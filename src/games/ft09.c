/*
 * ft09.c - ft09 game implementation (color cycling grid puzzle)
 * 
 * Click-based puzzle where clicking cells cycles colors of neighbors.
 * Complete port with all 6 levels (generated separately).
 */

#include "ft09.h"
#include "ft09_levels.h"
#include <string.h>

/*============================================================================
 * HELPER FUNCTIONS
 *============================================================================*/

static Ft09State* get_ft09_state(ARCGame* game) {
    return (Ft09State*)game->user_data;
}

static int find_sprite_by_tag(Level* level, const char* tag) {
    for (int i = 0; i < level->sprite_count; i++) {
        if (sprite_has_tag(&level->sprites[i], tag)) {
            return i;
        }
    }
    return -1;
}

static int find_all_sprites_by_tag(Level* level, const char* tag, int* indices, int max_count) {
    int count = 0;
    for (int i = 0; i < level->sprite_count && count < max_count; i++) {
        if (sprite_has_tag(&level->sprites[i], tag)) {
            indices[count++] = i;
        }
    }
    return count;
}

static int get_cell_color(Sprite* sprite) {
    return sprite->pixels[1][1];
}

static void cycle_cell_color(Sprite* sprite, Ft09State* state) {
    int current = get_cell_color(sprite);
    int new_idx = 0;
    
    for (int i = 0; i < state->level_data.color_count; i++) {
        if (state->level_data.colors[i] == current) {
            new_idx = (i + 1) % state->level_data.color_count;
            break;
        }
    }
    
    int new_color = state->level_data.colors[new_idx];
    sprite_color_remap(sprite, current, new_color, false);
}

static int find_cell_at(Level* level, Ft09State* state, int x, int y) {
    for (int i = 0; i < state->cell_count; i++) {
        Sprite* s = &level->sprites[state->cell_indices[i]];
        if (s->x == x && s->y == y) {
            return state->cell_indices[i];
        }
    }
    
    for (int i = 0; i < state->special_count; i++) {
        Sprite* s = &level->sprites[state->special_indices[i]];
        if (s->x == x && s->y == y) {
            return state->special_indices[i];
        }
    }
    
    return -1;
}

/*============================================================================
 * WIN CONDITION CHECK
 *============================================================================*/

bool ft09_check_win(ARCGame* game) {
    Ft09State* state = get_ft09_state(game);
    Level* level = &game->levels[game->current_level_index];
    
    for (int c = 0; c < state->constraint_count; c++) {
        Sprite* constraint = &level->sprites[state->constraint_indices[c]];
        int center_color = constraint->pixels[1][1];
        
        int offsets[9][2] = {
            {-4, -4}, {0, -4}, {4, -4},
            {-4, 0},  {0, 0},  {4, 0},
            {-4, 4},  {0, 4},  {4, 4}
        };
        
        for (int i = 0; i < 9; i++) {
            int nx = constraint->x + offsets[i][0];
            int ny = constraint->y + offsets[i][1];
            
            int cell_idx = find_cell_at(level, state, nx, ny);
            if (cell_idx < 0) continue;
            
            Sprite* cell = &level->sprites[cell_idx];
            int cell_color = get_cell_color(cell);
            
            int row = (i / 3);
            int col = (i % 3);
            bool should_match = (constraint->pixels[row][col] == 0);
            bool matches = (cell_color == center_color);
            
            if (should_match != matches) {
                return false;
            }
        }
    }
    
    return true;
}

/*============================================================================
 * GAME INITIALIZATION
 *============================================================================*/

void ft09_init_game(ARCGame* game) {
    game_init(game, "ft09", FT09_NUM_LEVELS);
    
    game->user_data = calloc(1, sizeof(Ft09State));
    
    game->camera.width = 32;
    game->camera.height = 32;
    game->camera.background = 4;
    game->camera.letter_box = 4;
    
    /* Initialize all 6 levels from generated code */
    ft09_init_all_levels(game);
    
    game->on_step = ft09_step;
    game->on_set_level = ft09_on_set_level;
    
    game->available_actions[0] = ACTION_6;
    game->available_action_count = 1;
}

