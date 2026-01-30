/*
 * vc33.c - vc33 game implementation (platform puzzle)
 * 
 * Port of the Python vc33.py game to C.
 * Complete port with all 7 levels.
 * Click-based puzzle with platforms and characters.
 */

#include "vc33.h"
#include <string.h>
#include <stdlib.h>

/*============================================================================
 * SPRITE PIXEL DATA
 *============================================================================*/

/* Sprite: xQZ - switch (2x2) - tagged "ZGd", "ACQ" */
static const int8_t SPRITE_XQZ[] = {
    9, 9,
    9, 9
};

/* Sprite: MPi - switch (3x3) - tagged "ZGd", "ACQ" */
static const int8_t SPRITE_MPI[] = {
    9, 9, 9,
    9, 9, 9,
    9, 9, 9
};

/* Sprite: dBq - lever (3x12) - tagged "zHk", "ACQ" */
static const int8_t SPRITE_DBQ[3*12] = {
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1,
    1, 1, 1
};

/* Sprite: WfE - lever short (2x8) - tagged "zHk", "ACQ" */
static const int8_t SPRITE_WFE[2*8] = {
    1, 1,
    1, 1,
    1, 1,
    1, 1,
    1, 1,
    1, 1,
    1, 1,
    1, 1
};

/* Sprite: PPS - character (3x3) - tagged "HQB" - color 14 */
static const int8_t SPRITE_PPS[] = {
    -1, 4, -1,
    4, 4, 4,
    14, 14, 14
};

/* Sprite: ChX - character variant (3x3) - tagged "HQB" - color 11 */
static const int8_t SPRITE_CHX[] = {
    -1, 4, -1,
    4, 4, 4,
    11, 11, 11
};

/* Sprite: VAJ - character variant (3x3) - tagged "HQB" - color 15 */
static const int8_t SPRITE_VAJ[] = {
    -1, 4, -1,
    4, 4, 4,
    15, 15, 15
};

/* Sprite: Ubu - character big (6x6) - tagged "HQB" - color 11 */
static const int8_t SPRITE_UBU[] = {
    -1, -1, 4, 4, -1, -1,
    -1, -1, 4, 4, -1, -1,
    4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4,
    11, 11, 11, 11, 11, 11,
    11, 11, 11, 11, 11, 11
};

/* Sprite: cni - character big (6x6) - tagged "HQB" - color 14 */
static const int8_t SPRITE_CNI[] = {
    -1, -1, 4, 4, -1, -1,
    -1, -1, 4, 4, -1, -1,
    4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4,
    14, 14, 14, 14, 14, 14,
    14, 14, 14, 14, 14, 14
};

/* Sprite: cCW - target (2x3) - tagged "fZK" - color 14 */
static const int8_t SPRITE_CCW[] = {
    -2, -2,
    -2, -2,
    14, 14
};

/* Sprite: EtZ - target (2x3) - tagged "fZK" - color 11 */
static const int8_t SPRITE_ETZ[] = {
    -2, -2,
    -2, -2,
    11, 11
};

/* Sprite: xIX - target (2x3) - tagged "fZK" - color 15 */
static const int8_t SPRITE_XIX[] = {
    -2, -2,
    -2, -2,
    15, 15
};

/* Sprite: eoH - target (3x6) - tagged "fZK" - color 14 */
static const int8_t SPRITE_EOH[] = {
    -2, -2, -2,
    -2, -2, -2,
    -2, -2, -2,
    -2, -2, -2,
    14, 14, 14,
    14, 14, 14
};

/* Sprite: UIT - target (3x6) - tagged "fZK" - color 11 */
static const int8_t SPRITE_UIT[] = {
    -2, -2, -2,
    -2, -2, -2,
    -2, -2, -2,
    -2, -2, -2,
    11, 11, 11,
    11, 11, 11
};

/* Sprite: KEA - lever connector (7x12) - tagged "rlV" */
static const int8_t SPRITE_KEA[7*12] = {
    -2, -1, -1, -1, -1, -1, -2,
    -2, -1, -1, -1, -1, -1, -2,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, -1, 0,
    -2, -1, -1, -1, -1, -1, -2,
    -2, -1, -1, -1, -1, -1, -2
};

/* Sprite: HPB - lever connector (6x8) - tagged "rlV" */
static const int8_t SPRITE_HPB[6*8] = {
    -2, -1, -1, -1, -1, -2,
    0, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, 0,
    0, -1, -1, -1, -1, 0,
    -2, -1, -1, -1, -1, -2
};

/*============================================================================
 * HELPER FUNCTIONS
 *============================================================================*/

static Vc33State* get_vc33_state(ARCGame* game) {
    return (Vc33State*)game->user_data;
}

