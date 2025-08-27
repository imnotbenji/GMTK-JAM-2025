#include "cglm/vec3.h"
#include "cglm/util.h"

#include "context.h"
#include "tini_rt.h"
#include "tini_app.h"
#include "tini_ease.h"
#include "tini_audio.h"
#include "tini_color.h"

#include "game/routines.h"
#include "game/factory.h"
#include "game/context.h"
#include "game/constants.h"
#include "game/grid.h"

#include "tutorial/context.h"

#include "app/context.h"

#include "debug/profile.h"

#define SQRT3 (1.73205080756887729352)

static void hex_grid_axial_to_world_vert(int q, int r, float radius, float* out_x, float* out_y)
{
    *out_x = radius * (SQRT3 * (q + 0.5 * r));
    *out_y = radius * (1.5 * r);
}

static void hex_grid_axial_to_world_horz(int q, int r, float radius, float* out_x, float* out_y)
{
    *out_x = radius * (1.5 * q);
    *out_y = radius * (SQRT3 * (r + 0.5 * q));
}

void game_routines_traverse_path(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    tini_rt_begin(rt, dt);
    {
        tini_rt_for(TILE_TRANSITION_TIME / (float)60, dt);
        {
            {
                PROFILE_IN("player_move");

                float t = rt->repeat / (TILE_TRANSITION_TIME / (float)60);

                float x = 0;
                float y = 0;
                float z = 0;

                int q = game->map.active[0];
                int r = game->map.active[1];

                int curr_index = hex_grid_get_index_at(game->map.grid, q, r);
                int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

                float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8 - 0.5;
                float next_y = (game->map.grid_data[next_index].height - 0.66) * 8 - 0.5;

                float curr_pos[2];
                float next_pos[2];

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ:
                        hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;

                    case HEX_GRID_ORIENTATION_VERT:
                        hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;
                }

                tini_3d_transform_t transform;

                tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

                x = glm_lerp(curr_pos[0], next_pos[0], t);
                y = glm_lerp(curr_y, next_y, t);
                z = glm_lerp(curr_pos[1], next_pos[1], t);

                float dx = next_pos[0] - curr_pos[0];
                float dz = next_pos[1] - curr_pos[1];

                float angle = atan2f(dx, dz);

                float dr = glm_deg(angle) - transform.rotation[1];

                dr = fmodf(dr + 180, 360);

                if (dr < 0)
                {
                    dr += 360;
                }

                dr -= 180;

                float total = tini_app_get_total_time();

                transform.position[0] = x;
                transform.position[1] = glm_lerp(transform.position[1], y + 0.5 + 0.5 * cosf(total * 16) * 0.5, 0.3);
                transform.position[2] = z;

                transform.rotation[0] = glm_lerp(transform.rotation[0], -12 + sinf(total * 24) * 8, 0.1);
                transform.rotation[1] = fmodf(transform.rotation[1] + glm_lerp(0, dr, 0.1), 360);
                transform.rotation[2] = glm_lerp(transform.rotation[2], sinf(total * 8) * 15, 0.1);

                tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);

                PROFILE_EX;
            }
        }

        tini_rt_step();
        {
            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            transform.rotation[0] = 0;
            transform.rotation[2] = 0;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            game->map.active[0] = game->map.grid_path->path[game->map.path_step][0];
            game->map.active[1] = game->map.grid_path->path[game->map.path_step][1];

            ++game->map.path_step;

            // if (game->hour == 6)
            // {
            //     tini_audio_channel_sample_stop(audio->channels.ambience);
            //     tini_audio_mixer_find_open_channel(&audio->channels.ambience, TINI_AUDIO_MIXER_FLAGS_NONE);
            //     tini_audio_channel_sample_play(audio->channels.ambience, audio->samples.daytime.data);
            //     tini_audio_channel_sample_loop(audio->channels.ambience, true);
            //     tini_audio_channel_set_volume(audio->channels.ambience, ctx->audio->volume.ambience);
            // }
            // else if (game->hour == HOURS_PER_DAY - 12)
            // {
            //     tini_audio_channel_sample_stop(audio->channels.ambience);
            //     tini_audio_mixer_find_open_channel(&audio->channels.ambience, TINI_AUDIO_MIXER_FLAGS_NONE);
            //     tini_audio_channel_sample_play(audio->channels.ambience, audio->samples.nighttime.data);
            //     tini_audio_channel_sample_loop(audio->channels.ambience, true);
            //     tini_audio_channel_set_volume(audio->channels.ambience, ctx->audio->volume.ambience);
            // }

            if (game->map.path_step >= game->map.grid_path->path_len)
            {
                game->map.path_step           = 0;
                game->map.grid_path->path_len = 0;

                game->map.is_traveling = false;
            }

            hex_grid_get_visible_range_at(game->map.grid_view, game->map.active[0], game->map.active[1]);

            for (int i = 0; i < game->map.grid_view->view_len; ++i)
            {
                int q = game->map.grid_view->view[i][0];
                int r = game->map.grid_view->view[i][1];

                if (hex_grid_is_valid_at(game->map.grid, q, r))
                {
                    int index = hex_grid_get_index_at(game->map.grid, q, r);

                    if (!game->map.grid_data[index].shown)
                    {
                        game->map.grid_data[index].shown      = true;
                        game->map.grid_data[index].transition = TILE_TRANSITION_TIME;

                        if (game->map.grid_data[index].type != GAME_TILE_TYPE_WATER)
                        {
                            tini_3d_transform_t transform = {0};

                            tini_db_val(game->db, game->map.grid_data[index].id, tini_3d_transform_t, &transform);

                            transform.position[1] = -32;

                            tini_db_add(game->db, game->map.grid_data[index].id, tini_3d_transform_t, transform);
                        }
                    }
                }
            }
        }
    }
    tini_rt_end();
}

