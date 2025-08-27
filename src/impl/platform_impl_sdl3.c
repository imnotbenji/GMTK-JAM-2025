#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#include "SDL3/SDL_init.h"
#include "SDL3/SDL_metal.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include "SDL3/SDL_gamepad.h"
#include "SDL3/SDL_version.h"
#include "SDL3/SDL_scancode.h"
#include "SDL3/SDL_filesystem.h"

#include "tini_app.h"

#include "impl/platform_impl_sdl3.h"

typedef struct platform_impl_sdl3_keyboard_t
{
    bool prev[SDL_SCANCODE_COUNT];
    bool curr[SDL_SCANCODE_COUNT];
} platform_impl_sdl3_keyboard_t;

typedef struct platform_impl_sdl3_mouse_t
{
    tini_app_platform_mouse_button_t prev;
    tini_app_platform_mouse_button_t curr;

    float x;
    float y;
    float wheel;
    bool  moved;
} platform_impl_sdl3_mouse_t;

typedef struct platform_impl_sdl3_controller_t
{
    bool connected;

    SDL_Gamepad   *gamepad;
    SDL_Joystick  *joystick;
    SDL_JoystickID id;

    const char *name;
    uint16_t    vendor;
    uint16_t    product;
    uint16_t    version;

    size_t axis_count;
    size_t buttons_count;

    float prev_axis[TINI_CONTROLLER_AXIS_COUNT];
    float curr_axis[TINI_CONTROLLER_AXIS_COUNT];

    tini_app_platform_controller_button_t prev_button[TINI_CONTROLLER_BUTTON_COUNT];
    tini_app_platform_controller_button_t curr_button[TINI_CONTROLLER_BUTTON_COUNT];
} platform_impl_sdl3_controller_t;

typedef struct platform_impl_sdl3_input_t
{
    char   *input_ptr;
    char   *input_end;
    size_t *input_len;

    platform_impl_sdl3_mouse_t      mouse;
    platform_impl_sdl3_keyboard_t   keyboard;
    platform_impl_sdl3_controller_t controllers[TINI_APP_CONTROLLERS_COUNT];
} platform_impl_sdl3_input_t;

static tini_app_window_t          window            = NULL;
static tini_app_render_ctx_t      context           = NULL;
static tini_app_platform_t        sdl3_app_platform = {0};
static tini_app_renderer_t        renderer          = TINI_APP_RENDERER_NONE;
static platform_impl_sdl3_input_t input             = {0};

static void *platform_impl_sdl3_window_new(const tini_app_window_desc_t *desc);
static void *platform_impl_sdl3_context_new(const tini_app_window_desc_t *desc);
static void *platform_impl_sdl3_get_window(void);
static void *platform_impl_sdl3_get_context(void);
static void  platform_impl_sdl3_window_free(void);
static void  platform_impl_sdl3_context_free(void);

static void platform_impl_sdl3_quit(void);
static bool platform_impl_sdl3_poll_events(int *event, void **data);

static uint64_t platform_impl_sdl3_ticks(void);
static void     platform_impl_sdl3_delay(uint64_t ticks);

static const char *platform_impl_sdl3_get_base_path(void);
static void *(*platform_impl_sdl3_get_renderer_proc_address(void))(const char *fn);

static void platform_impl_sdl3_input_begin(char *ptr, size_t *len);
static void platform_impl_sdl3_input_end(void);

static void platform_impl_sdl3_display_get_dpi(float *dpi);
static void platform_impl_sdl3_display_get_size(int *width, int *height);
static void platform_impl_sdl3_display_get_position(int *x, int *y);

static void platform_impl_sdl3_window_swap(void);
static void platform_impl_sdl3_window_get_size(int *width, int *height);
static void platform_impl_sdl3_window_set_size(int width, int height);
static void platform_impl_sdl3_window_get_position(int *x, int *y);
static void platform_impl_sdl3_window_set_position(int x, int y);
static void platform_impl_sdl3_window_vsync(bool vsync);
static void platform_impl_sdl3_window_border(bool border);
static void platform_impl_sdl3_window_resizable(bool resizable);
static void platform_impl_sdl3_window_fullscreen(bool fullscreen);
static void platform_impl_sdl3_window_always_on_top(bool on_top);
static bool platform_impl_sdl3_window_is_active(void);
static bool platform_impl_sdl3_window_is_vsync(void);
static bool platform_impl_sdl3_window_is_fullscreen(void);

static void  platform_impl_sdl3_reset_input(void);
static void  platform_impl_sdl3_cache_input(void);
static bool  platform_impl_sdl3_input_key_up(tini_app_platform_keycode_t key);
static bool  platform_impl_sdl3_input_key_down(tini_app_platform_keycode_t key);
static bool  platform_impl_sdl3_input_key_press(tini_app_platform_keycode_t key);
static bool  platform_impl_sdl3_input_mouse_up(tini_app_platform_mouse_button_t button);
static bool  platform_impl_sdl3_input_mouse_down(tini_app_platform_mouse_button_t button);
static bool  platform_impl_sdl3_input_mouse_press(tini_app_platform_mouse_button_t button);
static float platform_impl_sdl3_input_mouse_wheel(void);
static void  platform_impl_sdl3_input_mouse_position(float *x, float *y);
static void  platform_impl_sdl3_input_mouse_warp(float x, float y);
static void  platform_impl_sdl3_input_mouse_show(bool show);
static bool  platform_impl_sdl3_input_mouse_moved(void);
static bool  platform_impl_sdl3_input_controller_button_up(int index, tini_app_platform_controller_button_t button);
static bool  platform_impl_sdl3_input_controller_button_down(int index, tini_app_platform_controller_button_t button);
static bool  platform_impl_sdl3_input_controller_button_press(int index, tini_app_platform_controller_button_t button);
static bool  platform_impl_sdl3_input_controller_axis_up(int index, tini_app_platform_controller_axis_t axis, float threshold);
static bool  platform_impl_sdl3_input_controller_axis_down(int index, tini_app_platform_controller_axis_t axis, float threshold);
static bool  platform_impl_sdl3_input_controller_axis_press(int index, tini_app_platform_controller_axis_t axis, float threshold);
static float platform_impl_sdl3_input_controller_axis_value(int index, tini_app_platform_controller_axis_t axis);
static float platform_impl_sdl3_input_controller_axis_vertical_value(int index, bool alt);
static float platform_impl_sdl3_input_controller_axis_horizontal_value(int index, bool alt);
static float platform_impl_sdl3_input_controller_trigger_left_value(int index);
static float platform_impl_sdl3_input_controller_trigger_right_value(int index);
static void  platform_impl_sdl3_input_controllers(bool *connected);

