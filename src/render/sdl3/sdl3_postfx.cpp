/*
 * The player's post-processing shader (sdl3_postfx.h; its contract: docs/shaders/README.md).
 *
 * At start-up the shaders folder next to the game's data is looked in for *.spv files; the first by name is the one
 * used, the others are named in the log. It must be a SPIR-V fragment shader. SDL_shadercross makes it, and this
 * pass's own vertex shader (shaders/postfx.vert, one triangle over the picture), for the backend in use: SPIR-V as it
 * is for Vulkan, MSL for Metal, DXBC through the system's d3dcompiler_47.dll for Direct3D. A file that cannot be used
 * is logged and left out: the frame is then copied into the window as without one.
 *
 * Each frame the pass draws into the swapchain texture, over the rectangle the frame is scaled into (the aspect kept,
 * black bars around it), with the frame as texture 0 (linear filtering, clamped) and a uniform block of its sizes and
 * a frame counter.
 */
#include <SDL3/SDL.h>
#include <SDL3_shadercross/SDL_shadercross.h>

#include "sdl3_postfx.h"
#include "sdl3_postfx_vs.h"
#include "../../platform/platform.h"

#define POSTFX_FOLDER "shaders"
#define SPIRV_MAGIC 0x07230203u
#define SPIRV_OP_ENTRY_POINT 15
#define SPIRV_MODEL_FRAGMENT 4

struct Sdl3PostFx {
    SDL_GPUShader *vertexShader, *fragmentShader;
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUSampler *sampler;
    Uint32 numSamplers; /* 0 or 1: the frame */
};

/* the fragment shader's uniform block (set 3, binding 0; std140) */
struct PostFxParams {
    float sourceSize[4]; /* the frame: width, height, 1 / width, 1 / height */
    float outputSize[4]; /* the picture in the window, without the bars: the same */
    Uint32 frameCount;
    Uint32 pad[3];
};

static int s_shadercrossReady;

/* the name of the first fragment entry point of a SPIR-V module (OpEntryPoint, execution model Fragment); 0 when
 * there is none. Glslang names it "main", dxc after its -E */
static const char *PostFx_FragmentEntry(const Uint32 *words, size_t count)
{
    size_t i = 5; /* after the header: magic, version, generator, bound, schema */
    while (i < count) {
        Uint32 length = words[i] >> 16, opcode = words[i] & 0xffff;
        if (!length || i + length > count)
            return 0;
        if (opcode == SPIRV_OP_ENTRY_POINT && length >= 4 && words[i + 1] == SPIRV_MODEL_FRAGMENT) {
            const char *name = (const char *)&words[i + 3];
            size_t k, room = (size_t)(length - 3) * 4;
            for (k = 0; k < room; k++)
                if (!name[k]) /* the literal ends inside the instruction */
                    return name;
        }
        i += length;
    }
    return 0;
}

static int SDLCALL PostFx_CompareNames(const void *a, const void *b)
{
    return SDL_strcmp(*(char *const *)a, *(char *const *)b);
}

/* the path of the first *.spv of the shaders folder by name, in out; 0 when there is none */
static int PostFx_FindFile(char *out, int size)
{
    char base[1024], folder[1100];
    char **names;
    int count = 0, i;
    if (!Platform_GetBasePath(base, sizeof(base)))
        base[0] = 0;
    SDL_snprintf(folder, sizeof(folder), "%s%s", base, POSTFX_FOLDER);
    names = SDL_GlobDirectory(folder, "*.spv", SDL_GLOB_CASEINSENSITIVE, &count);
    if (!names || count <= 0) {
        SDL_free(names);
        return 0;
    }
    SDL_qsort(names, (size_t)count, sizeof(names[0]), PostFx_CompareNames);
    SDL_snprintf(out, size, "%s/%s", folder, names[0]);
    for (i = 1; i < count; i++)
        SDL_Log("SheepD3D: shader %s/%s not used: only the first by name (%s) is", POSTFX_FOLDER, names[i], names[0]);
    SDL_free(names);
    return 1;
}

