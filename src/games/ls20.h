/*
 * ls20.h - ls20 game implementation (Sokoban-like puzzle)
 */

#ifndef LS20_H
#define LS20_H

#include "../arcengine.h"

/* Number of levels in ls20 */
#define LS20_NUM_LEVELS 7

/* Number of shape types */
#define LS20_NUM_SHAPES 6

/* Colors used for pieces */
#define LS20_NUM_COLORS 4

/* Rotations */
#define LS20_NUM_ROTATIONS 4

/* Game-specific data stored per level */
typedef struct {
    int timer_max;              /* vxy - max timer value */
    int initial_timer;          /* tuv - initial timer values per goal (can be array) */
    int initial_timer_count;
    int initial_colors[8];      /* nlo - initial colors per goal */
    int initial_color_count;
    int initial_rotations[8];   /* opw - initial rotations per goal */
    int initial_rotation_count;
    int initial_shape;          /* qqv - initial shape index */
    int target_color;           /* ggk - target color */
    int initial_rotation;       /* fij - initial piece rotation */
    bool fog_enabled;           /* kdy - fog of war mode */
} Ls20LevelData;

/* Game state for ls20 */
typedef struct {
    /* Player sprite index */
    int player_idx;
    
    /* Current piece display sprite index */
    int piece_display_idx;
    
    /* UI panel sprite index */
    int ui_panel_idx;
    
    /* Boundary check sprite index */
    int boundary_idx;
    
    /* Target area sprite indices */
    int target_indices[16];
    int target_count;
    
    /* Goal area sprite indices */
    int goal_indices[16];
    int goal_count;
    
    /* CACHED INDICES FOR FAST LOOKUP */
    int wall_indices[128];      /* "jdd" tag */
    int wall_count;
    int collectible_indices[32]; /* "iri" tag */
    int collectible_count;
    int shape_mod_indices[8];   /* "gsu" tag */
    int shape_mod_count;
    int color_mod_indices[8];   /* "gic" tag */
    int color_mod_count;
    int rotation_mod_indices[8]; /* "bgt" tag */
    int rotation_mod_count;
    
    /* Completed flags for each goal */
    bool completed[16];
    
    /* Current piece state */
    int current_shape;     /* snw - current shape index */
    int current_color;     /* tmx - current color index */
    int current_rotation;  /* tuv - current rotation index */
    
    /* Target states per goal */
    int target_shapes[8];
    int target_colors[8];
    int target_rotations[8];
    
    /* Timer state */
    int timer_current;
    int timer_max;
    
    /* Lives */
    int lives;
    
    /* Collected items tracking */
    int collected_count;
    
    /* Flash screen state */
    bool flash_active;
    bool ui_flash_active;
    
    /* Starting position */
    int start_x;
    int start_y;
    
    /* Fog of war mode */
    bool fog_enabled;
    
    /* Level data reference */
    Ls20LevelData level_data;
    
    /* Flash overlay sprite index */
    int flash_sprite_idx;
} Ls20State;

/* Initialize ls20 game levels */
void ls20_init_game(ARCGame* game);

/* Step function for ls20 */
void ls20_step(ARCGame* game);

/* On set level callback */
void ls20_on_set_level(ARCGame* game, Level* level);

#endif /* LS20_H */
