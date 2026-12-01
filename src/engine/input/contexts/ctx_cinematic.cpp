/* the cinematic input context (input_context.h). Skipping a cinematic */
#include "../input_context.h"

static const char *const s_cineNames[CA_COUNT] = {"SKIP"};
static const InputBindingRef s_cineDefaults[CA_COUNT][INPUT_MAX_BINDINGS] = {
    {KEY(DIK_ESCAPE), PAD(INPUT_BIND_START), PAD(INPUT_BIND_CROSS), INPUT_MOUSE(0)}};

const InputContextDef g_inputCtxCinematic = {"CINEMATIC", CA_COUNT, s_cineNames, s_cineDefaults, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0};
