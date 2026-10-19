/* the catapult context's actions and axes (ctx_catapult.cpp) */
#ifndef SDW_CTX_CATAPULT_H
#define SDW_CTX_CATAPULT_H

enum CatapultAction { CT_LEFT, CT_RIGHT, CT_EXIT, CT_COUNT }; /* the catapult: less / more power, let go of it */
enum CatapultAxis { CPX_POWER, CPX_COUNT }; /* the catapult's left stick: power by how far it is pushed (x) */

#endif
