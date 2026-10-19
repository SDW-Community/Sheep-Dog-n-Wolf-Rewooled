/* the cannon input context (input_context.h). The cannons: CanonSimple's aiming, CanonSheep with Ralph inside */
#include "../input_context.h"

/* the cannon's aiming: fire on the gameplay Action's keys and button, leave on the right mouse button, Backspace or
 * the north button (Triangle, as on the disc) */
static const char *const s_cannonNames[CN_COUNT] = {"FIRE", "EXIT"};
static const InputBindingRef s_cannonDefaults[CN_COUNT][INPUT_MAX_BINDINGS] = {
    /* CN_FIRE */ {MOUSE(0), KEY(DIK_X), PAD(INPUT_PAD_WEST), NONE},
    /* CN_EXIT */ {MOUSE(1), KEY(DIK_BACK), PAD(INPUT_PAD_NORTH), NONE},
};
/* Legacy Controls: fire where the legacy Action is (X, the south button); no mouse */
static const InputBindingRef s_cannonLegacyDefaults[CN_COUNT][INPUT_MAX_BINDINGS] = {
    /* CN_FIRE */ {KEY(DIK_X), PAD(INPUT_PAD_SOUTH), NONE, NONE},
    /* CN_EXIT */ {KEY(DIK_BACK), PAD(INPUT_PAD_NORTH), NONE, NONE},
};

static const char *const s_cannonAxisNames[CX_COUNT] = {"AIM", "STEP"};
static const InputAxisBindingRef s_cannonAxisDefaults[CX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* CX_AIM  */ {AXIS(AXSRC_MOUSE), AXIS(AXSRC_PAD_RIGHT_STICK), AXIS_NONE},
    /* CX_STEP */ {AXIS_KEYS(DIK_W, DIK_D, DIK_S, DIK_A), AXIS(AXSRC_PAD_DPAD), AXIS_NONE},
};
/* Legacy Controls: the disc's layout, no mouse (it is not captured then); the arrows, as the legacy Move */
static const InputAxisBindingRef s_cannonLegacyAxisDefaults[CX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* CX_AIM  */ {AXIS(AXSRC_PAD_RIGHT_STICK), AXIS_NONE, AXIS_NONE},
    /* CX_STEP */ {AXIS_KEYS(DIK_UP, DIK_RIGHT, DIK_DOWN, DIK_LEFT), AXIS(AXSRC_PAD_DPAD), AXIS_NONE},
};

const InputContextDef g_inputCtxCannon = {"CANNON", CN_COUNT, s_cannonNames, s_cannonDefaults, 0, 0, CX_COUNT,
                                          s_cannonAxisNames, s_cannonAxisDefaults, -1, 0, s_cannonLegacyDefaults,
                                          s_cannonLegacyAxisDefaults, 0};