static inline SDL_Scancode      platform_impl_sdl3_tini_keycode_to_sdl_scancode(tini_app_platform_keycode_t key);
static inline uint8_t           platform_impl_sdl3_tini_mouse_button_to_sdl_mouse_button(tini_app_platform_mouse_button_t button);
static inline SDL_GamepadButton platform_impl_sdl3_tini_controller_button_to_sdl(tini_app_platform_controller_button_t button);
static inline SDL_GamepadAxis   platform_impl_sdl3_tini_controller_axis_to_sdl(tini_app_platform_controller_axis_t axis);

tini_app_platform_t *platform_impl_sdl3_new(void *user_data)
{
    sdl3_app_platform = (tini_app_platform_t){
        .window_new                       = platform_impl_sdl3_window_new,
        .context_new                      = platform_impl_sdl3_context_new,
        .get_window                       = platform_impl_sdl3_get_window,
        .get_context                      = platform_impl_sdl3_get_context,
        .window_free                      = platform_impl_sdl3_window_free,
        .context_free                     = platform_impl_sdl3_context_free,
        .quit                             = platform_impl_sdl3_quit,
        .poll_events                      = platform_impl_sdl3_poll_events,
        .ticks                            = platform_impl_sdl3_ticks,
        .delay                            = platform_impl_sdl3_delay,
        .get_base_path                    = platform_impl_sdl3_get_base_path,
        .get_renderer_proc_address        = platform_impl_sdl3_get_renderer_proc_address,
        .input_begin                      = platform_impl_sdl3_input_begin,
        .input_end                        = platform_impl_sdl3_input_end,
        .display_get_dpi                  = platform_impl_sdl3_display_get_dpi,
        .display_get_size                 = platform_impl_sdl3_display_get_size,
        .display_get_position             = platform_impl_sdl3_display_get_position,
        .window_swap                      = platform_impl_sdl3_window_swap,
        .window_get_size                  = platform_impl_sdl3_window_get_size,
        .window_set_size                  = platform_impl_sdl3_window_set_size,
        .window_get_position              = platform_impl_sdl3_window_get_position,
        .window_set_position              = platform_impl_sdl3_window_set_position,
        .window_vsync                     = platform_impl_sdl3_window_vsync,
        .window_border                    = platform_impl_sdl3_window_border,
        .window_resizable                 = platform_impl_sdl3_window_resizable,
        .window_fullscreen                = platform_impl_sdl3_window_fullscreen,
        .window_always_on_top             = platform_impl_sdl3_window_always_on_top,
        .window_is_active                 = platform_impl_sdl3_window_is_active,
        .window_is_vsync                  = platform_impl_sdl3_window_is_vsync,
        .window_is_fullscreen             = platform_impl_sdl3_window_is_fullscreen,
        .reset_input                      = platform_impl_sdl3_reset_input,
        .cache_input                      = platform_impl_sdl3_cache_input,
        .key_up                           = platform_impl_sdl3_input_key_up,
        .key_down                         = platform_impl_sdl3_input_key_down,
        .key_press                        = platform_impl_sdl3_input_key_press,
        .mouse_up                         = platform_impl_sdl3_input_mouse_up,
        .mouse_down                       = platform_impl_sdl3_input_mouse_down,
        .mouse_press                      = platform_impl_sdl3_input_mouse_press,
        .mouse_wheel                      = platform_impl_sdl3_input_mouse_wheel,
        .mouse_position                   = platform_impl_sdl3_input_mouse_position,
        .mouse_warp                       = platform_impl_sdl3_input_mouse_warp,
        .mouse_show                       = platform_impl_sdl3_input_mouse_show,
        .mouse_moved                      = platform_impl_sdl3_input_mouse_moved,
        .controller_button_up             = platform_impl_sdl3_input_controller_button_up,
        .controller_button_down           = platform_impl_sdl3_input_controller_button_down,
        .controller_button_press          = platform_impl_sdl3_input_controller_button_press,
        .controller_axis_up               = platform_impl_sdl3_input_controller_axis_up,
        .controller_axis_down             = platform_impl_sdl3_input_controller_axis_down,
        .controller_axis_press            = platform_impl_sdl3_input_controller_axis_press,
        .controller_axis_value            = platform_impl_sdl3_input_controller_axis_value,
        .controller_axis_vertical_value   = platform_impl_sdl3_input_controller_axis_vertical_value,
        .controller_axis_horizontal_value = platform_impl_sdl3_input_controller_axis_horizontal_value,
        .controller_trigger_left_value    = platform_impl_sdl3_input_controller_trigger_left_value,
        .controller_trigger_right_value   = platform_impl_sdl3_input_controller_trigger_right_value,
        .controllers                      = platform_impl_sdl3_input_controllers,
    };

    const char *name    = "SDL";
    const char *version = "3";

    char linked[32];
    char compiled[32];

    sprintf(linked, "%d", SDL_GetVersion());
    sprintf(compiled, "%d", SDL_VERSION);

    size_t name_len     = strlen(name) + 1;
    size_t version_len  = strlen(version) + 1;
    size_t linked_len   = strlen(linked) + 1;
    size_t compiled_len = strlen(compiled) + 1;

    sdl3_app_platform.info.name     = malloc(name_len);
    sdl3_app_platform.info.version  = malloc(version_len);
    sdl3_app_platform.info.linked   = malloc(linked_len);
    sdl3_app_platform.info.compiled = malloc(compiled_len);

    assert(sdl3_app_platform.info.name);
    assert(sdl3_app_platform.info.version);
    assert(sdl3_app_platform.info.linked);
    assert(sdl3_app_platform.info.compiled);

    memcpy((char *)sdl3_app_platform.info.name, name, name_len);
    memcpy((char *)sdl3_app_platform.info.version, version, version_len);
    memcpy((char *)sdl3_app_platform.info.linked, linked, linked_len);
    memcpy((char *)sdl3_app_platform.info.compiled, compiled, compiled_len);

    sdl3_app_platform.user_data = user_data;

    return &sdl3_app_platform;
}