void game_routines_player_attack(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    const game_player_t* player = tini_db_get(game->db, game->player_id, game_player_t);

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.model = ctx->gfx->models.knight_attk.data;

            tini_db_add(game->db, game->player_id, game_model_t, model);

            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float curr_pos[2];
            float next_pos[2];

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;
            }

            float dx = next_pos[0] - curr_pos[0];
            float dz = next_pos[1] - curr_pos[1];

            float angle = glm_deg(atan2f(dx, dz));

            transform.rotation[1] = angle;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t* sample = NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "swing", (void**)&sample));

            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                // audio_channel_play_synth(channel, ctx->audio->synths.hit);
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }

        tini_rt_for(0.4, dt);
        {
            float t  = tini_ease_linear(rt->repeat / 0.4);
            float t2 = rt->repeat <= 0.2 ? tini_ease_out_cubic(rt->repeat / 0.2) : tini_ease_in_cubic((rt->repeat - 0.2) / 0.2);

            float curr_pos[2];
            float next_pos[2];

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;
            }

            int curr_index = hex_grid_get_index_at(game->map.grid, game->map.active[0], game->map.active[1]);
            int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

            float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8;
            float next_y = (game->map.grid_data[next_index].height - 0.66) * 8;

            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            transform.position[0] = glm_lerp(curr_pos[0], next_pos[0], t);
            if (rt->repeat <= 0.2)
            {
                transform.position[1] = glm_lerp(curr_y, next_y + 4, t2);
            }
            else
            {
                transform.position[1] = glm_lerp(next_y + 4, next_y, t2);
            }
            transform.position[2] = glm_lerp(curr_pos[1], next_pos[1], t);

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "attack", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.death);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx - 0.4);
            }
        }

        tini_rt_for(0.4, dt);
        {
            {
                float t = tini_ease_out_quart(rt->repeat / 0.4);

                float curr_pos[2];
                float next_pos[2];

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ:
                        hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;

                    case HEX_GRID_ORIENTATION_VERT:
                        hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;
                }

                int curr_index = hex_grid_get_index_at(game->map.grid, game->map.active[0], game->map.active[1]);
                int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

                float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8;
                float next_y = (game->map.grid_data[next_index].height - 0.66) * 8;

                tini_3d_transform_t transform;

                tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

                transform.position[0] = glm_lerp(next_pos[0], curr_pos[0], t);
                transform.position[1] = glm_lerp(next_y, curr_y, t);
                transform.position[2] = glm_lerp(next_pos[1], curr_pos[1], t);

                tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
            }

            {
                int q = game->map.grid_path->path[game->map.path_step][0];
                int r = game->map.grid_path->path[game->map.path_step][1];

                int index = hex_grid_get_index_at(game->map.grid, q, r);

                tini_id_t id = game->map.grid_data[index].child;

                vec2 center;

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                }

                game_model_t        model;
                tini_3d_transform_t transform;

                tini_db_val(game->db, id, game_model_t, &model);
                tini_db_val(game->db, id, tini_3d_transform_t, &transform);

                float x = (float)rand() / (float)RAND_MAX * 2 - 1;
                float z = (float)rand() / (float)RAND_MAX * 2 - 1;

                float t   = rt->repeat / 0.4;
                float amp = (1 - t) * 0.2;

                transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
                transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

                tini_rgbf_t start = {.r = 1, .g = 1, .b = 1};
                tini_rgbf_t end   = {.r = 1, .g = -1, .b = -1};
                tini_rgbf_t tint  = tini_color_rgbf_lerp(start, end, t);

                if (rt->repeat < 0.2)
                {
                    model.material |= 4;
                }
                else
                {
                    model.material &= ~4;
                }

                glm_vec3_copy(tint.rgb, model.tint);

                tini_db_add(game->db, id, game_model_t, model);
                tini_db_add(game->db, id, tini_3d_transform_t, transform);
            }
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            {
                tini_audio_sample_t* sample = NULL;

                assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "defeat", (void**)&sample));

                tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

                if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
                {
                    tini_audio_channel_sample_play(channel, sample);
                    tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
                }
            }

            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.model = ctx->gfx->models.knight_idle.data;

            tini_db_add(game->db, game->player_id, game_model_t, model);

            int q = game->map.grid_path->path[game->map.path_step][0];
            int r = game->map.grid_path->path[game->map.path_step][1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_id_t id = game->map.grid_data[index].child;

            {
                game_player_t       player = {0};
                const game_actor_t* actor  = tini_db_get(game->db, id, game_actor_t);

                tini_db_val(game->db, game->player_id, game_player_t, &player);

                player.health -= actor->health;

                if (player.health < 0)
                {
                    player.health = 0;
                }

                tini_db_add(game->db, game->player_id, game_player_t, player);
            }

            game->map.grid_data[index].child = TINI_ID_NULL;

            tini_db_free_id(game->db, id);
        }

        tini_rt_step();
        {
            if (player->health < 1)
            {
                tini_rt_queue_shift(
                    game->routines,
                    (tini_rt_task_desc_t){
                        .fn        = game_routines_player_death,
                        .blocking  = true,
                        .user_data = ctx,
                    }
                );
            }
        }
    }
    tini_rt_end();
}