static void create_sprite_from_data(Sprite* sprite, const int8_t* data, int w, int h, const char* name) {
    sprite_init(sprite);
    sprite_set_pixels(sprite, data, w, h);
    strncpy(sprite->name, name, ARC_NAME_LEN - 1);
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

/* Check if movement is horizontal */
static bool is_horizontal(Vc33State* state) {
    return state->move_dx != 0;
}

/* Get position in movement axis */
static int get_pos_in_axis(Sprite* s, Vc33State* state) {
    return is_horizontal(state) ? s->y : s->x;
}

/* Get position perpendicular to movement axis */
static int get_pos_perp_axis(Sprite* s, Vc33State* state) {
    return is_horizontal(state) ? s->x : s->y;
}

/* Get size in movement axis */
static int get_size_in_axis(Sprite* s, Vc33State* state) {
    sprite_render(s);
    return is_horizontal(state) ? s->rendered_height : s->rendered_width;
}

/* Get size perpendicular to movement axis */
static int get_size_perp_axis(Sprite* s, Vc33State* state) {
    sprite_render(s);
    return is_horizontal(state) ? s->rendered_width : s->rendered_height;
}

/* Get leading edge position */
static int get_leading_edge(Sprite* s, Vc33State* state) {
    if (state->move_dx > 0 || state->move_dy > 0) {
        return get_pos_perp_axis(s, state) + get_size_perp_axis(s, state);
    } else {
        return get_pos_perp_axis(s, state);
    }
}

/* Get trailing edge position */
static int get_trailing_edge(Sprite* s, Vc33State* state) {
    if (state->move_dx > 0 || state->move_dy > 0) {
        return get_pos_perp_axis(s, state);
    } else {
        return get_pos_perp_axis(s, state) + get_size_perp_axis(s, state);
    }
}

/* Check if sprite a is "ahead" of sprite b */
static bool is_ahead(Sprite* a, Sprite* b, Vc33State* state) {
    if (state->move_dx > 0 || state->move_dy > 0) {
        return get_leading_edge(a, state) >= get_trailing_edge(b, state);
    } else {
        return get_leading_edge(a, state) <= get_trailing_edge(b, state);
    }
}

/* Check if a character is on a platform */
static bool character_on_platform(Level* level, Vc33State* state, Sprite* character, Sprite* platform) {
    int char_pos = get_pos_in_axis(character, state);
    int plat_pos = get_pos_in_axis(platform, state);
    int plat_size = get_size_in_axis(platform, state);
    
    return (char_pos >= plat_pos && char_pos < plat_pos + plat_size &&
            get_leading_edge(character, state) == get_trailing_edge(platform, state));
}

/* Find characters on a platform */
static int find_characters_on_platform(Level* level, Vc33State* state, Sprite* platform, int* out_indices) {
    int count = 0;
    for (int i = 0; i < state->character_count && count < 16; i++) {
        Sprite* character = &level->sprites[state->character_indices[i]];
        if (character_on_platform(level, state, character, platform)) {
            out_indices[count++] = state->character_indices[i];
        }
    }
    return count;
}

/* Add xQZ switches at given positions with rotation */
static void add_xqz_switches(Level* level, const int positions[][2], int count, int rotation) {
    Sprite sprite;
    for (int i = 0; i < count; i++) {
        create_sprite_from_data(&sprite, SPRITE_XQZ, 2, 2, "xQZ");
        sprite_add_tag(&sprite, "ZGd");
        sprite_add_tag(&sprite, "ACQ");
        sprite_set_position(&sprite, positions[i][0], positions[i][1]);
        sprite_set_rotation(&sprite, rotation);
        sprite_set_layer(&sprite, 1);
        level_add_sprite(level, &sprite);
    }
}

/* Add MPi switches at given positions with rotation */
static void add_mpi_switches(Level* level, const int positions[][2], int count, int rotation) {
    Sprite sprite;
    for (int i = 0; i < count; i++) {
        create_sprite_from_data(&sprite, SPRITE_MPI, 3, 3, "MPi");
        sprite_add_tag(&sprite, "ZGd");
        sprite_add_tag(&sprite, "ACQ");
        sprite_set_position(&sprite, positions[i][0], positions[i][1]);
        sprite_set_rotation(&sprite, rotation);
        sprite_set_layer(&sprite, 1);
        level_add_sprite(level, &sprite);
    }
}

/* Add dBq levers at given positions with rotation */
static void add_dbq_levers(Level* level, const int positions[][2], int count, int rotation) {
    Sprite sprite;
    for (int i = 0; i < count; i++) {
        create_sprite_from_data(&sprite, SPRITE_DBQ, 3, 12, "dBq");
        sprite_add_tag(&sprite, "zHk");
        sprite_add_tag(&sprite, "ACQ");
        sprite_set_position(&sprite, positions[i][0], positions[i][1]);
        sprite_set_rotation(&sprite, rotation);
        sprite_set_layer(&sprite, 3);
        level_add_sprite(level, &sprite);
    }
}

/* Add WfE levers (short) at given positions with rotation */
static void add_wfe_levers(Level* level, const int positions[][2], int count, int rotation) {
    Sprite sprite;
    for (int i = 0; i < count; i++) {
        create_sprite_from_data(&sprite, SPRITE_WFE, 2, 8, "WfE");
        sprite_add_tag(&sprite, "zHk");
        sprite_add_tag(&sprite, "ACQ");
        sprite_set_position(&sprite, positions[i][0], positions[i][1]);
        sprite_set_rotation(&sprite, rotation);
        sprite_set_layer(&sprite, 3);
        level_add_sprite(level, &sprite);
    }
}

/*============================================================================
 * WIN CONDITION CHECK
 *============================================================================*/

bool vc33_check_win(ARCGame* game) {
    Vc33State* state = get_vc33_state(game);
    Level* level = &game->levels[game->current_level_index];
    
    /* Each character must be on a matching colored target */
    for (int i = 0; i < state->character_count; i++) {
        Sprite* character = &level->sprites[state->character_indices[i]];
        int char_color = character->pixels[character->pixel_height - 1][character->pixel_width - 1];
        
        bool found_match = false;
        
        /* Find platforms under this character */
        for (int p = 0; p < state->platform_count; p++) {
            Sprite* platform = &level->sprites[state->platform_indices[p]];
            if (character_on_platform(level, state, character, platform)) {
                /* Check if there's a matching target on this platform's columns */
                for (int t = 0; t < state->target_count; t++) {
                    Sprite* target = &level->sprites[state->target_indices[t]];
                    int target_color = target->pixels[target->pixel_height - 1][target->pixel_width - 1];
                    
                    /* Check if target is on the same column and character color matches */
                    if (char_color == target_color &&
                        get_pos_perp_axis(character, state) == get_pos_perp_axis(target, state)) {
                        /* Check if the column is connected */
                        for (int c = 0; c < state->column_count; c++) {
                            Sprite* col = &level->sprites[state->column_indices[c]];
                            if (sprite_collides_with(col, target, true)) {
                                found_match = true;
                                break;
                            }
                        }
                    }
                    if (found_match) break;
                }
            }
            if (found_match) break;
        }
        
        if (!found_match) {
            return false;
        }
    }
    
    return true;
}

/*============================================================================
 * LEVER/SWITCH LOGIC
 *============================================================================*/

/* Check if a lever is connected (can be activated) */
static bool lever_is_connected(Level* level, Vc33State* state, Sprite* lever) {
    int lever_pos = get_pos_in_axis(lever, state);
    int lever_size = get_size_in_axis(lever, state);
    
    bool found_above = false, found_below = false;
    
    for (int i = 0; i < state->platform_count; i++) {
        Sprite* plat = &level->sprites[state->platform_indices[i]];
        int plat_pos = get_pos_in_axis(plat, state);
        int plat_size = get_size_in_axis(plat, state);
        
        /* Check if platform aligns with lever */
        if (get_trailing_edge(plat, state) == get_leading_edge(lever, state)) {
            if (plat_pos + plat_size == lever_pos) {
                found_above = true;
            }
            if (plat_pos == lever_pos + lever_size) {
                found_below = true;
            }
        }
    }
    
    return found_above && found_below;
}

/* Apply switch click - shrink one platform, grow another */
static void apply_switch(ARCGame* game, int switch_idx) {
    Vc33State* state = get_vc33_state(game);
    Level* level = &game->levels[game->current_level_index];
    
    int plat_a_idx = state->switch_to_platform_a[switch_idx];
    int plat_b_idx = state->switch_to_platform_b[switch_idx];
    
    if (plat_a_idx < 0 || plat_b_idx < 0) return;
    
    Sprite* plat_a = &level->sprites[plat_a_idx];
    Sprite* plat_b = &level->sprites[plat_b_idx];
    
    /* Get characters on each platform */
    int chars_a[16], chars_b[16];
    int num_chars_a = find_characters_on_platform(level, state, plat_a, chars_a);
    int num_chars_b = find_characters_on_platform(level, state, plat_b, chars_b);
    
    /* Move characters and resize platforms */
    int dx = state->move_dx;
    int dy = state->move_dy;
    
    /* Move characters on platform A */
    for (int i = 0; i < num_chars_a; i++) {
        Sprite* c = &level->sprites[chars_a[i]];
        sprite_move(c, dx, dy);
    }
    
    /* Move characters on platform B in opposite direction */
    for (int i = 0; i < num_chars_b; i++) {
        Sprite* c = &level->sprites[chars_b[i]];
        sprite_move(c, -dx, -dy);
    }
    
    /* Shrink platform A */
    if (dx >= 0) {
        sprite_move(plat_a, dx, 0);
    }
    if (dy >= 0) {
        sprite_move(plat_a, 0, dy);
    }
    
    /* Shrink by removing a row from the edge */
    int rows = plat_a->pixel_height;
    if (rows > 1) {
        int8_t new_pixels[ARC_MAX_SPRITE_SIZE * ARC_MAX_SPRITE_SIZE];
        int new_h = rows - abs(dx > 0 ? dx : dy);
        if (new_h < 1) new_h = 1;
        
        memcpy(new_pixels, plat_a->pixels, plat_a->pixel_width * new_h);
        sprite_set_pixels(plat_a, new_pixels, plat_a->pixel_width, new_h);
    }
    
    /* Grow platform B */
    rows = plat_b->pixel_height;
    if (rows < ARC_MAX_SPRITE_SIZE - 1) {
        int8_t new_pixels[ARC_MAX_SPRITE_SIZE * ARC_MAX_SPRITE_SIZE];
        int add = abs(dx > 0 ? dx : dy);
        int new_h = rows + add;
        
        /* Fill new rows with 0 */
        memset(new_pixels, 0, plat_b->pixel_width * new_h);
        memcpy(new_pixels, plat_b->pixels, plat_b->pixel_width * rows);
        sprite_set_pixels(plat_b, new_pixels, plat_b->pixel_width, new_h);
    }
}

/*============================================================================
 * LEVEL 1 - data: RoA=50, TiD=[2,0]
 *============================================================================*/

static void create_level_1(Level* level) {
    level_init(level);
    level->grid_width = 32;
    level->grid_height = 32;
    strncpy(level->name, "Level 1", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* ChX at (23, 22) rotated 270 */
    create_sprite_from_data(&sprite, SPRITE_CHX, 3, 3, "ChX");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 23, 22);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* EtZ at (17, 14) rotated 270 */
    create_sprite_from_data(&sprite, SPRITE_ETZ, 2, 3, "EtZ");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 17, 14);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 2);
    level_add_sprite(level, &sprite);
    
    /* Platform: KLo (16x6) at (26, 16) rotated 270 */
    int8_t platform_data[16*6];
    memset(platform_data, 0, sizeof(platform_data));
    create_sprite_from_data(&sprite, platform_data, 16, 6, "KLo");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 26, 16);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* pYt column (2x22) at (10, 14) rotated 270 */
    int8_t column_data[2*22];
    memset(column_data, 5, sizeof(column_data));
    create_sprite_from_data(&sprite, column_data, 2, 22, "pYt");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 10, 14);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* qAd platform (14x16) at (16, 0) rotated 270 */
    int8_t platform2_data[14*16];
    memset(platform2_data, 0, sizeof(platform2_data));
    create_sprite_from_data(&sprite, platform2_data, 14, 16, "qAd");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 16, 0);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* xQZ switches */
    const int xqz_pos[][2] = {{30, 12}, {30, 16}};
    add_xqz_switches(level, xqz_pos, 2, 270);
}