void platform_impl_sdl3_free(tini_app_platform_t *platform)
{
    if (!platform)
    {
        return;
    }

    free((char *)platform->info.name);
    free((char *)platform->info.version);
    free((char *)platform->info.linked);
    free((char *)platform->info.compiled);

    platform->info.name     = NULL;
    platform->info.version  = NULL;
    platform->info.linked   = NULL;
    platform->info.compiled = NULL;
}

static void *platform_impl_sdl3_window_new(const tini_app_window_desc_t *desc)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD) != true)
    {
        printf("%s\n", SDL_GetError());
        return NULL;
    }

    SDL_WindowFlags flags  = 0x00u;
    SDL_WindowFlags driver = 0x00u;

    if (desc->flags & TINI_APP_FLAGS_HIGH_DPI)
    {
        flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    }

    if (desc->flags & TINI_APP_FLAGS_NO_BORDER)
    {
        flags |= SDL_WINDOW_BORDERLESS;
    }

    if (desc->flags & TINI_APP_FLAGS_RESIZABLE)
    {
        flags |= SDL_WINDOW_RESIZABLE;
    }

    if (desc->flags & TINI_APP_FLAGS_FULLSCREEN)
    {
        flags |= SDL_WINDOW_FULLSCREEN;
    }

    if (desc->flags & TINI_APP_FLAGS_TRANSPARENT)
    {
        flags |= SDL_WINDOW_TRANSPARENT;
    }

    switch (desc->renderer)
    {
        case TINI_APP_RENDERER_DIRECTX:
        case TINI_APP_RENDERER_SOFTWARE: break;

        case TINI_APP_RENDERER_METAL: driver = SDL_WINDOW_METAL; break;
        case TINI_APP_RENDERER_VULKAN: driver = SDL_WINDOW_VULKAN; break;

        case TINI_APP_RENDERER_OPENGL_ES:
        case TINI_APP_RENDERER_OPENGL_WEB:
        case TINI_APP_RENDERER_OPENGL_LEGACY:
        case TINI_APP_RENDERER_OPENGL_MODERN: driver = SDL_WINDOW_OPENGL; break;

        default:
        case TINI_APP_RENDERER_NONE: assert(false); break;
    }

    window = SDL_CreateWindow(desc->title, desc->width, desc->height, driver | flags);

    return window;
}

static void *platform_impl_sdl3_context_new(const tini_app_window_desc_t *desc)
{
    renderer = desc->renderer;

    switch (desc->renderer)
    {
        case TINI_APP_RENDERER_METAL:
        {
            SDL_MetalView view = SDL_Metal_CreateView(window);
            context            = SDL_Metal_GetLayer(view);
        }
        break;

        case TINI_APP_RENDERER_SOFTWARE:
        {
            context = NULL;
        }
        break;

        case TINI_APP_RENDERER_OPENGL_ES:
        case TINI_APP_RENDERER_OPENGL_WEB:
        {
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);

            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
            SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 2);

            context = SDL_GL_CreateContext(window);

            SDL_GL_MakeCurrent(window, context);
        }
        break;

        case TINI_APP_RENDERER_OPENGL_LEGACY:
        case TINI_APP_RENDERER_OPENGL_MODERN:
        {
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);

            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
            SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 2);

            context = SDL_GL_CreateContext(window);

            SDL_GL_MakeCurrent(window, context);
        }
        break;

        default:
        case TINI_APP_RENDERER_VULKAN:
        case TINI_APP_RENDERER_DIRECTX:
        case TINI_APP_RENDERER_NONE: assert(false); break;
    }

    return context;
}

static void *platform_impl_sdl3_get_window(void) { return window; }

static void *platform_impl_sdl3_get_context(void) { return context; }

static void platform_impl_sdl3_window_free(void)
{
    SDL_DestroyWindow(window);

    window = NULL;
}

static void platform_impl_sdl3_context_free(void)
{
    switch (renderer)
    {
        case TINI_APP_RENDERER_METAL:
        {
            SDL_Metal_DestroyView(context);
        }
        break;

        case TINI_APP_RENDERER_OPENGL_ES:
        case TINI_APP_RENDERER_OPENGL_WEB:
        case TINI_APP_RENDERER_OPENGL_LEGACY:
        case TINI_APP_RENDERER_OPENGL_MODERN:
        {
            SDL_GL_DestroyContext(context);
        }
        break;

        default:
        case TINI_APP_RENDERER_VULKAN:
        case TINI_APP_RENDERER_DIRECTX:
        case TINI_APP_RENDERER_SOFTWARE:
        case TINI_APP_RENDERER_NONE: assert(false); break;
    }

    context  = NULL;
    renderer = TINI_APP_RENDERER_NONE;
}

static void platform_impl_sdl3_quit(void) { SDL_Quit(); }