void game_routines_player_slay_dragon(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    const game_player_t* player = tini_db_get(game->db, game->player_id, game_player_t);

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.model = ctx->gfx->models.knight_attk.data;

            tini_db_add(game->db, game->player_id, game_model_t, model);

            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float curr_pos[2];
            float next_pos[2];

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;
            }

            float dx = next_pos[0] - curr_pos[0];
            float dz = next_pos[1] - curr_pos[1];

            float angle = glm_deg(atan2f(dx, dz));

            transform.rotation[1] = angle;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t* sample = NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "swing", (void**)&sample));

            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                // audio_channel_play_synth(channel, ctx->audio->synths.hit);
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }

        tini_rt_for(0.4, dt);
        {
            float t  = tini_ease_linear(rt->repeat / 0.4);
            float t2 = rt->repeat <= 0.2 ? tini_ease_out_cubic(rt->repeat / 0.2) : tini_ease_in_cubic((rt->repeat - 0.2) / 0.2);

            float curr_pos[2];
            float next_pos[2];

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;
            }

            int curr_index = hex_grid_get_index_at(game->map.grid, game->map.active[0], game->map.active[1]);
            int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

            float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8;
            float next_y = (game->map.grid_data[next_index].height - 0.66) * 8;

            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            transform.position[0] = glm_lerp(curr_pos[0], next_pos[0], t);
            if (rt->repeat <= 0.2)
            {
                transform.position[1] = glm_lerp(curr_y, next_y + 4, t2);
            }
            else
            {
                transform.position[1] = glm_lerp(next_y + 4, next_y, t2);
            }
            transform.position[2] = glm_lerp(curr_pos[1], next_pos[1], t);

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "attack", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.death);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx - 0.4);
            }
        }

        tini_rt_for(0.4, dt);
        {
            {
                float t = tini_ease_out_quart(rt->repeat / 0.4);

                float curr_pos[2];
                float next_pos[2];

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ:
                        hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;

                    case HEX_GRID_ORIENTATION_VERT:
                        hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;
                }

                int curr_index = hex_grid_get_index_at(game->map.grid, game->map.active[0], game->map.active[1]);
                int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

                float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8;
                float next_y = (game->map.grid_data[next_index].height - 0.66) * 8;

                tini_3d_transform_t transform;

                tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

                transform.position[0] = glm_lerp(next_pos[0], curr_pos[0], t);
                transform.position[1] = glm_lerp(next_y, curr_y, t);
                transform.position[2] = glm_lerp(next_pos[1], curr_pos[1], t);

                tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
            }

            {
                int q = game->map.grid_path->path[game->map.path_step][0];
                int r = game->map.grid_path->path[game->map.path_step][1];

                int index = hex_grid_get_index_at(game->map.grid, q, r);

                tini_id_t id = game->map.grid_data[index].child;

                vec2 center;

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                }

                game_model_t        model;
                tini_3d_transform_t transform;

                tini_db_val(game->db, id, game_model_t, &model);
                tini_db_val(game->db, id, tini_3d_transform_t, &transform);

                float x = (float)rand() / (float)RAND_MAX * 2 - 1;
                float z = (float)rand() / (float)RAND_MAX * 2 - 1;

                float t   = rt->repeat / 0.4;
                float amp = (1 - t) * 0.2;

                transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
                transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

                tini_rgbf_t start = {.r = 1, .g = 1, .b = 1};
                tini_rgbf_t end   = {.r = 1, .g = -1, .b = -1};
                tini_rgbf_t tint  = tini_color_rgbf_lerp(start, end, t);

                if (rt->repeat < 0.2)
                {
                    model.material |= 4;
                }
                else
                {
                    model.material &= ~4;
                }

                glm_vec3_copy(tint.rgb, model.tint);

                tini_db_add(game->db, id, game_model_t, model);
                tini_db_add(game->db, id, tini_3d_transform_t, transform);
            }
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            {
                tini_audio_sample_t* sample = NULL;

                assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "defeat", (void**)&sample));

                tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

                if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
                {
                    tini_audio_channel_sample_play(channel, sample);
                    tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
                }
            }

            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.model = ctx->gfx->models.knight_idle.data;

            tini_db_add(game->db, game->player_id, game_model_t, model);

            int q = game->map.grid_path->path[game->map.path_step][0];
            int r = game->map.grid_path->path[game->map.path_step][1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_id_t id = game->map.grid_data[index].child;

            {
                game_player_t       player = {0};
                const game_actor_t* actor  = tini_db_get(game->db, id, game_actor_t);

                tini_db_val(game->db, game->player_id, game_player_t, &player);

                player.health -= actor->health;

                if (player.health < 0)
                {
                    player.health = 0;
                }

                tini_db_add(game->db, game->player_id, game_player_t, player);
            }
        }

        tini_rt_step();
        {
            if (player->health < 1)
            {
                tini_rt_queue_shift(
                    game->routines,
                    (tini_rt_task_desc_t){
                        .fn        = game_routines_player_death,
                        .blocking  = true,
                        .user_data = ctx,
                    }
                );
            }
        }
    }
    tini_rt_end();
}

