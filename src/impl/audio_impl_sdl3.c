#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "SDL3/SDL_audio.h"
#include "SDL3/SDL_version.h"

#include "tini_audio.h"

#include "impl/audio_impl_sdl3.h"

typedef struct audio_impl_sdl3_buffer_t
{
    uint8_t *bytes;
    uint32_t count;
} audio_impl_sdl3_buffer_t;

typedef struct audio_impl_sdl3_mixer_t
{
    SDL_AudioSpec     spec;
    SDL_AudioDeviceID device;
} audio_impl_sdl3_mixer_t;

static tini_audio_ctx_t sdl3_audio_ctx = {0};

static tini_audio_buffer_t audio_impl_sdl3_wav_new(const char *filepath, const tini_audio_mixer_data_t mixer);
static void                audio_impl_sdl3_wav_free(tini_audio_buffer_t buffer);

static tini_audio_mixer_data_t audio_impl_sdl3_mixer_new(const tini_audio_mixer_desc_t *desc);
static void                    audio_impl_sdl3_mixer_free(tini_audio_mixer_data_t mixer);
static int                     audio_impl_sdl3_mixer_get_sample_rate(const tini_audio_mixer_data_t mixer);

static tini_audio_channel_data_t audio_impl_sdl3_channel_new(tini_audio_channel_t *channel);
static void                      audio_impl_sdl3_channel_free(tini_audio_channel_data_t channel);
static void                      audio_impl_sdl3_channel_play(const tini_audio_channel_t *channel);
static void                      audio_impl_sdl3_channel_stop(const tini_audio_channel_t *channel);
static void                      audio_impl_sdl3_channel_set_gain(const tini_audio_channel_t *channel, float volume);
static void                      audio_impl_sdl3_channel_set_pitch(const tini_audio_channel_t *channel, float pitch);
static void                      audio_impl_sdl3_channel_get_position(const tini_audio_channel_t *channel, uint32_t *current, uint32_t *total);

static void audio_impl_sdl3_mixer_callback(void *userdata, const SDL_AudioSpec *spec, float *buffer, int buflen);
static void audio_impl_sdl3_channel_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount);

tini_audio_ctx_t *audio_impl_sdl3_new(void *user_data)
{
    sdl3_audio_ctx = (tini_audio_ctx_t){
        .wav_new               = audio_impl_sdl3_wav_new,
        .wav_free              = audio_impl_sdl3_wav_free,
        .mixer_new             = audio_impl_sdl3_mixer_new,
        .mixer_free            = audio_impl_sdl3_mixer_free,
        .mixer_get_sample_rate = audio_impl_sdl3_mixer_get_sample_rate,
        .channel_new           = audio_impl_sdl3_channel_new,
        .channel_free          = audio_impl_sdl3_channel_free,
        .channel_play          = audio_impl_sdl3_channel_play,
        .channel_stop          = audio_impl_sdl3_channel_stop,
        .channel_set_gain      = audio_impl_sdl3_channel_set_gain,
        .channel_set_pitch     = audio_impl_sdl3_channel_set_pitch,
        .channel_get_position  = audio_impl_sdl3_channel_get_position,
    };

    const char *name    = "SDL";
    const char *version = "3";

    char linked[32];
    char compiled[32];

    sprintf(linked, "%d", SDL_GetVersion());
    sprintf(compiled, "%d", SDL_VERSION);

    size_t name_len    = strlen(name) + 1;
    size_t version_len = strlen(version) + 1;

    sdl3_audio_ctx.info.name    = malloc(name_len);
    sdl3_audio_ctx.info.version = malloc(version_len);

    assert(sdl3_audio_ctx.info.name);
    assert(sdl3_audio_ctx.info.version);

    memcpy((char *)sdl3_audio_ctx.info.name, name, name_len);
    memcpy((char *)sdl3_audio_ctx.info.version, version, version_len);

    sdl3_audio_ctx.user_data = user_data;

    return &sdl3_audio_ctx;
}

void audio_impl_sdl3_free(tini_audio_ctx_t *ctx)
{
    if (!ctx)
    {
        return;
    }

    free((char *)ctx->info.name);
    free((char *)ctx->info.version);
}

