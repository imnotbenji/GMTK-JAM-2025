#include "tini_3d.h"

#include "game/factory.h"
#include "game/components.h"

tini_id_t game_factory_spawn_player(tini_db_t *db, const void *data)
{
    const game_factory_player_desc_t *desc = (const game_factory_player_desc_t *)data;

    tini_id_t id = tini_db_new_id(db);

    tini_db_add(db, id, game_model_t, desc->model);
    tini_db_add(db, id, game_player_t, desc->player);
    tini_db_add(db, id, game_position_t, desc->position);
    tini_db_add(db, id, tini_3d_transform_t, desc->transform);

    return id;
}

tini_id_t game_factory_spawn_actor(tini_db_t *db, const void *data)
{
    const game_factory_actor_desc_t *desc = (const game_factory_actor_desc_t *)data;

    tini_id_t id = tini_db_new_id(db);

    tini_db_add(db, id, game_model_t, desc->model);
    tini_db_add(db, id, game_actor_t, desc->actor);
    tini_db_add(db, id, game_position_t, desc->position);
    tini_db_add(db, id, tini_3d_transform_t, desc->transform);

    return id;
}

tini_id_t game_factory_spawn_tile(tini_db_t *db, const void *data)
{
    const game_factory_tile_desc_t *desc = (const game_factory_tile_desc_t *)data;

    tini_id_t id = tini_db_new_id(db);

    tini_db_add(db, id, game_model_t, desc->model);
    tini_db_add(db, id, game_position_t, desc->position);
    tini_db_add(db, id, game_tile_ref_t, (game_tile_ref_t){.ref = desc->tile});
    tini_db_add(db, id, tini_3d_transform_t, desc->transform);

    return id;
}

tini_id_t game_factory_spawn_key(tini_db_t *db, const void *data)
{
    const game_factory_key_desc_t *desc = (game_factory_key_desc_t *)data;

    tini_id_t id = tini_db_new_id(db);

    tini_db_add(db, id, game_key_t, desc->key);
    tini_db_add(db, id, game_model_t, desc->model);
    tini_db_add(db, id, tini_3d_transform_t, desc->transform);

    return id;
}

tini_id_t game_factory_spawn_coin(tini_db_t *db, const void *data)
{
    const game_factory_coin_desc_t *desc = (const game_factory_coin_desc_t *)data;

    tini_id_t id = tini_db_new_id(db);

    tini_db_add(db, id, game_coin_t, desc->coin);
    tini_db_add(db, id, game_model_t, desc->model);
    tini_db_add(db, id, tini_3d_transform_t, desc->transform);

    return id;
}
