/*
 * arcengine.h - C port of ARC-AGI-3 arcengine
 * 
 * A 1-to-1 replica of the Python arcengine for PufferLib Ocean integration.
 * Designed for maximum performance (1M+ steps/sec).
 */

#ifndef ARCENGINE_H
#define ARCENGINE_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/*============================================================================
 * CONSTANTS
 *============================================================================*/

#define ARC_MAX_DIMENSION 64
#define ARC_MAX_SPRITES 256
#define ARC_MAX_LEVELS 16
#define ARC_MAX_TAGS 16
#define ARC_TAG_LEN 32
#define ARC_NAME_LEN 64
#define ARC_MAX_SPRITE_SIZE 128
#define ARC_MAX_FRAME_PER_ACTION 1000
#define ARC_MAX_REASONING_BYTES (16 * 1024)
#define ARC_MAX_PLACEABLE_AREAS 64
#define ARC_MAX_ACTIONS 8
#define ARC_TRANSPARENT -1

/*============================================================================
 * ENUMS
 *============================================================================*/

typedef enum {
    BLOCKING_NOT_BLOCKED = 0,
    BLOCKING_BOUNDING_BOX = 1,
    BLOCKING_PIXEL_PERFECT = 2
} BlockingMode;

typedef enum {
    INTERACTION_TANGIBLE = 0,    // Visible and collidable
    INTERACTION_INTANGIBLE = 1,  // Visible but not collidable
    INTERACTION_INVISIBLE = 2,   // Not visible but collidable
    INTERACTION_REMOVED = 3      // Not visible and not collidable
} InteractionMode;

typedef enum {
    STATE_NOT_PLAYED = 0,
    STATE_NOT_FINISHED = 1,
    STATE_WIN = 2,
    STATE_GAME_OVER = 3
} GameState;

typedef enum {
    ACTION_RESET = 0,
    ACTION_1 = 1,
    ACTION_2 = 2,
    ACTION_3 = 3,
    ACTION_4 = 4,
    ACTION_5 = 5,
    ACTION_6 = 6,  // Complex action with x,y
    ACTION_7 = 7
} GameAction;

/*============================================================================
 * CORE STRUCTURES
 *============================================================================*/

/* PlaceableArea - Defines where sprites can be placed */
typedef struct {
    int x;
    int y;
    int width;
    int height;
    int x_scale;
    int y_scale;
} PlaceableArea;

/* Sprite - 2D sprite with position, transforms, and pixels */
typedef struct Sprite {
    int8_t pixels[ARC_MAX_SPRITE_SIZE][ARC_MAX_SPRITE_SIZE];
    int pixel_width;
    int pixel_height;
    
    char name[ARC_NAME_LEN];
    int x;
    int y;
    int layer;
    int rotation;       // 0, 90, 180, 270
    bool mirror_ud;
    bool mirror_lr;
    int scale;          // Positive = upscale, negative = downscale
    
    BlockingMode blocking;
    InteractionMode interaction;
    
    char tags[ARC_MAX_TAGS][ARC_TAG_LEN];
    int tag_count;
    
    // Cached rendered pixels (after transforms) - max 256x4 = 1024
    int8_t rendered[ARC_MAX_SPRITE_SIZE][ARC_MAX_SPRITE_SIZE];
    int rendered_width;
    int rendered_height;
    bool render_dirty;
} Sprite;

/* Level - Collection of sprites */
typedef struct Level {
    Sprite sprites[ARC_MAX_SPRITES];
    int sprite_count;
    
    int grid_width;
    int grid_height;
    char name[ARC_NAME_LEN];
    
    PlaceableArea placeable_areas[ARC_MAX_PLACEABLE_AREAS];
    int placeable_area_count;
    
    // Sorted sprites cache (by layer, high to low)
    int sorted_indices[ARC_MAX_SPRITES];
    bool need_sort;
} Level;

/* Camera - Viewport into the game world */
typedef struct Camera {
    int x;
    int y;
    int width;
    int height;
    int8_t background;
    int8_t letter_box;
} Camera;

/* ActionInput - Input action with optional coordinates */
typedef struct ActionInput {
    GameAction action;
    int x;  // For ACTION_6 (complex action)
    int y;
} ActionInput;

