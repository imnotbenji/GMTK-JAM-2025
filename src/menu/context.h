#ifndef MENU_STATE_H
#define MENU_STATE_H

#include "tini_rt.h"
#include "tini_mem.h"

#include "game/components.h"

typedef enum menu_page_t
{
    MENU_PAGE_TITLE,
    MENU_PAGE_START,
    MENU_PAGE_OPTNS,
} menu_page_t;

typedef struct menu_ctx_t
{
    menu_page_t page;

    game_camera_t camera;

    tini_rt_queue_t*  routines;
    tini_mem_arena_t* arena;

    float title_alpha;
    float transition;
} menu_ctx_t;

#endif  // MENU_STATE_H