/*============================================================================
 * LEVEL 2 - data: RoA=50, TiD=[-2,0]
 *============================================================================*/

static void create_level_2(Level* level) {
    level_init(level);
    level->grid_width = 32;
    level->grid_height = 32;
    strncpy(level->name, "Level 2", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* cCW at (14, 20) rotated 90 */
    create_sprite_from_data(&sprite, SPRITE_CCW, 2, 3, "cCW");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 14, 20);
    sprite_set_rotation(&sprite, 90);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* dkk platform (8x6) at (0, 12) rotated 90 */
    int8_t dkk_data[8*6];
    memset(dkk_data, 0, sizeof(dkk_data));
    create_sprite_from_data(&sprite, dkk_data, 8, 6, "dkk");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 12);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* MZz column (2x22) at (0, 20) rotated 90 */
    int8_t mzz_data[2*22];
    memset(mzz_data, 5, sizeof(mzz_data));
    create_sprite_from_data(&sprite, mzz_data, 2, 22, "MZz");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 0, 20);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* PPS at (4, 26) rotated 90 */
    create_sprite_from_data(&sprite, SPRITE_PPS, 3, 3, "PPS");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 4, 26);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* rVy platform (10x4) at (0, 22) rotated 90 */
    int8_t rvy_data[10*4];
    memset(rvy_data, 0, sizeof(rvy_data));
    create_sprite_from_data(&sprite, rvy_data, 10, 4, "rVy");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 22);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* Tif platform (10x26) at (0, 0) rotated 90 */
    int8_t tif_data[10*26];
    memset(tif_data, 0, sizeof(tif_data));
    create_sprite_from_data(&sprite, tif_data, 10, 26, "Tif");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 0);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* xQZ switches */
    const int xqz_pos[][2] = {{0, 8}, {0, 12}, {0, 18}, {0, 22}};
    add_xqz_switches(level, xqz_pos, 4, 90);
    
    /* ySt column (2x28) at (0, 10) rotated 90 */
    int8_t yst_data[2*28];
    memset(yst_data, 5, sizeof(yst_data));
    create_sprite_from_data(&sprite, yst_data, 2, 28, "ySt");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 0, 10);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
}

