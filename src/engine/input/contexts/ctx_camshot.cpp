/* the camera shot input context (input_context.h). Skipping a launch's camera shot while it holds Ralph frozen
 * (objects/cam_shot.cpp: the seesaw, Rock, SmallRock). Its own context, not the cinematic's: a cinematic starting
 * during a shot pops and pushes ICTX_CINEMATIC (Cine::Start), which would take the shot's entry with it */
#include "../input_context.h"

/* Escape and the jump key, the left click, the controller's south face button */
static const char *const s_camShotNames[CSA_COUNT] = {"SKIP"};
static const InputBindingRef s_camShotDefaults[CSA_COUNT][INPUT_MAX_BINDINGS] = {
    {KEY(DIK_ESCAPE), KEY(DIK_SPACE), MOUSE(0), PAD(INPUT_PAD_SOUTH)}};

const InputContextDef g_inputCtxCamShot = {"CAMSHOT", CSA_COUNT, s_camShotNames, s_camShotDefaults, 0, 0,
                                           0,         0,         0,              -1, 0, 0, 0, 0};