static bool platform_impl_sdl3_poll_events(int *event, void **data)
{
    static SDL_Event e;

    bool has_event = SDL_PollEvent(&e);

    switch (e.type)
    {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        {
            *event = TINI_APP_EVENT_QUIT;
        }
        break;

        case SDL_EVENT_WINDOW_RESIZED:
        {
            *event = TINI_APP_EVENT_RESIZE;
        }
        break;

        case SDL_EVENT_MOUSE_WHEEL:
        {
            input.mouse.wheel += e.wheel.y;
        }
        break;

        case SDL_EVENT_MOUSE_MOTION:
        {
            input.mouse.moved = true;
        }
        break;

        case SDL_EVENT_GAMEPAD_ADDED:
        {
            SDL_JoystickID id = e.gdevice.which;

            if (id == 0)
            {
                break;
            }

            for (int i = 0; i < TINI_APP_CONTROLLERS_COUNT; ++i)
            {
                platform_impl_sdl3_controller_t *controller = &input.controllers[i];

                if (!controller->connected)
                {
                    SDL_Gamepad  *gamepad  = SDL_OpenGamepad(id);
                    SDL_Joystick *joystick = SDL_GetGamepadJoystick(gamepad);

                    const char *name = SDL_GetGamepadName(gamepad);

                    uint16_t vendor  = SDL_GetGamepadVendor(gamepad);
                    uint16_t product = SDL_GetGamepadProduct(gamepad);
                    uint16_t version = SDL_GetGamepadProductVersion(gamepad);

                    int axis_count    = SDL_GetNumJoystickAxes(joystick);
                    int buttons_count = SDL_GetNumJoystickButtons(joystick);

                    input.controllers[i].connected     = true;
                    input.controllers[i].gamepad       = gamepad;
                    input.controllers[i].joystick      = joystick;
                    input.controllers[i].id            = id;
                    input.controllers[i].name          = name;
                    input.controllers[i].vendor        = vendor;
                    input.controllers[i].product       = product;
                    input.controllers[i].version       = version;
                    input.controllers[i].axis_count    = axis_count;
                    input.controllers[i].buttons_count = buttons_count;

                    break;
                }
            }
        }
        break;

        case SDL_EVENT_GAMEPAD_REMOVED:
        {
            SDL_JoystickID id = e.gdevice.which;

            for (int i = 0; i < TINI_APP_CONTROLLERS_COUNT; ++i)
            {
                platform_impl_sdl3_controller_t *controller = &input.controllers[i];

                if (controller->id == id)
                {
                    memset(controller, 0, sizeof(platform_impl_sdl3_controller_t));
                    SDL_CloseGamepad(controller->gamepad);

                    break;
                }
            }
        }
        break;

        case SDL_EVENT_KEY_DOWN:
        {
            if (input.input_ptr != NULL)
            {
                if (*input.input_len > 0 && e.key.scancode == SDL_SCANCODE_BACKSPACE)
                {
                    input.input_ptr[0] = 0;

                    --input.input_ptr;
                    --(*input.input_len);
                }
            }
        }
        break;

        case SDL_EVENT_TEXT_INPUT:
        {
            if (input.input_ptr != NULL)
            {
                const char *chars = e.text.text;

                while (*chars != 0)
                {
                    input.input_ptr[0] = *chars;

                    ++chars;
                    ++input.input_ptr;
                    ++(*input.input_len);
                }
            }
        }
        break;

        default: break;
    }

    *data = &e;

    return has_event;
}

static uint64_t platform_impl_sdl3_ticks(void) { return SDL_GetTicksNS(); }

static void platform_impl_sdl3_delay(uint64_t ticks) { return SDL_DelayNS(ticks); }

static const char *platform_impl_sdl3_get_base_path(void) { return SDL_GetBasePath(); }

static void *(*platform_impl_sdl3_get_renderer_proc_address(void))(const char *fn)
{
    switch (renderer)
    {
        case TINI_APP_RENDERER_OPENGL_ES:
        case TINI_APP_RENDERER_OPENGL_WEB:
        case TINI_APP_RENDERER_OPENGL_LEGACY:
        case TINI_APP_RENDERER_OPENGL_MODERN:
        {
            return (void *(*)(const char *))SDL_GL_GetProcAddress;
        }

        default: assert(false); return NULL;
    }
}

static void platform_impl_sdl3_input_begin(char *ptr, size_t *len)
{
    input.input_ptr = ptr;
    input.input_len = len;

    SDL_SetTextInputArea(window, NULL, 0);
    SDL_StartTextInput(window);
}

static void platform_impl_sdl3_input_end(void)
{
    input.input_ptr = NULL;
    input.input_len = NULL;

    SDL_StopTextInput(window);
}

static void platform_impl_sdl3_display_get_dpi(float *dpi)
{
    *dpi = SDL_GetWindowDisplayScale(window);
}

static void platform_impl_sdl3_display_get_size(int *width, int *height)
{
    SDL_Rect      bounds  = {0};
    SDL_DisplayID display = SDL_GetDisplayForWindow(window);

    SDL_GetDisplayUsableBounds(display, &bounds);

    *width  = bounds.w;
    *height = bounds.h;
}

static void platform_impl_sdl3_display_get_position(int *x, int *y)
{
    SDL_Rect      bounds  = {0};
    SDL_DisplayID display = SDL_GetDisplayForWindow(window);

    SDL_GetDisplayUsableBounds(display, &bounds);

    *x = bounds.x;
    *y = bounds.y;
}

static void platform_impl_sdl3_window_swap(void)
{
    switch (renderer)
    {
        case TINI_APP_RENDERER_OPENGL_ES:
        case TINI_APP_RENDERER_OPENGL_WEB:
        case TINI_APP_RENDERER_OPENGL_LEGACY:
        case TINI_APP_RENDERER_OPENGL_MODERN:
        {
            SDL_GL_SwapWindow(window);
        }
        break;

        default: assert(false); break;
    }
}

