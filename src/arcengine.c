/*
 * arcengine.c - C port of ARC-AGI-3 arcengine
 * 
 * Implementation of all arcengine functions.
 */

#include "arcengine.h"
#include <math.h>

/*============================================================================
 * UTILITY FUNCTIONS
 *============================================================================*/

void rotate_array_90(const int8_t* src, int8_t* dst, int width, int height, int k) {
    k = ((k % 4) + 4) % 4;  // Normalize k to 0-3
    
    if (k == 0) {
        memcpy(dst, src, width * height * sizeof(int8_t));
        return;
    }
    
    int new_w, new_h;
    if (k == 1 || k == 3) {
        new_w = height;
        new_h = width;
    } else {
        new_w = width;
        new_h = height;
    }
    
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int new_x, new_y;
            switch (k) {
                case 1:  // 90 degrees clockwise
                    new_x = height - 1 - y;
                    new_y = x;
                    break;
                case 2:  // 180 degrees
                    new_x = width - 1 - x;
                    new_y = height - 1 - y;
                    break;
                case 3:  // 270 degrees clockwise (90 counter-clockwise)
                    new_x = y;
                    new_y = width - 1 - x;
                    break;
                default:
                    new_x = x;
                    new_y = y;
            }
            dst[new_y * new_w + new_x] = src[y * width + x];
        }
    }
}

void flip_array_ud(const int8_t* src, int8_t* dst, int width, int height) {
    for (int y = 0; y < height; y++) {
        memcpy(&dst[(height - 1 - y) * width], &src[y * width], width * sizeof(int8_t));
    }
}

void flip_array_lr(const int8_t* src, int8_t* dst, int width, int height) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            dst[y * width + (width - 1 - x)] = src[y * width + x];
        }
    }
}

void upscale_array(const int8_t* src, int8_t* dst, int width, int height, int factor) {
    int new_w = width * factor;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int8_t val = src[y * width + x];
            for (int fy = 0; fy < factor; fy++) {
                for (int fx = 0; fx < factor; fx++) {
                    dst[(y * factor + fy) * new_w + (x * factor + fx)] = val;
                }
            }
        }
    }
}

void downscale_array_mode(const int8_t* src, int8_t* dst, int width, int height, int factor) {
    int new_w = width / factor;
    int new_h = height / factor;
    int block_size = factor * factor;
    
    // Count array for finding mode
    int counts[256];
    
    for (int by = 0; by < new_h; by++) {
        for (int bx = 0; bx < new_w; bx++) {
            memset(counts, 0, sizeof(counts));
            int transparent_count = 0;
            
            // Count pixels in block
            for (int fy = 0; fy < factor; fy++) {
                for (int fx = 0; fx < factor; fx++) {
                    int8_t val = src[(by * factor + fy) * width + (bx * factor + fx)];
                    if (val < 0) {
                        transparent_count++;
                    } else {
                        counts[(uint8_t)val]++;
                    }
                }
            }
            
            // If majority transparent, keep transparent
            if (transparent_count > block_size / 2) {
                dst[by * new_w + bx] = ARC_TRANSPARENT;
            } else {
                // Find mode (most common color), tie-break by highest index
                int max_count = 0;
                int8_t mode_val = 0;
                for (int i = 0; i < 256; i++) {
                    if (counts[i] >= max_count) {
                        max_count = counts[i];
                        mode_val = (int8_t)i;
                    }
                }
                dst[by * new_w + bx] = mode_val;
            }
        }
    }
}

/*============================================================================
 * SPRITE FUNCTIONS
 *============================================================================*/

void sprite_init(Sprite* sprite) {
    memset(sprite, 0, sizeof(Sprite));
    sprite->pixel_width = 0;
    sprite->pixel_height = 0;
    sprite->x = 0;
    sprite->y = 0;
    sprite->layer = 0;
    sprite->rotation = 0;
    sprite->mirror_ud = false;
    sprite->mirror_lr = false;
    sprite->scale = 1;
    sprite->blocking = BLOCKING_PIXEL_PERFECT;
    sprite->interaction = INTERACTION_TANGIBLE;
    sprite->tag_count = 0;
    sprite->render_dirty = true;
    strcpy(sprite->name, "sprite");
}