void game_routines_player_slay_cardboard(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*          ctx      = (ctx_t*)data;
    gfx_ctx_t*      gfx      = ctx->gfx;
    game_ctx_t*     game     = ctx->game;
    audio_ctx_t*    audio    = ctx->audio;
    tutorial_ctx_t* tutorial = ctx->tutorial;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tutorial->completed = true;
        }

        tini_rt_step();
        {
            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.model = ctx->gfx->models.knight_attk.data;

            tini_db_add(game->db, game->player_id, game_model_t, model);

            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float curr_pos[2];
            float next_pos[2];

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;
            }

            float dx = next_pos[0] - curr_pos[0];
            float dz = next_pos[1] - curr_pos[1];

            float angle = glm_deg(atan2f(dx, dz));

            transform.rotation[1] = angle;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t* sample = NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "swing", (void**)&sample));

            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                // audio_channel_play_synth(channel, ctx->audio->synths.hit);
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_for(0.4, dt);
        {
            float t  = tini_ease_linear(rt->repeat / 0.4);
            float t2 = rt->repeat <= 0.2 ? tini_ease_out_cubic(rt->repeat / 0.2) : tini_ease_in_cubic((rt->repeat - 0.2) / 0.2);

            float curr_pos[2];
            float next_pos[2];

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                    hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                    break;
            }

            int curr_index = hex_grid_get_index_at(game->map.grid, game->map.active[0], game->map.active[1]);
            int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

            float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8;
            float next_y = (game->map.grid_data[next_index].height - 0.66) * 8;

            tini_3d_transform_t transform;

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            transform.position[0] = glm_lerp(curr_pos[0], next_pos[0], t);
            if (rt->repeat <= 0.2)
            {
                transform.position[1] = glm_lerp(curr_y, next_y + 4, t2);
            }
            else
            {
                transform.position[1] = glm_lerp(next_y + 4, next_y, t2);
            }
            transform.position[2] = glm_lerp(curr_pos[1], next_pos[1], t);

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "attack", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, audio->synths.death);
                tini_audio_channel_set_volume(channel, audio->volume.sfx - 0.4);
            }
        }

        tini_rt_for(0.4, dt);
        {
            {
                float t = tini_ease_out_quart(rt->repeat / 0.4);

                float curr_pos[2];
                float next_pos[2];

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ:
                        hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_horz(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;

                    case HEX_GRID_ORIENTATION_VERT:
                        hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &curr_pos[0], &curr_pos[1]);
                        hex_grid_axial_to_world_vert(game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1], TILE_RADIUS, &next_pos[0], &next_pos[1]);
                        break;
                }

                int curr_index = hex_grid_get_index_at(game->map.grid, game->map.active[0], game->map.active[1]);
                int next_index = hex_grid_get_index_at(game->map.grid, game->map.grid_path->path[game->map.path_step][0], game->map.grid_path->path[game->map.path_step][1]);

                float curr_y = (game->map.grid_data[curr_index].height - 0.66) * 8;
                float next_y = (game->map.grid_data[next_index].height - 0.66) * 8;

                tini_3d_transform_t transform;

                tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

                transform.position[0] = glm_lerp(next_pos[0], curr_pos[0], t);
                transform.position[1] = glm_lerp(next_y, curr_y, t);
                transform.position[2] = glm_lerp(next_pos[1], curr_pos[1], t);

                tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
            }

            {
                int q = game->map.grid_path->path[game->map.path_step][0];
                int r = game->map.grid_path->path[game->map.path_step][1];

                int index = hex_grid_get_index_at(game->map.grid, q, r);

                tini_id_t id = game->map.grid_data[index].child;

                vec2 center;

                switch (game->map.grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                }

                game_model_t        model;
                tini_3d_transform_t transform;

                tini_db_val(game->db, id, game_model_t, &model);
                tini_db_val(game->db, id, tini_3d_transform_t, &transform);

                float x = (float)rand() / (float)RAND_MAX * 2 - 1;
                float z = (float)rand() / (float)RAND_MAX * 2 - 1;

                float t   = rt->repeat / 0.4;
                float amp = (1 - t) * 0.2;

                transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
                transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

                tini_rgbf_t start = {.r = 1, .g = 1, .b = 1};
                tini_rgbf_t end   = {.r = 1, .g = -1, .b = -1};
                tini_rgbf_t tint  = tini_color_rgbf_lerp(start, end, t);

                if (rt->repeat < 0.2)
                {
                    model.material |= 4;
                }
                else
                {
                    model.material &= ~4;
                }

                glm_vec3_copy(tint.rgb, model.tint);

                tini_db_add(game->db, id, game_model_t, model);
                tini_db_add(game->db, id, tini_3d_transform_t, transform);
            }
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            {
                tini_audio_sample_t* sample = NULL;

                assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "defeat", (void**)&sample));

                tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

                if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
                {
                    tini_audio_channel_sample_play(channel, sample);
                    tini_audio_channel_set_volume(channel, audio->volume.sfx);
                }
            }

            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.model = ctx->gfx->models.knight_idle.data;

            tini_db_add(game->db, game->player_id, game_model_t, model);

            int q = game->map.grid_path->path[game->map.path_step][0];
            int r = game->map.grid_path->path[game->map.path_step][1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_id_t id = game->map.grid_data[index].child;

            tini_db_remove(game->db, id, game_model_t);
        }

        tini_rt_step();
        {
            tini_audio_channel_sample_stop(audio->channels.ambience);
            tini_audio_channel_sample_stop(audio->channels.music);
            tini_audio_mixer_find_open_channel(&audio->channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
            tini_audio_channel_sample_play(audio->channels.music, audio->samples.victory.data);
            tini_audio_channel_sample_loop(audio->channels.music, false);
            tini_audio_channel_set_volume(audio->channels.music, audio->volume.music);

            game->game_over               = true;
            game->map.path_step           = 0;
            game->map.grid_path->path_len = 0;
            game->map.is_traveling        = false;
            game->map.hovered[0]          = -1;
            game->map.hovered[1]          = -1;
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "jump", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_for(1.0, dt);
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            float y = (game->map.grid_data[index].height - 0.66) * 8;

            tini_3d_transform_t transform = {0};

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            if (rt->repeat < 1.0)
            {
                float t = tini_ease_out_quint(rt->repeat / 1.0);

                transform.position[1] = glm_lerp(y, y + 6, t);
                transform.rotation[1] += glm_lerp(120, 0, t);
            }
            else
            {
                float t = tini_ease_in_quint((rt->repeat - 1.0) / 0.6);

                transform.position[1] = glm_lerp(y + 6, y, t);

                game_model_t model;

                tini_db_val(game->db, game->player_id, game_model_t, &model);

                model.model = ctx->gfx->models.knight_attk.data;

                tini_db_add(game->db, game->player_id, game_model_t, model);
            }

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_for(0.4, dt);
        {
            tini_3d_transform_t transform;

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float x = (float)rand() / (float)RAND_MAX * 2 - 1;
            float z = (float)rand() / (float)RAND_MAX * 2 - 1;

            float t   = rt->repeat / 0.4;
            float amp = (1 - t) * 0.2;

            transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
            transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_for(5, dt);
        {
            float t = tini_ease_in_out_cubic(rt->repeat / 5);

            game->camera.distance = glm_lerp(48, 16, t);
            game->transition      = glm_lerp(0, 1, rt->repeat / 5);

            gfx->light.color = tini_color_rgbf_lerp_multistep(
                (tini_rgbf_t[4]){
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0xFF0000),
                    TINI_HEX2RGBF(0x000000),
                    TINI_HEX2RGBF(0x000000),
                },
                (float[4]){
                    0,
                    0.2,
                    0.6,
                    0.8,
                },
                4, rt->repeat / 5
            );

            gfx->light.ambient = tini_color_rgbf_lerp_multistep(
                (tini_rgbf_t[4]){
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0x000099),
                },
                (float[4]){
                    0,
                    0.2,
                    0.6,
                },
                3, rt->repeat / 5

            );
        }

        tini_rt_wait(0.3);

        tini_rt_step();
        {
            tini_scene_manager_queue_scene(ctx->app->scenes.menu);
        }
    }
    tini_rt_end();
}

