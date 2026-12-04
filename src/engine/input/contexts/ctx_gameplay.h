/* the gameplay context's actions and axes (ctx_gameplay.cpp) */
#ifndef SDW_CTX_GAMEPLAY_H
#define SDW_CTX_GAMEPLAY_H

/* saved bindings are read by index (Input_LoadBindings): new actions only ever go at the end, before GA_COUNT */
enum GameplayAction {
    GA_JUMP,
    GA_RUN,
    GA_ACTION,
    GA_SNEAK,
    GA_LOOK,
    GA_ITEMWHEEL,
    GA_CAM_LEFT,
    GA_CAM_RIGHT,
    GA_MAP,
    GA_PAUSE,
    GA_STOP_RUN, /* no binding: the gameplay hook presses it when the movement key opposite a tap-run is pressed */
    GA_EXIT_ROBOT,
    GA_SLOT_1, /* the hotbar (inventory_hotbar.h): its ten slots, the number row 1 .. 9 then 0; on with the hotbar */
    GA_SLOT_2,
    GA_SLOT_3,
    GA_SLOT_4,
    GA_SLOT_5,
    GA_SLOT_6,
    GA_SLOT_7,
    GA_SLOT_8,
    GA_SLOT_9,
    GA_SLOT_10,
    GA_SLOT_PREV, /* the hotbar's cursor one slot left / right (the d-pad), choosing once it rests */
    GA_SLOT_NEXT,
    GA_COUNT
};
enum GameplayAxis { GX_MOVE, GX_LOOK, GX_COUNT };

/* Action's press edge for the objects that read it themselves, outside ScnControllable::ReadPad (the struggles out of
 * the wolf trap and Gossamer's hug, ...): live from this context; in an attract demo from the recorded pad, as the
 * disc read it (its Cross slot in g_inputMap: the Action button) */
u8 Gameplay_ActionPressed();

#endif
