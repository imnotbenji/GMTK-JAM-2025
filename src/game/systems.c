#include "cglm/util.h"

#include "tini_3d.h"
#include "tini_app.h"

#include "game/context.h"
#include "game/systems.h"
#include "game/constants.h"
#include "game/components.h"

#include "debug/profile.h"

void game_systems_build_object_bvh(tini_db_t *db, tini_iter_t query, void *data)
{
    PROFILE_IN(__FUNCTION__);

    game_ctx_t *game = (game_ctx_t *)data;

    int i = 0;

    size_t transforms_count = query.count;

    tini_id_t         *ids    = (tini_id_t *)tini_mem_arena_alloc(game->arena, transforms_count * sizeof(tini_id_t));
    tini_bvh_data_t   *datas  = (tini_bvh_data_t *)tini_mem_arena_alloc(game->arena, transforms_count * sizeof(tini_bvh_data_t));
    tini_bvh_bounds_t *bounds = (tini_bvh_bounds_t *)tini_mem_arena_alloc(game->arena, transforms_count * sizeof(tini_bvh_bounds_t));

    for (query.index = query.begin; query.index < query.end; tini_iter_next(&query), ++i)
    {
        tini_id_t id = tini_iter_get_id(query);

        if (!tini_db_id_alive(db, id))
        {
            continue;
        }

        const tini_3d_transform_t *transform = tini_db_get(db, id, tini_3d_transform_t);

        ids[i]    = id;
        datas[i]  = (void *)&ids[i];
        bounds[i] = (tini_bvh_bounds_t){
            .min =
                {
                    transform->position[0] - transform->scale[0] * 0.5,
                    -transform->scale[1] * 0.5,
                    transform->position[2] - transform->scale[2] * 0.5,
                },
            .max = {
                transform->position[0] + transform->scale[0] * 0.5,
                transform->scale[1] * 0.5,
                transform->position[2] + transform->scale[2] * 0.5,
            },
        };
    }

    tini_bvh_tree_reset(game->bvh);
    tini_bvh_tree_build(game->bvh, transforms_count, bounds, datas);
    tini_mem_arena_clear(game->arena);

    PROFILE_EX;
}

void game_systems_transition_actor(tini_db_t *db, tini_iter_t query, void *data)
{
    PROFILE_IN(__FUNCTION__);

    game_tile_t *grid_data = (game_tile_t *)data;

    for (query.index = query.begin; query.index < query.end; tini_iter_next(&query))
    {
        tini_id_t id = tini_iter_get_id(query);

        if (!tini_db_id_alive(db, id))
        {
            continue;
        }

        const game_position_t *position = tini_db_get(db, id, game_position_t);

        if (!grid_data[position->index].shown)
        {
            continue;
        }

        tini_3d_transform_t transform = {0};

        tini_db_val(db, id, tini_3d_transform_t, &transform);

        if (grid_data[position->index].transition > 0)
        {
            const float base_y = (grid_data[position->index].height - 0.66) * 8;

            transform.position[1] = glm_lerp(base_y, -16, grid_data[position->index].transition / TILE_TRANSITION_TIME);
        }

        tini_db_add(db, id, tini_3d_transform_t, transform);
    }

    PROFILE_EX;
}

void game_systems_actor_move_tiles(tini_db_t *db, tini_iter_t query, void *data)
{
    PROFILE_IN(__FUNCTION__);

    game_ctx_t *game = (game_ctx_t *)data;

    for (query.index = query.begin; query.index < query.end; tini_iter_next(&query))
    {
        tini_id_t id = tini_iter_get_id(query);

        if (!tini_db_id_alive(db, id))
        {
            continue;
        }

        game_position_t position = {0};

        tini_db_val(db, id, game_position_t, &position);

        const unsigned int limit = RAND_MAX - (RAND_MAX % 3u);

        int q     = -1;
        int r     = -1;
        int index = -1;

        hex_grid_t grid = game->map.grid;

        bool is_valid_tile = false;

        while (is_valid_tile)
        {
            while (!hex_grid_is_valid_at(grid, q, r))
            {
                unsigned int random;

                do {
                    random = (unsigned)rand();
                } while (random >= limit);

                int x = (int)(random % 3u) - 1;

                do {
                    random = (unsigned)rand();
                } while (random >= limit);

                int y = (int)(random % 3u) - 1;

                q = position.q + x;
                r = position.r + y;
            }

            index = hex_grid_get_index_at(grid, q, r);

            bool is_water    = game->map.grid_data[index].type == GAME_TILE_TYPE_WATER;
            bool is_mountain = game->map.grid_data[index].type == GAME_TILE_TYPE_MOUNTAIN;
            bool is_hidden   = !game->map.grid_data[index].shown;

            is_valid_tile = !is_water && !is_mountain && !is_hidden;
        }

        position.q     = q;
        position.r     = r;
        position.index = index;

        tini_db_add(db, id, game_position_t, position);
    }

    PROFILE_EX;
}

void game_systems_animation_hearts(tini_db_t *db, tini_iter_t query, void *data)
{
    PROFILE_IN(__FUNCTION__);

    float time = tini_app_get_total_time();

    for (query.index = query.begin; query.index < query.end; tini_iter_next(&query))
    {
        tini_id_t id = tini_iter_get_id(query);

        if (!tini_db_id_alive(db, id))
        {
            continue;
        }

        const game_actor_t *actor = tini_db_get(db, id, game_actor_t);

        game_model_t model = {0};

        tini_db_val(db, id, game_model_t, &model);

        if (actor->type == GAME_ACTOR_TYPE_HEART)
        {
            model.transform.position[1] = sinf(time * 2) + 0.8;
            model.transform.rotation[1] = time * 180;
        }

        tini_db_add(db, id, game_model_t, model);
    }

    PROFILE_EX;
}
