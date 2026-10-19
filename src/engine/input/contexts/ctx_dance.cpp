/* the dance input context (input_context.h). Level 12's dance round (dancingghost_manager.cpp, dancingghost_track.cpp) */
#include "../input_context.h"

/* the dance's four steps: the defusal's keys, the face buttons and the d-pad */
static const char *const s_danceNames[DN_COUNT] = {"TOP", "RIGHT", "LEFT", "BOTTOM"};
static const InputBindingRef s_danceDefaults[DN_COUNT][INPUT_MAX_BINDINGS] = {
    /* DN_TOP    */ {KEY(DIK_W), PAD(INPUT_BIND_TRIANGLE), DPAD(PLATFORM_DPAD_UP), NONE},
    /* DN_RIGHT  */ {KEY(DIK_D), PAD(INPUT_BIND_CIRCLE), DPAD(PLATFORM_DPAD_RIGHT), NONE},
    /* DN_LEFT   */ {KEY(DIK_A), PAD(INPUT_BIND_SQUARE), DPAD(PLATFORM_DPAD_LEFT), NONE},
    /* DN_BOTTOM */ {KEY(DIK_S), PAD(INPUT_BIND_CROSS), DPAD(PLATFORM_DPAD_DOWN), NONE},
};

const InputContextDef g_inputCtxDance = {"DANCE", DN_COUNT, s_danceNames, s_danceDefaults, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0};
