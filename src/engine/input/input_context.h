/* The input contexts' definitions (input_actions.h): what a context is, for the engine (input_actions.cpp) and the
 * files that define one each (contexts/ctx_*.cpp). Not for the game's readers: they use input_actions.h. */
#ifndef SDW_INPUT_CONTEXT_H
#define SDW_INPUT_CONTEXT_H

#include "sdw_types.h"
#include "sdw_enums.h"
#include "../../sdk/dinput.h"
#include "../../platform/platform.h"
#include "input_actions.h"

/* bindings for the tables, short: KEY(DIK_X), MOUSE(0), PAD(INPUT_PAD_SOUTH), DPAD(PLATFORM_DPAD_UP) */
#define KEY(k) {SRC_KEY, k}
#define MOUSE(b) {SRC_MOUSE, b}
#define PAD(slot) {SRC_PAD_BUTTON, slot}                    /* on every controller */
#define PAD_ON(family, slot) {SRC_PAD_BUTTON, slot, family} /* only on that family (INPUT_FAMILY_*) */
#define DPAD(d) {SRC_PAD_DPAD, d}
#define AXIS_POS(a) {SRC_PAD_AXIS_POS, a}
#define AXIS_NEG(a) {SRC_PAD_AXIS_NEG, a}
#define NONE {SRC_NONE, 0}

/* where a following context's action is on the PlayStation pad */
enum {
    FOLLOW_NONE,
    FOLLOW_SLOT, /* a fixed slot (INPUT_BIND_*) */
    FOLLOW_MASK, /* the slot g_inputMap[arg] currently points at (the remappable actions) */
};
struct InputFollow {
    u8 kind;
    u8 arg;
};

struct InputContextDef {
    const char *name;
    u8 actionCount;
    const char *const *actionNames;
    const InputBindingRef (*defaults)[INPUT_MAX_BINDINGS];
    const InputFollow *followsSlot; /* per action, or 0: the context has its own bindings only */
    u8 autoRepeat;                  /* held actions repeat (Input_Repeat) */
    u8 axisCount;
    const char *const *axisNames;
    const InputAxisBindingRef (*axisDefaults)[INPUT_MAX_AXIS_BINDINGS];
    s8 followsMoveKeys; /* the axis whose binding 0 is rebuilt from the game's movement keys (keyTable 12..15); -1 */
    /* custom logic after the bindings are read (and before the edges, the swallowing and the repeats): it may set or
     * clear action bits in *down, actions no single binding can express. Called every frame, also when the context is
     * not on top (*down is 0 then): a chance to forget its state. 0 for most contexts */
    void (*postProcess)(u8 ctx, u32 *down);
    /* the defaults with Legacy Controls on (the disc's layout); 0: the same as `defaults` */
    const InputBindingRef (*legacyDefaults)[INPUT_MAX_BINDINGS];
    const InputAxisBindingRef (*legacyAxisDefaults)[INPUT_MAX_AXIS_BINDINGS];
    /* the CfgGame value its bindings are saved in (Input_SaveBindings); 0: not saved */
    const char *saveName;
};

#define AXIS_KEYS(u, r, d, l) {AXSRC_KEYS, {u, r, d, l}}
#define AXIS(src) {src, {0, 0, 0, 0}}
#define AXIS_NONE AXIS(AXSRC_NONE)

/* the contexts, one per file (contexts/ctx_*.cpp), in the order of InputContextId (input_actions.cpp's s_contexts) */
extern const InputContextDef g_inputCtxGameplay;
extern const InputContextDef g_inputCtxMenu;
extern const InputContextDef g_inputCtxDefuse;
extern const InputContextDef g_inputCtxCinematic;
extern const InputContextDef g_inputCtxDance;
extern const InputContextDef g_inputCtxCannon;
extern const InputContextDef g_inputCtxCatapult;
extern const InputContextDef g_inputCtxTelescope;
extern const InputContextDef g_inputCtxCamShot;
extern const InputContextDef g_inputCtxTextBox;

/* the engine's, for a context's postProcess hook */
u8 Input_KeyDown(u16 code); /* a key (DIK_*) down this frame */
const InputAxisBindingRef *Input_AxisBinding(u8 ctx, u8 axis, u8 k); /* binding k of an axis in use */

#endif
