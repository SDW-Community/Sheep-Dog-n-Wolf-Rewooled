/* the text box input context (input_context.h): on top while a box waits for the player (interface.cpp's box input:
 * the yes / no questions of Ui_DrawTextBox, the answer lists of Ui_DrawMenuBox, the signs' messages). Confirm picks
 * the row under the cursor or closes a message, Cancel answers No, closes a list unanswered or closes a message. The
 * directions repeat while held. No Escape: it opens the pause menu */
#include "../input_context.h"

static const char *const s_textBoxNames[TB_COUNT] = {"UP", "DOWN", "OK", "CANCEL"};
static const InputBindingRef s_textBoxDefaults[TB_COUNT][INPUT_MAX_BINDINGS] = {
    /* TB_UP      */ {KEY(DIK_UP), KEY(DIK_W), DPAD(PLATFORM_DPAD_UP), AXIS_NEG(1)},
    /* TB_DOWN    */ {KEY(DIK_DOWN), KEY(DIK_S), DPAD(PLATFORM_DPAD_DOWN), AXIS_POS(1)},
    /* TB_CONFIRM */ {MOUSE(0), KEY(DIK_RETURN), KEY(DIK_SPACE), PAD(INPUT_PAD_SOUTH)},
    /* TB_CANCEL  */ {MOUSE(1), KEY(DIK_BACK), PAD(INPUT_PAD_EAST), NONE},
};
/* Legacy Controls: the disc's keys (the arrows; Cross on X), no mouse */
static const InputBindingRef s_textBoxLegacyDefaults[TB_COUNT][INPUT_MAX_BINDINGS] = {
    /* TB_UP      */ {KEY(DIK_UP), DPAD(PLATFORM_DPAD_UP), AXIS_NEG(1), NONE},
    /* TB_DOWN    */ {KEY(DIK_DOWN), DPAD(PLATFORM_DPAD_DOWN), AXIS_POS(1), NONE},
    /* TB_CONFIRM */ {KEY(DIK_X), KEY(DIK_RETURN), PAD(INPUT_PAD_SOUTH), NONE},
    /* TB_CANCEL  */ {KEY(DIK_BACK), PAD(INPUT_PAD_EAST), NONE, NONE},
};

const InputContextDef g_inputCtxTextBox = {"TEXTBOX", TB_COUNT, s_textBoxNames, s_textBoxDefaults, 0, 1, 0, 0, 0, -1,
                                           0,         s_textBoxLegacyDefaults, 0, 0};
