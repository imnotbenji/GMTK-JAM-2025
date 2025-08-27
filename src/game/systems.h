#ifndef GAME_SYSTEMS_H
#define GAME_SYSTEMS_H

#include "tini_db.h"
#include "tini_id.h"

#ifdef __cplusplus
extern "C"
{
#endif

    void game_systems_build_object_bvh(tini_db_t *db, tini_iter_t query, void *data);
    void game_systems_transition_actor(tini_db_t *db, tini_iter_t query, void *data);
    void game_systems_actor_move_tiles(tini_db_t *db, tini_iter_t query, void *data);
    void game_systems_animation_hearts(tini_db_t *db, tini_iter_t query, void *data);

#ifdef __cplusplus
}
#endif

#endif  // GAME_SYSTEMS_H
