/* the gameplay context's actions and axes (ctx_gameplay.cpp) */
#ifndef SDW_CTX_GAMEPLAY_H
#define SDW_CTX_GAMEPLAY_H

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
    GA_COUNT
};
enum GameplayAxis { GX_MOVE, GX_LOOK, GX_COUNT };

#endif
