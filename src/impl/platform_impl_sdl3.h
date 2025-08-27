#ifndef PLATFORM_IMPL_SDL3_H
#define PLATFORM_IMPL_SDL3_H

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct tini_app_platform_t tini_app_platform_t;

    tini_app_platform_t *platform_impl_sdl3_new(void *user_data);
    void                 platform_impl_sdl3_free(tini_app_platform_t *platform);

#ifdef __cplusplus
}
#endif

#endif  // PLATFORM_IMPL_SDL3_H