/* FrameData - Output from performing an action */
typedef struct FrameData {
    int8_t frame[ARC_MAX_DIMENSION][ARC_MAX_DIMENSION];
    GameState state;
    int levels_completed;
    int win_levels;
    ActionInput action_input;
    bool full_reset;
    int available_actions[ARC_MAX_ACTIONS];
    int available_action_count;
} FrameData;

/* ARCGame - Complete game state */
typedef struct ARCGame {
    char game_id[ARC_NAME_LEN];
    
    Level levels[ARC_MAX_LEVELS];
    Level clean_levels[ARC_MAX_LEVELS];  // For reset
    int level_count;
    int current_level_index;
    
    Camera camera;
    
    GameState state;
    int score;
    int win_score;
    int action_count;
    bool full_reset;
    bool next_level;
    bool action_complete;
    
    ActionInput current_action;
    
    int available_actions[ARC_MAX_ACTIONS];
    int available_action_count;
    
    int seed;
    
    // Function pointers for game-specific logic
    void (*on_step)(struct ARCGame* game);
    void (*on_set_level)(struct ARCGame* game, Level* level);
    
    // User data pointer for game-specific state
    void* user_data;
} ARCGame;

/*============================================================================
 * SPRITE FUNCTIONS
 *============================================================================*/

/* Initialize a sprite with default values */
void sprite_init(Sprite* sprite);

/* Set sprite pixels from a 2D array */
void sprite_set_pixels(Sprite* sprite, const int8_t* pixels, int width, int height);

/* Clone a sprite */
void sprite_clone(const Sprite* src, Sprite* dst);

/* Set sprite position */
void sprite_set_position(Sprite* sprite, int x, int y);

/* Move sprite by delta */
void sprite_move(Sprite* sprite, int dx, int dy);

/* Set sprite rotation (0, 90, 180, 270) */
bool sprite_set_rotation(Sprite* sprite, int rotation);

/* Rotate sprite by delta */
bool sprite_rotate(Sprite* sprite, int delta);

/* Set sprite scale */
bool sprite_set_scale(Sprite* sprite, int scale);

/* Set sprite layer */
void sprite_set_layer(Sprite* sprite, int layer);

/* Set sprite blocking mode */
void sprite_set_blocking(Sprite* sprite, BlockingMode blocking);

/* Set sprite interaction mode */
void sprite_set_interaction(Sprite* sprite, InteractionMode interaction);

/* Add a tag to sprite */
bool sprite_add_tag(Sprite* sprite, const char* tag);

/* Check if sprite has a tag */
bool sprite_has_tag(const Sprite* sprite, const char* tag);

/* Check if sprite is visible */
bool sprite_is_visible(const Sprite* sprite);

/* Check if sprite is collidable */
bool sprite_is_collidable(const Sprite* sprite);

/* Render sprite (apply transforms) and cache result */
void sprite_render(Sprite* sprite);

/* Get rendered width */
int sprite_get_width(Sprite* sprite);

/* Get rendered height */
int sprite_get_height(Sprite* sprite);

/* Check collision between two sprites */
bool sprite_collides_with(Sprite* a, Sprite* b, bool ignore_mode);

/* Remap colors in sprite */
void sprite_color_remap(Sprite* sprite, int old_color, int new_color, bool all);

/*============================================================================
 * LEVEL FUNCTIONS
 *============================================================================*/

/* Initialize a level */
void level_init(Level* level);

/* Clone a level */
void level_clone(const Level* src, Level* dst);

/* Add a sprite to level */
int level_add_sprite(Level* level, const Sprite* sprite);

/* Remove a sprite from level by index */
void level_remove_sprite(Level* level, int index);

/* Get sprites by name */
int level_get_sprites_by_name(const Level* level, const char* name, int* indices, int max_count);

/* Get sprites by tag */
int level_get_sprites_by_tag(const Level* level, const char* tag, int* indices, int max_count);

/* Get sprite at position */
int level_get_sprite_at(Level* level, int x, int y, const char* tag, bool ignore_collidable);

/* Sort sprites by layer */
void level_sort_sprites(Level* level);