static void platform_impl_sdl3_window_get_size(int *width, int *height)
{
#ifdef __EMSCRIPTEN__
    EMSCRIPTEN_WEBGL_CONTEXT_HANDLE context = emscripten_webgl_get_current_context();
    emscripten_webgl_get_drawing_buffer_size(context, width, height);
#else
    SDL_GetWindowSizeInPixels(window, width, height);
#endif
}

static void platform_impl_sdl3_window_set_size(int width, int height) { SDL_SetWindowSize(window, width, height); }

static void platform_impl_sdl3_window_get_position(int *x, int *y) { SDL_GetWindowPosition(window, x, y); }

static void platform_impl_sdl3_window_set_position(int x, int y)
{
    if (x == TINI_APP_WINDOW_CENTERED)
    {
        x = SDL_WINDOWPOS_CENTERED;
    }

    if (y == TINI_APP_WINDOW_CENTERED)
    {
        y = SDL_WINDOWPOS_CENTERED;
    }

    SDL_SetWindowPosition(window, x, y);
}

static void platform_impl_sdl3_window_vsync(bool vsync)
{
    switch (renderer)
    {
        case TINI_APP_RENDERER_OPENGL_ES:
        case TINI_APP_RENDERER_OPENGL_WEB:
        case TINI_APP_RENDERER_OPENGL_LEGACY:
        case TINI_APP_RENDERER_OPENGL_MODERN:
        {
            if (vsync)
            {
                SDL_GL_SetSwapInterval(1);
            }
            else
            {
                SDL_GL_SetSwapInterval(0);
            }
        }
        break;

        default:
        {
        }
        break;
    }
}

static void platform_impl_sdl3_window_border(bool border)
{
    if (border)
    {
        SDL_SetWindowBordered(window, true);
    }
    else
    {
        SDL_SetWindowBordered(window, false);
    }
}

static void platform_impl_sdl3_window_resizable(bool resizable)
{
    if (resizable)
    {
        SDL_SetWindowResizable(window, true);
    }
    else
    {
        SDL_SetWindowResizable(window, false);
    }
}

static void platform_impl_sdl3_window_fullscreen(bool fullscreen)
{
    if (fullscreen)
    {
        SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN);
    }
    else
    {
        SDL_SetWindowFullscreen(window, false);
    }
}

static void platform_impl_sdl3_window_always_on_top(bool on_top)
{
    if (on_top)
    {
        SDL_SetWindowAlwaysOnTop(window, true);
    }
    else
    {
        SDL_SetWindowAlwaysOnTop(window, false);
    }
}

static bool platform_impl_sdl3_window_is_active(void)
{
    SDL_WindowFlags flags = SDL_GetWindowFlags(window);

    bool in_focus      = (flags & SDL_WINDOW_INPUT_FOCUS) != 0;
    bool not_minimized = (flags & SDL_WINDOW_MINIMIZED) == 0;

    return in_focus && not_minimized;
}

static bool platform_impl_sdl3_window_is_vsync(void)
{
    int interval = 0;

    SDL_GL_GetSwapInterval(&interval);

    return interval == 1;
}

static bool platform_impl_sdl3_window_is_fullscreen(void) { return (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == SDL_WINDOW_FULLSCREEN; }

static void platform_impl_sdl3_reset_input(void)
{
    memcpy(input.keyboard.prev, input.keyboard.curr, sizeof(bool) * SDL_SCANCODE_COUNT);

    input.mouse.prev  = input.mouse.curr;
    input.mouse.wheel = 0;
    input.mouse.moved = false;

    for (int i = 0; i < TINI_APP_CONTROLLERS_COUNT; ++i)
    {
        platform_impl_sdl3_controller_t *controller = &input.controllers[i];

        if (controller->connected)
        {
            memcpy(controller->prev_axis, controller->curr_axis, sizeof(int) * TINI_CONTROLLER_AXIS_COUNT);
            memcpy(controller->prev_button, controller->curr_button, sizeof(int) * TINI_CONTROLLER_BUTTON_COUNT);
        }
    }
}

static void platform_impl_sdl3_cache_input(void)
{
    memcpy(input.keyboard.curr, SDL_GetKeyboardState(NULL), sizeof(bool) * SDL_SCANCODE_COUNT);

    input.mouse.curr = SDL_GetMouseState(&input.mouse.x, &input.mouse.y);

    for (int i = 0; i < TINI_APP_CONTROLLERS_COUNT; ++i)
    {
        platform_impl_sdl3_controller_t *controller = &input.controllers[i];

        if (controller->connected)
        {
            for (int button = 0; button < controller->buttons_count; ++button)
            {
                controller->curr_button[button] = SDL_GetGamepadButton(controller->gamepad, (SDL_GamepadButton)button);
            }

            for (int axis = 0; axis < controller->axis_count; ++axis)
            {
                float value = SDL_GetGamepadAxis(controller->gamepad, (SDL_GamepadAxis)axis);

                if (value >= 0)
                {
                    value /= SDL_JOYSTICK_AXIS_MAX;
                }
                else
                {
                    value /= SDL_JOYSTICK_AXIS_MAX + 1;
                }

                controller->curr_axis[axis] = value;
            }
        }
    }
}

static bool platform_impl_sdl3_input_key_up(tini_app_platform_keycode_t key)
{
    SDL_Scancode scancode = platform_impl_sdl3_tini_keycode_to_sdl_scancode(key);

    return scancode != SDL_SCANCODE_UNKNOWN && !input.keyboard.curr[scancode] && input.keyboard.prev[scancode];
}

static bool platform_impl_sdl3_input_key_down(tini_app_platform_keycode_t key)
{
    SDL_Scancode scancode = platform_impl_sdl3_tini_keycode_to_sdl_scancode(key);

    return scancode != SDL_SCANCODE_UNKNOWN && input.keyboard.curr[scancode];
}

static bool platform_impl_sdl3_input_key_press(tini_app_platform_keycode_t key)
{
    SDL_Scancode scancode = platform_impl_sdl3_tini_keycode_to_sdl_scancode(key);

    return scancode != SDL_SCANCODE_UNKNOWN && input.keyboard.curr[scancode] && !input.keyboard.prev[scancode];
}

static bool platform_impl_sdl3_input_mouse_up(tini_app_platform_mouse_button_t button)
{
    uint8_t btn = platform_impl_sdl3_tini_mouse_button_to_sdl_mouse_button(button);

    if (btn == 0)
    {
        return false;
    }

    uint32_t mask = SDL_BUTTON_MASK(btn);

    return ((mask & input.mouse.curr) == 0) && ((mask & input.mouse.prev) != 0);
}

static bool platform_impl_sdl3_input_mouse_down(tini_app_platform_mouse_button_t button)
{
    uint8_t btn = platform_impl_sdl3_tini_mouse_button_to_sdl_mouse_button(button);

    if (btn == 0)
    {
        return false;
    }

    return (SDL_BUTTON_MASK(btn) & input.mouse.curr);
}

static bool platform_impl_sdl3_input_mouse_press(tini_app_platform_mouse_button_t button)
{
    uint8_t btn = platform_impl_sdl3_tini_mouse_button_to_sdl_mouse_button(button);

    if (btn == 0)
    {
        return false;
    }

    uint32_t mask = SDL_BUTTON_MASK(btn);

    return (mask & input.mouse.curr) && !(mask & input.mouse.prev);
}

static float platform_impl_sdl3_input_mouse_wheel(void)
{
    float value = input.mouse.wheel;

    return value;
}

static void platform_impl_sdl3_input_mouse_position(float *x, float *y)
{
    *x = input.mouse.x;
    *y = input.mouse.y;
}

static void platform_impl_sdl3_input_mouse_warp(float x, float y) { SDL_WarpMouseInWindow(window, x, y); }

static void platform_impl_sdl3_input_mouse_show(bool show)
{
    if (show)
    {
        SDL_ShowCursor();
    }
    else
    {
        SDL_HideCursor();
    }
}

static bool platform_impl_sdl3_input_mouse_moved(void) { return input.mouse.moved; }

static bool platform_impl_sdl3_input_controller_button_up(int index, tini_app_platform_controller_button_t button)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return false;
    }

    SDL_GamepadButton btn = platform_impl_sdl3_tini_controller_button_to_sdl(button);

    if (btn == SDL_GAMEPAD_BUTTON_INVALID)
    {
        return false;
    }

    return !controller.curr_button[btn] && controller.prev_button[btn];
}

