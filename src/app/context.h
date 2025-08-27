#ifndef CONTEXT_H
#define CONTEXT_H

#include "cglm/types.h"

#include "tini_kb.h"
#include "tini_ui.h"
#include "tini_app.h"
#include "tini_mem.h"
#include "tini_gfx.h"
#include "tini_font.h"
#include "tini_asset.h"
#include "tini_atlas.h"
#include "tini_audio.h"
#include "tini_audio.h"
#include "tini_batch.h"
#include "tini_scene.h"

#include "menu/context.h"

#include "game/context.h"
#include "game/components.h"

#include "tutorial/context.h"

typedef struct app_ctx_t
{
    tini_app_platform_t* platform;
    tini_gfx_ctx_t*      graphics;
    tini_audio_ctx_t*    audio;

    struct
    {
        int width;
        int height;
        int resolution;

        float dpi;
        float aspect;

        bool is_vsync;
        bool is_fullscreen;
    } window;

    struct
    {
        int sfx;
        int music;
        int ambient;
        int master;
    } volume;

    struct
    {
        struct
        {
            tini_kb_button_bind_t escape;
            tini_kb_button_bind_t cancel;
            tini_kb_button_bind_t interact;
            tini_kb_button_bind_t up;
            tini_kb_button_bind_t down;
            tini_kb_button_bind_t left;
            tini_kb_button_bind_t right;

            tini_kb_axis_bind_t horz;
            tini_kb_axis_bind_t vert;

            tini_kb_stick_bind_t stick;
        } keybinds;

        struct
        {
            vec2 world;
            vec2 screen;
        } mouse;
    } input;

    struct
    {
        tini_scene_id_t preload;
        tini_scene_id_t offload;
        tini_scene_id_t menu;
        tini_scene_id_t game;
        tini_scene_id_t tutorial;
        tini_scene_id_t credits;
    } scenes;

    struct
    {
        tini_asset_importer_t* fonts;
        tini_asset_importer_t* shaders;
        tini_asset_importer_t* textures;
        tini_asset_importer_t* models;
        tini_asset_importer_t* sounds;
    } assets;

    struct
    {
        const char* fonts;
        const char* shaders;
        const char* textures;
        const char* models;
        const char* sounds;
    } paths;
} app_ctx_t;