void sprite_set_pixels(Sprite* sprite, const int8_t* pixels, int width, int height) {
    sprite->pixel_width = width < ARC_MAX_SPRITE_SIZE ? width : ARC_MAX_SPRITE_SIZE;
    sprite->pixel_height = height < ARC_MAX_SPRITE_SIZE ? height : ARC_MAX_SPRITE_SIZE;
    
    for (int y = 0; y < sprite->pixel_height; y++) {
        for (int x = 0; x < sprite->pixel_width; x++) {
            sprite->pixels[y][x] = pixels[y * width + x];
        }
    }
    sprite->render_dirty = true;
}

void sprite_clone(const Sprite* src, Sprite* dst) {
    memcpy(dst, src, sizeof(Sprite));
    dst->render_dirty = true;
}

void sprite_set_position(Sprite* sprite, int x, int y) {
    sprite->x = x;
    sprite->y = y;
}

void sprite_move(Sprite* sprite, int dx, int dy) {
    sprite->x += dx;
    sprite->y += dy;
}

bool sprite_set_rotation(Sprite* sprite, int rotation) {
    int normalized = ((rotation % 360) + 360) % 360;
    if (normalized != 0 && normalized != 90 && normalized != 180 && normalized != 270) {
        return false;
    }
    sprite->rotation = normalized;
    sprite->render_dirty = true;
    return true;
}

bool sprite_rotate(Sprite* sprite, int delta) {
    int new_rotation = sprite->rotation + delta;
    return sprite_set_rotation(sprite, new_rotation);
}

bool sprite_set_scale(Sprite* sprite, int scale) {
    if (scale == 0) return false;
    
    if (scale < 0) {
        int factor = -scale + 1;
        if (sprite->pixel_width % factor != 0 || sprite->pixel_height % factor != 0) {
            return false;
        }
    }
    
    sprite->scale = scale;
    sprite->render_dirty = true;
    return true;
}

void sprite_set_layer(Sprite* sprite, int layer) {
    sprite->layer = layer;
}

void sprite_set_blocking(Sprite* sprite, BlockingMode blocking) {
    sprite->blocking = blocking;
}

void sprite_set_interaction(Sprite* sprite, InteractionMode interaction) {
    sprite->interaction = interaction;
}

bool sprite_add_tag(Sprite* sprite, const char* tag) {
    if (sprite->tag_count >= ARC_MAX_TAGS) return false;
    strncpy(sprite->tags[sprite->tag_count], tag, ARC_TAG_LEN - 1);
    sprite->tags[sprite->tag_count][ARC_TAG_LEN - 1] = '\0';
    sprite->tag_count++;
    return true;
}

bool sprite_has_tag(const Sprite* sprite, const char* tag) {
    for (int i = 0; i < sprite->tag_count; i++) {
        if (strcmp(sprite->tags[i], tag) == 0) {
            return true;
        }
    }
    return false;
}

bool sprite_is_visible(const Sprite* sprite) {
    return sprite->interaction == INTERACTION_TANGIBLE || 
           sprite->interaction == INTERACTION_INTANGIBLE;
}

bool sprite_is_collidable(const Sprite* sprite) {
    return sprite->interaction == INTERACTION_TANGIBLE || 
           sprite->interaction == INTERACTION_INVISIBLE;
}