static bool platform_impl_sdl3_input_controller_button_down(int index, tini_app_platform_controller_button_t button)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return false;
    }

    SDL_GamepadButton btn = platform_impl_sdl3_tini_controller_button_to_sdl(button);

    if (btn == SDL_GAMEPAD_BUTTON_INVALID)
    {
        return false;
    }

    return controller.curr_button[btn];
}

static bool platform_impl_sdl3_input_controller_button_press(int index, tini_app_platform_controller_button_t button)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return false;
    }

    SDL_GamepadButton btn = platform_impl_sdl3_tini_controller_button_to_sdl(button);

    if (btn == SDL_GAMEPAD_BUTTON_INVALID)
    {
        return false;
    }

    return controller.curr_button[btn] && !controller.prev_button[btn];
}

static bool platform_impl_sdl3_input_controller_axis_up(int index, tini_app_platform_controller_axis_t axis, float threshold)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return false;
    }

    SDL_GamepadAxis a = platform_impl_sdl3_tini_controller_axis_to_sdl(axis);

    if (a == SDL_GAMEPAD_AXIS_INVALID)
    {
        return false;
    }

    return fabsf(controller.curr_axis[a]) < threshold && fabsf(controller.prev_axis[a]) >= threshold;
}

static bool platform_impl_sdl3_input_controller_axis_down(int index, tini_app_platform_controller_axis_t axis, float threshold)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return false;
    }

    SDL_GamepadAxis a = platform_impl_sdl3_tini_controller_axis_to_sdl(axis);

    if (a == SDL_GAMEPAD_AXIS_INVALID)
    {
        return false;
    }

    return fabsf(controller.curr_axis[a]) >= threshold;
}

static bool platform_impl_sdl3_input_controller_axis_press(int index, tini_app_platform_controller_axis_t axis, float threshold)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return false;
    }

    SDL_GamepadAxis a = platform_impl_sdl3_tini_controller_axis_to_sdl(axis);

    if (a == SDL_GAMEPAD_AXIS_INVALID)
    {
        return false;
    }

    return fabsf(controller.curr_axis[a]) >= threshold && fabsf(controller.prev_axis[a]) < threshold;
}

static float platform_impl_sdl3_input_controller_axis_value(int index, tini_app_platform_controller_axis_t axis)
{
    platform_impl_sdl3_controller_t controller = input.controllers[index];

    if (index < 0 || !controller.connected)
    {
        return 0;
    }

    SDL_GamepadAxis a = platform_impl_sdl3_tini_controller_axis_to_sdl(axis);

    if (a == SDL_GAMEPAD_AXIS_INVALID)
    {
        return 0;
    }

    float value = SDL_GetGamepadAxis(input.controllers[index].gamepad, a);

    if (value >= 0)
    {
        value /= SDL_JOYSTICK_AXIS_MAX;
    }
    else
    {
        value /= SDL_JOYSTICK_AXIS_MAX + 1;
    }

    return value;
}

static float platform_impl_sdl3_input_controller_axis_vertical_value(int index, bool alt)
{
    float value = platform_impl_sdl3_input_controller_axis_value(index, alt ? TINI_CONTROLLER_AXIS_RIGHT_X : TINI_CONTROLLER_AXIS_LEFT_X);

    return value;
}