/* Check collisions with a sprite */
int level_collides_with(Level* level, Sprite* sprite, int* indices, int max_count, bool ignore_mode);

/* Helper to create sprite from pixel data */
void create_sprite_from_data(Sprite* sprite, const int8_t* data, int w, int h, const char* name);

/*============================================================================
 * CAMERA FUNCTIONS
 *============================================================================*/

/* Initialize camera */
void camera_init(Camera* camera);

/* Set camera position */
void camera_set_position(Camera* camera, int x, int y);

/* Move camera */
void camera_move(Camera* camera, int dx, int dy);

/* Resize camera */
bool camera_resize(Camera* camera, int width, int height);

/* Render sprites through camera to 64x64 output */
void camera_render(Camera* camera, Level* level, int8_t output[ARC_MAX_DIMENSION][ARC_MAX_DIMENSION]);

/* Convert display coordinates to grid coordinates */
bool camera_display_to_grid(Camera* camera, int display_x, int display_y, int* grid_x, int* grid_y);

/* Calculate scale and offset for letterboxing */
void camera_calc_scale_offset(Camera* camera, int* scale, int* x_offset, int* y_offset);

/*============================================================================
 * GAME FUNCTIONS
 *============================================================================*/

/* Initialize a game */
void game_init(ARCGame* game, const char* game_id, int win_score);

/* Add a level to the game */
int game_add_level(ARCGame* game, const Level* level);

/* Set current level by index */
bool game_set_level(ARCGame* game, int index);

/* Perform an action and get the result */
void game_perform_action(ARCGame* game, ActionInput* action, FrameData* result);

/* Complete the current action */
void game_complete_action(ARCGame* game);

/* Signal win */
void game_win(ARCGame* game);

/* Signal lose */
void game_lose(ARCGame* game);

/* Go to next level */
void game_next_level(ARCGame* game);

/* Full reset */
void game_full_reset(ARCGame* game);

/* Level reset */
void game_level_reset(ARCGame* game);

/* Try to move a sprite, returns collision count */
int game_try_move_sprite(ARCGame* game, Sprite* sprite, int dx, int dy, int* collision_indices, int max_collisions);

/* Default step function (completes action) */
void game_default_step(ARCGame* game);

/*============================================================================
 * UTILITY FUNCTIONS
 *============================================================================*/

/* Rotate a 2D array 90 degrees clockwise (k times) */
void rotate_array_90(const int8_t* src, int8_t* dst, int width, int height, int k);

/* Flip array vertically */
void flip_array_ud(const int8_t* src, int8_t* dst, int width, int height);

/* Flip array horizontally */
void flip_array_lr(const int8_t* src, int8_t* dst, int width, int height);

/* Upscale array by factor */
void upscale_array(const int8_t* src, int8_t* dst, int width, int height, int factor);

/* Downscale array by factor using mode */
void downscale_array_mode(const int8_t* src, int8_t* dst, int width, int height, int factor);

/*============================================================================
 * PUFFERLIB OCEAN INTERFACE
 *============================================================================*/

/* Environment structure for PufferLib */
typedef struct ArcEnv {
    ARCGame game;
    
    // Observation buffer (64x64)
    int8_t observation[ARC_MAX_DIMENSION * ARC_MAX_DIMENSION];
    
    // Reward
    float reward;
    
    // Done flags
    bool terminal;
    bool truncated;
    
    // Step count
    int step_count;
    int max_steps;
    
    // Render control for optimization
    bool render_enabled;  // If false, skip rendering (for ultra-fast state-only training)
    bool obs_dirty;       // If true, observation needs re-rendering
} ArcEnv;

/* Create environment */
ArcEnv* arc_env_create(void);

/* Free environment */
void arc_env_free(ArcEnv* env);

/* Reset environment */
void arc_env_reset(ArcEnv* env, int seed);

/* Step environment */
void arc_env_step(ArcEnv* env, int action, int action_x, int action_y);

/* Get observation pointer */
int8_t* arc_env_get_obs(ArcEnv* env);

/* Get reward */
float arc_env_get_reward(ArcEnv* env);

/* Check if done */
bool arc_env_is_done(ArcEnv* env);

#endif /* ARCENGINE_H */
