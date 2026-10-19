/* the catapult input context (input_context.h). The catapult while Ralph works it (catapult.cpp) */
#include "../input_context.h"

/* the catapult while Ralph works it: left / right take power off / put it on at full speed (the movement keys, the
 * d-pad; the left stick is CPX_POWER, by how far it is pushed), and he lets go with the Action's keys and button as
 * on the disc, or Backspace */
static const char *const s_catapultNames[CT_COUNT] = {"LEFT", "RIGHT", "EXIT"};
static const InputBindingRef s_catapultDefaults[CT_COUNT][INPUT_MAX_BINDINGS] = {
    /* CT_LEFT  */ {KEY(DIK_A), DPAD(PLATFORM_DPAD_LEFT), NONE, NONE},
    /* CT_RIGHT */ {KEY(DIK_D), DPAD(PLATFORM_DPAD_RIGHT), NONE, NONE},
    /* CT_EXIT  */ {MOUSE(0), KEY(DIK_X), PAD(INPUT_PAD_WEST), KEY(DIK_BACK)},
};
/* Legacy Controls: the arrows, and the legacy Action (X, the south button); no mouse */
static const InputBindingRef s_catapultLegacyDefaults[CT_COUNT][INPUT_MAX_BINDINGS] = {
    /* CT_LEFT  */ {KEY(DIK_LEFT), DPAD(PLATFORM_DPAD_LEFT), NONE, NONE},
    /* CT_RIGHT */ {KEY(DIK_RIGHT), DPAD(PLATFORM_DPAD_RIGHT), NONE, NONE},
    /* CT_EXIT  */ {KEY(DIK_X), PAD(INPUT_PAD_SOUTH), KEY(DIK_BACK), NONE},
};
static const char *const s_catapultAxisNames[CPX_COUNT] = {"POWER"};
static const InputAxisBindingRef s_catapultAxisDefaults[CPX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* CPX_POWER */ {AXIS(AXSRC_PAD_LEFT_STICK), AXIS_NONE, AXIS_NONE},
};

const InputContextDef g_inputCtxCatapult = {"CATAPULT", CT_COUNT, s_catapultNames, s_catapultDefaults, 0, 0, CPX_COUNT,
                                            s_catapultAxisNames, s_catapultAxisDefaults, -1, 0,
                                            s_catapultLegacyDefaults, 0, 0};