/*============================================================================
 * LEVEL 3 - data: RoA=75, TiD=[0,2]
 *============================================================================*/

static void create_level_3(Level* level) {
    level_init(level);
    level->grid_width = 52;
    level->grid_height = 52;
    strncpy(level->name, "Level 3", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* cCW at (8, 33) */
    create_sprite_from_data(&sprite, SPRITE_CCW, 2, 3, "cCW");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 8, 33);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* ChX at (46, 21) */
    create_sprite_from_data(&sprite, SPRITE_CHX, 3, 3, "ChX");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 46, 21);
    level_add_sprite(level, &sprite);
    
    /* EGp column (2x28) at (42, 24) */
    int8_t egp_data[2*28];
    memset(egp_data, 5, sizeof(egp_data));
    create_sprite_from_data(&sprite, egp_data, 2, 28, "EGp");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 42, 24);
    level_add_sprite(level, &sprite);
    
    /* Eto column (2x20) at (8, 32) */
    int8_t eto_data[2*20];
    memset(eto_data, 5, sizeof(eto_data));
    create_sprite_from_data(&sprite, eto_data, 2, 20, "Eto");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 8, 32);
    level_add_sprite(level, &sprite);
    
    /* EtZ at (42, 39) */
    create_sprite_from_data(&sprite, SPRITE_ETZ, 2, 3, "EtZ");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 42, 39);
    sprite_set_layer(&sprite, 2);
    level_add_sprite(level, &sprite);
    
    /* fCG platform (8x4) at (0, 48) */
    int8_t fcg_data[8*4];
    memset(fcg_data, 0, sizeof(fcg_data));
    create_sprite_from_data(&sprite, fcg_data, 8, 4, "fCG");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 48);
    level_add_sprite(level, &sprite);
    
    /* GBb column (2x22) at (30, 30) */
    int8_t gbb_data[2*22];
    memset(gbb_data, 5, sizeof(gbb_data));
    create_sprite_from_data(&sprite, gbb_data, 2, 22, "GBb");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 30, 30);
    level_add_sprite(level, &sprite);
    
    /* hiB column (2x6) at (20, 46) */
    int8_t hib_data[2*6];
    memset(hib_data, 5, sizeof(hib_data));
    create_sprite_from_data(&sprite, hib_data, 2, 6, "hiB");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 20, 46);
    level_add_sprite(level, &sprite);
    
    /* nDF platform (10x6) at (32, 46) */
    int8_t ndf_data[10*6];
    memset(ndf_data, 0, sizeof(ndf_data));
    create_sprite_from_data(&sprite, ndf_data, 10, 6, "nDF");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 32, 46);
    level_add_sprite(level, &sprite);
    
    /* PPS at (2, 45) */
    create_sprite_from_data(&sprite, SPRITE_PPS, 3, 3, "PPS");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 2, 45);
    level_add_sprite(level, &sprite);
    
    /* sro platform (10x2) at (10, 50) */
    int8_t sro_data[10*2];
    memset(sro_data, 0, sizeof(sro_data));
    create_sprite_from_data(&sprite, sro_data, 10, 2, "sro");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 10, 50);
    level_add_sprite(level, &sprite);
    
    /* TKb platform (8x4) at (22, 48) */
    int8_t tkb_data[8*4];
    memset(tkb_data, 0, sizeof(tkb_data));
    create_sprite_from_data(&sprite, tkb_data, 8, 4, "TKb");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 22, 48);
    level_add_sprite(level, &sprite);
    
    /* uUB platform (8x28) at (44, 24) */
    int8_t uub_data[8*28];
    memset(uub_data, 0, sizeof(uub_data));
    create_sprite_from_data(&sprite, uub_data, 8, 28, "uUB");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 44, 24);
    level_add_sprite(level, &sprite);
    
    /* VAJ at (35, 43) */
    create_sprite_from_data(&sprite, SPRITE_VAJ, 3, 3, "VAJ");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 35, 43);
    level_add_sprite(level, &sprite);
    
    /* xIX at (30, 31) */
    create_sprite_from_data(&sprite, SPRITE_XIX, 2, 3, "xIX");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 30, 31);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* xQZ switches */
    const int xqz_pos[][2] = {
        {6, 50}, {10, 50}, {22, 50}, {18, 50},
        {32, 50}, {28, 50}, {44, 50}, {40, 50}
    };
    add_xqz_switches(level, xqz_pos, 8, 0);
}

/*============================================================================
 * LEVEL 4 - data: RoA=50, TiD=[0,3]
 *============================================================================*/