void game_routines_player_victory(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*       ctx   = (ctx_t*)data;
    gfx_ctx_t*   gfx   = ctx->gfx;
    game_ctx_t*  game  = ctx->game;
    audio_ctx_t* audio = ctx->audio;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tini_audio_channel_sample_stop(audio->channels.ambience);
            tini_audio_channel_sample_stop(audio->channels.music);
            tini_audio_mixer_find_open_channel(&audio->channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
            tini_audio_channel_sample_play(audio->channels.music, audio->samples.victory.data);
            tini_audio_channel_sample_loop(audio->channels.music, false);
            tini_audio_channel_set_volume(audio->channels.music, audio->volume.music);

            game->game_over               = true;
            game->map.path_step           = 0;
            game->map.grid_path->path_len = 0;
            game->map.is_traveling        = false;
            game->map.hovered[0]          = -1;
            game->map.hovered[1]          = -1;
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "jump", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_for(1.0, dt);
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            float y = (game->map.grid_data[index].height - 0.66) * 8;

            tini_3d_transform_t transform = {0};

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            if (rt->repeat < 1.0)
            {
                float t = tini_ease_out_quint(rt->repeat / 1.0);

                transform.position[1] = glm_lerp(y, y + 6, t);
                transform.rotation[1] += glm_lerp(120, 0, t);
            }
            else
            {
                float t = tini_ease_in_quint((rt->repeat - 1.0) / 0.6);

                transform.position[1] = glm_lerp(y + 6, y, t);

                game_model_t model;

                tini_db_val(game->db, game->player_id, game_model_t, &model);

                model.model = ctx->gfx->models.knight_attk.data;

                tini_db_add(game->db, game->player_id, game_model_t, model);
            }

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_for(0.4, dt);
        {
            tini_3d_transform_t transform;

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float x = (float)rand() / (float)RAND_MAX * 2 - 1;
            float z = (float)rand() / (float)RAND_MAX * 2 - 1;

            float t   = rt->repeat / 0.4;
            float amp = (1 - t) * 0.2;

            transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
            transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_for(5, dt);
        {
            float t = tini_ease_in_out_cubic(rt->repeat / 5);

            game->camera.distance = glm_lerp(48, 16, t);
            game->transition      = glm_lerp(0, 1, rt->repeat / 5);

            gfx->light.color = tini_color_rgbf_lerp_multistep(
                (tini_rgbf_t[4]){
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0xFF0000),
                    TINI_HEX2RGBF(0x000000),
                    TINI_HEX2RGBF(0x000000),
                },
                (float[4]){
                    0,
                    0.2,
                    0.6,
                    0.8,
                },
                4, rt->repeat / 5
            );

            gfx->light.ambient = tini_color_rgbf_lerp_multistep(
                (tini_rgbf_t[4]){
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0x000099),
                },
                (float[4]){
                    0,
                    0.2,
                    0.6,
                },
                3, rt->repeat / 5

            );
        }

        tini_rt_wait(0.3);

        tini_rt_step();
        {
            tini_scene_manager_queue_scene(ctx->app->scenes.credits);
        }
    }
    tini_rt_end();
}

