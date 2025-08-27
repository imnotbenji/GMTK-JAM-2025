#ifndef GAME_ROUTINES_H
#define GAME_ROUTINES_H

#include "tini_rt.h"

#ifdef __cplusplus
extern "C"
{
#endif

    void game_routines_traverse_path(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_attack(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_slay_dragon(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_slay_cardboard(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_victory(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_death(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_level_up(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_pickup_key(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_pickup_gold(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_pickup_heart(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_pickup_chest(tini_rt_t* rt, double dt, void* data);
    void game_routines_player_stepon_spike(tini_rt_t* rt, double dt, void* data);

#ifdef __cplusplus
}
#endif

#endif  // GAME_ROUTINES_H