typedef struct gfx_ctx_t
{
    struct
    {
        tini_batch_pipeline_t* text;
        tini_batch_pipeline_t* sprite;
    } batch_pipelines;

    struct
    {
        tini_gfx_vertex_pipeline_t* text;
        tini_gfx_vertex_pipeline_t* sprite;

        struct
        {
        } forward;
    } vertex_pipelines;

    struct
    {
        tini_asset(tini_gfx_shader_pipeline_t*) text;
        tini_asset(tini_gfx_shader_pipeline_t*) sprite;
        tini_asset(tini_gfx_shader_pipeline_t*) transition;
        tini_asset(tini_gfx_shader_pipeline_t*) backbuffer;

        struct
        {
            tini_asset(tini_gfx_shader_pipeline_t*) water;
            tini_asset(tini_gfx_shader_pipeline_t*) cloud;
            tini_asset(tini_gfx_shader_pipeline_t*) damage;
            tini_asset(tini_gfx_shader_pipeline_t*) inventory;
        } forward;

        struct
        {
            tini_asset(tini_gfx_shader_pipeline_t*) shadows;
            tini_asset(tini_gfx_shader_pipeline_t*) geometry;
            tini_asset(tini_gfx_shader_pipeline_t*) lighting;
        } deferred;
    } shader_pipelines;

    struct
    {
        tini_gfx_render_target_t* game;
        tini_gfx_render_target_t* world;
        tini_gfx_render_target_t* screen;

        struct
        {
            tini_gfx_render_target_t* water;
            tini_gfx_render_target_t* cloud;
            tini_gfx_render_target_t* damage;
            tini_gfx_render_target_t* inventory;
        } forward;

        struct
        {
            tini_gfx_render_target_t* shadows;
            tini_gfx_render_target_t* geometry;
            tini_gfx_render_target_t* lighting;
        } deferred;
    } targets;

    struct
    {
        tini_ui_ctx_t* game;
        tini_ui_ctx_t* debug;
    } ui;

    struct
    {
        mat4 view;
        mat4 inv_view;
        mat4 projection;
        mat4 inv_projection;
        mat4 vp;
        mat4 screen;
    } matrices;

    struct
    {
        tini_mem_arena_t* render;
        tini_mem_arena_t* widgets;
    } arenas;

    struct
    {
        tini_asset(tini_font_atlas_t*) renogare;
    } fonts;

    struct
    {
        tini_atlas_t* sprite;
    } textures;

    struct
    {
        tini_asset(game_model_instances_t*) knight_idle;
        tini_asset(game_model_instances_t*) knight_attk;
        tini_asset(game_model_instances_t*) knight_dead;
        tini_asset(game_model_instances_t*) dragon;
        tini_asset(game_model_instances_t*) cardboard;
        tini_asset(game_model_instances_t*) key;
        tini_asset(game_model_instances_t*) coin;
        tini_asset(game_model_instances_t*) heart;
        tini_asset(game_model_instances_t*) chest;
        tini_asset(game_model_instances_t*) rat;
        tini_asset(game_model_instances_t*) slime;
        tini_asset(game_model_instances_t*) eyeball;
        tini_asset(game_model_instances_t*) spike;
        tini_asset(game_model_instances_t*) cloud;
        tini_asset(game_model_instances_t*) flag;
        tini_asset(game_model_instances_t*) sphere;
        tini_asset(game_model_instances_t*) arrow;
        tini_asset(game_model_instances_t*) compass;
        tini_asset(game_model_instances_t*) plane;
        tini_asset(game_model_instances_t*) icosphere;
        tini_asset(game_model_instances_t*) grass_tile;
        tini_asset(game_model_instances_t*) mountain_tile;
    } models;

    struct
    {
        tini_gfx_pass_t  backbuffer;
        tini_gfx_pass_t* active;

        struct
        {
            bool skip_water;
            bool skip_cloud;
            bool skip_damage;
            bool skip_inventory;

            tini_gfx_pass_t water;
            tini_gfx_pass_t cloud;
            tini_gfx_pass_t damage;
            tini_gfx_pass_t inventory;
        } forward;

        struct
        {
            bool skip_shadows;
            bool skip_geometry;
            bool skip_lighting;

            tini_gfx_pass_t shadows;
            tini_gfx_pass_t geometry;
            tini_gfx_pass_t lighting;
        } deferred;
    } passes;

    struct
    {
        vec3 position;
        vec3 direction;

        tini_rgbf_t color;
        tini_rgbf_t ambient;
    } light;

    struct
    {
        mat4 views;
        mat4 projections;
        mat4 vps;
    } shadows;

#ifdef DEBUG
    size_t indices_count;
    size_t vertices_count;
    size_t indices_size;
    size_t vertices_size;
    size_t draw_calls_count;
#endif
} gfx_ctx_t;

typedef struct audio_ctx_t
{
    tini_audio_mixer_t* mixer;

    struct
    {
        tini_audio_synth_desc_t start;
        tini_audio_synth_desc_t move;
        tini_audio_synth_desc_t hit;
        tini_audio_synth_desc_t death;
        tini_audio_synth_desc_t heal;
        tini_audio_synth_desc_t heart;
        tini_audio_synth_desc_t coin;
        tini_audio_synth_desc_t select;
        tini_audio_synth_desc_t dialogue;
    } synths;

    struct
    {
        tini_asset(tini_audio_sample_t*) intro;
        tini_asset(tini_audio_sample_t*) outro;
        tini_asset(tini_audio_sample_t*) victory;
        tini_asset(tini_audio_sample_t*) gameover;
        tini_asset(tini_audio_sample_t*) tutorial;
        tini_asset(tini_audio_sample_t*) overworld;
        tini_asset(tini_audio_sample_t*) daytime;
        tini_asset(tini_audio_sample_t*) nighttime;
    } samples;

    struct
    {
        tini_audio_channel_id_t sfx;
        tini_audio_channel_id_t music;
        tini_audio_channel_id_t ambience;
    } channels;

    struct
    {
        float sfx;
        float music;
        float ambience;
    } volume;
} audio_ctx_t;

#ifdef DEBUG
typedef struct dbg_ctx_t
{
    bool viewport_is_hovered;
    bool viewport_fullscreen;

    tini_gfx_texture_t* viewport_active_buffer;
} dbg_ctx_t;
#endif

typedef struct ctx_t
{
    app_ctx_t*   app;
    gfx_ctx_t*   gfx;
    audio_ctx_t* audio;

    menu_ctx_t*     menu;
    game_ctx_t*     game;
    tutorial_ctx_t* tutorial;
} ctx_t;

#endif  // CONTEXT_H
