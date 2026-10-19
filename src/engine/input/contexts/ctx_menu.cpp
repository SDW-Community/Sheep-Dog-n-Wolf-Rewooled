/* the menu input context (input_context.h). The menus: directions repeat while held */
#include "../input_context.h"

static const char *const s_menuNames[MA_COUNT] = {"UP", "DOWN", "LEFT", "RIGHT", "OK", "BACK"};
/* the menus' own keys (InputMgr::Poll reads the arrows, Enter and Esc outside the binding table), the d-pad and the
 * left stick, Cross / Triangle as Pad_MenuPressed tests them */
static const InputBindingRef s_menuDefaults[MA_COUNT][INPUT_MAX_BINDINGS] = {
    /* MA_UP      */ {KEY(DIK_UP), DPAD(PLATFORM_DPAD_UP), AXIS_NEG(1), NONE},
    /* MA_DOWN    */ {KEY(DIK_DOWN), DPAD(PLATFORM_DPAD_DOWN), AXIS_POS(1), NONE},
    /* MA_LEFT    */ {KEY(DIK_LEFT), DPAD(PLATFORM_DPAD_LEFT), AXIS_NEG(0), NONE},
    /* MA_RIGHT   */ {KEY(DIK_RIGHT), DPAD(PLATFORM_DPAD_RIGHT), AXIS_POS(0), NONE},
    /* Nintendo pads confirm with A (east) and go back with B (south); the others as the PlayStation game */
    /* MA_CONFIRM */ {KEY(DIK_RETURN), PAD(INPUT_PAD_SOUTH), PAD_ON(INPUT_FAMILY_NINTENDO, INPUT_PAD_EAST), NONE},
    /* MA_BACK    */ {KEY(DIK_ESCAPE), PAD(INPUT_PAD_NORTH), PAD_ON(INPUT_FAMILY_NINTENDO, INPUT_PAD_SOUTH), NONE},
};

const InputContextDef g_inputCtxMenu = {"MENU", MA_COUNT, s_menuNames, s_menuDefaults, 0, 1, 0, 0, 0, -1, 0, 0, 0, 0};