static void create_level_4(Level* level) {
    level_init(level);
    level->grid_width = 64;
    level->grid_height = 64;
    strncpy(level->name, "Level 4", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* BfR platform (14x12) at (30, 55) */
    int8_t bfr_data[14*12];
    memset(bfr_data, 0, sizeof(bfr_data));
    create_sprite_from_data(&sprite, bfr_data, 14, 12, "BfR");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 30, 55);
    level_add_sprite(level, &sprite);
    
    /* cGJ platform (9x6) at (45, 58) */
    int8_t cgj_data[9*6];
    memset(cgj_data, 0, sizeof(cgj_data));
    create_sprite_from_data(&sprite, cgj_data, 9, 6, "cGJ");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 45, 58);
    level_add_sprite(level, &sprite);
    
    /* dBq levers */
    const int dbq_pos[][2] = {{27, 34}, {12, 43}};
    add_dbq_levers(level, dbq_pos, 2, 0);
    
    /* JYf platform (12x15) at (0, 49) */
    int8_t jyf_data[12*15];
    memset(jyf_data, 0, sizeof(jyf_data));
    create_sprite_from_data(&sprite, jyf_data, 12, 15, "JYf");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 49);
    level_add_sprite(level, &sprite);
    
    /* jyx column (3x30) at (54, 34) */
    int8_t jyx_data[3*30];
    memset(jyx_data, 5, sizeof(jyx_data));
    create_sprite_from_data(&sprite, jyx_data, 3, 30, "jyx");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 54, 34);
    level_add_sprite(level, &sprite);
    
    /* MPi switches */
    const int mpi_pos[][2] = {
        {15, 61}, {57, 61}, {9, 61}, {51, 61}, {45, 61}, {39, 61}
    };
    add_mpi_switches(level, mpi_pos, 6, 0);
    
    /* mZh platform (7x18) at (57, 46) */
    int8_t mzh_data[7*18];
    memset(mzh_data, 0, sizeof(mzh_data));
    create_sprite_from_data(&sprite, mzh_data, 7, 18, "mZh");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 57, 46);
    level_add_sprite(level, &sprite);
    
    /* Nxo column (3x42) at (27, 22) */
    int8_t nxo_data[3*42];
    memset(nxo_data, 5, sizeof(nxo_data));
    /* Add gaps for doors */
    for (int i = 0; i < 42; i++) {
        for (int j = 0; j < 3; j++) {
            nxo_data[i*3 + j] = (i >= 12 && i < 24) ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, nxo_data, 3, 42, "Nxo");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 27, 22);
    level_add_sprite(level, &sprite);
    
    /* Oqo platform (12x3) at (15, 61) */
    int8_t oqo_data[12*3];
    memset(oqo_data, 0, sizeof(oqo_data));
    create_sprite_from_data(&sprite, oqo_data, 12, 3, "Oqo");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 15, 61);
    level_add_sprite(level, &sprite);
    
    /* Ubu at (3, 43) */
    create_sprite_from_data(&sprite, SPRITE_UBU, 6, 6, "Ubu");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 3, 43);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* UIT at (42, 25) */
    create_sprite_from_data(&sprite, SPRITE_UIT, 3, 6, "UIT");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 42, 25);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* WGb column (3x39) at (42, 25) */
    int8_t wgb_data[3*39];
    memset(wgb_data, 5, sizeof(wgb_data));
    create_sprite_from_data(&sprite, wgb_data, 3, 39, "WGb");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 42, 25);
    level_add_sprite(level, &sprite);
    
    /* YBr column (3x33) at (12, 31) */
    int8_t ybr_data[3*33];
    memset(ybr_data, 5, sizeof(ybr_data));
    /* Add gaps */
    for (int i = 0; i < 33; i++) {
        for (int j = 0; j < 3; j++) {
            ybr_data[i*3 + j] = (i >= 12 && i < 24) ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, ybr_data, 3, 33, "YBr");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 12, 31);
    level_add_sprite(level, &sprite);
}

/*============================================================================
 * LEVEL 5 - data: RoA=200, TiD=[3,0]
 *============================================================================*/

static void create_level_5(Level* level) {
    level_init(level);
    level->grid_width = 64;
    level->grid_height = 64;
    strncpy(level->name, "Level 5", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* BqR column (3x54) at (10, 49) rotated 270 */
    int8_t bqr_data[3*54];
    memset(bqr_data, 5, sizeof(bqr_data));
    /* Add gaps */
    for (int i = 0; i < 54; i++) {
        for (int j = 0; j < 3; j++) {
            bqr_data[i*3 + j] = ((i >= 15 && i < 27) || (i >= 41 && i < 54)) ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, bqr_data, 3, 54, "BqR");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 10, 49);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* bUo platform (14x48) at (16, 0) rotated 270 */
    int8_t buo_data[14*48];
    memset(buo_data, 0, sizeof(buo_data));
    create_sprite_from_data(&sprite, buo_data, 14, 48, "bUo");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 16, 0);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* cni at (10, 5) rotated 270 */
    create_sprite_from_data(&sprite, SPRITE_CNI, 6, 6, "cni");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 10, 5);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* dBq levers rotated 270 */
    const int dbq_pos[][2] = {{28, 14}, {25, 49}, {40, 32}};
    add_dbq_levers(level, dbq_pos, 3, 270);
    
    /* eoH at (10, 49) rotated 270 */
    create_sprite_from_data(&sprite, SPRITE_EOH, 3, 6, "eoH");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 10, 49);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* MPi switches rotated 270 */
    const int mpi_pos[][2] = {
        {61, 29}, {61, 35}, {61, 17}, {61, 46}, {61, 11}, {61, 52}
    };
    add_mpi_switches(level, mpi_pos, 6, 270);
    
    /* SnP platform (14x18) at (46, 35) rotated 270 */
    int8_t snp_data[14*18];
    memset(snp_data, 0, sizeof(snp_data));
    create_sprite_from_data(&sprite, snp_data, 14, 18, "SnP");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 46, 35);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* tHm column (3x39) at (25, 32) rotated 270 */
    int8_t thm_data[3*39];
    memset(thm_data, 5, sizeof(thm_data));
    /* Add gaps */
    for (int i = 0; i < 39; i++) {
        for (int j = 0; j < 3; j++) {
            thm_data[i*3 + j] = (i >= 15 && i < 27) ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, thm_data, 3, 39, "tHm");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 25, 32);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* Ubu at (37, 55) rotated 270 */
    create_sprite_from_data(&sprite, SPRITE_UBU, 6, 6, "Ubu");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 37, 55);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* UIT at (16, 14) rotated 270 */
    create_sprite_from_data(&sprite, SPRITE_UIT, 3, 6, "UIT");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 16, 14);
    sprite_set_rotation(&sprite, 270);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* UWO platform (15x6) at (58, 17) rotated 270 */
    int8_t uwo_data[15*6];
    memset(uwo_data, 0, sizeof(uwo_data));
    create_sprite_from_data(&sprite, uwo_data, 15, 6, "UWO");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 58, 17);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* Xfy platform (12x21) at (43, 52) rotated 270 */
    int8_t xfy_data[12*21];
    memset(xfy_data, 0, sizeof(xfy_data));
    create_sprite_from_data(&sprite, xfy_data, 12, 21, "Xfy");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 43, 52);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
    
    /* XTW column (3x48) at (16, 14) rotated 270 */
    int8_t xtw_data[3*48];
    memset(xtw_data, 5, sizeof(xtw_data));
    /* Add gaps */
    for (int i = 0; i < 48; i++) {
        for (int j = 0; j < 3; j++) {
            xtw_data[i*3 + j] = (i >= 12 && i < 24) ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, xtw_data, 3, 48, "XTW");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 16, 14);
    sprite_set_rotation(&sprite, 270);
    level_add_sprite(level, &sprite);
}

