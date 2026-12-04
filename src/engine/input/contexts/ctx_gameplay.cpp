/* the gameplay input context (input_context.h). Ralph's controls, saved and rebindable; running by tapping a movement key */
#include "../input_context.h"

#include "sdw_classes.h" /* Pad */
#include "../../input.h" /* g_legacyControls, g_pad, g_inputMap */

extern s32 g_rawTimeMs; /* the real time in ms, unscaled, unpaused (time.cpp) */

static void Gameplay_PostProcess(u8 ctx, u32 *down);

static const char *const s_gameplayNames[GA_COUNT] = {
    "JUMP",  "RUN",   "ACTION", "SNEAK", "LOOK",  "WHEEL", "CAM-L",  "CAM-R",  "MAP",    "PAUSE", "STOP",   "EXIT_ROBOT",
    "SLOT1", "SLOT2", "SLOT3",  "SLOT4", "SLOT5", "SLOT6", "SLOT7",  "SLOT8",  "SLOT9",  "SLOT10", "SLOT-L", "SLOT-R"};
/* the hotbar's, the same in both layouts: the number row, the d-pad (taken from Move while the hotbar is on) */
#define GAMEPLAY_HOTBAR_DEFAULTS                                            \
    /* GA_SLOT_1    */ {INPUT_KEY(DIK_1), NONE, NONE, NONE},                \
    /* GA_SLOT_2    */ {INPUT_KEY(DIK_2), NONE, NONE, NONE},                \
    /* GA_SLOT_3    */ {INPUT_KEY(DIK_3), NONE, NONE, NONE},                \
    /* GA_SLOT_4    */ {INPUT_KEY(DIK_4), NONE, NONE, NONE},                \
    /* GA_SLOT_5    */ {INPUT_KEY(DIK_5), NONE, NONE, NONE},                \
    /* GA_SLOT_6    */ {INPUT_KEY(DIK_6), NONE, NONE, NONE},                \
    /* GA_SLOT_7    */ {INPUT_KEY(DIK_7), NONE, NONE, NONE},                \
    /* GA_SLOT_8    */ {INPUT_KEY(DIK_8), NONE, NONE, NONE},                \
    /* GA_SLOT_9    */ {INPUT_KEY(DIK_9), NONE, NONE, NONE},                \
    /* GA_SLOT_10   */ {INPUT_KEY(DIK_0), NONE, NONE, NONE},                \
    /* GA_SLOT_PREV */ {INPUT_DPAD(PLATFORM_DPAD_LEFT), NONE, NONE, NONE},  \
    /* GA_SLOT_NEXT */ {INPUT_DPAD(PLATFORM_DPAD_RIGHT), NONE, NONE, NONE},
/* the context's own bindings, besides the game's that it follows (s_gameplayFollow) */
static const InputBindingRef s_gameplayDefaults[GA_COUNT][INPUT_MAX_BINDINGS] = {
    /* GA_JUMP      */ {INPUT_KEY(DIK_SPACE), INPUT_PAD(INPUT_PAD_SOUTH), NONE, NONE},
    /* GA_RUN       */ {INPUT_KEY(DIK_Z), INPUT_PAD(INPUT_PAD_EAST), NONE, NONE},
    /* GA_ACTION    */ {INPUT_MOUSE(0), INPUT_KEY(DIK_X), INPUT_PAD(INPUT_PAD_WEST), NONE},
    /* GA_SNEAK     */ {INPUT_KEY(DIK_LSHIFT), INPUT_PAD(INPUT_BIND_R1), NONE, NONE},
    /* GA_LOOK      */ {INPUT_KEY(DIK_C), INPUT_PAD(INPUT_BIND_L3), NONE, NONE},
    /* GA_ITEMWHEEL */ {INPUT_KEY(DIK_LMENU), INPUT_PAD(INPUT_BIND_L1), NONE, NONE},
    /* GA_CAM_LEFT  */ {INPUT_KEY(DIK_Q), INPUT_PAD(INPUT_BIND_L2), NONE, NONE},
    /* GA_CAM_RIGHT */ {INPUT_KEY(DIK_E), INPUT_PAD(INPUT_BIND_R2), NONE, NONE},
    /* GA_MAP       */ {INPUT_KEY(DIK_TAB), INPUT_PAD(INPUT_BIND_SELECT), NONE, NONE},
    /* GA_PAUSE     */ {INPUT_KEY(DIK_ESCAPE), INPUT_PAD(INPUT_BIND_START), NONE, NONE},
    /* GA_STOP_RUN  */ {NONE, NONE, NONE, NONE}, /* pressed by Gameplay_PostProcess only */
    /* GA_EXIT_ROBOT */ {INPUT_MOUSE(1), INPUT_PAD(INPUT_BIND_L3), NONE, NONE}, /* stop driving the robot */
    GAMEPLAY_HOTBAR_DEFAULTS
};
/* Legacy Controls: the disc's keyboard layout (DefKConf.BSC; sneak on C, the port's change: macOS takes Ctrl + the
 * arrows), the arrows to move. The controller as in the new controls */
