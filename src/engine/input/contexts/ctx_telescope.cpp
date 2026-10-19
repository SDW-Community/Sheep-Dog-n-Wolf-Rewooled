/* the telescope input context (input_context.h). Looking through a telescope (telescope.cpp) */
#include "../input_context.h"

/* the telescope: as the cannon (leave on the right mouse button, Backspace or the north button), but with Legacy
 * Controls it is left as on the disc, with the Action (X, the south button) */
static const char *const s_telescopeNames[TS_COUNT] = {"EXIT"};
static const InputBindingRef s_telescopeDefaults[TS_COUNT][INPUT_MAX_BINDINGS] = {
    /* TS_EXIT */ {MOUSE(1), KEY(DIK_BACK), PAD(INPUT_PAD_NORTH), NONE},
};
static const InputBindingRef s_telescopeLegacyDefaults[TS_COUNT][INPUT_MAX_BINDINGS] = {
    /* TS_EXIT */ {KEY(DIK_X), PAD(INPUT_PAD_SOUTH), KEY(DIK_BACK), NONE},
};
/* looking: the right stick, the left one, the mouse (not with Legacy Controls); the movement keys and the d-pad */
static const char *const s_telescopeAxisNames[TX_COUNT] = {"LOOK", "STEP"};
static const InputAxisBindingRef s_telescopeAxisDefaults[TX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* TX_LOOK */ {AXIS(AXSRC_MOUSE), AXIS(AXSRC_PAD_RIGHT_STICK), AXIS(AXSRC_PAD_LEFT_STICK)},
    /* TX_STEP */ {AXIS_KEYS(DIK_W, DIK_D, DIK_S, DIK_A), AXIS(AXSRC_PAD_DPAD), AXIS_NONE},
};
static const InputAxisBindingRef s_telescopeLegacyAxisDefaults[TX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* TX_LOOK */ {AXIS(AXSRC_PAD_RIGHT_STICK), AXIS(AXSRC_PAD_LEFT_STICK), AXIS_NONE},
    /* TX_STEP */ {AXIS_KEYS(DIK_UP, DIK_RIGHT, DIK_DOWN, DIK_LEFT), AXIS(AXSRC_PAD_DPAD), AXIS_NONE},
};

const InputContextDef g_inputCtxTelescope = {"TELESCOPE", TS_COUNT, s_telescopeNames, s_telescopeDefaults, 0, 0,
                                             TX_COUNT, s_telescopeAxisNames, s_telescopeAxisDefaults, -1, 0,
                                             s_telescopeLegacyDefaults, s_telescopeLegacyAxisDefaults, 0};