static float platform_impl_sdl3_input_controller_axis_horizontal_value(int index, bool alt)
{
    float value = platform_impl_sdl3_input_controller_axis_value(index, alt ? TINI_CONTROLLER_AXIS_RIGHT_Y : TINI_CONTROLLER_AXIS_LEFT_Y);

    return value;
}

static float platform_impl_sdl3_input_controller_trigger_left_value(int index)
{
    float value = platform_impl_sdl3_input_controller_axis_value(index, TINI_CONTROLLER_TRIGGER_LEFT);

    return value;
}

static float platform_impl_sdl3_input_controller_trigger_right_value(int index)
{
    float value = platform_impl_sdl3_input_controller_axis_value(index, TINI_CONTROLLER_TRIGGER_RIGHT);

    return value;
}

static void platform_impl_sdl3_input_controllers(bool *connected)
{
    TINI_ASSERT(connected);

    for (int i = 0; i < TINI_APP_CONTROLLERS_COUNT; ++i)
    {
        connected[i] = input.controllers[i].connected;
    }
}

static inline SDL_Scancode platform_impl_sdl3_tini_keycode_to_sdl_scancode(tini_app_platform_keycode_t key)
{
    switch (key)
    {
        case TINI_KEYCODE_A: return SDL_SCANCODE_A;
        case TINI_KEYCODE_B: return SDL_SCANCODE_B;
        case TINI_KEYCODE_C: return SDL_SCANCODE_C;
        case TINI_KEYCODE_D: return SDL_SCANCODE_D;
        case TINI_KEYCODE_E: return SDL_SCANCODE_E;
        case TINI_KEYCODE_F: return SDL_SCANCODE_F;
        case TINI_KEYCODE_G: return SDL_SCANCODE_G;
        case TINI_KEYCODE_H: return SDL_SCANCODE_H;
        case TINI_KEYCODE_I: return SDL_SCANCODE_I;
        case TINI_KEYCODE_J: return SDL_SCANCODE_J;
        case TINI_KEYCODE_K: return SDL_SCANCODE_K;
        case TINI_KEYCODE_L: return SDL_SCANCODE_L;
        case TINI_KEYCODE_M: return SDL_SCANCODE_M;
        case TINI_KEYCODE_N: return SDL_SCANCODE_N;
        case TINI_KEYCODE_O: return SDL_SCANCODE_O;
        case TINI_KEYCODE_P: return SDL_SCANCODE_P;
        case TINI_KEYCODE_Q: return SDL_SCANCODE_Q;
        case TINI_KEYCODE_R: return SDL_SCANCODE_R;
        case TINI_KEYCODE_S: return SDL_SCANCODE_S;
        case TINI_KEYCODE_T: return SDL_SCANCODE_T;
        case TINI_KEYCODE_U: return SDL_SCANCODE_U;
        case TINI_KEYCODE_V: return SDL_SCANCODE_V;
        case TINI_KEYCODE_W: return SDL_SCANCODE_W;
        case TINI_KEYCODE_X: return SDL_SCANCODE_X;
        case TINI_KEYCODE_Y: return SDL_SCANCODE_Y;
        case TINI_KEYCODE_Z: return SDL_SCANCODE_Z;

        case TINI_KEYCODE_1: return SDL_SCANCODE_1;
        case TINI_KEYCODE_2: return SDL_SCANCODE_2;
        case TINI_KEYCODE_3: return SDL_SCANCODE_3;
        case TINI_KEYCODE_4: return SDL_SCANCODE_4;
        case TINI_KEYCODE_5: return SDL_SCANCODE_5;
        case TINI_KEYCODE_6: return SDL_SCANCODE_6;
        case TINI_KEYCODE_7: return SDL_SCANCODE_7;
        case TINI_KEYCODE_8: return SDL_SCANCODE_8;
        case TINI_KEYCODE_9: return SDL_SCANCODE_9;
        case TINI_KEYCODE_0: return SDL_SCANCODE_0;

        case TINI_KEYCODE_ENTER: return SDL_SCANCODE_RETURN;
        case TINI_KEYCODE_ESCAPE: return SDL_SCANCODE_ESCAPE;
        case TINI_KEYCODE_BACKSPACE: return SDL_SCANCODE_BACKSPACE;
        case TINI_KEYCODE_TAB: return SDL_SCANCODE_TAB;
        case TINI_KEYCODE_SPACE: return SDL_SCANCODE_SPACE;
        case TINI_KEYCODE_MINUS: return SDL_SCANCODE_MINUS;
        case TINI_KEYCODE_EQUAL: return SDL_SCANCODE_EQUALS;
        case TINI_KEYCODE_LEFT_BRACKET: return SDL_SCANCODE_LEFTBRACKET;
        case TINI_KEYCODE_RIGHT_BRACKET: return SDL_SCANCODE_RIGHTBRACKET;
        case TINI_KEYCODE_BACKSLASH: return SDL_SCANCODE_BACKSLASH;
        case TINI_KEYCODE_SEMICOLON: return SDL_SCANCODE_SEMICOLON;
        case TINI_KEYCODE_APOSTROPHE: return SDL_SCANCODE_APOSTROPHE;
        case TINI_KEYCODE_TILDE: return SDL_SCANCODE_GRAVE;
        case TINI_KEYCODE_COMMA: return SDL_SCANCODE_COMMA;
        case TINI_KEYCODE_PERIOD: return SDL_SCANCODE_PERIOD;
        case TINI_KEYCODE_FORWARDSLASH: return SDL_SCANCODE_SLASH;

        case TINI_KEYCODE_CAPSLOCK: return SDL_SCANCODE_CAPSLOCK;

        case TINI_KEYCODE_F1: return SDL_SCANCODE_F1;
        case TINI_KEYCODE_F2: return SDL_SCANCODE_F2;
        case TINI_KEYCODE_F3: return SDL_SCANCODE_F3;
        case TINI_KEYCODE_F4: return SDL_SCANCODE_F4;
        case TINI_KEYCODE_F5: return SDL_SCANCODE_F5;
        case TINI_KEYCODE_F6: return SDL_SCANCODE_F6;
        case TINI_KEYCODE_F7: return SDL_SCANCODE_F7;
        case TINI_KEYCODE_F8: return SDL_SCANCODE_F8;
        case TINI_KEYCODE_F9: return SDL_SCANCODE_F9;
        case TINI_KEYCODE_F10: return SDL_SCANCODE_F10;
        case TINI_KEYCODE_F11: return SDL_SCANCODE_F11;
        case TINI_KEYCODE_F12: return SDL_SCANCODE_F12;

        case TINI_KEYCODE_INSERT: return SDL_SCANCODE_INSERT;
        case TINI_KEYCODE_HOME: return SDL_SCANCODE_HOME;
        case TINI_KEYCODE_DELETE: return SDL_SCANCODE_DELETE;
        case TINI_KEYCODE_END: return SDL_SCANCODE_END;
        case TINI_KEYCODE_RIGHT: return SDL_SCANCODE_RIGHT;
        case TINI_KEYCODE_LEFT: return SDL_SCANCODE_LEFT;
        case TINI_KEYCODE_DOWN: return SDL_SCANCODE_DOWN;
        case TINI_KEYCODE_UP: return SDL_SCANCODE_UP;

        case TINI_KEYCODE_LEFTCONTROL: return SDL_SCANCODE_LCTRL;
        case TINI_KEYCODE_LEFTSHIFT: return SDL_SCANCODE_LSHIFT;
        case TINI_KEYCODE_LEFTALT: return SDL_SCANCODE_LALT;
        case TINI_KEYCODE_LEFTOS: return SDL_SCANCODE_LGUI;
        case TINI_KEYCODE_RIGHTCONTROL: return SDL_SCANCODE_RCTRL;
        case TINI_KEYCODE_RIGHTSHIFT: return SDL_SCANCODE_RSHIFT;
        case TINI_KEYCODE_RIGHTALT: return SDL_SCANCODE_RALT;
        case TINI_KEYCODE_RIGHTOS: return SDL_SCANCODE_RGUI;

        default: return SDL_SCANCODE_UNKNOWN;
    }
}

