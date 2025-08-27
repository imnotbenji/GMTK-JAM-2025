#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "tini_db.h"
#include "tini_id.h"
#include "tini_rt.h"
#include "tini_bvh.h"
#include "tini_mem.h"

#include "game/grid.h"
#include "game/components.h"

typedef enum
{
    GAME_PAUSE_STATE_CLOSED,
    GAME_PAUSE_STATE_OPENED,
    GAME_PAUSE_STATE_OPTION,
    GAME_PAUSE_STATE_QUIT,
} game_pause_state_t;

typedef struct game_ctx_t
{
    game_camera_t camera;

    tini_db_t        *db;
    tini_bvh_tree_t  *bvh;
    tini_mem_arena_t *arena;
    tini_rt_queue_t  *routines;

    double accumulator;

    float transition;

    bool  game_over;
    float game_over_alpha;

    tini_id_t player_id;
    tini_id_t dragon_id;

    game_dialogue_t *dialogue;

    struct
    {
        int path_step;
        int active[2];
        int hovered[2];

        bool is_hovered;
        bool is_traveling;

        hex_grid_t       grid;
        game_tile_t     *grid_data;
        hex_grid_view_t *grid_view;
        hex_grid_path_t *grid_path;
    } map;

    game_pause_state_t paused;
} game_ctx_t;

#endif  // GAME_STATE_H