void sprite_render(Sprite* sprite) {
    if (!sprite->render_dirty) return;
    
    // Validate sprite dimensions
    if (sprite->pixel_width <= 0 || sprite->pixel_width > ARC_MAX_SPRITE_SIZE ||
        sprite->pixel_height <= 0 || sprite->pixel_height > ARC_MAX_SPRITE_SIZE) {
        // Invalid sprite, set minimal rendered output
        sprite->rendered_width = 1;
        sprite->rendered_height = 1;
        sprite->rendered[0][0] = -1;  // Transparent
        sprite->render_dirty = false;
        return;
    }
    
    // Start with base pixels - max size is sprite size (no upscaling beyond 1x)
    int8_t temp1[ARC_MAX_SPRITE_SIZE][ARC_MAX_SPRITE_SIZE];
    int8_t temp2[ARC_MAX_SPRITE_SIZE][ARC_MAX_SPRITE_SIZE];
    
    int cur_w = sprite->pixel_width;
    int cur_h = sprite->pixel_height;
    
    // Copy base pixels
    for (int y = 0; y < cur_h; y++) {
        for (int x = 0; x < cur_w; x++) {
            temp1[y][x] = sprite->pixels[y][x];
        }
    }
    
    // Apply rotation
    if (sprite->rotation != 0) {
        int k = ((-sprite->rotation % 360) + 360) / 90 % 4;
        if (k != 0) {
            rotate_array_90((int8_t*)temp1, (int8_t*)temp2, cur_w, cur_h, k);
            if (k == 1 || k == 3) {
                int tmp = cur_w;
                cur_w = cur_h;
                cur_h = tmp;
            }
            memcpy(temp1, temp2, sizeof(temp1));
        }
    }
    
    // Apply mirror_ud
    if (sprite->mirror_ud) {
        flip_array_ud((int8_t*)temp1, (int8_t*)temp2, cur_w, cur_h);
        memcpy(temp1, temp2, sizeof(temp1));
    }
    
    // Apply mirror_lr
    if (sprite->mirror_lr) {
        flip_array_lr((int8_t*)temp1, (int8_t*)temp2, cur_w, cur_h);
        memcpy(temp1, temp2, sizeof(temp1));
    }
    
    // Apply scaling
    if (sprite->scale != 1) {
        if (sprite->scale > 1) {
            // Check if scaling would exceed max size
            int new_w = cur_w * sprite->scale;
            int new_h = cur_h * sprite->scale;
            if (new_w <= ARC_MAX_SPRITE_SIZE && new_h <= ARC_MAX_SPRITE_SIZE) {
                upscale_array((int8_t*)temp1, (int8_t*)temp2, cur_w, cur_h, sprite->scale);
                cur_w = new_w;
                cur_h = new_h;
                memcpy(temp1, temp2, sizeof(temp1));
            }
            // If would exceed, keep unscaled
        } else {
            int factor = -sprite->scale + 1;
            if (factor > 1) {
                downscale_array_mode((int8_t*)temp1, (int8_t*)temp2, cur_w, cur_h, factor);
                cur_w /= factor;
                cur_h /= factor;
                memcpy(temp1, temp2, sizeof(temp1));
            }
        }
    }
    
    // Ensure dimensions are within bounds
    if (cur_w > ARC_MAX_SPRITE_SIZE) cur_w = ARC_MAX_SPRITE_SIZE;
    if (cur_h > ARC_MAX_SPRITE_SIZE) cur_h = ARC_MAX_SPRITE_SIZE;
    if (cur_w < 1) cur_w = 1;
    if (cur_h < 1) cur_h = 1;
    
    // Store result
    sprite->rendered_width = cur_w;
    sprite->rendered_height = cur_h;
    for (int y = 0; y < cur_h; y++) {
        for (int x = 0; x < cur_w; x++) {
            sprite->rendered[y][x] = temp1[y][x];
        }
    }
    
    sprite->render_dirty = false;
}

int sprite_get_width(Sprite* sprite) {
    sprite_render(sprite);
    return sprite->rendered_width;
}

int sprite_get_height(Sprite* sprite) {
    sprite_render(sprite);
    return sprite->rendered_height;
}