void game_routines_player_death(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*       ctx   = (ctx_t*)data;
    gfx_ctx_t*   gfx   = ctx->gfx;
    game_ctx_t*  game  = ctx->game;
    audio_ctx_t* audio = ctx->audio;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tini_audio_channel_sample_stop(audio->channels.ambience);
            tini_audio_channel_sample_stop(audio->channels.music);
            tini_audio_mixer_find_open_channel(&audio->channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
            tini_audio_channel_sample_play(audio->channels.music, audio->samples.gameover.data);
            tini_audio_channel_sample_loop(audio->channels.music, false);
            tini_audio_channel_set_volume(audio->channels.music, audio->volume.music);

            game->game_over               = true;
            game->map.path_step           = 0;
            game->map.grid_path->path_len = 0;
            game->map.is_traveling        = false;
            game->map.hovered[0]          = -1;
            game->map.hovered[1]          = -1;
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "jump", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_for(1.6, dt);
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            float y = (game->map.grid_data[index].height - 0.66) * 8;

            tini_3d_transform_t transform = {0};

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            if (rt->repeat < 1.0)
            {
                float t = tini_ease_out_quint(rt->repeat / 1.0);

                transform.position[1] = glm_lerp(y, y + 6, t);
                transform.rotation[1] += glm_lerp(120, 0, t);
            }
            else
            {
                float t = tini_ease_in_quint((rt->repeat - 1.0) / 0.6);

                transform.position[1] = glm_lerp(y + 6, y, t);

                game_model_t model;

                tini_db_val(game->db, game->player_id, game_model_t, &model);

                model.model = ctx->gfx->models.knight_dead.data;

                tini_db_add(game->db, game->player_id, game_model_t, model);
            }

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "kaput", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_for(0.4, dt);
        {
            tini_3d_transform_t transform;

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float x = (float)rand() / (float)RAND_MAX * 2 - 1;
            float z = (float)rand() / (float)RAND_MAX * 2 - 1;

            float t   = rt->repeat / 0.4;
            float amp = (1 - t) * 0.2;

            transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
            transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            glm_vec3_copy(GLM_VEC3_ZERO, model.tint);

            tini_db_add(game->db, game->player_id, game_model_t, model);
        }

        tini_rt_for(5, dt);
        {
            float t = tini_ease_in_out_cubic(rt->repeat / 5);

            game->camera.distance = glm_lerp(48, 16, t);
            game->transition      = glm_lerp(0, 1, rt->repeat / 5);

            gfx->light.color = tini_color_rgbf_lerp_multistep(
                (tini_rgbf_t[4]){
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0xFF0000),
                    TINI_HEX2RGBF(0x000000),
                    TINI_HEX2RGBF(0x000000),
                },
                (float[4]){
                    0,
                    0.2,
                    0.6,
                    0.8,
                },
                4, rt->repeat / 5
            );

            gfx->light.ambient = tini_color_rgbf_lerp_multistep(
                (tini_rgbf_t[4]){
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0xFFFFFF),
                    TINI_HEX2RGBF(0x000099),
                },
                (float[4]){
                    0,
                    0.2,
                    0.6,
                },
                3, rt->repeat / 5

            );
        }

        tini_rt_for(2, dt);
        {
            game->game_over_alpha = glm_lerp(0, 1, rt->repeat / 2);
        }

        tini_rt_wait(0.6);

        tini_rt_for(1, dt);
        {
            game->game_over_alpha = glm_lerp(1, 0, rt->repeat / 1);
        }

        tini_rt_wait(0.6);

        tini_rt_step();
        {
            tini_scene_manager_queue_scene(ctx->app->scenes.menu);
        }

        tini_rt_step();
        {
            tini_rt_queue_clear(game->routines);
        }
    }
    tini_rt_end();
}

