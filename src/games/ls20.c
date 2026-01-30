/*
 * ls20.c - ls20 game implementation (Sokoban-like puzzle)
 * 
 * Complete port with all 7 levels (generated separately).
 */

#include "ls20.h"
#include "ls20_levels.h"
#include <string.h>
#include <math.h>

/*============================================================================
 * CONSTANTS
 *============================================================================*/

#define LS20_NUM_SHAPES 6
#define LS20_NUM_COLORS 4
#define LS20_NUM_ROTATIONS 4

static const int LS20_COLORS[] = {12, 9, 14, 8};
static const int LS20_ROTATIONS[] = {0, 90, 180, 270};

/*============================================================================
 * HELPER FUNCTIONS
 *============================================================================*/

static Ls20State* get_ls20_state(ARCGame* game) {
    return (Ls20State*)game->user_data;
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

static bool piece_matches_goal(Ls20State* state, int goal_idx) {
    return (state->current_shape == state->target_shapes[goal_idx] &&
            state->current_color == state->target_colors[goal_idx] &&
            state->current_rotation == state->target_rotations[goal_idx]);
}

static void update_piece_display(ARCGame* game, Ls20State* state) {
    Level* level = &game->levels[game->current_level_index];
    if (state->piece_display_idx < 0) return;
    
    Sprite* piece = &level->sprites[state->piece_display_idx];
    int color = LS20_COLORS[state->current_color];
    sprite_color_remap(piece, 0, color, false);
    sprite_set_rotation(piece, LS20_ROTATIONS[state->current_rotation]);
}

static bool all_goals_complete(Ls20State* state) {
    for (int i = 0; i < state->goal_count; i++) {
        if (!state->completed[i]) {
            return false;
        }
    }
    return true;
}

/*============================================================================
 * GAME INITIALIZATION
 *============================================================================*/

void ls20_init_game(ARCGame* game) {
    game_init(game, "ls20", LS20_NUM_LEVELS);
    
    /* Allocate game-specific state */
    game->user_data = calloc(1, sizeof(Ls20State));
    
    /* Set up camera */
    game->camera.width = 64;
    game->camera.height = 64;
    game->camera.background = 3;
    game->camera.letter_box = 3;
    
    /* Initialize all 7 levels from generated code */
    ls20_init_all_levels(game);
    
    /* Set callbacks */
    game->on_step = ls20_step;
    game->on_set_level = ls20_on_set_level;
    
    /* Set available actions (1-4 for movement) */
    game->available_actions[0] = ACTION_1;
    game->available_actions[1] = ACTION_2;
    game->available_actions[2] = ACTION_3;
    game->available_actions[3] = ACTION_4;
    game->available_action_count = 4;
}

void ls20_on_set_level(ARCGame* game, Level* level) {
    Ls20State* state = get_ls20_state(game);
    
    /* Find key sprites by tag */
    state->player_idx = find_sprite_by_tag(level, "caf");
    state->piece_display_idx = find_sprite_by_tag(level, "wex");
    state->ui_panel_idx = find_sprite_by_tag(level, "nfq");
    state->boundary_idx = find_sprite_by_tag(level, "fng");
    
    /* Find goals and targets */
    state->goal_count = find_all_sprites_by_tag(level, "mae", state->goal_indices, 16);
    state->target_count = find_all_sprites_by_tag(level, "axa", state->target_indices, 16);
    
    /* Cache sprite indices for fast collision detection */
    state->wall_count = find_all_sprites_by_tag(level, "jdd", state->wall_indices, 128);
    state->collectible_count = find_all_sprites_by_tag(level, "iri", state->collectible_indices, 32);
    state->shape_mod_count = find_all_sprites_by_tag(level, "gsu", state->shape_mod_indices, 8);
    state->color_mod_count = find_all_sprites_by_tag(level, "gic", state->color_mod_indices, 8);
    state->rotation_mod_count = find_all_sprites_by_tag(level, "bgt", state->rotation_mod_indices, 8);
    
    /* Initialize completed flags */
    for (int i = 0; i < 16; i++) {
        state->completed[i] = false;
    }
    
    /* Initialize piece state based on level */
    int level_idx = game->current_level_index;
    
    /* Level-specific initial states (from Python level data) */
    switch (level_idx) {
        case 0: /* krg: qqv=5, ggk=9, fij=270 */
            state->current_shape = 5;
            state->current_color = 1;
            state->current_rotation = 3;
            break;
        case 1: /* mgu: qqv=5, ggk=9, fij=0 */
            state->current_shape = 5;
            state->current_color = 1;
            state->current_rotation = 0;
            break;
        case 2: /* puq: qqv=5, ggk=12, fij=0 */
            state->current_shape = 5;
            state->current_color = 0;
            state->current_rotation = 0;
            break;
        case 3: /* tmx: qqv=4, ggk=14, fij=0 */
            state->current_shape = 4;
            state->current_color = 2;
            state->current_rotation = 0;
            break;
        case 4: /* zba: qqv=4, ggk=12, fij=0 */
            state->current_shape = 4;
            state->current_color = 0;
            state->current_rotation = 0;
            break;
        case 5: /* lyd: qqv=0, ggk=14, fij=0 */
            state->current_shape = 0;
            state->current_color = 2;
            state->current_rotation = 0;
            break;
        case 6: /* fij: qqv=1, ggk=12, fij=0 */
            state->current_shape = 1;
            state->current_color = 0;
            state->current_rotation = 0;
            break;
    }
    
    /* Initialize timer */
    state->timer_max = 42;
    state->timer_current = state->timer_max;
    
    /* Initialize lives */
    state->lives = 3;
    
    /* Set target requirements */
    for (int i = 0; i < state->goal_count; i++) {
        state->target_shapes[i] = 5;
        state->target_colors[i] = 1;
        state->target_rotations[i] = 0;
    }
    
    /* Store starting position */
    if (state->player_idx >= 0) {
        Sprite* player = &level->sprites[state->player_idx];
        state->start_x = player->x;
        state->start_y = player->y;
    }
    
    /* Reset flash state */
    state->flash_active = false;
    state->ui_flash_active = false;
    state->collected_count = 0;
    
    update_piece_display(game, state);
}

/*============================================================================
 * STEP FUNCTION
 *============================================================================*/

void ls20_step(ARCGame* game) {
    Ls20State* state = get_ls20_state(game);
    Level* level = &game->levels[game->current_level_index];
    
    /* Handle flash screen recovery */
    if (state->flash_active) {
        state->flash_active = false;
        game_complete_action(game);
        return;
    }
    
    if (state->ui_flash_active) {
        state->ui_flash_active = false;
        game_complete_action(game);
        return;
    }
    
    /* Get movement direction from action */
    int dx = 0, dy = 0;
    bool is_move = false;
    
    switch (game->current_action.action) {
        case ACTION_1: dy = -1; is_move = true; break;
        case ACTION_2: dy = 1; is_move = true; break;
        case ACTION_3: dx = -1; is_move = true; break;
        case ACTION_4: dx = 1; is_move = true; break;
        default: break;
    }
    
    if (!is_move) {
        game_complete_action(game);
        return;
    }
    
    if (state->player_idx < 0) {
        game_complete_action(game);
        return;
    }
    
    Sprite* player = &level->sprites[state->player_idx];
    int new_x = player->x + dx * 5;
    int new_y = player->y + dy * 5;
    
    /* Check for wall collisions (use cached wall indices) */
    bool blocked = false;
    for (int i = 0; i < state->wall_count; i++) {
        Sprite* sprite = &level->sprites[state->wall_indices[i]];
        if (new_x < sprite->x + 5 && new_x + 5 > sprite->x &&
            new_y < sprite->y + 5 && new_y + 5 > sprite->y) {
            blocked = true;
            break;
        }
    }
    
    /* Check for goal collision */
    for (int i = 0; i < state->goal_count && !blocked; i++) {
        Sprite* goal = &level->sprites[state->goal_indices[i]];
        if (new_x == goal->x && new_y == goal->y) {
            if (!piece_matches_goal(state, i)) {
                state->ui_flash_active = true;
                return;
            }
        }
    }
    
    bool collected_item = false;
    
    /* Check for collectibles (use cached indices) */
    for (int i = 0; i < state->collectible_count; i++) {
        Sprite* sprite = &level->sprites[state->collectible_indices[i]];
        if (sprite_is_visible(sprite)) {
            if (new_x < sprite->x + 3 && new_x + 5 > sprite->x &&
                new_y < sprite->y + 3 && new_y + 5 > sprite->y) {
                state->timer_current = state->timer_max;
                sprite_set_interaction(sprite, INTERACTION_REMOVED);
                state->collected_count++;
                collected_item = true;
            }
        }
    }
    
    /* Check for shape modifier (use cached indices) */
    for (int i = 0; i < state->shape_mod_count; i++) {
        Sprite* sprite = &level->sprites[state->shape_mod_indices[i]];
        if (new_x < sprite->x + 5 && new_x + 5 > sprite->x &&
            new_y < sprite->y + 5 && new_y + 5 > sprite->y) {
            state->current_shape = (state->current_shape + 1) % LS20_NUM_SHAPES;
            update_piece_display(game, state);
        }
    }
    
    /* Check for color modifier (use cached indices) */
    for (int i = 0; i < state->color_mod_count; i++) {
        Sprite* sprite = &level->sprites[state->color_mod_indices[i]];
        if (new_x < sprite->x + 5 && new_x + 5 > sprite->x &&
            new_y < sprite->y + 5 && new_y + 5 > sprite->y) {
            state->current_color = (state->current_color + 1) % LS20_NUM_COLORS;
            update_piece_display(game, state);
        }
    }
    
    /* Check for rotation modifier (use cached indices) */
    for (int i = 0; i < state->rotation_mod_count; i++) {
        Sprite* sprite = &level->sprites[state->rotation_mod_indices[i]];
        if (new_x < sprite->x + 5 && new_x + 5 > sprite->x &&
            new_y < sprite->y + 5 && new_y + 5 > sprite->y) {
            state->current_rotation = (state->current_rotation + 1) % LS20_NUM_ROTATIONS;
            update_piece_display(game, state);
        }
    }
    
    /* Move player if not blocked */
    if (!blocked) {
        sprite_set_position(player, new_x, new_y);
    }
    
    /* Check for goal completion */
    for (int i = 0; i < state->goal_count; i++) {
        if (!state->completed[i]) {
            Sprite* goal = &level->sprites[state->goal_indices[i]];
            if (player->x == goal->x && player->y == goal->y && piece_matches_goal(state, i)) {
                state->completed[i] = true;
                sprite_set_interaction(goal, INTERACTION_REMOVED);
            }
        }
    }
    
    /* Check win condition */
    if (all_goals_complete(state)) {
        game_next_level(game);
        game_complete_action(game);
        return;
    }
    
    /* Decrement timer if no item collected */
    if (!collected_item) {
        state->timer_current--;
    }
    
    if (state->timer_current <= 0) {
        state->lives--;
        if (state->lives <= 0) {
            game_lose(game);
            game_complete_action(game);
            return;
        }
        
        sprite_set_position(player, state->start_x, state->start_y);
        state->timer_current = state->timer_max;
        state->flash_active = true;
        
        for (int i = 0; i < 16; i++) {
            state->completed[i] = false;
        }
        return;
    }
    
    game_complete_action(game);
}
