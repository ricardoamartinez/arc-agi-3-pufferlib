#ifndef VC33_LEVELS_H
#define VC33_LEVELS_H

#include "../arcengine.h"

/* Initialize all vc33 levels (7 total) */
void vc33_init_all_levels(ARCGame* game);

/* Individual level creation functions */
void vc33_create_level_1(Level* level);
void vc33_create_level_2(Level* level);
void vc33_create_level_3(Level* level);
void vc33_create_level_4(Level* level);
void vc33_create_level_5(Level* level);
void vc33_create_level_6(Level* level);
void vc33_create_level_7(Level* level);

#endif
