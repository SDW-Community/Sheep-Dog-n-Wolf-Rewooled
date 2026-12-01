# Post-processing shaders

Put a compiled shader (`.spv`) in a `shaders` folder next to the game's data (the folder that holds `Levels`) and
the game runs every frame through it on the way to the window. Delete or move it to go back to the plain picture.
Only one is used: if there are several, the first by name, and the log names the others.

It needs the SDL3 renderer (the default). The shader is read at start-up: restart the game after changing it.

## Writing one

A shader is a **fragment shader compiled to SPIR-V**. The game turns it into what the graphics backend needs (Vulkan,
Metal, Direct3D) itself, through SDL_shadercross. Write it in GLSL or HLSL and compile it with:

- GLSL: [glslang](https://github.com/KhronosGroup/glslang/releases): `glslang -V -o myshader.spv myshader.frag`
- HLSL: [DXC](https://github.com/microsoft/DirectXShaderCompiler/releases):
  `dxc -spirv -T ps_6_0 -E main -Fo myshader.spv myshader.hlsl`

`scanlines.frag` here is a complete example (`scanlines.spv` is it compiled).

### What it gets

| | GLSL | HLSL (with `-spirv`) |
|---|---|---|
| The frame's coordinate, (0, 0) top left to (1, 1) bottom right | `layout(location = 0) in vec2` | `float2 : TEXCOORD0` |
| The frame (linear filtering, clamped to the edges) | `layout(set = 2, binding = 0) uniform sampler2D` | `Texture2D : register(t0, space2)` + `SamplerState : register(s0, space2)` |
| The uniform block below | `layout(set = 3, binding = 0, std140) uniform` | `cbuffer : register(b0, space3)` |
| Its output, the window's colour | `layout(location = 0) out vec4` | `float4 : SV_Target0` |

The uniform block, all optional (a shader may leave it out):

```glsl
layout(set = 3, binding = 0, std140) uniform Params {
    vec4 SourceSize; // the frame: width, height, 1 / width, 1 / height
    vec4 OutputSize; // the picture in the window, without the black bars: the same
    uint FrameCount; // frames shown so far, for animation
};
```

The frame is the game's render size (the launcher's resolution, 1920 x 1080 by default), not the original's 640 x 480:
effects that work per source pixel (scanlines, CRT masks) look best at a low resolution, or, like the example, count
their lines themselves.

A shader may use one texture (the frame) and one uniform block; one that uses more, or does not compile for the
backend, is skipped with a line in the log saying why, and the picture is shown as without it.
