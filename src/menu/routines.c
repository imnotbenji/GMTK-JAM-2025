#include "cglm/util.h"

#include "tini_rt.h"
#include "tini_ease.h"
#include "tini_audio.h"
#include "tini_scene.h"

#include "menu/routines.h"
#include "menu/context.h"

#include "app/context.h"

void menu_routines_title_intro_transition(tini_rt_t* rt, double dt, void* data)
{
    ctx_t* ctx = (ctx_t*)data;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            ctx->menu->page = MENU_PAGE_START;

            tini_audio_mixer_find_open_channel(&ctx->audio->channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
            tini_audio_channel_sample_play(ctx->audio->channels.music, ctx->audio->samples.intro.data);
            tini_audio_channel_sample_loop(ctx->audio->channels.music, true);
            tini_audio_channel_set_volume(ctx->audio->channels.music, ctx->audio->volume.music);

            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.start);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
                tini_audio_channel_set_fx(
                    channel,
                    (tini_audio_fx_desc_t){
                        .bitcrush.bits  = 16,
                        .lowpass.poles  = 4,
                        .lowpass.cutoff = 22050,
                        .delay =
                            {
                                .time     = 350,
                                .feedback = 20,
                                .mix      = 30,
                            },
                    }
                );
            }
        }

        tini_rt_for(3, dt)
        {
            float t = tini_ease_in_out_cubic(rt->repeat / 3);

            ctx->menu->camera.pitch       = glm_lerp(-18, 14, t);
            ctx->menu->camera.position[1] = glm_lerp(6, 12, t);
            ctx->menu->camera.position[2] = glm_lerp(16, 32, t);

            if (rt->repeat > 2)
            {
                ctx->menu->title_alpha = glm_lerp(0, 1, rt->repeat - 2 / 1.0);
            }
        }
    }
    tini_rt_end();
}

void menu_routines_title_outro_transition_game(tini_rt_t* rt, double dt, void* data)
{
    ctx_t* ctx = (ctx_t*)data;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.start);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
                tini_audio_channel_set_fx(
                    channel,
                    (tini_audio_fx_desc_t){
                        .bitcrush.bits  = 16,
                        .lowpass.poles  = 4,
                        .lowpass.cutoff = 22050,
                        .delay =
                            {
                                .time     = 350,
                                .feedback = 20,
                                .mix      = 30,
                            },
                    }
                );
            }
        }

        tini_rt_for(0.8, dt);
        {
            ctx->menu->transition = glm_lerp(0, 1, rt->repeat / 0.8);
        }

        tini_rt_wait(0.3);

        tini_rt_step();
        {
            tini_scene_manager_queue_scene(ctx->app->scenes.game);
        }
    }
    tini_rt_end();
}

void menu_routines_title_outro_transition_tutorial(tini_rt_t* rt, double dt, void* data)
{
    ctx_t* ctx = (ctx_t*)data;

    tini_rt_begin(rt, dt);
    {
        tini_rt_step();
        {
            tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

            if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
            {
                tini_audio_channel_synth_play(channel, ctx->audio->synths.start);
                tini_audio_channel_set_volume(channel, ctx->audio->volume.sfx);
                tini_audio_channel_set_fx(
                    channel,
                    (tini_audio_fx_desc_t){
                        .bitcrush.bits  = 16,
                        .lowpass.poles  = 4,
                        .lowpass.cutoff = 22050,
                        .delay =
                            {
                                .time     = 350,
                                .feedback = 20,
                                .mix      = 30,
                            },
                    }
                );
            }
        }

        tini_rt_for(0.8, dt);
        {
            ctx->menu->transition = glm_lerp(0, 1, rt->repeat / 0.8);
        }

        tini_rt_wait(0.3);

        tini_rt_step();
        {
            tini_scene_manager_queue_scene(ctx->app->scenes.tutorial);
        }
    }
    tini_rt_end();
}