static tini_audio_buffer_t audio_impl_sdl3_wav_new(const char *filepath, const tini_audio_mixer_data_t mixer)
{
    SDL_AudioSpec            *spec   = &((audio_impl_sdl3_mixer_t *)mixer)->spec;
    audio_impl_sdl3_buffer_t *buffer = (audio_impl_sdl3_buffer_t *)malloc(sizeof(audio_impl_sdl3_buffer_t));

    uint8_t *bytes = NULL;
    uint32_t count = 0x00;

    assert(buffer);
    assert(SDL_LoadWAV(filepath, spec, &bytes, &count));

    buffer->bytes = bytes;
    buffer->count = count;

    return buffer;
}

static void audio_impl_sdl3_wav_free(tini_audio_buffer_t data)
{
    audio_impl_sdl3_buffer_t *buffer = (audio_impl_sdl3_buffer_t *)data;

    SDL_free(buffer->bytes);
    free(buffer);
}

static tini_audio_mixer_data_t audio_impl_sdl3_mixer_new(const tini_audio_mixer_desc_t *desc)
{
    audio_impl_sdl3_mixer_t *mixer = (audio_impl_sdl3_mixer_t *)malloc(sizeof(audio_impl_sdl3_mixer_t));

    assert(mixer);

    SDL_AudioSpec spec = {
        .channels = 2,
        .format   = SDL_AUDIO_S16LE,
        .freq     = 44100,
    };

    SDL_AudioDeviceID device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);

    mixer->spec   = spec;
    mixer->device = device;

    SDL_SetAudioPostmixCallback(device, audio_impl_sdl3_mixer_callback, NULL);

    return mixer;
}

static void audio_impl_sdl3_mixer_free(tini_audio_mixer_data_t data)
{
    audio_impl_sdl3_mixer_t *mixer = (audio_impl_sdl3_mixer_t *)data;

    SDL_CloseAudioDevice(mixer->device);

    free(mixer);
}

static int audio_impl_sdl3_mixer_get_sample_rate(const tini_audio_mixer_data_t data)
{
    audio_impl_sdl3_mixer_t *mixer = (audio_impl_sdl3_mixer_t *)data;

    return mixer->spec.freq;
}

static tini_audio_channel_data_t audio_impl_sdl3_channel_new(tini_audio_channel_t *channel)
{
    audio_impl_sdl3_mixer_t *mixer = (audio_impl_sdl3_mixer_t *)channel->mixer->data;

    SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(mixer->device, &mixer->spec, audio_impl_sdl3_channel_callback, channel);

    assert(stream);

    return stream;
}

static void audio_impl_sdl3_channel_free(tini_audio_channel_data_t channel) {}

static void audio_impl_sdl3_channel_play(const tini_audio_channel_t *channel)
{
    SDL_AudioStream *stream = channel->data;

    SDL_ClearAudioStream(stream);
    SDL_ResumeAudioStreamDevice(stream);
}

static void audio_impl_sdl3_channel_stop(const tini_audio_channel_t *channel)
{
    SDL_AudioStream *stream = channel->data;

    SDL_ClearAudioStream(stream);
    SDL_PauseAudioStreamDevice(stream);
}

static void audio_impl_sdl3_channel_set_gain(const tini_audio_channel_t *channel, float volume) { SDL_SetAudioStreamGain(channel->data, volume); }

static void audio_impl_sdl3_channel_set_pitch(const tini_audio_channel_t *channel, float pitch) { SDL_SetAudioStreamFrequencyRatio(channel->data, pitch); }

static void audio_impl_sdl3_channel_get_position(const tini_audio_channel_t *channel, uint32_t *position, uint32_t *total)
{
    const tini_audio_mixer_t *mixer = channel->mixer;
    const SDL_AudioSpec      *spec  = &((audio_impl_sdl3_mixer_t *)mixer->data)->spec;

    uint32_t bytes_per_sample = SDL_AUDIO_BITSIZE(spec->freq) / 8;
    uint32_t bytes_per_frame  = bytes_per_sample * spec->channels;

    uint32_t current = channel->position / bytes_per_frame;

    if (position != NULL)
    {
        *position = (current / (double)spec->freq) * 1000;
    }

    if (total != NULL && channel->sample != NULL)
    {
        const audio_impl_sdl3_buffer_t *buffer = channel->sample->data;

        *total = ((buffer->count / (double)bytes_per_frame) / (double)spec->freq) * 1000;
    }
}