static inline uint8_t platform_impl_sdl3_tini_mouse_button_to_sdl_mouse_button(tini_app_platform_mouse_button_t button)
{
    switch (button)
    {
        case TINI_MOUSE_BUTTON_LEFT: return SDL_BUTTON_LEFT;
        case TINI_MOUSE_BUTTON_MIDDLE: return SDL_BUTTON_MIDDLE;
        case TINI_MOUSE_BUTTON_RIGHT: return SDL_BUTTON_RIGHT;

        default: return 0;
    }
}

static inline SDL_GamepadButton platform_impl_sdl3_tini_controller_button_to_sdl(tini_app_platform_controller_button_t button)
{
    switch (button)
    {
        case TINI_CONTROLLER_BUTTON_A: return SDL_GAMEPAD_BUTTON_SOUTH;
        case TINI_CONTROLLER_BUTTON_B: return SDL_GAMEPAD_BUTTON_EAST;
        case TINI_CONTROLLER_BUTTON_X: return SDL_GAMEPAD_BUTTON_WEST;
        case TINI_CONTROLLER_BUTTON_Y: return SDL_GAMEPAD_BUTTON_NORTH;
        case TINI_CONTROLLER_BUTTON_BACK: return SDL_GAMEPAD_BUTTON_BACK;
        case TINI_CONTROLLER_BUTTON_SELECT: return SDL_GAMEPAD_BUTTON_GUIDE;
        case TINI_CONTROLLER_BUTTON_START: return SDL_GAMEPAD_BUTTON_START;
        case TINI_CONTROLLER_BUTTON_LEFTSTICK: return SDL_GAMEPAD_BUTTON_LEFT_STICK;
        case TINI_CONTROLLER_BUTTON_RIGHTSTICK: return SDL_GAMEPAD_BUTTON_RIGHT_STICK;
        case TINI_CONTROLLER_BUTTON_LEFTSHOULDER: return SDL_GAMEPAD_BUTTON_LEFT_SHOULDER;
        case TINI_CONTROLLER_BUTTON_RIGHTSHOULDER: return SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;
        case TINI_CONTROLLER_BUTTON_UP: return SDL_GAMEPAD_BUTTON_DPAD_UP;
        case TINI_CONTROLLER_BUTTON_DOWN: return SDL_GAMEPAD_BUTTON_DPAD_DOWN;
        case TINI_CONTROLLER_BUTTON_LEFT: return SDL_GAMEPAD_BUTTON_DPAD_LEFT;
        case TINI_CONTROLLER_BUTTON_RIGHT: return SDL_GAMEPAD_BUTTON_DPAD_RIGHT;

        default: return SDL_GAMEPAD_BUTTON_INVALID;
    }
}

static inline SDL_GamepadAxis platform_impl_sdl3_tini_controller_axis_to_sdl(tini_app_platform_controller_axis_t axis)
{
    switch (axis)
    {
        case TINI_CONTROLLER_AXIS_LEFT_X: return SDL_GAMEPAD_AXIS_LEFTX;
        case TINI_CONTROLLER_AXIS_LEFT_Y: return SDL_GAMEPAD_AXIS_LEFTY;
        case TINI_CONTROLLER_AXIS_RIGHT_X: return SDL_GAMEPAD_AXIS_RIGHTX;
        case TINI_CONTROLLER_AXIS_RIGHT_Y: return SDL_GAMEPAD_AXIS_RIGHTY;
        case TINI_CONTROLLER_TRIGGER_LEFT: return SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
        case TINI_CONTROLLER_TRIGGER_RIGHT: return SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
        default: return SDL_GAMEPAD_AXIS_INVALID;
    }
}
