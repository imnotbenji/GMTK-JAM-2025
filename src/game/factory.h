#ifndef GAME_FACTORY_H
#define GAME_FACTORY_H

#include "tini_db.h"
#include "tini_id.h"

#include "game/components.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct game_factory_player_desc_t
    {
        game_model_t        model;
        game_player_t       player;
        game_position_t     position;
        tini_3d_transform_t transform;
    } game_factory_player_desc_t;

    typedef struct game_factory_actor_desc_t
    {
        game_actor_t        actor;
        game_model_t        model;
        game_position_t     position;
        tini_3d_transform_t transform;
    } game_factory_actor_desc_t;

    typedef struct game_factory_tile_desc_t
    {
        game_tile_t        *tile;
        game_model_t        model;
        game_position_t     position;
        tini_3d_transform_t transform;
    } game_factory_tile_desc_t;

    typedef struct game_factory_key_desc_t
    {
        game_key_t          key;
        game_model_t        model;
        tini_3d_transform_t transform;
    } game_factory_key_desc_t;

    typedef struct game_factory_coin_desc_t
    {
        game_coin_t         coin;
        game_model_t        model;
        tini_3d_transform_t transform;
    } game_factory_coin_desc_t;

    tini_id_t game_factory_spawn_player(tini_db_t *db, const void *data);
    tini_id_t game_factory_spawn_actor(tini_db_t *db, const void *data);
    tini_id_t game_factory_spawn_flag(tini_db_t *db, const void *data);
    tini_id_t game_factory_spawn_tile(tini_db_t *db, const void *data);
    tini_id_t game_factory_spawn_key(tini_db_t *db, const void *data);
    tini_id_t game_factory_spawn_coin(tini_db_t *db, const void *data);

#ifdef __cplusplus
}
#endif

#endif  // GAME_FACTORY_H
