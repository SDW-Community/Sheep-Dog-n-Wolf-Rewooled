44// An example post-processing shader (docs/shaders/README.md): dark scanlines, 240 of them whatever the resolution
// (the game's own picture height), and a slight vignette. Compile it to SPIR-V and put the .spv in the shaders folder:
//   glslang -V -o scanlines.spv scanlines.frag
#version 450

layout(location = 0) in vec2 vTexCoord;      // the frame's coordinate: (0, 0) top left, (1, 1) bottom right
layout(location = 0) out vec4 FragColor;

layout(set = 2, binding = 0) uniform sampler2D Source; // the frame

layout(set = 3, binding = 0, std140) uniform Params {
    vec4 SourceSize; // the frame: width, height, 1 / width, 1 / height
    vec4 OutputSize; // the picture in the window (without the black bars): the same
    uint FrameCount; // frames shown so far
} params;

const float LINES = 240.0;  // scanlines over the picture's height
const float DEPTH = 0.35;   // how dark between them (0: none)

void main()
{
    vec3 color = texture(Source, vTexCoord).rgb;
    float line = fract(vTexCoord.y * LINES);                       // 0 .. 1 across one scanline
    float shade = 1.0 - DEPTH * (0.5 - 0.5 * cos(line * 6.2831853)); // brightest at the line's middle
    vec2 d = vTexCoord - 0.5;
    float vignette = 1.0 - 0.35 * dot(d, d);
    FragColor = vec4(color * shade * vignette, 1.0);
}
