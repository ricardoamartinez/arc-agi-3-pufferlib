/*
 * game_loader.c - Game loading implementation
 */

#include "game_loader.h"
#include "games/ls20.h"
#include "games/ft09.h"
#include "games/vc33.h"
#include <string.h>
#include <stdlib.h>

/* Game names array */
const char* GAME_NAMES[] = {
    "ls20",
    "ft09",
    "vc33"
};

GameType arc_get_game_type(const char* game_id) {
    if (!game_id) return GAME_COUNT;
    
    for (int i = 0; i < GAME_COUNT; i++) {
        if (strcmp(game_id, GAME_NAMES[i]) == 0) {
            return (GameType)i;
        }
    }
    
    return GAME_COUNT;  /* Invalid */
}

bool arc_load_game_by_type(ArcEnv* env, GameType game_type) {
    if (!env) return false;
    
    switch (game_type) {
        case GAME_LS20:
            ls20_init_game(&env->game);
            break;
            
        case GAME_FT09:
            ft09_init_game(&env->game);
            break;
            
        case GAME_VC33:
            vc33_init_game(&env->game);
            break;
            
        default:
            return false;
    }
    
    /* Set initial level */
    if (env->game.level_count > 0) {
        game_set_level(&env->game, 0);
    }
    
    return true;
}

bool arc_load_game(ArcEnv* env, const char* game_id) {
    GameType type = arc_get_game_type(game_id);
    if (type >= GAME_COUNT) {
        return false;
    }
    return arc_load_game_by_type(env, type);
}

ArcEnvExt* arc_env_ext_create(void) {
    ArcEnvExt* env = (ArcEnvExt*)calloc(1, sizeof(ArcEnvExt));
    if (!env) return NULL;
    
    /* Initialize base environment */
    game_init(&env->base.game, "arc", 1);
    env->base.reward = 0.0f;
    env->base.terminal = false;
    env->base.truncated = false;
    env->base.step_count = 0;
    env->base.max_steps = 1000;
    
    return env;
}

void arc_env_ext_free(ArcEnvExt* env) {
    if (env) {
        free(env);
    }
}
