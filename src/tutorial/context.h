#ifndef TUTORIAL_CONTEXT_H
#define TUTORIAL_CONTEXT_H

#include "game/components.h"

typedef struct tutorial_ctx_t
{
    struct
    {
        game_dialogue_t welcome_1;
        game_dialogue_t welcome_2;
        game_dialogue_t welcome_3;
        game_dialogue_t combat_1;
        game_dialogue_t combat_2;
        game_dialogue_t combat_3;
        game_dialogue_t combat_4;
        game_dialogue_t combat_5;
        game_dialogue_t keys_1;
        game_dialogue_t keys_2;
        game_dialogue_t keys_3;
        game_dialogue_t levelup_1;
        game_dialogue_t levelup_2;
        game_dialogue_t levelup_3;
        game_dialogue_t dragon_1;
        game_dialogue_t dragon_2;
        game_dialogue_t dragon_3;
    } dialogues;

    bool completed;
} tutorial_ctx_t;

#endif  // TUTORIAL_CONTEXT_H
