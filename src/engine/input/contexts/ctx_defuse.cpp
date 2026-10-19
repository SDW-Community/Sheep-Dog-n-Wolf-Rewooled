/* the defuse input context (input_context.h). A mine's defusal (mine.cpp) */
#include "../input_context.h"

static const char *const s_defuseNames[DA_COUNT] = {"TOP", "RIGHT", "LEFT", "BOTTOM"};

static const InputBindingRef s_defuseDefaults[DA_COUNT][INPUT_MAX_BINDINGS] = {
        /* DA_TOP    */ {NONE, KEY(DIK_W), PAD(INPUT_BIND_TRIANGLE), DPAD(PLATFORM_DPAD_UP)},
        /* DA_RIGHT  */ {NONE, KEY(DIK_D), PAD(INPUT_BIND_CIRCLE), DPAD(PLATFORM_DPAD_RIGHT)},
        /* DA_LEFT   */ {NONE, KEY(DIK_A), PAD(INPUT_BIND_SQUARE), DPAD(PLATFORM_DPAD_LEFT)},
        /* DA_BOTTOM */ {NONE, KEY(DIK_S), PAD(INPUT_BIND_CROSS), DPAD(PLATFORM_DPAD_DOWN)},
};

const InputContextDef g_inputCtxDefuse = {"DEFUSE", DA_COUNT, s_defuseNames, s_defuseDefaults, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0};
