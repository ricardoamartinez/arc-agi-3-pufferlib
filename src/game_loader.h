/*
 * game_loader.h - Game loading interface for ARC-AGI games
 */

#ifndef GAME_LOADER_H
#define GAME_LOADER_H

#include "arcengine.h"

/* List of available games */
typedef enum {
    GAME_LS20,
    GAME_FT09,
    GAME_VC33,
    GAME_COUNT
} GameType;

/* Game names (for lookup) */
extern const char* GAME_NAMES[];

/* Maximum extra state size needed by any game */
#define MAX_GAME_STATE_SIZE 4096

/* Extended environment structure with game-specific state */
typedef struct {
    ArcEnv base;
    char game_state[MAX_GAME_STATE_SIZE];
} ArcEnvExt;

/* Load a game by name into the environment */
bool arc_load_game(ArcEnv* env, const char* game_id);

/* Load a game by type into the environment */
bool arc_load_game_by_type(ArcEnv* env, GameType game_type);

/* Get game type from name */
GameType arc_get_game_type(const char* game_id);

/* Create an extended environment with game support */
ArcEnvExt* arc_env_ext_create(void);

/* Free extended environment */
void arc_env_ext_free(ArcEnvExt* env);

#endif /* GAME_LOADER_H */