/*============================================================================
 * LEVEL 6 - data: RoA=50, TiD=[-3,0]
 *============================================================================*/

static void create_level_6(Level* level) {
    level_init(level);
    level->grid_width = 64;
    level->grid_height = 64;
    strncpy(level->name, "Level 6", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* dBq levers rotated 90 */
    const int dbq_pos[][2] = {{30, 30}, {6, 30}};
    add_dbq_levers(level, dbq_pos, 2, 90);
    
    /* egw platform (30x15) at (24, 0) rotated 90 */
    int8_t egw_data[30*15];
    memset(egw_data, 0, sizeof(egw_data));
    create_sprite_from_data(&sprite, egw_data, 30, 15, "egw");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 24, 0);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* JHJ platform (30x3) at (0, 0) rotated 90 */
    int8_t jhj_data[30*3];
    memset(jhj_data, 0, sizeof(jhj_data));
    create_sprite_from_data(&sprite, jhj_data, 30, 3, "JHJ");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 0);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* MPi switches rotated 90 */
    const int mpi_pos[][2] = {{0, 27}, {0, 33}, {24, 33}, {24, 27}};
    add_mpi_switches(level, mpi_pos, 4, 90);
    
    /* PlW column (3x54) at (0, 30) rotated 90 */
    int8_t plw_data[3*54];
    memset(plw_data, 5, sizeof(plw_data));
    /* Add multiple gaps */
    for (int i = 0; i < 54; i++) {
        for (int j = 0; j < 3; j++) {
            bool is_gap = ((i >= 12 && i < 24) || (i >= 36 && i < 48));
            plw_data[i*3 + j] = is_gap ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, plw_data, 3, 54, "PlW");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 0, 30);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* rBz floor (30x3) at (21, 0) rotated 90 */
    int8_t rbz_data[30*3];
    memset(rbz_data, 5, sizeof(rbz_data));
    create_sprite_from_data(&sprite, rbz_data, 30, 3, "rBz");
    sprite_add_tag(&sprite, "WuO");
    sprite_set_position(&sprite, 21, 0);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* Ubu at (3, 12) rotated 90 */
    create_sprite_from_data(&sprite, SPRITE_UBU, 6, 6, "Ubu");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 3, 12);
    sprite_set_rotation(&sprite, 90);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* uct platform (31x18) at (0, 33) rotated 90 */
    int8_t uct_data[31*18];
    memset(uct_data, 0, sizeof(uct_data));
    create_sprite_from_data(&sprite, uct_data, 31, 18, "uct");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 33);
    sprite_set_rotation(&sprite, 90);
    level_add_sprite(level, &sprite);
    
    /* UIT at (48, 30) rotated 90 */
    create_sprite_from_data(&sprite, SPRITE_UIT, 3, 6, "UIT");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 48, 30);
    sprite_set_rotation(&sprite, 90);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
}

/*============================================================================
 * LEVEL 7 - data: RoA=200, TiD=[0,-2]
 *============================================================================*/

