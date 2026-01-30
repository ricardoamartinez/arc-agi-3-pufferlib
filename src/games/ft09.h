/*
 * ft09.h - ft09 game implementation (color cycling grid puzzle)
 */

#ifndef FT09_H
#define FT09_H

#include "../arcengine.h"

/* Number of levels in ft09 */
#define FT09_NUM_LEVELS 6

/* Maximum grid cells */
#define FT09_MAX_CELLS 64

/* Maximum constraint sprites */
#define FT09_MAX_CONSTRAINTS 64

/* Game-specific data stored per level */
typedef struct {
    int timer_max;              /* kCv - max timer value */
    int colors[8];              /* cwU - cycling colors */
    int color_count;
    int pattern[3][3];          /* elp - neighbor pattern for cycling */
} Ft09LevelData;

/* Game state for ft09 */
typedef struct {
    /* Grid cell sprite indices (tagged "Hkx") */
    int cell_indices[FT09_MAX_CELLS];
    int cell_count;
    
    /* Special cell sprite indices (tagged "NTi") */
    int special_indices[FT09_MAX_CELLS];
    int special_count;
    
    /* Constraint sprite indices (tagged "bsT") */
    int constraint_indices[FT09_MAX_CONSTRAINTS];
    int constraint_count;
    
    /* Tutorial overlay sprite index (tagged "Ycb") */
    int tutorial_idx;
    int tutorial_flash_count;
    
    /* Last clicked sprite */
    int last_clicked_idx;
    
    /* Timer state */
    int timer_current;
    int timer_max;
    
    /* Grid dimensions */
    int grid_width;
    int grid_height;
    
    /* Level data */
    Ft09LevelData level_data;
} Ft09State;

/* Initialize ft09 game levels */
void ft09_init_game(ARCGame* game);

/* Step function for ft09 */
void ft09_step(ARCGame* game);

/* On set level callback */
void ft09_on_set_level(ARCGame* game, Level* level);

/* Check win condition */
bool ft09_check_win(ARCGame* game);

#endif /* FT09_H */
