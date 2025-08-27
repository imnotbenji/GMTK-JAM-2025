#ifndef AUDIO_IMPL_SDL3_H
#define AUDIO_IMPL_SDL3_H

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct tini_audio_ctx_t tini_audio_ctx_t;

    tini_audio_ctx_t *audio_impl_sdl3_new(void *user_data);
    void              audio_impl_sdl3_free(tini_audio_ctx_t *ctx);

#ifdef __cplusplus
}
#endif

#endif  // AUDIO_IMPL_SDL3_H