static const InputBindingRef s_gameplayLegacyDefaults[GA_COUNT][INPUT_MAX_BINDINGS] = {
    /* GA_JUMP      */ {INPUT_KEY(DIK_SPACE), INPUT_PAD(INPUT_PAD_WEST), NONE, NONE},
    /* GA_RUN       */ {INPUT_KEY(DIK_Z), INPUT_PAD(INPUT_PAD_EAST), NONE, NONE},
    /* GA_ACTION    */ {INPUT_KEY(DIK_X), INPUT_PAD(INPUT_PAD_SOUTH), NONE, NONE},
    /* GA_SNEAK     */ {INPUT_KEY(DIK_C), INPUT_PAD(INPUT_BIND_R1), NONE, NONE},
    /* GA_LOOK      */ {INPUT_KEY(DIK_LSHIFT), INPUT_PAD(INPUT_PAD_NORTH), NONE, NONE},
    /* GA_ITEMWHEEL */ {INPUT_KEY(DIK_LMENU), INPUT_PAD(INPUT_BIND_L1), NONE, NONE},
    /* GA_CAM_LEFT  */ {INPUT_KEY(DIK_A), INPUT_PAD(INPUT_BIND_L2), NONE, NONE},
    /* GA_CAM_RIGHT */ {INPUT_KEY(DIK_S), INPUT_PAD(INPUT_BIND_R2), NONE, NONE},
    /* GA_MAP       */ {INPUT_KEY(DIK_F12), INPUT_PAD(INPUT_BIND_SELECT), NONE, NONE},
    /* GA_PAUSE     */ {INPUT_KEY(DIK_ESCAPE), INPUT_PAD(INPUT_BIND_START), NONE, NONE},
    /* GA_STOP_RUN  */ {NONE, NONE, NONE, NONE},
    /* GA_EXIT_ROBOT */ {INPUT_KEY(DIK_LSHIFT), INPUT_PAD(INPUT_PAD_NORTH), NONE, NONE}, /* the disc's: the Look's */
    GAMEPLAY_HOTBAR_DEFAULTS
};

/* the remappable actions through g_inputMap (ScnControllable::ReadPad's g_padMasks indices: 4 camera left .. 11
 * jump); Select and Start are fixed */
static const InputFollow s_gameplayFollow[GA_COUNT] = {
    {FOLLOW_MASK, 4 + 11}, {FOLLOW_MASK, 4 + 9}, {FOLLOW_MASK, 4 + 10}, {FOLLOW_MASK, 4 + 7}, {FOLLOW_MASK, 4 + 8},
    {FOLLOW_MASK, 4 + 6},  {FOLLOW_MASK, 4 + 4}, {FOLLOW_MASK, 4 + 5},  {FOLLOW_SLOT, INPUT_BIND_SELECT},
    {FOLLOW_SLOT, INPUT_BIND_START}, {FOLLOW_NONE, 0},
};

/* Move: binding 0 is the game's movement keys (rebuilt every frame), then the left stick and the d-pad (the game
 * reads no d-pad in play: this context's own). Look: the right stick and the mouse */
static const char *const s_gameplayAxisNames[GX_COUNT] = {"MOVE", "LOOK"};
static const InputAxisBindingRef s_gameplayAxisDefaults[GX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* GX_MOVE */ {AXIS_KEYS(DIK_W, DIK_D, DIK_S, DIK_A), AXIS(AXSRC_PAD_LEFT_STICK), AXIS(AXSRC_PAD_DPAD)},
    /* GX_LOOK */ {AXIS(AXSRC_PAD_RIGHT_STICK), AXIS(AXSRC_MOUSE), AXIS_NONE},
};

static const InputAxisBindingRef s_gameplayLegacyAxisDefaults[GX_COUNT][INPUT_MAX_AXIS_BINDINGS] = {
    /* GX_MOVE */ {AXIS_KEYS(DIK_UP, DIK_RIGHT, DIK_DOWN, DIK_LEFT), AXIS(AXSRC_PAD_LEFT_STICK), AXIS(AXSRC_PAD_DPAD)},
    /* GX_LOOK */ {AXIS(AXSRC_PAD_RIGHT_STICK), AXIS(AXSRC_MOUSE), AXIS_NONE},
};

const InputContextDef g_inputCtxGameplay = {"GAMEPLAY", GA_COUNT, s_gameplayNames, s_gameplayDefaults, 0, 0,
                                            GX_COUNT, s_gameplayAxisNames, s_gameplayAxisDefaults, -1,
                                            Gameplay_PostProcess, s_gameplayLegacyDefaults,
                                            s_gameplayLegacyAxisDefaults, "InputGameplay"};

u8 Gameplay_ActionPressed()
{
    if (Input_GetMode() != INPUT_MODE_LIVE)
        return !(g_pad.cur.buttons & ~g_inputMap[INPUT_SLOT_CROSS]) &&
               (g_pad.prev.buttons & ~g_inputMap[INPUT_SLOT_CROSS]);
    return Input_Pressed(ICTX_GAMEPLAY, GA_ACTION);
}