bool sprite_collides_with(Sprite* a, Sprite* b, bool ignore_mode) {
    if (a == b) return false;
    
    if (!ignore_mode) {
        if (!sprite_is_collidable(a) || !sprite_is_collidable(b)) return false;
        if (a->blocking == BLOCKING_NOT_BLOCKED || b->blocking == BLOCKING_NOT_BLOCKED) return false;
    }
    
    sprite_render(a);
    sprite_render(b);
    
    int a_w = a->rendered_width;
    int a_h = a->rendered_height;
    int b_w = b->rendered_width;
    int b_h = b->rendered_height;
    
    // Bounding box check
    if (a->x >= b->x + b_w || a->x + a_w <= b->x ||
        a->y >= b->y + b_h || a->y + a_h <= b->y) {
        return false;
    }
    
    // Pixel perfect check if needed
    if (a->blocking == BLOCKING_PIXEL_PERFECT || b->blocking == BLOCKING_PIXEL_PERFECT) {
        int x_min = a->x > b->x ? a->x : b->x;
        int x_max = (a->x + a_w) < (b->x + b_w) ? (a->x + a_w) : (b->x + b_w);
        int y_min = a->y > b->y ? a->y : b->y;
        int y_max = (a->y + a_h) < (b->y + b_h) ? (a->y + a_h) : (b->y + b_h);
        
        for (int y = y_min; y < y_max; y++) {
            for (int x = x_min; x < x_max; x++) {
                int a_px = a->rendered[y - a->y][x - a->x];
                int b_px = b->rendered[y - b->y][x - b->x];
                if (a_px >= 0 && b_px >= 0) {
                    return true;
                }
            }
        }
        return false;
    }
    
    return true;
}

void sprite_color_remap(Sprite* sprite, int old_color, int new_color, bool all) {
    for (int y = 0; y < sprite->pixel_height; y++) {
        for (int x = 0; x < sprite->pixel_width; x++) {
            if (all) {
                if (sprite->pixels[y][x] >= 0) {
                    sprite->pixels[y][x] = (int8_t)new_color;
                }
            } else {
                if (sprite->pixels[y][x] == old_color) {
                    sprite->pixels[y][x] = (int8_t)new_color;
                }
            }
        }
    }
    sprite->render_dirty = true;
}

void create_sprite_from_data(Sprite* sprite, const int8_t* data, int w, int h, const char* name) {
    sprite_init(sprite);
    sprite_set_pixels(sprite, data, w, h);
    strncpy(sprite->name, name, ARC_NAME_LEN - 1);
}

/*============================================================================
 * LEVEL FUNCTIONS
 *============================================================================*/

void level_init(Level* level) {
    memset(level, 0, sizeof(Level));
    level->sprite_count = 0;
    level->grid_width = 64;
    level->grid_height = 64;
    level->need_sort = true;
    strcpy(level->name, "Level");
}

void level_clone(const Level* src, Level* dst) {
    memcpy(dst, src, sizeof(Level));
    // Deep clone sprites
    for (int i = 0; i < dst->sprite_count; i++) {
        dst->sprites[i].render_dirty = true;
    }
    dst->need_sort = true;
}

int level_add_sprite(Level* level, const Sprite* sprite) {
    if (level->sprite_count >= ARC_MAX_SPRITES) return -1;
    sprite_clone(sprite, &level->sprites[level->sprite_count]);
    level->need_sort = true;
    return level->sprite_count++;
}

void level_remove_sprite(Level* level, int index) {
    if (index < 0 || index >= level->sprite_count) return;
    
    // Shift remaining sprites
    for (int i = index; i < level->sprite_count - 1; i++) {
        level->sprites[i] = level->sprites[i + 1];
    }
    level->sprite_count--;
    level->need_sort = true;
}

int level_get_sprites_by_name(const Level* level, const char* name, int* indices, int max_count) {
    int count = 0;
    for (int i = 0; i < level->sprite_count && count < max_count; i++) {
        if (strcmp(level->sprites[i].name, name) == 0) {
            indices[count++] = i;
        }
    }
    return count;
}