void game_routines_player_level_up(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tini_audio_sample_t*    sample  = NULL;
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "kaching", (void**)&sample));

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }

        tini_rt_step();
        {
            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            player.gold -= 5;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.heart);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }

            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            ++player.health;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.heart);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }

            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            ++player.health;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.heart);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }

            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            ++player.health;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }
    }
    tini_rt_end();
}

void game_routines_player_pickup_key(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            {
                game_factory_spawn_key(
                    game->db,
                    &(game_factory_key_desc_t){
                        .key =
                            {
                                .value = 0,
                            },
                        .model =
                            {
                                .model    = ctx->gfx->models.key.data,
                                .material = 1 | 2,
                                .transform =
                                    {
                                        .position = {0, 0, 0},
                                        .rotation = {0, 0, -45},
                                        .scale    = {1, 1, 1},
                                    },
                                .has_shadow = false,
                            },
                        .transform =
                            {
                                .scale = {1, 1, 1},
                                .position =
                                    {
                                        center[0],
                                        -1,
                                        center[1],
                                    },
                            },
                    }
                );
            }
        }

        tini_rt_for(0.5, dt);
        {
            tini_iter_t query = tini_db_query(game->db, game_key_t);
            tini_id_t   id    = tini_iter_get_id(query);

            tini_3d_transform_t transform = {0};

            float t = tini_ease_out_back(rt->repeat / 0.5);

            tini_db_val(game->db, id, tini_3d_transform_t, &transform);

            transform.position[1] = glm_lerp(0, 4, t);
            transform.rotation[1] += 15;

            tini_db_add(game->db, id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_iter_t query = tini_db_query(game->db, game_key_t);
            tini_id_t   id    = tini_iter_get_id(query);

            tini_db_free_id(game->db, id);
        }

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.coin);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }

            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            ++player.keys;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }
    }
    tini_rt_end();
}

void game_routines_player_pickup_gold(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            {
                game_factory_spawn_coin(
                    game->db,
                    &(game_factory_coin_desc_t){
                        .coin =
                            {
                                .value = 0,
                            },
                        .model =
                            {
                                .model    = ctx->gfx->models.coin.data,
                                .material = 1 | 2,
                                .transform =
                                    {
                                        .position = {0, 0, 0},
                                        .rotation = {0, 0, 0},
                                        .scale    = {1, 1, 1},
                                    },
                                .has_shadow = false,
                            },
                        .transform =
                            {
                                .scale = {1, 1, 1},
                                .position =
                                    {
                                        center[0],
                                        -1,
                                        center[1],
                                    },
                            },
                    }
                );
            }
        }

        tini_rt_for(0.5, dt);
        {
            tini_iter_t query = tini_db_query(game->db, game_coin_t);
            tini_id_t   id    = tini_iter_get_id(query);

            tini_3d_transform_t transform = {0};

            float t = tini_ease_out_back(rt->repeat / 0.5);

            tini_db_val(game->db, id, tini_3d_transform_t, &transform);

            transform.position[1] = glm_lerp(0, 4, t);
            transform.rotation[1] += 15;

            tini_db_add(game->db, id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            tini_iter_t query = tini_db_query(game->db, game_coin_t);
            tini_id_t   id    = tini_iter_get_id(query);

            tini_db_free_id(game->db, id);
        }

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.coin);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }

            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            ++player.gold;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_step();
        {
            const game_player_t* player = tini_db_get(game->db, game->player_id, game_player_t);

            if (player->gold >= 5)
            {
                tini_rt_queue_shift(
                    game->routines,
                    (tini_rt_task_desc_t){
                        .fn        = game_routines_player_level_up,
                        .blocking  = true,
                        .user_data = ctx,
                    }
                );
            }
        }
    }
    tini_rt_end();
}

