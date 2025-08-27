#ifndef GAME_COMPONENTS_H
#define GAME_COMPONENTS_H

#include "tini_3d.h"
#include "tini_id.h"

#include "app/constants.h"

typedef enum
{
    GAME_ACTOR_TYPE_NONE,
    GAME_ACTOR_TYPE_RAT,
    GAME_ACTOR_TYPE_SLIME,
    GAME_ACTOR_TYPE_EYEBALL,
    GAME_ACTOR_TYPE_SPIKE,
    GAME_ACTOR_TYPE_CHEST,
    GAME_ACTOR_TYPE_HEART,
    GAME_ACTOR_TYPE_DRAGON,
    GAME_ACTOR_TYPE_CARDBOARD,
    GAME_ACTOR_TYPE_COUNT,
} game_actor_type_t;

typedef enum
{
    GAME_TILE_TYPE_NONE,
    GAME_TILE_TYPE_GRASS,
    GAME_TILE_TYPE_WATER,
    GAME_TILE_TYPE_MOUNTAIN,
} game_tile_type_t;

typedef struct game_camera_t
{
    float yaw;
    float pitch;

    float zfar;
    float znear;

    float fov;
    float aspect;
    float distance;

    vec3 position;
} game_camera_t;

typedef struct game_player_t
{
    int steps;
    int gold;
    int keys;
    int health;
} game_player_t;

typedef struct game_actor_t
{
    game_actor_type_t type;

    int  health;
    bool has_key;
} game_actor_t;

typedef struct game_position_t
{
    int q, r;
    int index;
} game_position_t;

typedef struct game_tile_t
{
    int q, r;
    int index;

    game_tile_type_t type;

    tini_id_t id;
    tini_id_t child;

    bool  shown;
    float transition;

    float height;
} game_tile_t;

typedef struct game_tile_ref_t
{
    game_tile_t *ref;
} game_tile_ref_t;

typedef struct game_light_t
{
    bool has_noise;
    bool has_flicker;
    bool has_falloff;
    bool has_falloff_pwr;
    bool has_posterize;
    bool has_posterize_smooth;

    float inset;
    float alpha;
    float steps;
    float hardness;
    float sharpness;
    float noise_scale;
    float noise_strength;

    tini_rgbf_t color;
} game_light_t;

typedef struct game_key_t
{
    int value;
} game_key_t;

typedef struct game_coin_t
{
    int value;
} game_coin_t;

typedef struct game_model_instances_t
{
    tini_3d_model_t *model;

    vec3                tints[MODEL_INSTANCE_COUNT];
    uint32_t            materials[MODEL_INSTANCE_COUNT];
    tini_3d_transform_t transforms[MODEL_INSTANCE_COUNT];

    size_t count;
} game_model_instances_t;

typedef struct game_model_t
{
    game_model_instances_t *model;
    vec3                    tint;
    uint32_t                material;
    tini_3d_transform_t     transform;

    bool has_shadow;
} game_model_t;

typedef struct game_dialogue_t
{
    char *text;

    float progress;

    bool skipped;
    bool completed;

    struct game_dialogue_t *next;
} game_dialogue_t;

#endif  // GAME_COMPONENTS_H
