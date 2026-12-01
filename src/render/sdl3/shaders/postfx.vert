// The post-processing pass's vertex shader (src/render/sdl3/sdl3_postfx.cpp): one triangle over the whole picture,
// from the vertex index alone (no vertex buffer). vTexCoord is the frame's texture coordinate, (0, 0) its top left
// and (1, 1) its bottom right - what the player's fragment shader (shaders/*.spv) receives at location 0.
//
// Compiled into sdl3_postfx_vs.h, SPIR-V that SDL_shadercross translates for the backend in use, with glslang
// (github.com/KhronosGroup/glslang releases):
//   glslang -V --vn g_sdl3_postfx_vs_spirv -o src/render/sdl3/sdl3_postfx_vs.h src/render/sdl3/shaders/postfx.vert
#version 450

layout(location = 0) out vec2 vTexCoord;

void main()
{
    vec2 uv = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2)); // (0, 0), (2, 0), (0, 2)
    vTexCoord = uv;
    gl_Position = vec4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
}
