/* the cannon context's actions and axes (ctx_cannon.cpp) */
#ifndef SDW_CTX_CANNON_H
#define SDW_CTX_CANNON_H

enum CannonAction { CN_FIRE, CN_EXIT, CN_COUNT }; /* CanonSimple's aiming */
/* the cannon: CX_AIM the sticks and the mouse (a speed / a distance), CX_STEP the movement keys and the d-pad (the
 * disc's d-pad aiming, which speeds up while held) */
enum CannonAxis { CX_AIM, CX_STEP, CX_COUNT };

#endif