static void create_level_7(Level* level) {
    level_init(level);
    level->grid_width = 48;
    level->grid_height = 48;
    strncpy(level->name, "Level 7", ARC_NAME_LEN - 1);
    
    Sprite sprite;
    
    /* AEF platform (14x10) at (34, 24) rotated 180 */
    int8_t aef_data[14*10];
    memset(aef_data, 0, sizeof(aef_data));
    create_sprite_from_data(&sprite, aef_data, 14, 10, "AEF");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 34, 24);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* cCW at (14, 10) rotated 180 */
    create_sprite_from_data(&sprite, SPRITE_CCW, 2, 3, "cCW");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 14, 10);
    sprite_set_rotation(&sprite, 180);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* ChX at (6, 32) rotated 180 */
    create_sprite_from_data(&sprite, SPRITE_CHX, 3, 3, "ChX");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 6, 32);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* EtZ at (32, 18) rotated 180 */
    create_sprite_from_data(&sprite, SPRITE_ETZ, 2, 3, "EtZ");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 32, 18);
    sprite_set_rotation(&sprite, 180);
    sprite_set_layer(&sprite, 2);
    level_add_sprite(level, &sprite);
    
    /* HfU platform (14x6) at (34, 0) rotated 180 */
    int8_t hfu_data[14*6];
    memset(hfu_data, 0, sizeof(hfu_data));
    create_sprite_from_data(&sprite, hfu_data, 14, 6, "HfU");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 34, 0);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* HMp platform (14x20) at (0, 0) rotated 180 */
    int8_t hmp_data[14*20];
    memset(hmp_data, 0, sizeof(hmp_data));
    create_sprite_from_data(&sprite, hmp_data, 14, 20, "HMp");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 0);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* iiv floor (14x2) at (0, 22) and (34, 22) rotated 180 */
    int8_t iiv_data[14*2];
    memset(iiv_data, 5, sizeof(iiv_data));
    create_sprite_from_data(&sprite, iiv_data, 14, 2, "iiv");
    sprite_add_tag(&sprite, "WuO");
    sprite_set_position(&sprite, 0, 22);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    create_sprite_from_data(&sprite, iiv_data, 14, 2, "iiv");
    sprite_add_tag(&sprite, "WuO");
    sprite_set_position(&sprite, 34, 22);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* keB column (2x48) at (32, 0) rotated 180 */
    int8_t keb_data[2*48];
    memset(keb_data, 5, sizeof(keb_data));
    /* Add gaps */
    for (int i = 0; i < 48; i++) {
        for (int j = 0; j < 2; j++) {
            bool is_gap = ((i >= 10 && i < 18) || (i >= 32 && i < 40));
            keb_data[i*2 + j] = is_gap ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, keb_data, 2, 48, "keB");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 32, 0);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* khL column (2x48) at (14, 0) rotated 180 */
    int8_t khl_data[2*48];
    memset(khl_data, 5, sizeof(khl_data));
    /* Add gap */
    for (int i = 0; i < 48; i++) {
        for (int j = 0; j < 2; j++) {
            khl_data[i*2 + j] = (i >= 10 && i < 18) ? -1 : 5;
        }
    }
    create_sprite_from_data(&sprite, khl_data, 2, 48, "khL");
    sprite_add_tag(&sprite, "UXg");
    sprite_set_position(&sprite, 14, 0);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* PPS at (40, 34) rotated 180 */
    create_sprite_from_data(&sprite, SPRITE_PPS, 3, 3, "PPS");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 40, 34);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* RmM platform (16x8) at (16, 0) rotated 180 */
    int8_t rmm_data[16*8];
    memset(rmm_data, 0, sizeof(rmm_data));
    create_sprite_from_data(&sprite, rmm_data, 16, 8, "RmM");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 16, 0);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* VAJ at (40, 6) rotated 180 */
    create_sprite_from_data(&sprite, SPRITE_VAJ, 3, 3, "VAJ");
    sprite_add_tag(&sprite, "HQB");
    sprite_set_position(&sprite, 40, 6);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* WfE levers rotated 180 */
    const int wfe_pos[][2] = {{14, 30}, {32, 8}, {32, 30}};
    add_wfe_levers(level, wfe_pos, 3, 180);
    
    /* wmR platform (14x8) at (0, 24) rotated 180 */
    int8_t wmr_data[14*8];
    memset(wmr_data, 0, sizeof(wmr_data));
    create_sprite_from_data(&sprite, wmr_data, 14, 8, "wmR");
    sprite_add_tag(&sprite, "rDn");
    sprite_set_position(&sprite, 0, 24);
    sprite_set_rotation(&sprite, 180);
    level_add_sprite(level, &sprite);
    
    /* xIX at (14, 42) rotated 180 */
    create_sprite_from_data(&sprite, SPRITE_XIX, 2, 3, "xIX");
    sprite_add_tag(&sprite, "fZK");
    sprite_set_position(&sprite, 14, 42);
    sprite_set_rotation(&sprite, 180);
    sprite_set_layer(&sprite, 1);
    level_add_sprite(level, &sprite);
    
    /* xQZ switches rotated 180 */
    const int xqz_pos[][2] = {
        {16, 0}, {12, 0}, {16, 24}, {12, 24},
        {34, 24}, {30, 24}, {34, 0}, {30, 0}
    };
    add_xqz_switches(level, xqz_pos, 8, 180);
}

/*============================================================================
 * GAME INITIALIZATION
 *============================================================================*/

void vc33_init_game(ARCGame* game) {
    game_init(game, "vc33", VC33_NUM_LEVELS);
    
    /* Allocate game-specific state */
    game->user_data = calloc(1, sizeof(Vc33State));
    
    /* Set up camera */
    game->camera.width = 64;
    game->camera.height = 64;
    game->camera.background = 3;
    game->camera.letter_box = 4;
    
    /* Create levels - use heap allocation because Level is ~8MB */
    Level* level = (Level*)malloc(sizeof(Level));
    if (!level) return;
    
    /* Level 1 */
    create_level_1(level);
    game_add_level(game, level);
    
    /* Level 2 */
    create_level_2(level);
    game_add_level(game, level);
    
    /* Level 3 */
    create_level_3(level);
    game_add_level(game, level);
    
    /* Level 4 */
    create_level_4(level);
    game_add_level(game, level);
    
    /* Level 5 */
    create_level_5(level);
    game_add_level(game, level);
    
    /* Level 6 */
    create_level_6(level);
    game_add_level(game, level);
    
    /* Level 7 */
    create_level_7(level);
    game_add_level(game, level);
    
    free(level);
    
    /* Set callbacks */
    game->on_step = vc33_step;
    game->on_set_level = vc33_on_set_level;
    
    /* Only click action (ACTION_6) */
    game->available_actions[0] = ACTION_6;
    game->available_action_count = 1;
}