int level_get_sprites_by_tag(const Level* level, const char* tag, int* indices, int max_count) {
    int count = 0;
    for (int i = 0; i < level->sprite_count && count < max_count; i++) {
        if (sprite_has_tag(&level->sprites[i], tag)) {
            indices[count++] = i;
        }
    }
    return count;
}

static int compare_layers_desc(const void* a, const void* b, void* level_ptr) {
    Level* level = (Level*)level_ptr;
    int idx_a = *(const int*)a;
    int idx_b = *(const int*)b;
    return level->sprites[idx_b].layer - level->sprites[idx_a].layer;
}

void level_sort_sprites(Level* level) {
    if (!level->need_sort) return;
    
    // Initialize indices
    for (int i = 0; i < level->sprite_count; i++) {
        level->sorted_indices[i] = i;
    }
    
    // Simple insertion sort (stable, good for nearly-sorted data)
    for (int i = 1; i < level->sprite_count; i++) {
        int key = level->sorted_indices[i];
        int key_layer = level->sprites[key].layer;
        int j = i - 1;
        
        while (j >= 0 && level->sprites[level->sorted_indices[j]].layer < key_layer) {
            level->sorted_indices[j + 1] = level->sorted_indices[j];
            j--;
        }
        level->sorted_indices[j + 1] = key;
    }
    
    level->need_sort = false;
}

int level_get_sprite_at(Level* level, int x, int y, const char* tag, bool ignore_collidable) {
    level_sort_sprites(level);
    
    for (int i = 0; i < level->sprite_count; i++) {
        int idx = level->sorted_indices[i];
        Sprite* sprite = &level->sprites[idx];
        
        if (!ignore_collidable && !sprite_is_collidable(sprite)) continue;
        
        int w = sprite_get_width(sprite);
        int h = sprite_get_height(sprite);
        
        if (x >= sprite->x && x < sprite->x + w &&
            y >= sprite->y && y < sprite->y + h) {
            
            if (sprite->blocking == BLOCKING_PIXEL_PERFECT) {
                sprite_render(sprite);
                if (sprite->rendered[y - sprite->y][x - sprite->x] == ARC_TRANSPARENT) {
                    continue;
                }
            }
            
            if (tag == NULL || sprite_has_tag(sprite, tag)) {
                return idx;
            }
        }
    }
    return -1;
}

int level_collides_with(Level* level, Sprite* sprite, int* indices, int max_count, bool ignore_mode) {
    int count = 0;
    for (int i = 0; i < level->sprite_count && count < max_count; i++) {
        if (sprite_collides_with(sprite, &level->sprites[i], ignore_mode)) {
            indices[count++] = i;
        }
    }
    return count;
}

/*============================================================================
 * CAMERA FUNCTIONS
 *============================================================================*/

void camera_init(Camera* camera) {
    camera->x = 0;
    camera->y = 0;
    camera->width = 64;
    camera->height = 64;
    camera->background = 5;
    camera->letter_box = 5;
}

void camera_set_position(Camera* camera, int x, int y) {
    camera->x = x;
    camera->y = y;
}

void camera_move(Camera* camera, int dx, int dy) {
    camera->x += dx;
    camera->y += dy;
}

bool camera_resize(Camera* camera, int width, int height) {
    if (width > ARC_MAX_DIMENSION || height > ARC_MAX_DIMENSION ||
        width < 0 || height < 0) {
        return false;
    }
    camera->width = width;
    camera->height = height;
    return true;
}

void camera_calc_scale_offset(Camera* camera, int* scale, int* x_offset, int* y_offset) {
    int scale_x = ARC_MAX_DIMENSION / camera->width;
    int scale_y = ARC_MAX_DIMENSION / camera->height;
    *scale = scale_x < scale_y ? scale_x : scale_y;
    
    int scaled_w = camera->width * (*scale);
    int scaled_h = camera->height * (*scale);
    
    *x_offset = (ARC_MAX_DIMENSION - scaled_w) / 2;
    *y_offset = (ARC_MAX_DIMENSION - scaled_h) / 2;
}