static SDL_GPUShader *PostFx_MakeShader(SDL_GPUDevice *gpu, const Uint8 *code, size_t size, const char *entry,
                                        SDL_ShaderCross_ShaderStage stage,
                                        const SDL_ShaderCross_GraphicsShaderResourceInfo *resources)
{
    SDL_ShaderCross_SPIRV_Info info;
    SDL_zero(info);
    info.bytecode = code;
    info.bytecode_size = size;
    info.entrypoint = entry;
    info.shader_stage = stage;
    return SDL_ShaderCross_CompileGraphicsShaderFromSPIRV(gpu, &info, resources, 0);
}

Sdl3PostFx *Sdl3PostFx_Load(SDL_GPUDevice *gpu, SDL_Window *window)
{
    char path[1200];
    void *file;
    size_t size = 0;
    const char *entry, *name;
    SDL_ShaderCross_GraphicsShaderMetadata *meta;
    SDL_ShaderCross_GraphicsShaderResourceInfo none;
    SDL_GPUGraphicsPipelineCreateInfo pipe;
    SDL_GPUColorTargetDescription target;
    SDL_GPUSamplerCreateInfo sampler;
    Sdl3PostFx *fx;

    if (!PostFx_FindFile(path, sizeof(path)))
        return 0;
    name = SDL_strrchr(path, '/') ? SDL_strrchr(path, '/') + 1 : path;
    if (!(file = SDL_LoadFile(path, &size))) {
        SDL_Log("SheepD3D: shader %s: %s", name, SDL_GetError());
        return 0;
    }
    if (size < 20 || size % 4 || ((const Uint32 *)file)[0] != SPIRV_MAGIC) {
        SDL_Log("SheepD3D: shader %s: not SPIR-V (compile it with glslang -V or dxc -spirv)", name);
        SDL_free(file);
        return 0;
    }
    if (!(entry = PostFx_FragmentEntry((const Uint32 *)file, size / 4))) {
        SDL_Log("SheepD3D: shader %s: no fragment shader in it", name);
        SDL_free(file);
        return 0;
    }
    if (!s_shadercrossReady && !(s_shadercrossReady = SDL_ShaderCross_Init())) {
        SDL_Log("SheepD3D: shader %s: SDL_shadercross: %s", name, SDL_GetError());
        SDL_free(file);
        return 0;
    }
    if (!(meta = SDL_ShaderCross_ReflectGraphicsSPIRV((const Uint8 *)file, size, 0))) {
        SDL_Log("SheepD3D: shader %s: %s", name, SDL_GetError());
        SDL_free(file);
        return 0;
    }
    if (meta->resource_info.num_samplers > 1 || meta->resource_info.num_uniform_buffers > 1 ||
        meta->resource_info.num_storage_textures || meta->resource_info.num_storage_buffers) {
        SDL_Log("SheepD3D: shader %s: uses %u textures, %u uniform blocks, %u storage textures and %u storage "
                "buffers; it may use one texture (the frame) and one uniform block",
                name, (unsigned)meta->resource_info.num_samplers, (unsigned)meta->resource_info.num_uniform_buffers,
                (unsigned)meta->resource_info.num_storage_textures, (unsigned)meta->resource_info.num_storage_buffers);
        SDL_free(meta);
        SDL_free(file);
        return 0;
    }

    fx = (Sdl3PostFx *)SDL_calloc(1, sizeof(*fx));
    fx->numSamplers = meta->resource_info.num_samplers;
    SDL_zero(none);
    fx->vertexShader = PostFx_MakeShader(gpu, (const Uint8 *)g_sdl3_postfx_vs_spirv, sizeof(g_sdl3_postfx_vs_spirv),
                                         "main", SDL_SHADERCROSS_SHADERSTAGE_VERTEX, &none);
    fx->fragmentShader = PostFx_MakeShader(gpu, (const Uint8 *)file, size, entry,
                                           SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT, &meta->resource_info);
    SDL_free(meta);
    SDL_free(file);
    if (!fx->vertexShader || !fx->fragmentShader) {
        SDL_Log("SheepD3D: shader %s: %s", name, SDL_GetError());
        Sdl3PostFx_Release(fx, gpu);
        return 0;
    }

    SDL_zero(target);
    target.format = SDL_GetGPUSwapchainTextureFormat(gpu, window);
    SDL_zero(pipe);
    pipe.vertex_shader = fx->vertexShader;
    pipe.fragment_shader = fx->fragmentShader;
    pipe.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipe.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipe.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipe.target_info.color_target_descriptions = &target;
    pipe.target_info.num_color_targets = 1;
    SDL_zero(sampler);
    sampler.min_filter = sampler.mag_filter = SDL_GPU_FILTER_LINEAR;
    sampler.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    if (!(fx->pipeline = SDL_CreateGPUGraphicsPipeline(gpu, &pipe)) ||
        !(fx->sampler = SDL_CreateGPUSampler(gpu, &sampler))) {
        SDL_Log("SheepD3D: shader %s: %s", name, SDL_GetError());
        Sdl3PostFx_Release(fx, gpu);
        return 0;
    }
    SDL_Log("SheepD3D: post-processing with %s/%s", POSTFX_FOLDER, name);
    return fx;
}