void vc33_on_set_level(ARCGame* game, Level* level) {
    Vc33State* state = get_vc33_state(game);
    
    /* Find sprites by tag */
    state->switch_count = find_all_sprites_by_tag(level, "ZGd", state->switch_indices, VC33_MAX_ITEMS);
    state->platform_count = find_all_sprites_by_tag(level, "rDn", state->platform_indices, VC33_MAX_PLATFORMS);
    state->column_count = find_all_sprites_by_tag(level, "UXg", state->column_indices, VC33_MAX_PLATFORMS);
    state->character_count = find_all_sprites_by_tag(level, "HQB", state->character_indices, VC33_MAX_ITEMS);
    state->target_count = find_all_sprites_by_tag(level, "fZK", state->target_indices, VC33_MAX_TARGETS);
    state->lever_count = find_all_sprites_by_tag(level, "zHk", state->lever_indices, VC33_MAX_ITEMS);
    state->floor_count = find_all_sprites_by_tag(level, "WuO", state->floor_indices, VC33_MAX_PLATFORMS);
    
    /* Set level-specific data */
    int level_idx = game->current_level_index;
    switch (level_idx) {
        case 0: /* Level 1: RoA=50, TiD=[2,0] */
            state->timer_max = 50;
            state->move_dx = 2;
            state->move_dy = 0;
            break;
        case 1: /* Level 2: RoA=50, TiD=[-2,0] */
            state->timer_max = 50;
            state->move_dx = -2;
            state->move_dy = 0;
            break;
        case 2: /* Level 3: RoA=75, TiD=[0,2] */
            state->timer_max = 75;
            state->move_dx = 0;
            state->move_dy = 2;
            break;
        case 3: /* Level 4: RoA=50, TiD=[0,3] */
            state->timer_max = 50;
            state->move_dx = 0;
            state->move_dy = 3;
            break;
        case 4: /* Level 5: RoA=200, TiD=[3,0] */
            state->timer_max = 200;
            state->move_dx = 3;
            state->move_dy = 0;
            break;
        case 5: /* Level 6: RoA=50, TiD=[-3,0] */
            state->timer_max = 50;
            state->move_dx = -3;
            state->move_dy = 0;
            break;
        case 6: /* Level 7: RoA=200, TiD=[0,-2] */
            state->timer_max = 200;
            state->move_dx = 0;
            state->move_dy = -2;
            break;
        default:
            state->timer_max = 50;
            state->move_dx = 2;
            state->move_dy = 0;
            break;
    }
    
    state->timer_current = state->timer_max;
    
    /* Initialize switch-to-platform mappings */
    for (int i = 0; i < VC33_MAX_ITEMS; i++) {
        state->switch_to_platform_a[i] = -1;
        state->switch_to_platform_b[i] = -1;
    }
    
    /* Build switch-to-platform mappings based on spatial relationships */
    for (int s = 0; s < state->switch_count; s++) {
        Sprite* sw = &level->sprites[state->switch_indices[s]];
        
        /* Find platforms that are "ahead" of this switch */
        for (int p = 0; p < state->platform_count; p++) {
            Sprite* plat = &level->sprites[state->platform_indices[p]];
            
            /* Check if platform is in the movement direction */
            if (get_pos_in_axis(plat, state) == get_pos_in_axis(sw, state) &&
                is_ahead(plat, sw, state)) {
                if (state->switch_to_platform_a[s] < 0) {
                    state->switch_to_platform_a[s] = state->platform_indices[p];
                } else if (state->switch_to_platform_b[s] < 0) {
                    state->switch_to_platform_b[s] = state->platform_indices[p];
                }
            }
        }
    }
    
    /* Clear active animation */
    state->active_sequence = NULL;
}

/*============================================================================
 * STEP FUNCTION
 *============================================================================*/

void vc33_step(ARCGame* game) {
    Vc33State* state = get_vc33_state(game);
    Level* level = &game->levels[game->current_level_index];
    
    /* Handle animation sequence */
    if (state->active_sequence) {
        /* Advance animation */
        Vc33MoveTarget* target = &state->active_sequence->moves[state->active_sequence->current_move];
        Sprite* s = target->sprite;
        
        /* Move towards target */
        int dx = 0, dy = 0;
        if (s->x < target->target_x) dx = 1;
        else if (s->x > target->target_x) dx = -1;
        if (s->y < target->target_y) dy = 1;
        else if (s->y > target->target_y) dy = -1;
        
        sprite_move(s, dx, dy);
        
        /* Check if reached target */
        if (s->x == target->target_x && s->y == target->target_y) {
            state->active_sequence->current_move++;
            if (state->active_sequence->current_move >= state->active_sequence->move_count) {
                /* Animation complete */
                free(state->active_sequence);
                state->active_sequence = NULL;
            }
        }
        return;
    }
    
    /* Handle click action */
    if (game->current_action.action != ACTION_6) {
        game_complete_action(game);
        return;
    }
    
    /* Decrement timer */
    state->timer_current--;
    
    int click_x = game->current_action.x;
    int click_y = game->current_action.y;
    
    /* Convert display to grid coordinates */
    int grid_x, grid_y;
    if (!camera_display_to_grid(&game->camera, click_x, click_y, &grid_x, &grid_y)) {
        game_complete_action(game);
        return;
    }
    
    /* Check if click is on a switch */
    for (int i = 0; i < state->switch_count; i++) {
        Sprite* sw = &level->sprites[state->switch_indices[i]];
        int w = sprite_get_width(sw);
        int h = sprite_get_height(sw);
        
        if (grid_x >= sw->x && grid_x < sw->x + w &&
            grid_y >= sw->y && grid_y < sw->y + h) {
            /* Apply switch effect */
            apply_switch(game, i);
            break;
        }
    }
    
    /* Check if click is on a lever */
    for (int i = 0; i < state->lever_count; i++) {
        Sprite* lever = &level->sprites[state->lever_indices[i]];
        int w = sprite_get_width(lever);
        int h = sprite_get_height(lever);
        
        if (grid_x >= lever->x && grid_x < lever->x + w &&
            grid_y >= lever->y && grid_y < lever->y + h) {
            /* Check if lever is connected */
            if (lever_is_connected(level, state, lever)) {
                /* Mark as activated by changing color */
                sprite_color_remap(lever, 1, 12, false);
            }
            break;
        }
    }
    
    /* Check win condition */
    if (vc33_check_win(game)) {
        game_next_level(game);
        game_complete_action(game);
        return;
    }
    
    /* Check lose condition */
    if (state->timer_current <= 0) {
        game_lose(game);
    }
    
    game_complete_action(game);
}
