#ifndef FT09_LEVELS_H
#define FT09_LEVELS_H

#include "../arcengine.h"

/* Initialize all ft09 levels (6 total) */
void ft09_init_all_levels(ARCGame* game);

/* Individual level creation functions */
void ft09_create_level_1(Level* level);
void ft09_create_level_2(Level* level);
void ft09_create_level_3(Level* level);
void ft09_create_level_4(Level* level);
void ft09_create_level_5(Level* level);
void ft09_create_level_6(Level* level);

#endif