void Sdl3PostFx_Release(Sdl3PostFx *fx, SDL_GPUDevice *gpu)
{
    if (!fx)
        return;
    if (fx->pipeline)
        SDL_ReleaseGPUGraphicsPipeline(gpu, fx->pipeline);
    if (fx->sampler)
        SDL_ReleaseGPUSampler(gpu, fx->sampler);
    if (fx->vertexShader)
        SDL_ReleaseGPUShader(gpu, fx->vertexShader);
    if (fx->fragmentShader)
        SDL_ReleaseGPUShader(gpu, fx->fragmentShader);
    SDL_free(fx);
}

void Sdl3PostFx_Draw(Sdl3PostFx *fx, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *swapchain, SDL_GPUTexture *source,
                     Uint32 sourceWidth, Uint32 sourceHeight, const SDL_FRect *dest, Uint32 frame)
{
    SDL_GPUColorTargetInfo color;
    SDL_GPURenderPass *pass;
    SDL_GPUViewport viewport;
    SDL_GPUTextureSamplerBinding binding;
    PostFxParams params;

    SDL_zero(params);
    params.sourceSize[0] = (float)sourceWidth;
    params.sourceSize[1] = (float)sourceHeight;
    params.sourceSize[2] = 1.0f / (float)sourceWidth;
    params.sourceSize[3] = 1.0f / (float)sourceHeight;
    params.outputSize[0] = dest->w;
    params.outputSize[1] = dest->h;
    params.outputSize[2] = 1.0f / dest->w;
    params.outputSize[3] = 1.0f / dest->h;
    params.frameCount = frame;
    SDL_PushGPUFragmentUniformData(cmd, 0, &params, sizeof(params));

    SDL_zero(color);
    color.texture = swapchain;
    color.load_op = SDL_GPU_LOADOP_CLEAR; /* black bars */
    color.clear_color.a = 1.0f;
    color.store_op = SDL_GPU_STOREOP_STORE;
    if (!(pass = SDL_BeginGPURenderPass(cmd, &color, 1, 0)))
        return;
    SDL_zero(viewport);
    viewport.x = dest->x;
    viewport.y = dest->y;
    viewport.w = dest->w;
    viewport.h = dest->h;
    viewport.max_depth = 1.0f;
    SDL_SetGPUViewport(pass, &viewport);
    SDL_BindGPUGraphicsPipeline(pass, fx->pipeline);
    if (fx->numSamplers) {
        binding.texture = source;
        binding.sampler = fx->sampler;
        SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1);
    }
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
}