void game_routines_player_pickup_heart(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            tini_id_t id = game->map.grid_data[index].child;

            game->map.grid_data[index].child = TINI_ID_NULL;

            tini_db_free_id(game->db, id);
        }

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.heart);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }

            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            ++player.health;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_wait(0.3);

        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.heal);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }
    }
    tini_rt_end();
}

void game_routines_player_pickup_chest(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*      ctx  = (ctx_t*)data;
    game_ctx_t* game = ctx->game;

    const game_player_t* player = tini_db_get(game->db, game->player_id, game_player_t);

    tini_rt_begin(rt, dt);
    {
        if (player->keys < 1)
        {
            tini_rt_exit();
        }

        tini_rt_step();
        {
            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            --player.keys;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_step();
        {
            tini_audio_sample_t* sample = NULL;

            assert(tini_asset_importer_find_ptr(ctx->app->assets.sounds, "chest", (void**)&sample));

            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_sample_play(channel, sample);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
            }
        }

        tini_rt_step();
        {
            int q = game->map.active[0];
            int r = game->map.active[1];

            int index = hex_grid_get_index_at(game->map.grid, q, r);

            tini_id_t id = game->map.grid_data[index].child;

            game->map.grid_data[index].child = TINI_ID_NULL;

            tini_db_free_id(game->db, id);
        }

        tini_rt_step();
        {
            for (int i = 0; i < 3; ++i)
            {
                tini_rt_queue_shift(
                    game->routines,
                    (tini_rt_task_desc_t){
                        .fn        = game_routines_player_pickup_gold,
                        .blocking  = true,
                        .user_data = ctx,
                    }
                );
            }
        }
    }
    tini_rt_end();
}

void game_routines_player_stepon_spike(tini_rt_t* rt, double dt, void* data)
{
    ctx_t*       ctx   = (ctx_t*)data;
    game_ctx_t*  game  = ctx->game;
    audio_ctx_t* audio = ctx->audio;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, audio->synths.hit);
                tini_audio_channel_set_volume(channel, audio->volume.sfx);
            }
        }

        tini_rt_for(0.4, dt);
        {
            game_model_t        model;
            tini_3d_transform_t transform;

            vec2 center;

            switch (game->map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(game->map.active[0], game->map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
            }

            tini_db_val(game->db, game->player_id, game_model_t, &model);
            tini_db_val(game->db, game->player_id, tini_3d_transform_t, &transform);

            float x = (float)rand() / (float)RAND_MAX * 2 - 1;
            float z = (float)rand() / (float)RAND_MAX * 2 - 1;

            float t   = rt->repeat / 0.4;
            float amp = (1 - t) * 0.2;

            transform.position[0] = center[0] + x * TILE_RADIUS * 2 * amp;
            transform.position[2] = center[1] + z * TILE_RADIUS * 2 * amp;

            tini_rgbf_t start = {.r = 1, .g = 1, .b = 1};
            tini_rgbf_t end   = {.r = 1, .g = -1, .b = -1};
            tini_rgbf_t tint  = tini_color_rgbf_lerp(start, end, t);

            if (rt->repeat < 0.2)
            {
                model.material |= 4;
            }
            else
            {
                model.material &= ~4;
            }

            glm_vec3_copy(tint.rgb, model.tint);

            tini_db_add(game->db, game->player_id, game_model_t, model);
            tini_db_add(game->db, game->player_id, tini_3d_transform_t, transform);
        }

        tini_rt_step();
        {
            game_model_t model;

            tini_db_val(game->db, game->player_id, game_model_t, &model);

            model.material &= ~4;

            glm_vec3_copy(GLM_VEC3_ZERO, model.tint);

            tini_db_add(game->db, game->player_id, game_model_t, model);
        }

        tini_rt_step();
        {
            game_player_t player = {0};

            tini_db_val(game->db, game->player_id, game_player_t, &player);

            --player.health;

            tini_db_add(game->db, game->player_id, game_player_t, player);
        }

        tini_rt_wait(0.1);

        tini_rt_step();
        {
            const game_player_t* player = tini_db_get(game->db, game->player_id, game_player_t);

            if (player->health < 1)
            {
                tini_rt_queue_shift(
                    game->routines,
                    (tini_rt_task_desc_t){
                        .fn        = game_routines_player_death,
                        .blocking  = true,
                        .user_data = ctx,
                    }
                );
            }
        }
    }
    tini_rt_end();
}
