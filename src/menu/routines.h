#ifndef MENU_ROUTINES_H
#define MENU_ROUTINES_H

#include "tini_rt.h"

#ifdef __cplusplus
extern "C"
{
#endif

    void menu_routines_title_intro_transition(tini_rt_t* rt, double dt, void* data);
    void menu_routines_title_outro_transition_game(tini_rt_t* rt, double dt, void* data);
    void menu_routines_title_outro_transition_tutorial(tini_rt_t* rt, double dt, void* data);

#ifdef __cplusplus
}
#endif

#endif  // MENU_ROUTINES_H
