#ifndef LS20_LEVELS_H
#define LS20_LEVELS_H

#include "../arcengine.h"

/* Initialize all ls20 levels (7 total) */
void ls20_init_all_levels(ARCGame* game);

/* Individual level creation functions */
void ls20_create_level_1(Level* level);
void ls20_create_level_2(Level* level);
void ls20_create_level_3(Level* level);
void ls20_create_level_4(Level* level);
void ls20_create_level_5(Level* level);
void ls20_create_level_6(Level* level);
void ls20_create_level_7(Level* level);

#endif