void ft09_on_set_level(ARCGame* game, Level* level) {
    Ft09State* state = get_ft09_state(game);
    
    state->cell_count = find_all_sprites_by_tag(level, "Hkx", state->cell_indices, 64);
    state->special_count = find_all_sprites_by_tag(level, "NTi", state->special_indices, 64);
    state->constraint_count = find_all_sprites_by_tag(level, "bsT", state->constraint_indices, 64);
    state->tutorial_idx = find_sprite_by_tag(level, "Ycb");
    
    /* Level-specific data (from Python kCv and cwU) */
    int level_idx = game->current_level_index;
    
    switch (level_idx) {
        case 0: /* THR: kCv=32, cwU=[9,8] */
            state->timer_max = 32;
            state->level_data.colors[0] = 9;
            state->level_data.colors[1] = 8;
            state->level_data.color_count = 2;
            break;
        case 1: /* hxv: kCv=32, cwU=[9,12] */
            state->timer_max = 32;
            state->level_data.colors[0] = 9;
            state->level_data.colors[1] = 12;
            state->level_data.color_count = 2;
            break;
        case 2: /* Fmh: kCv=96, cwU=[8,12] */
            state->timer_max = 96;
            state->level_data.colors[0] = 8;
            state->level_data.colors[1] = 12;
            state->level_data.color_count = 2;
            break;
        case 3: /* oea: kCv=96, cwU=[9,8,12] */
            state->timer_max = 96;
            state->level_data.colors[0] = 9;
            state->level_data.colors[1] = 8;
            state->level_data.colors[2] = 12;
            state->level_data.color_count = 3;
            break;
        case 4: /* INW: kCv=128, cwU=[14,15] */
            state->timer_max = 128;
            state->level_data.colors[0] = 14;
            state->level_data.colors[1] = 15;
            state->level_data.color_count = 2;
            break;
        case 5: /* DFx: kCv=128, cwU=[11,14] */
            state->timer_max = 128;
            state->level_data.colors[0] = 11;
            state->level_data.colors[1] = 14;
            state->level_data.color_count = 2;
            break;
    }
    
    state->timer_current = state->timer_max;
    state->tutorial_flash_count = 0;
    
    /* Default click pattern (center only) */
    for (int y = 0; y < 3; y++) {
        for (int x = 0; x < 3; x++) {
            state->level_data.pattern[y][x] = (x == 1 && y == 1) ? 1 : 0;
        }
    }
}

/*============================================================================
 * STEP FUNCTION
 *============================================================================*/

void ft09_step(ARCGame* game) {
    Ft09State* state = get_ft09_state(game);
    Level* level = &game->levels[game->current_level_index];
    
    /* Handle tutorial flash */
    if (state->tutorial_flash_count > 0) {
        state->tutorial_flash_count--;
        if (state->tutorial_idx >= 0) {
            Sprite* tutorial = &level->sprites[state->tutorial_idx];
            int color = (state->tutorial_flash_count % 2 == 1) ? 0 : 2;
            for (int y = 0; y < 15; y++) {
                for (int x = 0; x < 15; x++) {
                    if (tutorial->pixels[y][x] > -1) {
                        tutorial->pixels[y][x] = color;
                    }
                }
            }
        }
        if (state->tutorial_flash_count == 0) {
            game_complete_action(game);
        }
        return;
    }
    
    if (game->current_action.action != ACTION_6) {
        game_complete_action(game);
        return;
    }
    
    int click_x = game->current_action.x;
    int click_y = game->current_action.y;
    
    int grid_x, grid_y;
    if (!camera_display_to_grid(&game->camera, click_x, click_y, &grid_x, &grid_y)) {
        game_complete_action(game);
        return;
    }
    
    int clicked_idx = -1;
    bool is_special = false;
    
    for (int i = 0; i < state->cell_count; i++) {
        Sprite* cell = &level->sprites[state->cell_indices[i]];
        if (grid_x >= cell->x && grid_x < cell->x + 3 &&
            grid_y >= cell->y && grid_y < cell->y + 3) {
            clicked_idx = state->cell_indices[i];
            break;
        }
    }
    
    if (clicked_idx < 0) {
        for (int i = 0; i < state->special_count; i++) {
            Sprite* cell = &level->sprites[state->special_indices[i]];
            if (grid_x >= cell->x && grid_x < cell->x + 3 &&
                grid_y >= cell->y && grid_y < cell->y + 3) {
                clicked_idx = state->special_indices[i];
                is_special = true;
                break;
            }
        }
    }
    
    if (clicked_idx < 0) {
        if (game->current_level_index == 0 && state->tutorial_idx >= 0) {
            state->tutorial_flash_count = 4;
            return;
        }
        game_complete_action(game);
        return;
    }
    
    Sprite* clicked = &level->sprites[clicked_idx];
    
    int pattern[3][3];
    if (is_special) {
        for (int y = 0; y < 3; y++) {
            for (int x = 0; x < 3; x++) {
                pattern[y][x] = (clicked->pixels[y][x] == 6) ? 1 : 0;
            }
        }
    } else {
        for (int y = 0; y < 3; y++) {
            for (int x = 0; x < 3; x++) {
                pattern[y][x] = state->level_data.pattern[y][x];
            }
        }
    }
    
    int offsets[3][3][2] = {
        {{-4, -4}, {0, -4}, {4, -4}},
        {{-4, 0},  {0, 0},  {4, 0}},
        {{-4, 4},  {0, 4},  {4, 4}}
    };
    
    for (int py = 0; py < 3; py++) {
        for (int px = 0; px < 3; px++) {
            if (pattern[py][px] == 1) {
                int nx = clicked->x + offsets[py][px][0];
                int ny = clicked->y + offsets[py][px][1];
                
                int cell_idx = find_cell_at(level, state, nx, ny);
                if (cell_idx >= 0) {
                    Sprite* cell = &level->sprites[cell_idx];
                    cycle_cell_color(cell, state);
                }
            }
        }
    }
    
    if (ft09_check_win(game)) {
        game_next_level(game);
        game_complete_action(game);
        return;
    }
    
    state->timer_current--;
    if (state->timer_current <= 0) {
        game_lose(game);
    }
    
    game_complete_action(game);
}