void camera_render(Camera* camera, Level* level, int8_t output[ARC_MAX_DIMENSION][ARC_MAX_DIMENSION]) {
    /* Fill with letterbox color */
    memset(output, camera->letter_box, ARC_MAX_DIMENSION * ARC_MAX_DIMENSION);
    
    level_sort_sprites(level);
    
    const int cam_w = camera->width;
    const int cam_h = camera->height;
    const int cam_x = camera->x;
    const int cam_y = camera->y;
    
    /* View buffer at camera resolution */
    int8_t view[ARC_MAX_DIMENSION][ARC_MAX_DIMENSION];
    memset(view, camera->background, sizeof(view));
    
    /* Render sprites (low layer first) */
    for (int i = level->sprite_count - 1; i >= 0; i--) {
        int idx = level->sorted_indices[i];
        if (idx < 0 || idx >= level->sprite_count) continue;
        
        Sprite* sprite = &level->sprites[idx];
        if (!sprite_is_visible(sprite)) continue;
        
        sprite_render(sprite);
        
        const int sp_x = sprite->x - cam_x;
        const int sp_y = sprite->y - cam_y;
        const int sp_w = sprite->rendered_width;
        const int sp_h = sprite->rendered_height;
        
        /* Clip to camera bounds */
        int x0 = sp_x > 0 ? sp_x : 0;
        int y0 = sp_y > 0 ? sp_y : 0;
        int x1 = (sp_x + sp_w) < cam_w ? (sp_x + sp_w) : cam_w;
        int y1 = (sp_y + sp_h) < cam_h ? (sp_y + sp_h) : cam_h;
        
        if (x0 >= x1 || y0 >= y1) continue;
        
        int src_x0 = x0 - sp_x;
        int src_y0 = y0 - sp_y;
        
        /* Copy with transparency check */
        for (int dy = y0; dy < y1; dy++) {
            int sy = src_y0 + (dy - y0);
            if (sy < 0 || sy >= sp_h) continue;
            
            for (int dx = x0; dx < x1; dx++) {
                int sx = src_x0 + (dx - x0);
                if (sx < 0 || sx >= sp_w) continue;
                
                int8_t px = sprite->rendered[sy][sx];
                if (px >= 0 && px <= 15) {
                    view[dy][dx] = px;
                }
            }
        }
    }
    
    /* Scale and copy to output */
    int scale, x_offset, y_offset;
    camera_calc_scale_offset(camera, &scale, &x_offset, &y_offset);
    
    if (scale == 1) {
        /* Fast path: direct copy with offset */
        for (int y = 0; y < cam_h && (y_offset + y) < 64; y++) {
            if (x_offset + cam_w <= 64) {
                memcpy(&output[y_offset + y][x_offset], view[y], cam_w);
            }
        }
    } else {
        /* Scaled copy */
        for (int vy = 0; vy < cam_h; vy++) {
            for (int vx = 0; vx < cam_w; vx++) {
                int8_t pixel = view[vy][vx];
                int ox_base = x_offset + vx * scale;
                int oy_base = y_offset + vy * scale;
                
                for (int sy = 0; sy < scale && (oy_base + sy) < 64; sy++) {
                    for (int sx = 0; sx < scale && (ox_base + sx) < 64; sx++) {
                        output[oy_base + sy][ox_base + sx] = pixel;
                    }
                }
            }
        }
    }
}

bool camera_display_to_grid(Camera* camera, int display_x, int display_y, int* grid_x, int* grid_y) {
    int scale, x_offset, y_offset;
    camera_calc_scale_offset(camera, &scale, &x_offset, &y_offset);
    
    int gx = (display_x - x_offset) / scale;
    int gy = (display_y - y_offset) / scale;
    
    if (gx < 0 || gy < 0 || gx >= camera->width || gy >= camera->height) {
        return false;
    }
    
    *grid_x = gx + camera->x;
    *grid_y = gy + camera->y;
    return true;
}

