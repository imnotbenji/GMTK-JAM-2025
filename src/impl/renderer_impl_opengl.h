#ifndef RENDERER_IMPL_OPENGL_H
#define RENDERER_IMPL_OPENGL_H

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct tini_gfx_ctx_t tini_gfx_ctx_t;

    tini_gfx_ctx_t *renderer_impl_opengl_new(void *user_data);
    void            renderer_impl_opengl_free(tini_gfx_ctx_t *ctx);

#ifdef __cplusplus
}
#endif

#endif  // RENDERER_IMPL_OPENGL_H