/* ---- the gameplay context's custom logic ----
 * Running by repeated taps on a movement key (the new controls; not with Legacy Controls): the same key pressed
 * GP_RUN_TAPS times, each within GP_TAP_GAP_MS of the one before, the last one then held. The game keeps running
 * while the run button is TAPPED (Wolf::RunTapCheck: each tap 0.1 to 0.75 s after the last keeps the run, a faster one
 * cancels it, none ends it), so while the key is held GA_RUN is pressed for one frame every GP_RUN_TAP_MS; letting the
 * key go stops the taps and the Wolf, no longer steered, stops.
 * Stopping: while the key run with is held, or within the game's run window after it was let go, pressing the opposite
 * movement key presses GA_STOP_RUN (the Wolf brakes instead of turning round at a run) and counts as no tap.
 * The movement keys are the Move axis's (its binding 0: the game's, InputMgr keyTable 12..15), so rebinding Move moves
 * this too. (The same logic as InputMgr_TapRun, which feeds the game's g_pad until ScnControllable::ReadPad reads the
 * actions.) */
#define GP_RUN_TAPS 3       /* the presses that start a run */
#define GP_TAP_GAP_MS 300   /* the longest gap between two of them */
#define GP_RUN_TAP_MS 400   /* inside the game's window of 0.1 to 0.75 s (WolfMoveBank params[5], params[6]) */
#define GP_RUN_AFTER_MS 750 /* the game's run window: a run lasts this long after the last run tap */
#define GP_NONE 0xff

static struct {
    u8 wasDown[4];  /* the movement keys last frame: up, right, down, left (the Move axis's order) */
    u8 tapSlot;     /* the movement key tapped last, when, and its presses in a row so far */
    s32 tapTime;
    u8 tapCount;
    u8 runSlot;     /* the key held after its taps: running while it is held; GP_NONE none */
    s32 runTapTime; /* when GA_RUN was last pressed for it */
    u8 dirSlot;     /* the key the run is in, kept after the key is let go, for the stop */
    s32 dirTime;    /* when that key was last held */
} s_tapRun = {{0, 0, 0, 0}, GP_NONE, 0, 0, GP_NONE, 0, GP_NONE, 0};

static void Gameplay_ForgetTapRun()
{
    s_tapRun.tapSlot = s_tapRun.runSlot = s_tapRun.dirSlot = GP_NONE;
    s_tapRun.tapCount = 0;
}

static void Gameplay_PostProcess(u8 ctx, u32 *down)
{
    const InputAxisBindingRef *keys = Input_AxisBinding(ctx, GX_MOVE, 0);
    u8 slot, held;
    s32 now = g_rawTimeMs;
    if (!Input_IsTop(ctx) || g_legacyControls || keys->source != AXSRC_KEYS) {
        Gameplay_ForgetTapRun(); /* a menu or a minigame on top: no run carried past it */
        for (slot = 0; slot < 4; slot++)
            s_tapRun.wasDown[slot] = 0;
        return;
    }
    for (slot = 0; slot < 4; slot++) {
        held = Input_KeyDown(keys->keys[slot]);
        if (held && !s_tapRun.wasDown[slot]) {
            if (s_tapRun.dirSlot != GP_NONE && slot == ((s_tapRun.dirSlot + 2) & 3) && now >= s_tapRun.dirTime &&
                now - s_tapRun.dirTime <= GP_RUN_AFTER_MS) {
                *down |= 1u << GA_STOP_RUN; /* the opposite key: stop, and no tap counted from this press */
                Gameplay_ForgetTapRun();
            } else {
                if (slot == s_tapRun.tapSlot && now - s_tapRun.tapTime >= 0 && now - s_tapRun.tapTime <= GP_TAP_GAP_MS)
                    s_tapRun.tapCount++;
                else
                    s_tapRun.tapCount = 1; /* another key, or too late: counting again from this press */
                if (s_tapRun.tapCount >= GP_RUN_TAPS) {
                    s_tapRun.runSlot = s_tapRun.dirSlot = slot;
                    s_tapRun.runTapTime = now - GP_RUN_TAP_MS; /* the first tap at once */
                    s_tapRun.tapCount = 0;
                }
                s_tapRun.tapSlot = slot;
                s_tapRun.tapTime = now;
            }
        }
        s_tapRun.wasDown[slot] = held;
    }
    if (s_tapRun.runSlot != GP_NONE && !Input_KeyDown(keys->keys[s_tapRun.runSlot]))
        s_tapRun.runSlot = GP_NONE; /* let go: no more taps */
    if (s_tapRun.runSlot == GP_NONE)
        return;
    s_tapRun.dirTime = now; /* the opposite key stops the run until GP_RUN_AFTER_MS after this */
    if (now - s_tapRun.runTapTime >= GP_RUN_TAP_MS || now < s_tapRun.runTapTime) {
        s_tapRun.runTapTime = now;
        *down |= 1u << GA_RUN; /* one frame: a tap */
    }
}
