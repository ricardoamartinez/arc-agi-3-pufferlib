/*
 * vc33.h - vc33 game implementation (platform puzzle)
 */

#ifndef VC33_H
#define VC33_H

#include "../arcengine.h"

/* Number of levels in vc33 */
#define VC33_NUM_LEVELS 7

/* Maximum sprites per category */
#define VC33_MAX_PLATFORMS 64
#define VC33_MAX_ITEMS 32
#define VC33_MAX_TARGETS 32

/* Movement sequence for animations */
typedef struct {
    Sprite* sprite;
    int target_x;
    int target_y;
} Vc33MoveTarget;

typedef struct {
    Vc33MoveTarget moves[16];
    int move_count;
    int current_move;
} Vc33MoveSequence;

/* Game-specific level data */
typedef struct {
    int timer_max;              /* RoA - max timer value */
    int move_direction[2];      /* TiD - [dx, dy] per step */
} Vc33LevelData;

/* Game state for vc33 */
typedef struct {
    /* Switch/button sprite indices (tagged "ZGd") */
    int switch_indices[VC33_MAX_ITEMS];
    int switch_count;
    
    /* Platform sprite indices (tagged "rDn") */
    int platform_indices[VC33_MAX_PLATFORMS];
    int platform_count;
    
    /* Column sprite indices (tagged "UXg") */
    int column_indices[VC33_MAX_PLATFORMS];
    int column_count;
    
    /* Character sprite indices (tagged "HQB") */
    int character_indices[VC33_MAX_ITEMS];
    int character_count;
    
    /* Target sprite indices (tagged "fZK") */
    int target_indices[VC33_MAX_TARGETS];
    int target_count;
    
    /* Lever sprite indices (tagged "zHk") */
    int lever_indices[VC33_MAX_ITEMS];
    int lever_count;
    
    /* Floor sprite indices (tagged "WuO") */
    int floor_indices[VC33_MAX_PLATFORMS];
    int floor_count;
    
    /* Mapping from switches to platform pairs */
    int switch_to_platform_a[VC33_MAX_ITEMS];  /* Shrinking platform */
    int switch_to_platform_b[VC33_MAX_ITEMS];  /* Growing platform */
    
    /* Timer state */
    int timer_current;
    int timer_max;
    
    /* Movement direction */
    int move_dx;
    int move_dy;
    
    /* Active animation sequence */
    Vc33MoveSequence* active_sequence;
    
    /* Level data */
    Vc33LevelData level_data;
} Vc33State;

/* Initialize vc33 game levels */
void vc33_init_game(ARCGame* game);

/* Step function for vc33 */
void vc33_step(ARCGame* game);

/* On set level callback */
void vc33_on_set_level(ARCGame* game, Level* level);

/* Check win condition */
bool vc33_check_win(ARCGame* game);

#endif /* VC33_H */
