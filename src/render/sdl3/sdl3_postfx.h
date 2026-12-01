/* The player's post-processing shader (sdl3_postfx.cpp): a fragment shader in SPIR-V dropped in the shaders folder
 * next to the game's data, run over the finished frame on its way into the window. Without one the frame is copied
 * into the window as before (Sdl3RenderDevice::Present). docs/shaders/README.md is the shader's contract. */
#ifndef SDW_SDL3_POSTFX_H
#define SDW_SDL3_POSTFX_H

#include <SDL3/SDL.h>

struct Sdl3PostFx;

/* the first shaders/*.spv by name, made for this device and the window's format; 0 when there is none, or it could
 * not be used (the log says why) */
Sdl3PostFx *Sdl3PostFx_Load(SDL_GPUDevice *gpu, SDL_Window *window);
void Sdl3PostFx_Release(Sdl3PostFx *fx, SDL_GPUDevice *gpu);

/* the frame `source` (sourceWidth x sourceHeight) through the shader into `dest` of the swapchain texture, the rest
 * of it cleared black (the bars); `frame` counts the frames shown */
void Sdl3PostFx_Draw(Sdl3PostFx *fx, SDL_GPUCommandBuffer *cmd, SDL_GPUTexture *swapchain, SDL_GPUTexture *source,
                     Uint32 sourceWidth, Uint32 sourceHeight, const SDL_FRect *dest, Uint32 frame);

#endif