/*============================================================================
 * GAME FUNCTIONS
 *============================================================================*/

void game_init(ARCGame* game, const char* game_id, int win_score) {
    memset(game, 0, sizeof(ARCGame));
    strncpy(game->game_id, game_id, ARC_NAME_LEN - 1);
    game->level_count = 0;
    game->current_level_index = 0;
    camera_init(&game->camera);
    game->state = STATE_NOT_PLAYED;
    game->score = 0;
    game->win_score = win_score;
    game->action_count = 0;
    game->full_reset = false;
    game->next_level = false;
    game->action_complete = false;
    game->seed = 0;
    
    // Default available actions
    game->available_actions[0] = ACTION_1;
    game->available_actions[1] = ACTION_2;
    game->available_actions[2] = ACTION_3;
    game->available_actions[3] = ACTION_4;
    game->available_actions[4] = ACTION_5;
    game->available_actions[5] = ACTION_6;
    game->available_action_count = 6;
    
    game->on_step = game_default_step;
    game->on_set_level = NULL;
    game->user_data = NULL;
}

int game_add_level(ARCGame* game, const Level* level) {
    if (game->level_count >= ARC_MAX_LEVELS) return -1;
    
    level_clone(level, &game->levels[game->level_count]);
    level_clone(level, &game->clean_levels[game->level_count]);
    
    if (game->level_count == 0) {
        game->win_score = 1;
    }
    
    return game->level_count++;
}

bool game_set_level(ARCGame* game, int index) {
    if (index < 0 || index >= game->level_count) return false;
    
    game->current_level_index = index;
    game->action_count = 0;
    
    Level* level = &game->levels[index];
    if (level->grid_width > 0 && level->grid_height > 0) {
        camera_resize(&game->camera, level->grid_width, level->grid_height);
    }
    
    if (game->on_set_level) {
        game->on_set_level(game, level);
    }
    
    return true;
}

void game_perform_action(ARCGame* game, ActionInput* action, FrameData* result) {
    game->full_reset = false;
    
    if (action->action == ACTION_RESET) {
        if (game->action_count == 0 || game->state == STATE_WIN) {
            game_full_reset(game);
        } else {
            game_level_reset(game);
        }
    } else if (game->state == STATE_GAME_OVER || game->state == STATE_WIN) {
        result->state = game->state;
        result->levels_completed = game->score;
        result->win_levels = game->win_score;
        result->action_input = *action;
        result->full_reset = false;
        for (int i = 0; i < game->available_action_count; i++) {
            result->available_actions[i] = game->available_actions[i];
        }
        result->available_action_count = game->available_action_count;
        return;
    }
    
    // Set action
    game->state = STATE_NOT_FINISHED;
    game->current_action = *action;
    game->action_complete = false;
    if (action->action != ACTION_RESET) {
        game->action_count++;
    }
    
    int frame_count = 0;
    while (!game->action_complete && !game->next_level) {
        if (frame_count > ARC_MAX_FRAME_PER_ACTION) break;
        frame_count++;
        
        if (game->next_level) {
            game->score++;
            if (game->current_level_index < game->level_count - 1) {
                game_set_level(game, game->current_level_index + 1);
            } else {
                game->state = STATE_WIN;
            }
            game->next_level = false;
        } else {
            if (game->on_step) {
                game->on_step(game);
            }
        }
    }
    
    // Render final frame (can be skipped for ultra-fast training)
    // Check if render is enabled via result->skip_render flag
    camera_render(&game->camera, &game->levels[game->current_level_index], result->frame);
    
    result->state = game->state;
    result->levels_completed = game->score;
    result->win_levels = game->win_score;
    result->action_input = *action;
    result->full_reset = game->full_reset;
    for (int i = 0; i < game->available_action_count; i++) {
        result->available_actions[i] = game->available_actions[i];
    }
    result->available_action_count = game->available_action_count;
}