static void audio_impl_sdl3_mixer_callback(void *userdata, const SDL_AudioSpec *spec, float *buffer, int buflen) {}

static void audio_impl_sdl3_channel_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount)
{
    tini_audio_channel_t     *channel = (tini_audio_channel_t *)userdata;
    const tini_audio_mixer_t *mixer   = channel->mixer;
    const SDL_AudioSpec      *spec    = &((audio_impl_sdl3_mixer_t *)mixer->data)->spec;

    bool is_paused  = (channel->state & TINI_AUDIO_TRANSPORT_PAUSE) == TINI_AUDIO_TRANSPORT_PAUSE;
    bool is_stopped = channel->state == TINI_AUDIO_TRANSPORT_STOP;

    bool should_fade_in  = (channel->state & TINI_AUDIO_TRANSPORT_FADEIN) == TINI_AUDIO_TRANSPORT_FADEIN;
    bool should_fade_out = (channel->state & TINI_AUDIO_TRANSPORT_FADEOUT) == TINI_AUDIO_TRANSPORT_FADEOUT;

    if ((is_paused && !should_fade_out) || is_stopped)
    {
        (*channel->level)[0] = -100;
        (*channel->level)[1] = -100;
        (*channel->level)[2] = -100;

        return;
    }

    int channels = spec->channels;

    int bytes_per_sample = SDL_AUDIO_BITSIZE(spec->format) / 8;
    int bytes_per_frame  = bytes_per_sample * channels;

    switch (channel->mode)
    {
        case TINI_AUDIO_CHANNEL_MODE_SAMPLE:
        {
            if (channel->sample)
            {
                const audio_impl_sdl3_buffer_t *data = channel->sample->data;

                size_t total_frames = data->count / bytes_per_frame;
                size_t total_needed = (size_t)additional_amount;

                while (total_needed > 0)
                {
                    size_t remaining      = data->count - channel->position;
                    size_t amount_to_feed = SDL_min(total_needed, remaining);

                    if (amount_to_feed > 0)
                    {
                        size_t frames_played = channel->position / bytes_per_frame;
                        double current_ms    = (frames_played / (double)spec->freq) * 1000;

                        if (should_fade_out && is_paused)
                        {
                            if (current_ms >= (channel->out + channel->tail))
                            {
                                (*channel->level)[0] = -100;
                                (*channel->level)[1] = -100;
                                (*channel->level)[2] = -100;

                                return;
                            }
                        }

                        static uint8_t *buffer     = NULL;
                        static size_t   buffer_len = 0u;

                        if (amount_to_feed > buffer_len)
                        {
                            buffer     = (uint8_t *)realloc(buffer, amount_to_feed * sizeof(uint8_t));
                            buffer_len = amount_to_feed;
                        }

                        memcpy(buffer, data->bytes + channel->position, amount_to_feed);

                        float volume = mixer->volume * channel->volume;

                        if (should_fade_in || should_fade_out)
                        {
                            float t = 0;

                            if (should_fade_in)
                            {
                                if (current_ms >= channel->in && current_ms <= channel->in + channel->head)
                                {
                                    t = (current_ms - channel->in) / (double)channel->head;

                                    if (t < 1)
                                    {
                                        volume *= t;
                                    }
                                }
                            }

                            if (should_fade_out)
                            {
                                if (current_ms >= channel->out && current_ms <= channel->out + channel->tail)
                                {
                                    t = (channel->out + channel->tail - current_ms) / (double)channel->tail;

                                    if (t < 1)
                                    {
                                        volume *= t;
                                    }
                                }
                                else if (current_ms >= channel->out)
                                {
                                    bool should_stop = (channel->state & TINI_AUDIO_TRANSPORT_FADEOUT_STOP) == TINI_AUDIO_TRANSPORT_FADEOUT_STOP;

                                    if (should_stop)
                                    {
                                        channel->state    = TINI_AUDIO_TRANSPORT_STOP;
                                        channel->position = 0;

                                        SDL_ClearAudioStream(stream);
                                        return;
                                    }
                                }
                            }
                        }

                        size_t num_frames    = amount_to_feed / bytes_per_frame;
                        size_t total_samples = num_frames * (size_t)channels;

                        static float *sample_float_buffer = NULL;
                        static size_t sample_float_buflen = 0u;

                        if (total_samples > sample_float_buflen)
                        {
                            sample_float_buffer = (float *)realloc(sample_float_buffer, total_samples * sizeof(float));
                            sample_float_buflen = total_samples;
                        }

                        float pan        = 0;
                        float left_gain  = 1;
                        float right_gain = 1;

                        if (channels == 2)
                        {
                            pan        = SDL_clamp(channel->pan / 127, -1, 1);
                            left_gain  = (1 - pan) / 2;
                            right_gain = (1 + pan) / 2;
                        }

                        for (size_t i = 0; i < num_frames; ++i)
                        {
                            int16_t *samples = (int16_t *)(buffer + i * bytes_per_frame);

                            if (channels == 2)
                            {
                                float sample_left  = (float)samples[0] * volume * left_gain;
                                float sample_right = (float)samples[1] * volume * right_gain;

                                sample_float_buffer[i * 2 + 0] = sample_left;
                                sample_float_buffer[i * 2 + 1] = sample_right;
                            }
                            else
                            {
                                for (int c = 0; c < channels; ++c)
                                {
                                    float sample                          = (float)samples[c] * volume;
                                    sample_float_buffer[i * channels + c] = sample;
                                }
                            }
                        }

                        int current_frame  = (int)frames_played;
                        int total_frames_i = (int)total_frames;

                        tini_audio_fx_apply_flange(&channel->fx, sample_float_buffer, channels, (int)num_frames, current_frame, total_frames_i);
                        tini_audio_fx_apply_bcrush(&channel->fx, sample_float_buffer, channels, (int)num_frames, current_frame, total_frames_i);
                        tini_audio_fx_apply_lopass(&channel->fx, sample_float_buffer, channels, (int)num_frames, current_frame, total_frames_i);
                        tini_audio_fx_apply_hipass(&channel->fx, sample_float_buffer, channels, (int)num_frames, current_frame, total_frames_i);
                        tini_audio_fx_apply_delay(&channel->fx, sample_float_buffer, channels, (int)num_frames, current_frame, total_frames_i);

                        int16_t *out_i16 = (int16_t *)buffer;

                        for (size_t i = 0; i < total_samples; ++i)
                        {
                            float samp = sample_float_buffer[i];

                            if (samp < -32768.0f) samp = -32768;
                            if (samp > 32767.0f) samp = 32767;

                            out_i16[i] = (int16_t)samp;
                        }

                        double sum_squares[2]    = {0, 0};
                        double sum_squares_total = 0;

                        if (channels == 2)
                        {
                            for (size_t i = 0; i < num_frames; ++i)
                            {
                                float left_samp  = (float)out_i16[i * 2 + 0];
                                float right_samp = (float)out_i16[i * 2 + 1];

                                sum_squares[0] += left_samp * left_samp;
                                sum_squares[1] += right_samp * right_samp;
                            }

                            sum_squares_total = sum_squares[0] + sum_squares[1];

                            double mean_square_L = sum_squares[0] / num_frames;
                            double mean_square_R = sum_squares[1] / num_frames;
                            double mean_square_T = sum_squares_total / (num_frames * 2);

                            double rms_L = sqrt(mean_square_L);
                            double rms_R = sqrt(mean_square_R);
                            double rms_T = sqrt(mean_square_T);

                            double norm_L = rms_L / INT16_MAX;
                            double norm_R = rms_R / INT16_MAX;
                            double norm_T = rms_T / INT16_MAX;

                            double db_L = (norm_L > 0) ? 20 * log10(norm_L) : -100;
                            double db_R = (norm_R > 0) ? 20 * log10(norm_R) : -100;
                            double db_T = (norm_T > 0) ? 20 * log10(norm_T) : -100;

                            (*channel->level)[0] = db_T;
                            (*channel->level)[1] = db_L;
                            (*channel->level)[2] = db_R;
                        }
                        else
                        {
                            for (size_t i = 0; i < num_frames; ++i)
                            {
                                for (int c = 0; c < channels; ++c)
                                {
                                    float s = (float)out_i16[i * channels + c];
                                    sum_squares[c] += s * s;
                                    sum_squares_total += s * s;
                                }
                            }

                            for (int ch = 0; ch < channels; ++ch)
                            {
                                double mean_square        = sum_squares[ch] / num_frames;
                                double rms                = sqrt(mean_square);
                                double normalized_rms     = rms / INT16_MAX;
                                double db                 = (normalized_rms > 0) ? 20 * log10(normalized_rms) : -100;
                                (*channel->level)[ch + 1] = db;
                            }

                            double mean_square_total    = sum_squares_total / (num_frames * channels);
                            double rms_total            = sqrt(mean_square_total);
                            double normalized_rms_total = rms_total / INT16_MAX;
                            double db_total             = (normalized_rms_total > 0) ? 20 * log10(normalized_rms_total) : -100;

                            (*channel->level)[0] = db_total;
                        }

                        SDL_PutAudioStreamData(stream, buffer, amount_to_feed);

                        channel->position += amount_to_feed;
                        total_needed -= amount_to_feed;
                    }

                    if (channel->position >= data->count)
                    {
                        if ((channel->state & TINI_AUDIO_TRANSPORT_LOOP) == TINI_AUDIO_TRANSPORT_LOOP)
                        {
                            channel->position = 0;
                            channel->in       = 0;
                            channel->out      = (total_frames / (double)spec->freq) * 1000 - channel->tail;
                        }
                        else
                        {
                            channel->state    = TINI_AUDIO_TRANSPORT_STOP;
                            channel->position = 0;

                            SDL_ClearAudioStream(stream);

                            break;
                        }
                    }
                    else
                    {
                        break;
                    }
                }
            }
        }
        break;

        case TINI_AUDIO_CHANNEL_MODE_SYNTH:
        {
            int frames_needed = additional_amount / bytes_per_frame;

            if (frames_needed <= 0)
            {
                return;
            }

            static float   *synth_float_buffer = NULL;
            static int16_t *synth_int16_buffer = NULL;

            static int float_buflen = 0;
            static int int16_buflen = 0;

            int total_samples = frames_needed * channels;

            if (total_samples > float_buflen)
            {
                float_buflen       = total_samples;
                synth_float_buffer = (float *)realloc(synth_float_buffer, float_buflen * sizeof(float));
            }

            if (total_samples > int16_buflen)
            {
                int16_buflen       = total_samples;
                synth_int16_buffer = (int16_t *)realloc(synth_int16_buffer, int16_buflen * sizeof(int16_t));
            }

            bool has_delay = channel->fx.delay_buffer && channel->fx.delay_mix > 0 && (channel->fx.delay_feedback > 0 || channel->fx.delay_time_ms > 0);

            float ms_per_frame = 1000 / (float)spec->freq;
            float volume       = mixer->volume * channel->volume * 127 * 100;

            for (int i = 0; i < frames_needed; i++)
            {
                float current_frame = (float)(channel->synth.frames_elapsed + i);
                float time          = current_frame / spec->freq;

                tini_audio_synth_envelope_update(&channel->synth, ms_per_frame);

                tini_audio_adsr_t adsr = tini_audio_synth_envelope_get_adsr(&channel->synth);
                float             gain = tini_audio_synth_envelope_get_gain(&channel->synth, adsr);

                if (!has_delay)
                {
                    if (adsr == TINI_AUDIO_ADSR_DONE)
                    {
                        channel->state = TINI_AUDIO_TRANSPORT_STOP;

                        for (int c = 0; c < channels; c++)
                        {
                            synth_float_buffer[i * channels + c] = 0;
                        }

                        continue;
                    }
                }

                float fraction_rep = 0;

                if (channel->synth.repeat_frequency > 0)
                {
                    float f = fmodf(time * channel->synth.repeat_frequency, 1);

                    fraction_rep = (f < 0) ? f + 1 : f;
                }

                float freq = channel->synth.frequency + fraction_rep * channel->synth.frequency_sweep_linear + fraction_rep * fraction_rep * channel->synth.frequency_sweep_quadratic;

                if (fraction_rep > channel->synth.frequency_jump1_offset)
                {
                    freq *= (1 + channel->synth.frequency_jump1_amount);
                }
                if (fraction_rep > channel->synth.frequency_jump2_offset)
                {
                    freq *= (1 + channel->synth.frequency_jump2_amount);
                }
                if (freq < 0)
                {
                    freq = 0;
                }

                if (channel->synth.vibrato_depth != 0)
                {
                    float vib = 1 - channel->synth.vibrato_depth * (0.5 - 0.5 * sinf(2 * SDL_PI_F * channel->synth.vibrato_frequency * time));

                    freq += vib;

                    if (freq < 0)
                    {
                        freq = 0;
                    }
                }

                if (channel->synth.tremolo_depth != 0)
                {
                    float trem_factor = 1 - channel->synth.tremolo_depth * (0.5 + 0.5 * cosf(2 * SDL_PI_F * channel->synth.tremolo_frequency * time));

                    gain *= trem_factor;

                    if (gain < 0)
                    {
                        gain = 0;
                    }
                }

                float base_samp = tini_audio_synth_waveform_sample(&channel->synth);

                float phase_inc = (2 * SDL_PI_F) * (freq / (float)spec->freq);

                channel->synth.phase += phase_inc;

                float sample_f = base_samp * gain * volume;

                float pan        = SDL_clamp(channel->pan / 127, -1, 1);
                float left_gain  = (1 - pan) / 2;
                float right_gain = (1 + pan) / 2;

                if (channels == 1)
                {
                    float mono = sample_f;

                    synth_float_buffer[i] = mono;
                }
                else if (channels >= 2)
                {
                    float left_samp  = sample_f * left_gain;
                    float right_samp = sample_f * right_gain;

                    synth_float_buffer[i * 2 + 0] = left_samp;
                    synth_float_buffer[i * 2 + 1] = right_samp;
                }
            }

            channel->synth.frames_elapsed += frames_needed;

            int total_frames  = channel->synth.frames_total;
            int current_frame = channel->synth.frames_elapsed;

            tini_audio_fx_apply_flange(&channel->fx, synth_float_buffer, channels, frames_needed, current_frame, total_frames);
            tini_audio_fx_apply_bcrush(&channel->fx, synth_float_buffer, channels, frames_needed, current_frame, total_frames);
            tini_audio_fx_apply_lopass(&channel->fx, synth_float_buffer, channels, frames_needed, current_frame, total_frames);
            tini_audio_fx_apply_hipass(&channel->fx, synth_float_buffer, channels, frames_needed, current_frame, total_frames);
            tini_audio_fx_apply_delay(&channel->fx, synth_float_buffer, channels, frames_needed, current_frame, total_frames);

            for (int i = 0; i < frames_needed * channels; i++)
            {
                float samp = synth_float_buffer[i];

                if (samp < -32768)
                {
                    samp = -32768;
                }

                if (samp > 32767)
                {
                    samp = 32767;
                }

                synth_int16_buffer[i] = (int16_t)samp;
            }

            SDL_PutAudioStreamData(stream, synth_int16_buffer, frames_needed * bytes_per_frame);

            double sum_squares[2]    = {0, 0};
            double sum_squares_total = 0;

            for (int i = 0; i < frames_needed; ++i)
            {
                float left_samp  = (float)synth_int16_buffer[i * 2 + 0];
                float right_samp = (float)synth_int16_buffer[i * 2 + 1];

                sum_squares[0] += left_samp * left_samp;
                sum_squares[1] += right_samp * right_samp;
            }

            sum_squares_total = sum_squares[0] + sum_squares[1];

            double mean_square_L = sum_squares[0] / frames_needed;
            double mean_square_R = sum_squares[1] / frames_needed;
            double mean_square_T = sum_squares_total / (frames_needed * 2);

            double rms_L = sqrt(mean_square_L);
            double rms_R = sqrt(mean_square_R);
            double rms_T = sqrt(mean_square_T);

            double norm_L = rms_L / INT16_MAX;
            double norm_R = rms_R / INT16_MAX;
            double norm_T = rms_T / INT16_MAX;

            double db_L = (norm_L > 0) ? 20 * log10(norm_L) : -100;
            double db_R = (norm_R > 0) ? 20 * log10(norm_R) : -100;
            double db_T = (norm_T > 0) ? 20 * log10(norm_T) : -100;

            (*channel->level)[0] = db_T;
            (*channel->level)[1] = db_L;
            (*channel->level)[2] = db_R;

            if (has_delay && db_T < -60)
            {
                channel->state = TINI_AUDIO_TRANSPORT_STOP;
            }
        }
        break;

        default:
        case TINI_AUDIO_CHANNEL_MODE_NONE: break;
    }
}
