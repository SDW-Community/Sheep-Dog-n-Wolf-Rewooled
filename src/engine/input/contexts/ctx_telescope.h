/* the telescope context's actions and axes (ctx_telescope.cpp) */
#ifndef SDW_CTX_TELESCOPE_H
#define SDW_CTX_TELESCOPE_H

enum TelescopeAction { TS_EXIT, TS_COUNT }; /* the telescope: step back from it */
/* the telescope: TX_LOOK the sticks and the mouse, TX_STEP the movement keys and the d-pad (a fixed speed) */
enum TelescopeAxis { TX_LOOK, TX_STEP, TX_COUNT };

#endif