void game_complete_action(ARCGame* game) {
    game->action_complete = true;
}

void game_win(ARCGame* game) {
    game->state = STATE_WIN;
}

void game_lose(ARCGame* game) {
    game->state = STATE_GAME_OVER;
}

void game_next_level(ARCGame* game) {
    game->score++;
    if (game->current_level_index >= game->level_count - 1) {
        game_win(game);
    } else {
        game->next_level = true;
    }
}

void game_full_reset(ARCGame* game) {
    for (int i = 0; i < game->level_count; i++) {
        level_clone(&game->clean_levels[i], &game->levels[i]);
    }
    game->score = 0;
    game->action_count = 0;
    game->full_reset = true;
    game_set_level(game, 0);
    game->state = STATE_NOT_FINISHED;
}

void game_level_reset(ARCGame* game) {
    level_clone(&game->clean_levels[game->current_level_index], 
                &game->levels[game->current_level_index]);
    game_set_level(game, game->current_level_index);
    game->state = STATE_NOT_FINISHED;
}

int game_try_move_sprite(ARCGame* game, Sprite* sprite, int dx, int dy, 
                         int* collision_indices, int max_collisions) {
    int orig_x = sprite->x;
    int orig_y = sprite->y;
    
    sprite_move(sprite, dx, dy);
    
    int count = level_collides_with(&game->levels[game->current_level_index], 
                                    sprite, collision_indices, max_collisions, false);
    
    if (count > 0) {
        sprite_set_position(sprite, orig_x, orig_y);
    }
    
    return count;
}

void game_default_step(ARCGame* game) {
    game_complete_action(game);
}

/*============================================================================
 * PUFFERLIB OCEAN INTERFACE
 *============================================================================*/

ArcEnv* arc_env_create(void) {
    ArcEnv* env = (ArcEnv*)calloc(1, sizeof(ArcEnv));
    if (!env) return NULL;
    
    game_init(&env->game, "arc", 1);
    env->reward = 0.0f;
    env->terminal = false;
    env->truncated = false;
    env->step_count = 0;
    env->max_steps = 1000;
    
    return env;
}

void arc_env_free(ArcEnv* env) {
    if (env) {
        free(env);
    }
}

void arc_env_reset(ArcEnv* env, int seed) {
    game_full_reset(&env->game);
    env->game.seed = seed;
    env->reward = 0.0f;
    env->terminal = false;
    env->truncated = false;
    env->step_count = 0;
    
    // Render initial observation
    FrameData frame;
    ActionInput action = {ACTION_RESET, 0, 0};
    game_perform_action(&env->game, &action, &frame);
    
    // Copy frame to observation buffer (single memcpy)
    memcpy(env->observation, frame.frame, ARC_MAX_DIMENSION * ARC_MAX_DIMENSION);
}

void arc_env_step(ArcEnv* env, int action, int action_x, int action_y) {
    int prev_score = env->game.score;
    
    ActionInput act;
    act.action = (GameAction)action;
    act.x = action_x;
    act.y = action_y;
    
    FrameData frame;
    game_perform_action(&env->game, &act, &frame);
    
    // Calculate reward
    int score_delta = env->game.score - prev_score;
    env->reward = (float)score_delta;
    
    // Check terminal conditions
    env->terminal = (frame.state == STATE_WIN || frame.state == STATE_GAME_OVER);
    
    env->step_count++;
    env->truncated = (env->step_count >= env->max_steps);
    
    // Copy frame to observation buffer (single memcpy)
    memcpy(env->observation, frame.frame, ARC_MAX_DIMENSION * ARC_MAX_DIMENSION);
}

int8_t* arc_env_get_obs(ArcEnv* env) {
    return env->observation;
}

float arc_env_get_reward(ArcEnv* env) {
    return env->reward;
}

bool arc_env_is_done(ArcEnv* env) {
    return env->terminal || env->truncated;
}
