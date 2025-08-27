#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef DEBUG
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#endif

#include "cglm/cam.h"
#include "cglm/mat4.h"
#include "cglm/vec2.h"
#include "cglm/vec3.h"
#include "cglm/util.h"

#include "cJSON.h"

#define STB_INCLUDE_IMPLEMENTATION
#define STB_INCLUDE_LINE_GLSL
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_include.h"
#include "stb_image.h"

#ifdef DEBUG
#define TINI_LEAK_IMPL
#include "tini_leak.h"
#endif

#ifdef DEBUG
#define TINI_ASSERT(x) assert(x)
#else
#define TINI_ASSERT(x)
#endif

#ifdef TINI_MALLOC
#undef TINI_MALLOC
#endif
#ifdef TINI_CALLOC
#undef TINI_CALLOC
#endif
#ifdef TINI_REALLOC
#undef TINI_REALLOC
#endif
#ifdef TINI_FREE
#undef TINI_FREE
#endif

#ifdef DEBUG
#define TINI_MALLOC(size)       tini_leak_malloc_impl(size, __FILE__, __LINE__)
#define TINI_CALLOC(num, size)  tini_leak_calloc_impl(num* size, __FILE__, __LINE__)
#define TINI_REALLOC(ptr, size) tini_leak_realloc_impl(ptr, size, __FILE__, __LINE__)
#define TINI_FREE(ptr)          tini_leak_free(ptr)
#else
#define TINI_MALLOC(size)       malloc(size)
#define TINI_CALLOC(num, size)  calloc(num, size)
#define TINI_REALLOC(ptr, size) realloc(ptr, size)
#define TINI_FREE(ptr)          free(ptr)
#endif

#define MALLOC      TINI_MALLOC
#define CALLOC      TINI_CALLOC
#define REALLOC     TINI_REALLOC
#define FREE        TINI_FREE

#define INIT_FN     void
#define SHUTDOWN_FN void
#define EVENTS_FN   int width, int height
#define UPDATE_FN   double dt, double total
#define INPUTS_FN   double dt, double total
#define RENDER_FN   double dt, double total, double alpha

#define INIT_ARGS
#define SHUTDOWN_ARGS
#define EVENTS_ARGS width, height
#define UPDATE_ARGS dt, total
#define INPUTS_ARGS dt, total
#define RENDER_ARGS dt, total, alpha

#define TINI_3D_IMPL
#define TINI_DB_IMPL
#define TINI_DB_MAX_SIZE (0x7ffff)
#define TINI_DB_MIN_SIZE (128)
#define TINI_FS_IMPL
#define TINI_ID_IMPL
#define TINI_KB_IMPL
#define TINI_RT_IMPL
#define TINI_UI_IMPL
#define TINI_APP_IMPL
#define TINI_BVH_IMPL
#define TINI_GFX_IMPL
#define TINI_MEM_IMPL
#define TINI_SET_IMPL
#define TINI_FONT_IMPL
#define TINI_ASSET_IMPL
#define TINI_ATLAS_IMPL
#define TINI_AUDIO_IMPL
#define TINI_BATCH_IMPL
#define TINI_BATCH_INDEX_SIZE (32)
#define TINI_SCENE_IMPL
#include "tini_3d.h"
#include "tini_db.h"
#include "tini_id.h"
#include "tini_kb.h"
#include "tini_rt.h"
#include "tini_ui.h"
#include "tini_app.h"
#include "tini_bvh.h"
#include "tini_gfx.h"
#include "tini_mem.h"
#include "tini_set.h"
#include "tini_font.h"
#include "tini_asset.h"
#include "tini_atlas.h"
#include "tini_audio.h"
#include "tini_batch.h"
#include "tini_color.h"
#include "tini_scene.h"

#include "impl/audio_impl_sdl3.h"
#include "impl/platform_impl_sdl3.h"
#include "impl/renderer_impl_opengl.h"

#include "app/context.h"
#include "app/constants.h"

#include "menu/context.h"
#include "menu/routines.h"

#include "game/context.h"
#include "game/utils.h"
#include "game/frustum.h"
#include "game/routines.h"
#include "game/systems.h"
#include "game/factory.h"
#include "game/constants.h"
#include "game/components.h"

#include "tutorial/context.h"

#ifdef DEBUG
#include "debug/imgui.h"
#include "debug/icons.h"
#endif

#include "debug/profile.h"

#ifdef DEBUG
static const ImVec2 IMVEC2_ZERO   = {0};
static const ImVec4 IMVEC4_WHITE  = {1, 1, 1, 1};
static const ImVec4 IMVEC4_BLACK  = {0, 0, 0, 1};
static const ImVec4 IMVEC4_RED    = {1, 0, 0, 1};
static const ImVec4 IMVEC4_GREEN  = {0, 1, 0, 1};
static const ImVec4 IMVEC4_YELLOW = {1, 1, 0, 1};
#endif

#ifdef DEBUG
static dbg_ctx_t dbg = {0};
#endif

static app_ctx_t   app   = {0};
static gfx_ctx_t   gfx   = {0};
static audio_ctx_t audio = {0};
static struct
{
    menu_ctx_t curr;
    menu_ctx_t prev;
} menu = {0};
static struct
{
    game_ctx_t curr;
    game_ctx_t prev;
} game                         = {0};
static tutorial_ctx_t tutorial = {0};

static ctx_t ctx = {
    .app      = &app,
    .gfx      = &gfx,
    .audio    = &audio,
    .menu     = &menu.curr,
    .game     = &game.curr,
    .tutorial = &tutorial,
};

static int  app_init(const tini_app_window_desc_t* desc);
static int  app_exit(void);
static void app_events(tini_app_event_t event, void* data);
static void app_update(double dt, double total);
static void app_inputs(double dt, double total);
static void app_render(double dt, double total, double alpha);
static void app_new_frame(void);
static void app_end_frame(void);

void preload_scene_init(void* data);
void preload_scene_exit(void* data);
void preload_scene_events(int event, void* data);
void preload_scene_update(double dt, double total, void* data);
void preload_scene_inputs(double dt, double total, void* data);
void preload_scene_render(double dt, double total, double alpha, void* data);

static void preload_init_atlas(tini_atlas_t* atlas);

static bool asset_load_fonts(const char* filename, const char* filepath, void** out, void* data);
static bool asset_load_shaders(const char* filename, const char* filepath, void** out, void* data);
static bool asset_load_textures(const char* filename, const char* filepath, void** out, void* data);
static bool asset_load_models(const char* filename, const char* filepath, void** out, void* data);
static bool asset_load_sounds(const char* filename, const char* filepath, void** out, void* data);
static void asset_free_fonts(void** font, void* data);
static void asset_free_shaders(void** shader, void* data);
static void asset_free_textures(void** texture, void* data);
static void asset_free_models(void** model, void* data);
static void asset_free_sounds(void** sound, void* data);

void offload_scene_init(void* data);
void offload_scene_exit(void* data);
void offload_scene_events(int event, void* data);
void offload_scene_update(double dt, double total, void* data);
void offload_scene_inputs(double dt, double total, void* data);
void offload_scene_render(double dt, double total, double alpha, void* data);

void menu_scene_init(void* data);
void menu_scene_exit(void* data);
void menu_scene_events(int event, void* data);
void menu_scene_update(double dt, double total, void* data);
void menu_scene_inputs(double dt, double total, void* data);
void menu_scene_render(double dt, double total, double alpha, void* data);

void game_scene_init(void* data);
void game_scene_exit(void* data);
void game_scene_events(int event, void* data);
void game_scene_update(double dt, double total, void* data);
void game_scene_inputs(double dt, double total, void* data);
void game_scene_render(double dt, double total, double alpha, void* data);

void tutorial_scene_init(void* data);
void tutorial_scene_exit(void* data);
void tutorial_scene_events(int event, void* data);
void tutorial_scene_update(double dt, double total, void* data);
void tutorial_scene_inputs(double dt, double total, void* data);
void tutorial_scene_render(double dt, double total, double alpha, void* data);

void credits_scene_init(void* data);
void credits_scene_exit(void* data);
void credits_scene_events(int event, void* data);
void credits_scene_update(double dt, double total, void* data);
void credits_scene_inputs(double dt, double total, void* data);
void credits_scene_render(double dt, double total, double alpha, void* data);

#ifdef DEBUG
static void debug_render_gui_menubar(void);
static void debug_render_gui_viewport(void);
static void debug_render_gui_rendering(void);
static void debug_render_gui_rendering_pass(const tini_gfx_pass_t* pass, bool* skip);
static void debug_render_gui_performance(const char* name, size_t len, ptrdiff_t ptr, const float* prev, float lower, float upper);
static void debug_render_gui_application(void);
#endif

typedef enum
{
    MODEL_RENDER_PASS_WATER,
    MODEL_RENDER_PASS_CLOUD,
    MODEL_RENDER_PASS_DAMAGE,
    MODEL_RENDER_PASS_INVENTORY,
    MODEL_RENDER_PASS_SHADOW,
    MODEL_RENDER_PASS_GEOMETRY,
} model_render_pass_type_t;

static void model_render(model_render_pass_type_t pass, const tini_3d_model_t* model, const vec3* tints, const uint32_t* materials, const tini_3d_transform_t* transforms, size_t count);
static void model_node_render(
    model_render_pass_type_t pass, const tini_3d_model_t* model, const tini_3d_model_node_t* node, const vec3* tints, const uint32_t* materials, const mat4* transform, size_t count
);

static void model_render(model_render_pass_type_t pass, const tini_3d_model_t* model, const vec3* tints, const uint32_t* materials, const tini_3d_transform_t* transforms, size_t count)
{
    PROFILE_IN(__FUNCTION__);

    mat4* world = (mat4*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(mat4));

    for (int i = 0; i < count; ++i)
    {
        glm_mat4_identity(world[i]);
        tini_3d_transform_to_mat4(&transforms[i], world[i]);
    }

    for (int i = 0; i < model->children_count; ++i)
    {
        model_node_render(pass, model, &model->children[i], tints, materials, world, count);
    }

    PROFILE_EX;
}

static void model_node_render(
    model_render_pass_type_t pass, const tini_3d_model_t* model, const tini_3d_model_node_t* node, const vec3* tints, const uint32_t* materials, const mat4* transforms, size_t count
)
{
    PROFILE_IN(__FUNCTION__);

    mat4  node_transform;
    mat4* world_transforms = (mat4*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(mat4));

    size_t size = 4 * sizeof(float);

    memcpy(node_transform[0], node->transform + 0, size);
    memcpy(node_transform[1], node->transform + 4, size);
    memcpy(node_transform[2], node->transform + 8, size);
    memcpy(node_transform[3], node->transform + 12, size);

    for (int i = 0; i < count; ++i)
    {
        glm_mat4_mul((vec4*)transforms[i], node_transform, world_transforms[i]);
    }

    for (int i = 0; i < node->children_count; ++i)
    {
        model_node_render(pass, model, &node->children[i], tints, materials, world_transforms, count);
    }

    for (int i = 0; i < node->meshes_count; ++i)
    {
        tini_3d_model_mesh_t*    mesh     = node->meshes[i];
        tini_3d_material_index_t index    = node->material_indices[i];
        tini_3d_model_texture_t  texture  = index;
        tini_3d_model_material_t material = {0};

        if (index == TINI_3D_MATERIAL_INDEX_NULL)
        {
            texture = TINI_GFX_INVALID_HANDLE;

            material.albedo.r = 0.7;
            material.albedo.g = 0.7;
            material.albedo.b = 0.8;

            material.metallic  = 0.5;
            material.roughness = 0.5;
        }
        else
        {
            material = model->materials[index];
        }

        switch (pass)
        {
            case MODEL_RENDER_PASS_GEOMETRY:
            {
                gfx.passes.deferred.geometry.textures       = model->textures;
                gfx.passes.deferred.geometry.textures_count = model->materials_count;

                tini_gfx_pass_begin(&gfx.passes.deferred.geometry);
                tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.deferred.geometry.data, "u_roughness", material.roughness);
                tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.deferred.geometry.data, "u_metallic", material.metallic);
                tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.geometry.data, "u_albedo", material.albedo.rgb);
                tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.geometry.data, "u_texture", texture);
            }
            break;

            case MODEL_RENDER_PASS_INVENTORY:
            {
                gfx.passes.forward.inventory.textures       = model->textures;
                gfx.passes.forward.inventory.textures_count = model->materials_count;

                tini_gfx_pass_begin(&gfx.passes.forward.inventory);
                tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.inventory.data, "u_roughness", material.roughness);
                tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.inventory.data, "u_metallic", material.metallic);
                tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.inventory.data, "u_albedo", material.albedo.rgb);
                tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.forward.inventory.data, "u_texture", texture);
            }
            break;

            default:
            case MODEL_RENDER_PASS_WATER:
            case MODEL_RENDER_PASS_DAMAGE:
            case MODEL_RENDER_PASS_SHADOW: break;
        }

        tini_gfx_vertex_pipeline_bind(mesh);

        if (count > 0)
        {
            tini_gfx_vertex_pipeline_instance_buffer_update_attribute(mesh, 0, 0x00, count, (vec3*)tints);
            tini_gfx_vertex_pipeline_instance_buffer_update_attribute(mesh, 1, 0x00, count, (uint32_t*)materials);
            tini_gfx_vertex_pipeline_instance_buffer_update_attribute(mesh, 2, 0x00, count, world_transforms);

            if (mesh->instances_data_dirty)
            {
                mesh->instances_data_dirty = false;

                tini_gfx_vertex_pipeline_instance_buffer_update(mesh, 0x00, count, mesh->instances_data);
            }
        }

        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .indexed =
                {
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_LIST,
                    .index_count    = mesh->index_count,
                    .index_stride   = mesh->index_buffer_stride,
                    .instance_count = count,
                    .instanced      = true,
                },
            .mode = TINI_GFX_DRAW_MODE_INDEXED,
        });
    }

    PROFILE_EX;
}

static int app_init(const tini_app_window_desc_t* desc)
{
#ifdef DEBUG
    if (debug_profile_init() != 0)
    {
        return TINI_APP_EXIT_FAILURE;
    }

    tini_leak_begin();
#endif

    app.audio    = audio_impl_sdl3_new(NULL);
    app.graphics = renderer_impl_opengl_new(tini_app_platform_get_renderer_proc_address());

    tini_audio_ctx_bind(app.audio);
    tini_gfx_ctx_bind(app.graphics);

    printf("\n");
    printf("★ Application Window (%s %s)\n", app.platform->info.name, app.platform->info.version);
    printf("  Linked version  \t%s\n", app.platform->info.linked);
    printf("  Compiled version\t%s\n\n", app.platform->info.compiled);

    printf("★ Video Driver (%s %d.%d)\n", "OpenGL", 4, 10);
    printf("  Renderer\t\t%s\n", app.graphics->info.name);
    printf("  Vendor  \t\t%s\n", app.graphics->info.vendor);
    printf("  Version \t\t%s\n", app.graphics->info.version);
    printf("  Language\t\t%s\n\n", app.graphics->info.language);

#ifdef DEBUG
    void* window  = tini_app_platform_get_window();
    void* context = tini_app_platform_get_context();

    debug_imgui_init(window, context);
#endif

    app.scenes.preload = tini_scene_manager_register((tini_scene_desc_t){
        .name   = "preload",
        .init   = preload_scene_init,
        .exit   = preload_scene_exit,
        .events = preload_scene_events,
        .update = preload_scene_update,
        .inputs = preload_scene_inputs,
        .render = preload_scene_render,
    });

    app.scenes.offload = tini_scene_manager_register((tini_scene_desc_t){
        .name   = "offload",
        .init   = offload_scene_init,
        .exit   = offload_scene_exit,
        .events = offload_scene_events,
        .update = offload_scene_update,
        .inputs = offload_scene_inputs,
        .render = offload_scene_render,
    });

    app.scenes.menu = tini_scene_manager_register((tini_scene_desc_t){
        .name   = "menu",
        .init   = menu_scene_init,
        .exit   = menu_scene_exit,
        .events = menu_scene_events,
        .update = menu_scene_update,
        .inputs = menu_scene_inputs,
        .render = menu_scene_render,
    });

    app.scenes.game = tini_scene_manager_register((tini_scene_desc_t){
        .name   = "game",
        .init   = game_scene_init,
        .exit   = game_scene_exit,
        .events = game_scene_events,
        .update = game_scene_update,
        .inputs = game_scene_inputs,
        .render = game_scene_render,
    });

    app.scenes.tutorial = tini_scene_manager_register((tini_scene_desc_t){
        .name   = "tutorial",
        .init   = tutorial_scene_init,
        .exit   = tutorial_scene_exit,
        .events = tutorial_scene_events,
        .update = tutorial_scene_update,
        .inputs = tutorial_scene_inputs,
        .render = tutorial_scene_render,
    });

    app.scenes.credits = tini_scene_manager_register((tini_scene_desc_t){
        .name   = "credits",
        .init   = credits_scene_init,
        .exit   = credits_scene_exit,
        .events = credits_scene_events,
        .update = credits_scene_update,
        .inputs = credits_scene_inputs,
        .render = credits_scene_render,
    });

    tini_scene_manager_queue_scene(app.scenes.preload);

    return 0;
}

static int app_exit(void)
{
    tini_scene_manager_clear();

#ifdef DEBUG
    debug_imgui_shutdown();

    tini_leak_end();

    debug_profile_exit();
#endif

    return TINI_APP_EXIT_SUCCESS;
}

static void app_events_resize(void)
{
    int width  = 0;
    int height = 0;

    tini_app_platform_window_get_size(&width, &height);

    app.window.width  = width;
    app.window.height = height;
    app.window.aspect = width / (float)height;

    width  = app.window.resolution;
    height = width / app.window.aspect;

    tini_gfx_render_target_resize(gfx.targets.game, width, height);
    tini_gfx_render_target_resize(gfx.targets.world, width, height);
    tini_gfx_render_target_resize(gfx.targets.screen, width, height);
    tini_gfx_render_target_resize(gfx.targets.forward.water, width, height);
    tini_gfx_render_target_resize(gfx.targets.forward.cloud, width, height);
    tini_gfx_render_target_resize(gfx.targets.forward.damage, width, height);
    tini_gfx_render_target_resize(gfx.targets.forward.inventory, width, height);
    tini_gfx_render_target_resize(gfx.targets.deferred.geometry, width, height);
    tini_gfx_render_target_resize(gfx.targets.deferred.lighting, width, height);

    glm_ortho(0, gfx.targets.game->width, gfx.targets.game->height, 0, -1, 1, gfx.matrices.screen);
}

static void app_events(tini_app_event_t event, void* data)
{
    if (tini_scene_manager_has_queued())
    {
        return;
    }

#ifdef DEBUG
    debug_imgui_events(data);
#endif

    switch (event)
    {
        default:
        case TINI_APP_EVENT_NONE: break;

        case TINI_APP_EVENT_RESIZE:
        {
            app_events_resize();
        }
        break;

        case TINI_APP_EVENT_QUIT:
        {
            tini_scene_manager_queue_scene(app.scenes.offload);
        }
        break;
    }

    tini_scene_active_events(event);
}

static void app_update(double dt, double total)
{
    if (tini_scene_manager_has_queued())
    {
        return;
    }

    tini_scene_active_update(dt, total);
}

static void app_inputs(double dt, double total)
{
    if (!tini_app_platform_window_is_active())
    {
        return;
    }

    if (tini_scene_manager_has_queued())
    {
        return;
    }

    if (gfx.targets.game != NULL)
    {
        float mx, my;

        tini_app_platform_input_mouse_position(&mx, &my);

#ifndef _WIN32
        mx *= app.window.dpi;
        my *= app.window.dpi;
#endif

        float sx = (mx / (float)app.window.width) * (float)gfx.targets.game->width;
        float sy = (my / (float)app.window.height) * (float)gfx.targets.game->height;

        mat4 inverse;
        vec4 world, screen;

        glm_mat4_identity(inverse);
        glm_mat4_inv(gfx.matrices.view, inverse);
        glm_mat4_mulv3(inverse, (vec3){mx, my, 0}, 0, world);
        glm_mat4_mulv3(GLM_MAT4_IDENTITY, (vec3){sx, sy, 0}, 0, screen);

        glm_vec2_copy(world, app.input.mouse.world);
        glm_vec2_copy(screen, app.input.mouse.screen);
    }

    tini_scene_active_inputs(dt, total);

#ifdef DEBUG
    if (tini_app_platform_input_key_press(TINI_KEYCODE_TILDE))
    {
        dbg.viewport_fullscreen = !dbg.viewport_fullscreen;
    }
#endif
}

static void app_render(double dt, double total, double alpha)
{
    if (!tini_app_platform_window_is_active())
    {
        return;
    }

    if (tini_scene_manager_has_queued())
    {
        return;
    }

    tini_scene_active_render(dt, total, alpha);

#ifdef DEBUG
    if (!dbg.viewport_fullscreen)
    {
        PROFILE_IN("render_debug_imgui");

        debug_imgui_new_frame();

        static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;
        static ImGuiWindowFlags   window_flags    = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;

        ImGuiViewport* viewport = igGetMainViewport();
        ImVec2         size     = viewport->Size;
        ImVec2         pos      = viewport->Pos;

        igSetNextWindowPos(pos, ImGuiCond_Always, IMVEC2_ZERO);
        igSetNextWindowSize(size, ImGuiCond_Always);

        window_flags |=
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        ImGuiID id = igGetID_Str("###DOCKSPACE");

        igBegin("###PARENT", NULL, window_flags);
        igDockSpace(id, IMVEC2_ZERO, dockspace_flags, NULL);
        igEnd();

        debug_render_gui_menubar();
        debug_render_gui_viewport();
        debug_render_gui_rendering();
        debug_render_gui_application();

        static bool is_layout_initialized = false;

        if (!is_layout_initialized)
        {
            is_layout_initialized = true;

            igDockBuilderRemoveNode(id);
            igDockBuilderAddNode(id, ImGuiDockNodeFlags_DockSpace);
            igDockBuilderSetNodeSize(id, viewport->Size);

            ImGuiID left_node, right_node;
            igDockBuilderSplitNode(id, ImGuiDir_Left, 0.4, &left_node, &right_node);

            ImGuiID left_bottom_node, left_top_node;
            igDockBuilderSplitNode(left_node, ImGuiDir_Down, 0.5, &left_bottom_node, &left_top_node);

            ImGuiID right_top_node, right_bottom_node;
            igDockBuilderSplitNode(right_node, ImGuiDir_Down, 0.3, &right_bottom_node, &right_top_node);

            igDockBuilderDockWindow(ICON_MD_SETTINGS " Application", left_top_node);
            igDockBuilderDockWindow(ICON_MD_FORMAT_PAINT " Render", left_bottom_node);
            igDockBuilderDockWindow(ICON_MD_VISIBILITY " Viewport", right_node);
            igDockBuilderDockWindow(ICON_MD_EVENT " Events Log", right_bottom_node);

            igDockBuilderFinish(id);
        }

        debug_imgui_end_frame();

        PROFILE_EX;
    }
#endif
}

static void app_new_frame(void)
{
    if (tini_scene_manager_has_queued())
    {
        tini_scene_manager_swap_scenes();
    }
}

static void app_end_frame(void) {}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    srand(time(NULL));

    const char* title = "gmtk jam 2025";

    tini_app_flags_t flags = TINI_APP_FLAGS_VSYNC | TINI_APP_FLAGS_HIGH_DPI | TINI_APP_FLAGS_RESIZABLE;
#ifdef __EMSCRIPTEN__
    tini_app_renderer_t renderer = TINI_APP_RENDERER_OPENGL_WEB;
#else
    tini_app_renderer_t renderer = TINI_APP_RENDERER_OPENGL_LEGACY;
#endif

    app.platform = platform_impl_sdl3_new(NULL);

    tini_app_platform_bind(app.platform);

    tini_app_exit_code_t result = tini_app_run((tini_app_desc_t){
        .window =
            (tini_app_window_desc_t){
                .title    = title,
                .width    = GAME_BASE_RESOLUTION,
                .height   = GAME_BASE_RESOLUTION / GAME_BASE_ASPECT,
                .monitor  = 0,
                .flags    = flags,
                .renderer = renderer,
            },
        .update_fps = 60,
        .render_fps = 120,
        .init       = app_init,
        .exit       = app_exit,
        .events     = app_events,
        .update     = app_update,
        .inputs     = app_inputs,
        .render     = app_render,
        .new_frame  = app_new_frame,
        .end_frame  = app_end_frame,
        .user_data  = NULL,
    });

    return result;
}

static void flush_fn(void* indices, size_t indices_len, size_t index_size, void* vertices, size_t vertices_len, size_t vertex_size, void* user_data)
{
    if (vertices_len < 1)
    {
        return;
    }

    const tini_gfx_vertex_pipeline_t* vertex_pipeline = (tini_gfx_vertex_pipeline_t*)user_data;

    assert(vertex_pipeline);

    tini_gfx_vertex_pipeline_index_buffer_update(vertex_pipeline, 0, indices_len, indices);
    tini_gfx_vertex_pipeline_vertex_buffer_update(vertex_pipeline, 0, vertices_len, vertices);
    tini_gfx_pass_draw((tini_gfx_pass_draw_t){
        .indexed =
            {
                .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_LIST,
                .index_count    = indices_len,
                .index_stride   = sizeof(uint32_t),
                .instance_count = 1,
            },
        .mode = TINI_GFX_DRAW_MODE_INDEXED,
    });

#ifdef DEBUG
    gfx.indices_count += indices_len;
    gfx.vertices_count += vertices_len;
    gfx.indices_size += indices_len * index_size;
    gfx.vertices_size += vertices_len * vertex_size;
    ++gfx.draw_calls_count;
#endif
}

static void game_measure_text_fn(const char* text, uint32_t font_id, float font_size, float* width, float* height, void* user_data)
{
    tini_font_atlas_t* atlas = NULL;

    if (font_id == gfx.fonts.renogare.id)
    {
        atlas = gfx.fonts.renogare.data;
    }

    tini_font_measure_text(atlas, font_size, text, width, height);
}

void preload_scene_init(void* data)
{
    tini_3d_model_loader_init();

    audio.mixer = tini_audio_mixer_new((tini_audio_mixer_desc_t){
        .channels  = 16,
        .user_data = NULL,
    });

    audio.volume.sfx      = 1;
    audio.volume.music    = 1;
    audio.volume.ambience = 1;

    tini_audio_mixer_bind(audio.mixer);

    double elapsed_fonts    = 0;
    double elapsed_shaders  = 0;
    double elapsed_textures = 0;
    double elapsed_atlas    = 0;
    double elapsed_models   = 0;
    double elapsed_sounds   = 0;

    tini_atlas_t* atlas = tini_atlas_new((tini_atlas_desc_t){
        .resolution = 4096,
        .expand     = 4,
        .border     = 4,
    });

    app.assets.fonts = tini_asset_importer_new((tini_asset_importer_desc_t){
        .name   = "fonts",
        .exts   = ".ttf",
        .load   = asset_load_fonts,
        .free   = asset_free_fonts,
        .stride = sizeof(tini_font_atlas_t*),
    });

    app.assets.shaders = tini_asset_importer_new((tini_asset_importer_desc_t){
        .name   = "shaders",
        .exts   = ".json",
        .load   = asset_load_shaders,
        .free   = asset_free_shaders,
        .stride = sizeof(tini_gfx_shader_pipeline_t*),
    });

    app.assets.textures = tini_asset_importer_new((tini_asset_importer_desc_t){
        .name      = "textures",
        .exts      = ".png",
        .load      = asset_load_textures,
        .free      = asset_free_textures,
        .stride    = sizeof(tini_texture_src_t),
        .user_data = atlas,
    });

    app.assets.models = tini_asset_importer_new((tini_asset_importer_desc_t){
        .name   = "models",
        .exts   = ".glb",
        .load   = asset_load_models,
        .free   = asset_free_models,
        .stride = sizeof(game_model_instances_t*),
    });

    app.assets.sounds = tini_asset_importer_new((tini_asset_importer_desc_t){
        .name   = "sounds",
        .exts   = ".wav",
        .load   = asset_load_sounds,
        .free   = asset_free_sounds,
        .stride = sizeof(tini_audio_sample_t*),
    });

    size_t base_path_len   = strlen(tini_app_platform_get_base_path());
    size_t assets_path_len = strlen("assets");

    size_t fonts_path_len    = strlen("fonts");
    size_t shaders_path_len  = strlen("shaders/gl330");
    size_t textures_path_len = strlen("textures");
    size_t models_path_len   = strlen("models");
    size_t sounds_path_len   = strlen("sounds");

    const char* fonts_path    = MALLOC(base_path_len + assets_path_len + fonts_path_len + 3);
    const char* shaders_path  = MALLOC(base_path_len + assets_path_len + shaders_path_len + 3);
    const char* textures_path = MALLOC(base_path_len + assets_path_len + textures_path_len + 3);
    const char* models_path   = MALLOC(base_path_len + assets_path_len + models_path_len + 3);
    const char* sounds_path   = MALLOC(base_path_len + assets_path_len + sounds_path_len + 3);

    assert(fonts_path);
    assert(shaders_path);
    assert(textures_path);
    assert(models_path);
    assert(sounds_path);

    sprintf((char*)fonts_path, "%s/assets/%s", tini_app_platform_get_base_path(), "fonts");
    sprintf((char*)shaders_path, "%s/assets/%s", tini_app_platform_get_base_path(), "shaders/gl330");
    sprintf((char*)textures_path, "%s/assets/%s", tini_app_platform_get_base_path(), "textures");
    sprintf((char*)models_path, "%s/assets/%s", tini_app_platform_get_base_path(), "models");
    sprintf((char*)sounds_path, "%s/assets/%s", tini_app_platform_get_base_path(), "sounds");

    app.paths.fonts    = fonts_path;
    app.paths.shaders  = shaders_path;
    app.paths.textures = textures_path;
    app.paths.models   = models_path;
    app.paths.sounds   = sounds_path;

    TINI_APP_TIMER(tini_asset_importer_load_assets(app.assets.fonts, app.paths.fonts), elapsed_fonts);
    TINI_APP_TIMER(tini_asset_importer_load_assets(app.assets.shaders, app.paths.shaders), elapsed_shaders);
    TINI_APP_TIMER(tini_asset_importer_load_assets(app.assets.textures, app.paths.textures), elapsed_textures);
    TINI_APP_TIMER(tini_asset_importer_load_assets(app.assets.models, app.paths.models), elapsed_models);
    TINI_APP_TIMER(tini_asset_importer_load_assets(app.assets.sounds, app.paths.sounds), elapsed_sounds);

    TINI_APP_TIMER(preload_init_atlas(atlas), elapsed_atlas);

    assert(tini_asset_importer_find(app.assets.fonts, "renogare", &tini_asset_ref(gfx.fonts.renogare)));

    assert(tini_asset_importer_find(app.assets.shaders, "text", &tini_asset_ref(gfx.shader_pipelines.text)));
    assert(tini_asset_importer_find(app.assets.shaders, "sprite", &tini_asset_ref(gfx.shader_pipelines.sprite)));
    assert(tini_asset_importer_find(app.assets.shaders, "transition", &tini_asset_ref(gfx.shader_pipelines.transition)));
    assert(tini_asset_importer_find(app.assets.shaders, "backbuffer", &tini_asset_ref(gfx.shader_pipelines.backbuffer)));
    assert(tini_asset_importer_find(app.assets.shaders, "water", &tini_asset_ref(gfx.shader_pipelines.forward.water)));
    assert(tini_asset_importer_find(app.assets.shaders, "cloud", &tini_asset_ref(gfx.shader_pipelines.forward.cloud)));
    assert(tini_asset_importer_find(app.assets.shaders, "damage", &tini_asset_ref(gfx.shader_pipelines.forward.damage)));
    assert(tini_asset_importer_find(app.assets.shaders, "inventory", &tini_asset_ref(gfx.shader_pipelines.forward.inventory)));
    assert(tini_asset_importer_find(app.assets.shaders, "shadows", &tini_asset_ref(gfx.shader_pipelines.deferred.shadows)));
    assert(tini_asset_importer_find(app.assets.shaders, "geometry", &tini_asset_ref(gfx.shader_pipelines.deferred.geometry)));
    assert(tini_asset_importer_find(app.assets.shaders, "lighting", &tini_asset_ref(gfx.shader_pipelines.deferred.lighting)));

    assert(tini_asset_importer_find(app.assets.models, "knight_idle", &tini_asset_ref(gfx.models.knight_idle)));
    assert(tini_asset_importer_find(app.assets.models, "knight_attk", &tini_asset_ref(gfx.models.knight_attk)));
    assert(tini_asset_importer_find(app.assets.models, "knight_dead", &tini_asset_ref(gfx.models.knight_dead)));
    assert(tini_asset_importer_find(app.assets.models, "dragon", &tini_asset_ref(gfx.models.dragon)));
    assert(tini_asset_importer_find(app.assets.models, "cardboard", &tini_asset_ref(gfx.models.cardboard)));
    assert(tini_asset_importer_find(app.assets.models, "key", &tini_asset_ref(gfx.models.key)));
    assert(tini_asset_importer_find(app.assets.models, "coin", &tini_asset_ref(gfx.models.coin)));
    assert(tini_asset_importer_find(app.assets.models, "heart", &tini_asset_ref(gfx.models.heart)));
    assert(tini_asset_importer_find(app.assets.models, "chest", &tini_asset_ref(gfx.models.chest)));
    assert(tini_asset_importer_find(app.assets.models, "rat", &tini_asset_ref(gfx.models.rat)));
    assert(tini_asset_importer_find(app.assets.models, "slime", &tini_asset_ref(gfx.models.slime)));
    assert(tini_asset_importer_find(app.assets.models, "eyeball", &tini_asset_ref(gfx.models.eyeball)));
    assert(tini_asset_importer_find(app.assets.models, "spikes", &tini_asset_ref(gfx.models.spike)));
    assert(tini_asset_importer_find(app.assets.models, "cloud", &tini_asset_ref(gfx.models.cloud)));
    assert(tini_asset_importer_find(app.assets.models, "flag", &tini_asset_ref(gfx.models.flag)));
    assert(tini_asset_importer_find(app.assets.models, "sphere", &tini_asset_ref(gfx.models.sphere)));
    assert(tini_asset_importer_find(app.assets.models, "arrow", &tini_asset_ref(gfx.models.arrow)));
    assert(tini_asset_importer_find(app.assets.models, "compass", &tini_asset_ref(gfx.models.compass)));
    assert(tini_asset_importer_find(app.assets.models, "plane", &tini_asset_ref(gfx.models.plane)));
    assert(tini_asset_importer_find(app.assets.models, "icosphere", &tini_asset_ref(gfx.models.icosphere)));
    assert(tini_asset_importer_find(app.assets.models, "grass_tile", &tini_asset_ref(gfx.models.grass_tile)));
    assert(tini_asset_importer_find(app.assets.models, "mountain_tile", &tini_asset_ref(gfx.models.mountain_tile)));

    assert(tini_asset_importer_find(app.assets.sounds, "intro", &tini_asset_ref(audio.samples.intro)));
    assert(tini_asset_importer_find(app.assets.sounds, "outro", &tini_asset_ref(audio.samples.outro)));
    assert(tini_asset_importer_find(app.assets.sounds, "victory", &tini_asset_ref(audio.samples.victory)));
    assert(tini_asset_importer_find(app.assets.sounds, "gameover", &tini_asset_ref(audio.samples.gameover)));
    assert(tini_asset_importer_find(app.assets.sounds, "tutorial", &tini_asset_ref(audio.samples.tutorial)));
    assert(tini_asset_importer_find(app.assets.sounds, "overworld", &tini_asset_ref(audio.samples.overworld)));
    assert(tini_asset_importer_find(app.assets.sounds, "daytime", &tini_asset_ref(audio.samples.daytime)));
    assert(tini_asset_importer_find(app.assets.sounds, "nighttime", &tini_asset_ref(audio.samples.nighttime)));

#ifdef DEBUG
    printf("\n");
    printf(" ✓ Loaded Fonts ...................... %.2f ms\n", elapsed_fonts);
    printf(" ✓ Loaded Shaders .................... %.2f ms\n", elapsed_shaders);
    printf(" ✓ Loaded Textures ................... %.2f ms\n", elapsed_textures);
    printf(" ✓ Loaded Atlas ...................... %.2f ms\n", elapsed_atlas);
    printf(" ✓ Loaded Models ..................... %.2f ms\n", elapsed_models);
    printf(" ✓ Loaded Sounds ..................... %.2f ms\n", elapsed_sounds);
#endif

    tini_scene_manager_queue_scene(app.scenes.menu);

    tini_app_platform_display_get_dpi(&app.window.dpi);
    tini_app_platform_window_get_size(&app.window.width, &app.window.height);

    app.window.aspect     = app.window.width / (float)app.window.height;
    app.window.resolution = GAME_BASE_RESOLUTION;

    gfx.vertex_pipelines.text = tini_gfx_vertex_pipeline_new((tini_gfx_vertex_pipeline_desc_t){
        .indices =
            (tini_gfx_index_buffer_desc_t){
                .type  = TINI_GFX_BUFFER_TYPE_DYNAMIC,
                .count = 1024 * TINI_BATCH_INDEX_PER_QUAD,
            },
        .vertices =
            (tini_gfx_vertex_buffer_desc_t){
                .type  = TINI_GFX_BUFFER_TYPE_DYNAMIC,
                .count = 1024,
            },
        .vertex_format = (tini_gfx_vertex_format_t){
            .count      = 10,
            .attributes = (tini_gfx_vertex_attribute_t[]){
                TINI_GFX_VERTEX_ATTRIBUTE_VEC2,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC2,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC2,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC2,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC4,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC4,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC4,
                TINI_GFX_VERTEX_ATTRIBUTE_INT,
                TINI_GFX_VERTEX_ATTRIBUTE_FLOAT,
                TINI_GFX_VERTEX_ATTRIBUTE_FLOAT,
            },
        },
    });

    gfx.vertex_pipelines.sprite = tini_gfx_vertex_pipeline_new((tini_gfx_vertex_pipeline_desc_t){
        .indices =
            (tini_gfx_index_buffer_desc_t){
                .type  = TINI_GFX_BUFFER_TYPE_DYNAMIC,
                .count = 1024 * TINI_BATCH_INDEX_PER_QUAD,
            },
        .vertices =
            (tini_gfx_vertex_buffer_desc_t){
                .type  = TINI_GFX_BUFFER_TYPE_DYNAMIC,
                .count = 1024,
            },
        .vertex_format = (tini_gfx_vertex_format_t){
            .count      = 4,
            .attributes = (tini_gfx_vertex_attribute_t[]){
                TINI_GFX_VERTEX_ATTRIBUTE_VEC2,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC2,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC4,
                TINI_GFX_VERTEX_ATTRIBUTE_VEC4,
            },
        },
    });

    int width  = 0;
    int height = 0;

    tini_app_platform_window_get_size(&width, &height);

    app.window.width  = width;
    app.window.height = height;
    app.window.aspect = width / (float)height;

    width  = app.window.resolution;
    height = width / app.window.aspect;

    gfx.targets.game = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.world = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.screen = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.forward.water = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.forward.cloud = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR | TINI_GFX_ATTACHMENT_TYPE_DEPTH,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.forward.damage = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR | TINI_GFX_ATTACHMENT_TYPE_DEPTH,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.forward.inventory = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR | TINI_GFX_ATTACHMENT_TYPE_DEPTH,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.targets.deferred.shadows = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments = TINI_GFX_ATTACHMENT_TYPE_DEPTH,
        },
        SHADOWMAP_ATLAS_SIZE, SHADOWMAP_ATLAS_SIZE
    );

    gfx.targets.deferred.geometry = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments             = TINI_GFX_ATTACHMENT_TYPE_COLOR | TINI_GFX_ATTACHMENT_TYPE_DEPTH,
            .color_attachments_count = 2,
            .color_attachments_filters =
                (tini_gfx_texture_filter_t[]){
                    TINI_GFX_TEXTURE_FILTER_NEAREST,
                    TINI_GFX_TEXTURE_FILTER_NEAREST,
                },
            .color_attachments_formats =
                (tini_gfx_texture_format_t[]){
                    TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE,
                    TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE,
                },
        },
        width, height
    );

    gfx.targets.deferred.lighting = tini_gfx_render_target_new(
        (tini_gfx_frame_buffer_desc_t){
            .attachments               = TINI_GFX_ATTACHMENT_TYPE_COLOR | TINI_GFX_ATTACHMENT_TYPE_DEPTH,
            .color_attachments_count   = 1,
            .color_attachments_filters = (tini_gfx_texture_filter_t[]){TINI_GFX_TEXTURE_FILTER_NEAREST},
            .color_attachments_formats = (tini_gfx_texture_format_t[]){TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE},
        },
        width, height
    );

    gfx.batch_pipelines.text = tini_batch_pipeline_new(
        1024,
        (tini_batch_vertex_format_t){
            .count = 10,
            .attributes =
                {
                    TINI_BATCH_ATTR_UV,
                    TINI_BATCH_ATTR_POS,
                    TINI_BATCH_ATTR_VEC2,
                    TINI_BATCH_ATTR_VEC2,
                    TINI_BATCH_ATTR_VEC4,
                    TINI_BATCH_ATTR_VEC4,
                    TINI_BATCH_ATTR_VEC4,
                    TINI_BATCH_ATTR_INT,
                    TINI_BATCH_ATTR_FLOAT,
                    TINI_BATCH_ATTR_FLOAT,
                },
        }
    );

    gfx.batch_pipelines.sprite = tini_batch_pipeline_new(
        1024,
        (tini_batch_vertex_format_t){
            .count = 4,
            .attributes =
                {
                    TINI_BATCH_ATTR_UV,
                    TINI_BATCH_ATTR_POS,
                    TINI_BATCH_ATTR_COLOR0,
                    TINI_BATCH_ATTR_COLOR1,
                },
        }
    );

    gfx.batch_pipelines.text->user_data   = gfx.vertex_pipelines.text;
    gfx.batch_pipelines.sprite->user_data = gfx.vertex_pipelines.sprite;

    glm_ortho(0, gfx.targets.game->width, gfx.targets.game->height, 0, -1, 1, gfx.matrices.screen);

    tini_batch_set_flush_func(flush_fn);

    gfx.arenas.render  = tini_mem_arena_new(DEFAULT_MEMORY_BLOCK_SIZE);
    gfx.arenas.widgets = tini_mem_arena_new(DEFAULT_MEMORY_BLOCK_SIZE);

    gfx.ui.game  = tini_ui_ctx_new();
    gfx.ui.debug = tini_ui_ctx_new();

    tini_ui_ctx_set_user_data(gfx.ui.game, NULL);
    tini_ui_ctx_set_user_data(gfx.ui.debug, NULL);
    tini_ui_ctx_set_measure_text_func(gfx.ui.game, game_measure_text_fn);
    tini_ui_ctx_set_measure_text_func(gfx.ui.debug, game_measure_text_fn);

    audio.synths.start = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_TRIANGLE,
        .decay               = 1000,
        .frequency.hz        = 880,
        .repeat.hz           = 1,
        .repeat.jump1_offset = 5,
        .repeat.jump2_offset = 10,
        .repeat.jump1_amount = 50,
        .repeat.jump2_amount = 50,
    };

    audio.synths.move = (tini_audio_synth_desc_t){
        .waveform         = TINI_AUDIO_WAVEFORM_SINE,
        .decay            = 100,
        .frequency.hz     = 300,
        .frequency.linear = 2000,
        .repeat.hz        = 1,
    };

    audio.synths.hit = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_NOISE,
        .attack              = 10,
        .decay               = 500,
        .frequency.hz        = 6300,
        .frequency.linear    = -2000,
        .frequency.quadratic = -2000,
        .repeat.hz           = 1,
    };

    audio.synths.death = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_NOISE,
        .attack              = 10,
        .decay               = 1000,
        .frequency.hz        = 1500,
        .frequency.linear    = -300,
        .frequency.quadratic = -600,
        .repeat.hz           = 3,
    };

    audio.synths.heal = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_WHISTLE,
        .decay               = 700,
        .tremolo.hz          = 6,
        .tremolo.depth       = 60,
        .frequency.hz        = 576,
        .frequency.quadratic = 420,
        .harmonics.count     = 2,
        .repeat.hz           = 6,
    };

    audio.synths.heart = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_SINE,
        .attack              = 50,
        .decay               = 400,
        .frequency.hz        = 250,
        .frequency.quadratic = 800,
        .vibrato.depth       = 50,
        .vibrato.hz          = 20,
        .repeat.hz           = 1,
    };

    audio.synths.coin = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_WHISTLE,
        .decay               = 280,
        .frequency.hz        = 1300,
        .repeat.hz           = 1,
        .repeat.jump1_offset = 15,
        .repeat.jump1_amount = 60,
    };

    audio.synths.select = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_TRIANGLE,
        .decay               = 300,
        .frequency.hz        = 440,
        .repeat.hz           = 1,
        .repeat.jump1_offset = 5,
        .repeat.jump2_offset = 10,
        .repeat.jump1_amount = 50,
        .repeat.jump2_amount = 50,
    };

    audio.synths.dialogue = (tini_audio_synth_desc_t){
        .waveform            = TINI_AUDIO_WAVEFORM_BREAKER,
        .decay               = 40,
        .frequency.hz        = 140,
        .frequency.linear    = -100,
        .frequency.quadratic = 400,
        .repeat.hz           = 1,
    };

    tini_kb_bind_input_funcs((tini_kb_desc_t){
        .keyboard_key_up    = (tini_kb_keyboard_key_up_func)tini_app_platform_input_key_up,
        .keyboard_key_down  = (tini_kb_keyboard_key_down_func)tini_app_platform_input_key_down,
        .keyboard_key_press = (tini_kb_keyboard_key_press_func)tini_app_platform_input_key_press,

        .mouse_button_up    = (tini_kb_mouse_button_up_func)tini_app_platform_input_mouse_up,
        .mouse_button_down  = (tini_kb_mouse_button_down_func)tini_app_platform_input_mouse_down,
        .mouse_button_press = (tini_kb_mouse_button_press_func)tini_app_platform_input_mouse_press,

        .controller_axis_up    = (tini_kb_controller_axis_up_func)tini_app_platform_input_controller_axis_up,
        .controller_axis_down  = (tini_kb_controller_axis_down_func)tini_app_platform_input_controller_axis_down,
        .controller_axis_press = (tini_kb_controller_axis_press_func)tini_app_platform_input_controller_axis_press,
        .controller_axis_value = (tini_kb_controller_axis_value_func)tini_app_platform_input_controller_axis_value,

        .controller_button_up    = (tini_kb_controller_button_up_func)tini_app_platform_input_controller_button_up,
        .controller_button_down  = (tini_kb_controller_button_down_func)tini_app_platform_input_controller_button_down,
        .controller_button_press = (tini_kb_controller_button_press_func)tini_app_platform_input_controller_button_press,
    });

    int  controller = -1;
    bool controllers[TINI_APP_CONTROLLERS_COUNT];

    tini_app_platform_input_controllers(controllers);

    if (controllers[0])
    {
        controller = 0;
    }

    tini_kb_button_bind_add_key(&app.input.keybinds.escape, TINI_KEYCODE_ESCAPE);

    tini_kb_button_bind_add_key(&app.input.keybinds.cancel, TINI_KEYCODE_Z);
    tini_kb_button_bind_add_key(&app.input.keybinds.cancel, TINI_KEYCODE_C);
    tini_kb_button_bind_add_key(&app.input.keybinds.cancel, TINI_KEYCODE_BACKSPACE);
    tini_kb_button_bind_add_key(&app.input.keybinds.cancel, TINI_KEYCODE_LEFTSHIFT);
    tini_kb_button_bind_add_key(&app.input.keybinds.cancel, TINI_KEYCODE_RIGHTSHIFT);

    tini_kb_button_bind_add_key(&app.input.keybinds.interact, TINI_KEYCODE_X);
    tini_kb_button_bind_add_key(&app.input.keybinds.interact, TINI_KEYCODE_V);
    tini_kb_button_bind_add_key(&app.input.keybinds.interact, TINI_KEYCODE_SPACE);
    tini_kb_button_bind_add_key(&app.input.keybinds.interact, TINI_KEYCODE_ENTER);

    tini_kb_button_bind_add_controller_button(&app.input.keybinds.escape, controller, TINI_CONTROLLER_BUTTON_START);
    tini_kb_button_bind_add_controller_button(&app.input.keybinds.cancel, controller, TINI_CONTROLLER_BUTTON_B);
    tini_kb_button_bind_add_controller_button(&app.input.keybinds.interact, controller, TINI_CONTROLLER_BUTTON_A);

    tini_kb_button_bind_add_key(&app.input.keybinds.left, TINI_KEYCODE_A);
    tini_kb_button_bind_add_key(&app.input.keybinds.left, TINI_KEYCODE_LEFT);
    tini_kb_button_bind_add_key(&app.input.keybinds.right, TINI_KEYCODE_D);
    tini_kb_button_bind_add_key(&app.input.keybinds.right, TINI_KEYCODE_RIGHT);
    tini_kb_button_bind_add_key(&app.input.keybinds.up, TINI_KEYCODE_W);
    tini_kb_button_bind_add_key(&app.input.keybinds.up, TINI_KEYCODE_UP);
    tini_kb_button_bind_add_key(&app.input.keybinds.down, TINI_KEYCODE_S);
    tini_kb_button_bind_add_key(&app.input.keybinds.down, TINI_KEYCODE_DOWN);

    tini_kb_button_bind_add_controller_button(&app.input.keybinds.left, controller, TINI_CONTROLLER_BUTTON_LEFT);
    tini_kb_button_bind_add_controller_button(&app.input.keybinds.right, controller, TINI_CONTROLLER_BUTTON_RIGHT);
    tini_kb_button_bind_add_controller_button(&app.input.keybinds.up, controller, TINI_CONTROLLER_BUTTON_UP);
    tini_kb_button_bind_add_controller_button(&app.input.keybinds.down, controller, TINI_CONTROLLER_BUTTON_DOWN);

    tini_kb_button_bind_add_controller_trigger(&app.input.keybinds.left, controller, TINI_CONTROLLER_AXIS_LEFT_X, 0.2, false);
    tini_kb_button_bind_add_controller_trigger(&app.input.keybinds.right, controller, TINI_CONTROLLER_AXIS_LEFT_X, 0.2, true);
    tini_kb_button_bind_add_controller_trigger(&app.input.keybinds.up, controller, TINI_CONTROLLER_AXIS_LEFT_Y, 0.2, false);
    tini_kb_button_bind_add_controller_trigger(&app.input.keybinds.down, controller, TINI_CONTROLLER_AXIS_LEFT_Y, 0.2, true);

    tini_kb_axis_bind_add_negative(&app.input.keybinds.horz, app.input.keybinds.left);
    tini_kb_axis_bind_add_positive(&app.input.keybinds.horz, app.input.keybinds.right);
    tini_kb_axis_bind_add_negative(&app.input.keybinds.vert, app.input.keybinds.up);
    tini_kb_axis_bind_add_positive(&app.input.keybinds.vert, app.input.keybinds.down);

    tini_kb_stick_bind_add_axis(&app.input.keybinds.stick, app.input.keybinds.horz, app.input.keybinds.vert);

#ifdef DEBUG
    dbg.viewport_fullscreen    = true;
    dbg.viewport_active_buffer = gfx.targets.game->color_attachments_textures;
#endif
}

void preload_scene_exit(void* data) {}
void preload_scene_events(int event, void* data) {}
void preload_scene_update(double dt, double total, void* data) {}
void preload_scene_inputs(double dt, double total, void* data) {}
void preload_scene_render(double dt, double total, double alpha, void* data) {}

static void preload_init_atlas(tini_atlas_t* atlas)
{
    uint8_t*  pixels = NULL;
    uint32_t* id     = (uint32_t*)MALLOC(sizeof(uint32_t));

    int width  = 0;
    int height = 0;

    tini_atlas_pack(atlas);
    tini_atlas_generate_texture(atlas, &pixels, &width, &height);

    *id = tini_gfx_texture_new((tini_gfx_texture_desc_t){
        .pixels     = pixels,
        .width      = width,
        .height     = height,
        .wrap       = TINI_GFX_TEXTURE_WRAP_REPEAT,
        .format     = TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE,
        .min_filter = TINI_GFX_TEXTURE_FILTER_NEAREST,
        .mag_filter = TINI_GFX_TEXTURE_FILTER_NEAREST,
    });

    atlas->user_data    = id;
    gfx.textures.sprite = atlas;

    FREE(pixels);
}

static bool asset_load_fonts(const char* filename, const char* filepath, void** out, void* data)
{
    tini_font_t* font = tini_font_new(filepath);

    assert(font);

    static const size_t FONT_CODEPOINT_OFFSET = 32;
    static const size_t FONT_CHARACTER_COUNT  = 96;

    tini_font_atlas_t* atlas = tini_sdf_font_atlas_new(font, 64, FONT_CODEPOINT_OFFSET, FONT_CHARACTER_COUNT);

    assert(atlas);

    uint32_t* texture = (uint32_t*)MALLOC(sizeof(uint32_t));

    assert(texture);

    *texture = tini_gfx_texture_new((tini_gfx_texture_desc_t){
        .pixels     = atlas->pixels,
        .width      = atlas->resolution,
        .height     = atlas->resolution,
        .wrap       = TINI_GFX_TEXTURE_WRAP_CLAMP,
        .format     = TINI_GFX_TEXTURE_FORMAT_R8_UBYTE,
        .min_filter = TINI_GFX_TEXTURE_FILTER_LINEAR,
        .mag_filter = TINI_GFX_TEXTURE_FILTER_LINEAR,
    });

    atlas->user_data = texture;

    FREE(atlas->pixels);

    atlas->pixels = NULL;

    *out = atlas;

    return true;
}

static tini_gfx_shader_stage_t stage_from_string(const char* str)
{
    if (!str)
    {
        return TINI_GFX_SHADER_STAGE_COUNT;
    }

    if (strcmp(str, "vertex") == 0) return TINI_GFX_SHADER_STAGE_VERTEX;
    if (strcmp(str, "fragment") == 0) return TINI_GFX_SHADER_STAGE_FRAGMENT;

    return TINI_GFX_SHADER_STAGE_COUNT;
}

static tini_gfx_uniform_type_t uniform_type_from_string(const char* str)
{
    if (!str)
    {
        return TINI_GFX_UNIFORM_TYPE_NONE;
    }

    if (strcmp(str, "bool") == 0) return TINI_GFX_UNIFORM_TYPE_BOOL;
    if (strcmp(str, "float") == 0) return TINI_GFX_UNIFORM_TYPE_FLOAT;
    if (strcmp(str, "int") == 0) return TINI_GFX_UNIFORM_TYPE_INT;
    if (strcmp(str, "vec2") == 0) return TINI_GFX_UNIFORM_TYPE_VEC2;
    if (strcmp(str, "vec3") == 0) return TINI_GFX_UNIFORM_TYPE_VEC3;
    if (strcmp(str, "vec4") == 0) return TINI_GFX_UNIFORM_TYPE_VEC4;
    if (strcmp(str, "ivec2") == 0) return TINI_GFX_UNIFORM_TYPE_IVEC2;
    if (strcmp(str, "ivec3") == 0) return TINI_GFX_UNIFORM_TYPE_IVEC3;
    if (strcmp(str, "ivec4") == 0) return TINI_GFX_UNIFORM_TYPE_IVEC4;
    if (strcmp(str, "mat4") == 0) return TINI_GFX_UNIFORM_TYPE_MAT4;
    if (strcmp(str, "sampler2D") == 0) return TINI_GFX_UNIFORM_TYPE_SAMPLER2D;
    if (strcmp(str, "samplerCube") == 0) return TINI_GFX_UNIFORM_TYPE_SAMPLERCUBE;

    return TINI_GFX_UNIFORM_TYPE_NONE;
}

#ifdef __EMSCRIPTEN__
#define FS_TOKEN  "fs_in."
#define VS_TOKEN  "vs_out."
#define IN_VSOUT  "in VS_OUT"
#define OUT_VSOUT "out VS_OUT"
#define CLOSE_IN  "} fs_in;"
#define CLOSE_OUT "} vs_out;"

static int ensure_capacity(char** outp, size_t* cap, size_t olen, size_t extra)
{
    if (olen + extra + 1 > *cap)
    {
        size_t newcap = (*cap + extra + 1) * 2;
        char*  tmp    = (char*)realloc(*outp, newcap);
        if (!tmp) return 0;
        *outp = tmp;
        *cap  = newcap;
    }
    return 1;
}

static int append_replaced_segment(const char* s, size_t len, char** outp, size_t* olenp, size_t* capp)
{
    const size_t fs_len = sizeof(FS_TOKEN) - 1;
    const size_t vs_len = sizeof(VS_TOKEN) - 1;
    size_t       i      = 0;
    while (i < len)
    {
        if (i + fs_len <= len && strncmp(s + i, FS_TOKEN, fs_len) == 0)
        {
            if (!ensure_capacity(outp, capp, *olenp, 2)) return 0;
            (*outp)[(*olenp)++] = 'v';
            (*outp)[(*olenp)++] = '_';
            i += fs_len;
        }
        else if (i + vs_len <= len && strncmp(s + i, VS_TOKEN, vs_len) == 0)
        {
            if (!ensure_capacity(outp, capp, *olenp, 2)) return 0;
            (*outp)[(*olenp)++] = 'v';
            (*outp)[(*olenp)++] = '_';
            i += vs_len;
        }
        else
        {
            if (!ensure_capacity(outp, capp, *olenp, 1)) return 0;
            (*outp)[(*olenp)++] = s[i++];
        }
    }
    return 1;
}

static size_t find_pat(const char* src, size_t n, size_t pos, const char* pat)
{
    size_t plen = strlen(pat);
    if (plen == 0 || pos >= n) return n;
    for (size_t i = pos; i + plen <= n; ++i)
    {
        if (strncmp(src + i, pat, plen) == 0) return i;
    }
    return n;
}

/* Append one declaration line:
   - place "in"/"out" after leading 'smooth' or 'flat' (if present)
   - prefix the last identifier (before ';') with v_ */
static int append_decl_line_with_prefix(const char* src, size_t p, size_t line_end, int is_in, char** out, size_t* olen, size_t* cap)
{
    /* find semicolon */
    size_t semi = line_end;
    for (size_t t = line_end; t > p;)
    {
        --t;
        if (src[t] == ';')
        {
            semi = t;
            break;
        }
    }

    /* where to insert storage qualifier ("in "/"out ") */
    size_t insert_pos = p; /* default: beginning of line */
    size_t s          = p;
    while (s < line_end && isspace((unsigned char)src[s]) && src[s] != '\n') s++;

    /* check for 'smooth' or 'flat' as the first token (after whitespace) */
    const char* tok1    = "smooth";
    const char* tok2    = "flat";
    size_t      tok_len = 0;
    if (s + 6 <= line_end && strncmp(src + s, tok1, 6) == 0 && (s + 6 == line_end || !isalnum((unsigned char)src[s + 6]) && src[s + 6] != '_'))
    {
        tok_len = 6;
    }
    else if (s + 4 <= line_end && strncmp(src + s, tok2, 4) == 0 && (s + 4 == line_end || !isalnum((unsigned char)src[s + 4]) && src[s + 4] != '_'))
    {
        tok_len = 4;
    }

    if (tok_len)
    {
        insert_pos = s + tok_len;
        /* place after any spaces immediately following the interpolation qualifier */
        while (insert_pos < line_end && isspace((unsigned char)src[insert_pos]) && src[insert_pos] != '\n') insert_pos++;
    }

    /* if no semicolon found, just insert storage qualifier at insert_pos and copy line */
    if (semi == line_end)
    {
        if (!append_replaced_segment(src + p, insert_pos - p, out, olen, cap)) return 0;
        if (is_in)
        {
            if (!ensure_capacity(out, cap, *olen, 3)) return 0;
            (*out)[(*olen)++] = 'i';
            (*out)[(*olen)++] = 'n';
            (*out)[(*olen)++] = ' ';
        }
        else
        {
            if (!ensure_capacity(out, cap, *olen, 4)) return 0;
            (*out)[(*olen)++] = 'o';
            (*out)[(*olen)++] = 'u';
            (*out)[(*olen)++] = 't';
            (*out)[(*olen)++] = ' ';
        }
        if (!append_replaced_segment(src + insert_pos, line_end - insert_pos, out, olen, cap)) return 0;
        return 1;
    }

    /* compute start of last identifier (variable name) before ';' */
    size_t k = semi;
    while (k > p && isspace((unsigned char)src[k - 1])) k--;

    /* handle array suffix like name[3] */
    if (k > p && src[k - 1] == ']')
    {
        size_t q = k - 1;
        while (q > p && src[q] != '[') q--;
        if (q > p && src[q] == '[') k = q;
        while (k > p && isspace((unsigned char)src[k - 1])) k--;
    }

    size_t end_id     = k;
    size_t name_start = end_id ? end_id - 1 : p;
    while (name_start > p && (isalnum((unsigned char)src[name_start - 1]) || src[name_start - 1] == '_')) name_start--;

    /* if interpolation token somehow appears after the name, fall back to line start */
    if (insert_pos > name_start) insert_pos = p;

    /* emit: [p,insert_pos) + ("in "/"out ") + [insert_pos,name_start) + "v_" + [name_start,line_end) */
    if (!append_replaced_segment(src + p, insert_pos - p, out, olen, cap)) return 0;

    if (is_in)
    {
        if (!ensure_capacity(out, cap, *olen, 3)) return 0;
        (*out)[(*olen)++] = 'i';
        (*out)[(*olen)++] = 'n';
        (*out)[(*olen)++] = ' ';
    }
    else
    {
        if (!ensure_capacity(out, cap, *olen, 4)) return 0;
        (*out)[(*olen)++] = 'o';
        (*out)[(*olen)++] = 'u';
        (*out)[(*olen)++] = 't';
        (*out)[(*olen)++] = ' ';
    }

    if (!append_replaced_segment(src + insert_pos, name_start - insert_pos, out, olen, cap)) return 0;

    if (!ensure_capacity(out, cap, *olen, 2)) return 0;
    (*out)[(*olen)++] = 'v';
    (*out)[(*olen)++] = '_';

    if (!append_replaced_segment(src + name_start, line_end - name_start, out, olen, cap)) return 0;

    return 1;
}

char* glsl_rewrite(const char* src)
{
    if (!src) return NULL;

    size_t n   = strlen(src);
    size_t cap = n * 2 + 64;
    char*  out = (char*)malloc(cap);
    if (!out) return NULL;
    size_t olen = 0;

    const size_t fs_len  = sizeof(FS_TOKEN) - 1;
    const size_t vs_len  = sizeof(VS_TOKEN) - 1;
    const size_t in_len  = sizeof(IN_VSOUT) - 1;
    const size_t out_len = sizeof(OUT_VSOUT) - 1;

    size_t i = 0;
    while (i < n)
    {
        int starts_in  = (i + in_len <= n && strncmp(src + i, IN_VSOUT, in_len) == 0);
        int starts_out = (i + out_len <= n && strncmp(src + i, OUT_VSOUT, out_len) == 0);

        if (starts_in || starts_out)
        {
            const char* close_tok = starts_in ? CLOSE_IN : CLOSE_OUT;

            size_t j = i + (starts_in ? in_len : out_len);
            while (j < n && isspace((unsigned char)src[j])) j++;
            if (j < n && src[j] != '{')
            {
                while (j < n && src[j] != '{') j++;
            }
            if (j >= n || src[j] != '{')
            {
                if (!append_replaced_segment(src + i, 1, &out, &olen, &cap))
                {
                    free(out);
                    return NULL;
                }
                i++;
                continue;
            }
            j++; /* skip '{' */

            size_t close_pos = find_pat(src, n, j, close_tok);
            if (close_pos >= n)
            {
                if (!append_replaced_segment(src + i, 1, &out, &olen, &cap))
                {
                    free(out);
                    return NULL;
                }
                i++;
                continue;
            }

            size_t p = j;
            while (p < close_pos)
            {
                size_t line_end = p;
                while (line_end < close_pos && src[line_end] != '\n') line_end++;

                int has_semicolon = 0;
                for (size_t t = p; t < line_end; ++t)
                {
                    if (src[t] == ';')
                    {
                        has_semicolon = 1;
                        break;
                    }
                }

                if (has_semicolon)
                {
                    if (!append_decl_line_with_prefix(src, p, line_end, starts_in, &out, &olen, &cap))
                    {
                        free(out);
                        return NULL;
                    }
                }
                else
                {
                    if (!append_replaced_segment(src + p, line_end - p, &out, &olen, &cap))
                    {
                        free(out);
                        return NULL;
                    }
                }

                if (line_end < close_pos && src[line_end] == '\n')
                {
                    if (!ensure_capacity(&out, &cap, olen, 1))
                    {
                        free(out);
                        return NULL;
                    }
                    out[olen++] = '\n';
                    line_end++;
                }
                p = line_end;
            }

            i = close_pos + strlen(close_tok);
            continue;
        }

        if (i + fs_len <= n && strncmp(src + i, FS_TOKEN, fs_len) == 0)
        {
            if (!ensure_capacity(&out, &cap, olen, 2))
            {
                free(out);
                return NULL;
            }
            out[olen++] = 'v';
            out[olen++] = '_';
            i += fs_len;
        }
        else if (i + vs_len <= n && strncmp(src + i, VS_TOKEN, vs_len) == 0)
        {
            if (!ensure_capacity(&out, &cap, olen, 2))
            {
                free(out);
                return NULL;
            }
            out[olen++] = 'v';
            out[olen++] = '_';
            i += vs_len;
        }
        else
        {
            if (!ensure_capacity(&out, &cap, olen, 1))
            {
                free(out);
                return NULL;
            }
            out[olen++] = src[i++];
        }
    }

    out[olen] = '\0';
    return out;
}
#endif

static bool asset_load_shaders(const char* filename, const char* filepath, void** out, void* data)
{
    FILE* file = fopen(filepath, "rb");

    assert(file);

    fseek(file, 0, SEEK_END);

    long size = ftell(file);

    assert(size >= 0);

    rewind(file);

    char* text = MALLOC(size + 1);

    assert(text);

    size_t read = fread(text, 1, (size_t)size, file);

    assert(read == (size_t)size);

    text[size] = '\0';

    fclose(file);

    cJSON* jroot     = cJSON_Parse(text);
    cJSON* jname     = NULL;
    cJSON* jsources  = NULL;
    cJSON* juniforms = NULL;

    assert(jroot);

    jname     = cJSON_GetObjectItemCaseSensitive(jroot, "name");
    jsources  = cJSON_GetObjectItemCaseSensitive(jroot, "sources");
    juniforms = cJSON_GetObjectItemCaseSensitive(jroot, "uniforms");

    assert(jname);
    assert(jsources);
    assert(juniforms);
    assert(cJSON_IsString(jname) && jname->valuestring != NULL);
    assert(cJSON_IsArray(jsources));
    assert(cJSON_IsArray(juniforms));

    size_t defines_count  = 0;
    size_t uniforms_count = (size_t)cJSON_GetArraySize(juniforms);

    tini_gfx_shader_desc_t   shader   = {0};
    tini_gfx_define_t*       defines  = NULL;
    tini_gfx_uniform_desc_t* uniforms = (tini_gfx_uniform_desc_t*)MALLOC(uniforms_count * sizeof(tini_gfx_uniform_desc_t));

    assert(uniforms);

    for (cJSON* elem = jsources->child; elem; elem = elem->next)
    {
        cJSON* jsrc     = cJSON_GetObjectItemCaseSensitive(elem, "src");
        cJSON* jtype    = cJSON_GetObjectItemCaseSensitive(elem, "type");
        cJSON* jdefines = cJSON_GetObjectItemCaseSensitive(elem, "defines");

        assert(jsrc);
        assert(jtype);
        assert(cJSON_IsString(jsrc));
        assert(cJSON_IsString(jtype));

        tini_gfx_shader_stage_t stage = stage_from_string(jtype->valuestring);

        assert(stage < TINI_GFX_SHADER_STAGE_COUNT);

        char* defines_str = NULL;

        if (jdefines)
        {
            assert(cJSON_IsArray(jdefines));

            defines_count = cJSON_GetArraySize(jdefines);

            if (defines_count > 0)
            {
                defines = (tini_gfx_define_t*)MALLOC(defines_count * sizeof(tini_gfx_define_t));

                int    i            = 0;
                size_t defs_str_len = 0;

                for (cJSON* d = jdefines->child; d; d = d->next, ++i)
                {
                    cJSON* dname  = cJSON_GetObjectItemCaseSensitive(d, "name");
                    cJSON* dvalue = cJSON_GetObjectItemCaseSensitive(d, "value");

                    assert(dname);
                    assert(dvalue);
                    assert(cJSON_IsString(dname));
                    assert(!cJSON_IsNull(dvalue));

                    char tmp[256];

                    size_t len = strlen(dname->valuestring) + 1;

                    const char* name = (const char*)MALLOC(len);

                    assert(name);

                    memcpy((char*)name, dname->valuestring, len);

                    defines[i].name = name;

                    if (cJSON_IsNumber(dvalue))
                    {
                        defines[i].type         = TINI_GFX_DEFINE_TYPE_NUMBER;
                        defines[i].value.number = dvalue->valuedouble;

                        sprintf(tmp, "#define %s (%f)\n", dname->valuestring, dvalue->valuedouble);

                        defs_str_len += strlen(tmp);
                    }

                    if (cJSON_IsString(dvalue))
                    {
                        size_t len = strlen(dvalue->valuestring) + 1;

                        const char* str = (const char*)MALLOC(len);

                        assert(str);

                        memcpy((char*)str, dvalue->valuestring, len);
                        sprintf(tmp, "#define %s (%s)\n", dname->valuestring, dvalue->valuestring);

                        defines[i].type         = TINI_GFX_DEFINE_TYPE_STRING;
                        defines[i].value.string = str;

                        defs_str_len += strlen(tmp);
                    }

                    if (cJSON_IsBool(dvalue))
                    {
                        defines[i].type         = TINI_GFX_DEFINE_TYPE_BOOL;
                        defines[i].value.active = (bool)dvalue->valueint;

                        sprintf(tmp, "#define %s (%d)\n", dname->valuestring, dvalue->valueint);

                        defs_str_len += strlen(tmp);
                    }
                }

                defines_str = (char*)MALLOC(defs_str_len + 1);

                assert(defines_str);

                defines_str[0] = '\0';

                for (cJSON* d = jdefines->child; d; d = d->next)
                {
                    cJSON* dname  = cJSON_GetObjectItemCaseSensitive(d, "name");
                    cJSON* dvalue = cJSON_GetObjectItemCaseSensitive(d, "value");

                    char tmp[256];

                    sprintf(tmp, "#define %s (%d)\n", dname->valuestring, dvalue->valueint);

                    strcat(defines_str, tmp);
                }
            }
        }

        size_t parent_len = strlen(app.paths.shaders);
        size_t source_len = strlen(jsrc->valuestring);

        char* path = CALLOC(parent_len + source_len + 2, sizeof(char));

        assert(path);

        strcat(path, app.paths.shaders);
        strcat(path, "/");
        strcat(path, jsrc->valuestring);

        char* error = NULL;
#ifdef DEBUG
        char buff[256];

        error = buff;
#endif

        char* source = stb_include_file(path, "", (char*)app.paths.shaders, error);

#ifdef DEBUG
        if (!source)
        {
            puts(error);
        }
#endif

        assert(source);

#ifdef __EMSCRIPTEN__
        const char* output = glsl_rewrite(source);

        source = (char*)output;
#endif

#ifdef __EMSCRIPTEN__
        const char* version = "#version 300 es\n";
#else
        const char* version = "#version 330 core\n";
#endif

        size_t final_len = strlen(version) + (defines_str ? strlen(defines_str) : 0) + strlen(source) + 1;

        char* final_source = (char*)MALLOC(final_len);

        assert(final_source);

        final_source[0] = '\0';

        strcat(final_source, version);

        if (defines_str)
        {
            strcat(final_source, defines_str);
        }

        strcat(final_source, source);

        shader.sources[stage] = final_source;

        if (defines_str)
        {
            FREE(defines_str);
        }

        free(source);

        FREE(path);
    }

    int i = 0;

    for (cJSON* elem = juniforms->child; elem; elem = elem->next)
    {
        cJSON* jname  = cJSON_GetObjectItemCaseSensitive(elem, "name");
        cJSON* jtype  = cJSON_GetObjectItemCaseSensitive(elem, "type");
        cJSON* jcount = cJSON_GetObjectItemCaseSensitive(elem, "count");

        assert(jname);
        assert(jtype);
        assert(cJSON_IsString(jname));
        assert(cJSON_IsString(jtype));

        size_t len = strlen(jname->valuestring) + 1;

        const char* name = (const char*)MALLOC(len);

        assert(name);

        memcpy((char*)name, jname->valuestring, len);

        uniforms[i].name  = name;
        uniforms[i].type  = uniform_type_from_string(jtype->valuestring);
        uniforms[i].stage = TINI_GFX_SHADER_STAGE_FRAGMENT;
        uniforms[i].count = 1;

        if (jcount)
        {
            assert(cJSON_IsNumber(jcount));

            uniforms[i].count = jcount->valueint;
        }

        ++i;
    }

    cJSON_Delete(jroot);

    tini_gfx_shader_pipeline_t* shader_pipeline = tini_gfx_shader_pipeline_new((tini_gfx_shader_pipeline_desc_t){
        .name           = filename,
        .shader         = shader,
        .defines        = defines,
        .uniforms       = uniforms,
        .defines_count  = defines_count,
        .uniforms_count = uniforms_count,
    });

    *out = shader_pipeline;

    for (int i = 0; i < defines_count; ++i)
    {
        FREE((char*)defines[i].name);
    }

    for (int i = 0; i < uniforms_count; ++i)
    {
        FREE((char*)uniforms[i].name);
    }

    FREE(text);
    FREE(defines);
    FREE(uniforms);

    FREE((char*)shader.sources[TINI_GFX_SHADER_STAGE_VERTEX]);
    FREE((char*)shader.sources[TINI_GFX_SHADER_STAGE_FRAGMENT]);

    return true;
}

static bool asset_load_textures(const char* filename, const char* filepath, void** out, void* data)
{
    tini_atlas_t* atlas = (tini_atlas_t*)data;

    int width;
    int height;
    int bpp;

    uint8_t*            pixels = stbi_load(filepath, &width, &height, &bpp, STBI_rgb_alpha);
    tini_texture_src_t* src    = tini_atlas_add_texture(atlas, filename, pixels, width, height);

    assert(pixels);
    assert(src);

    stbi_image_free(pixels);

    *out = src;

    return true;
}

static bool asset_load_models(const char* filename, const char* filepath, void** out, void* data)
{
    size_t instance_count = MODEL_INSTANCE_COUNT;

    bool is_animated  = false;
    bool is_instanced = instance_count > 1;

    tini_3d_model_vertex_format_t vertex_format = {
        .count      = 4,
        .attributes = (tini_3d_model_vertex_attribute_t[]){
            TINI_3D_MODEL_ATTR_POSITION,
            TINI_3D_MODEL_ATTR_NORMAL,
            TINI_3D_MODEL_ATTR_TEXCOORD,
            TINI_3D_MODEL_ATTR_COLOR,
        },
    };

    tini_gfx_vertex_format_t instance_format = {
        .count = 0,
    };

    if (is_animated)
    {
        vertex_format = (tini_3d_model_vertex_format_t){
            .count      = 6,
            .attributes = (tini_3d_model_vertex_attribute_t[]){
                TINI_3D_MODEL_ATTR_POSITION,
                TINI_3D_MODEL_ATTR_NORMAL,
                TINI_3D_MODEL_ATTR_TEXCOORD,
                TINI_3D_MODEL_ATTR_COLOR,
                TINI_3D_MODEL_ATTR_JOINTS,
                TINI_3D_MODEL_ATTR_WEIGHTS,
            },
        };
    }

    if (is_instanced)
    {
        instance_format = (tini_gfx_vertex_format_t){
            .count      = 3,
            .attributes = (tini_gfx_vertex_attribute_t[]){
                TINI_GFX_VERTEX_ATTRIBUTE_VEC3,
                TINI_GFX_VERTEX_ATTRIBUTE_UINT,
                TINI_GFX_VERTEX_ATTRIBUTE_MAT4,
            },
        };
    }

    tini_3d_model_t* model = tini_3d_model_new((tini_3d_model_desc_t){
        .filename        = filename,
        .filepath        = filepath,
        .vertex_format   = vertex_format,
        .instance_count  = instance_count,
        .instance_format = instance_format,
    });

    game_model_instances_t* instances = (game_model_instances_t*)MALLOC(sizeof(game_model_instances_t));

    instances->model = model;
    instances->count = MODEL_INSTANCE_COUNT;

    memset(instances->tints, 0, MODEL_INSTANCE_COUNT * sizeof(vec3));
    memset(instances->materials, 0, MODEL_INSTANCE_COUNT * sizeof(uint32_t));

    *out = instances;

    return true;
}

static bool asset_load_sounds(const char* filename, const char* filepath, void** out, void* data)
{
    tini_audio_sample_t* sound = tini_audio_sample_new((tini_audio_sample_desc_t){
        .filepath = filepath,
        .filename = filename,
    });

    *out = sound;

    return true;
}

static void asset_free_fonts(void** data, void* _)
{
    tini_font_atlas_t* atlas   = *(tini_font_atlas_t**)data;
    uint32_t*          texture = (uint32_t*)atlas->user_data;

    tini_gfx_texture_free(*texture);

    FREE(texture);

    tini_font_free(atlas->font);
    tini_font_atlas_free(atlas);
}

static void asset_free_shaders(void** data, void* _)
{
    tini_gfx_shader_pipeline_t* shader = *(tini_gfx_shader_pipeline_t**)data;

    tini_gfx_shader_pipeline_free(shader);
}

static void asset_free_textures(void** data, void* _) {}

static void asset_free_models(void** data, void* _)
{
    game_model_instances_t* model = *(game_model_instances_t**)data;

    tini_3d_model_free(model->model);

    FREE(model);
}

static void asset_free_sounds(void** data, void* _)
{
    tini_audio_sample_t* audio = *(tini_audio_sample_t**)data;

    tini_audio_sample_free(audio);
}

void offload_scene_init(void* data)
{
#ifdef DEBUG
    tini_3d_model_loader_shutdown();

    tini_audio_mixer_free(audio.mixer);

    tini_asset_importer_free(app.assets.fonts);
    tini_asset_importer_free(app.assets.shaders);
    tini_asset_importer_free(app.assets.textures);
    tini_asset_importer_free(app.assets.models);
    tini_asset_importer_free(app.assets.sounds);
    tini_mem_arena_free(gfx.arenas.render);
    tini_mem_arena_free(gfx.arenas.widgets);
    tini_ui_ctx_free(gfx.ui.game);
    tini_ui_ctx_free(gfx.ui.debug);
    tini_batch_pipeline_free(gfx.batch_pipelines.text);
    tini_batch_pipeline_free(gfx.batch_pipelines.sprite);
    tini_gfx_vertex_pipeline_free(gfx.vertex_pipelines.text);
    tini_gfx_vertex_pipeline_free(gfx.vertex_pipelines.sprite);
    tini_gfx_render_target_free(gfx.targets.game);
    tini_gfx_render_target_free(gfx.targets.world);
    tini_gfx_render_target_free(gfx.targets.screen);
    tini_gfx_render_target_free(gfx.targets.forward.water);
    tini_gfx_render_target_free(gfx.targets.forward.cloud);
    tini_gfx_render_target_free(gfx.targets.forward.damage);
    tini_gfx_render_target_free(gfx.targets.forward.inventory);
    tini_gfx_render_target_free(gfx.targets.deferred.shadows);
    tini_gfx_render_target_free(gfx.targets.deferred.geometry);
    tini_gfx_render_target_free(gfx.targets.deferred.lighting);

    renderer_impl_opengl_free(app.graphics);
    platform_impl_sdl3_free(app.platform);

    tini_kb_button_bind_reset(&app.input.keybinds.escape);
    tini_kb_button_bind_reset(&app.input.keybinds.cancel);
    tini_kb_button_bind_reset(&app.input.keybinds.interact);
    tini_kb_button_bind_reset(&app.input.keybinds.up);
    tini_kb_button_bind_reset(&app.input.keybinds.down);
    tini_kb_button_bind_reset(&app.input.keybinds.left);
    tini_kb_button_bind_reset(&app.input.keybinds.right);
    tini_kb_axis_bind_reset(&app.input.keybinds.horz);
    tini_kb_axis_bind_reset(&app.input.keybinds.vert);
    tini_kb_stick_bind_reset(&app.input.keybinds.stick);

    tini_gfx_texture_free(*(uint32_t*)gfx.textures.sprite->user_data);
    FREE((uint32_t*)gfx.textures.sprite->user_data);
    tini_atlas_free(gfx.textures.sprite);

    FREE((char*)app.paths.fonts);
    FREE((char*)app.paths.shaders);
    FREE((char*)app.paths.textures);
    FREE((char*)app.paths.models);
    FREE((char*)app.paths.sounds);

    gfx.textures.sprite           = NULL;
    gfx.ui.game                   = NULL;
    gfx.ui.debug                  = NULL;
    gfx.batch_pipelines.text      = NULL;
    gfx.batch_pipelines.sprite    = NULL;
    gfx.vertex_pipelines.text     = NULL;
    gfx.vertex_pipelines.sprite   = NULL;
    gfx.targets.game              = NULL;
    gfx.targets.world             = NULL;
    gfx.targets.screen            = NULL;
    gfx.targets.forward.water     = NULL;
    gfx.targets.forward.cloud     = NULL;
    gfx.targets.forward.damage    = NULL;
    gfx.targets.forward.inventory = NULL;
    gfx.targets.deferred.shadows  = NULL;
    gfx.targets.deferred.geometry = NULL;
    gfx.targets.deferred.lighting = NULL;

    app.paths.fonts    = NULL;
    app.paths.shaders  = NULL;
    app.paths.textures = NULL;
    app.paths.models   = NULL;
    app.paths.sounds   = NULL;

    app.platform = NULL;
    app.graphics = NULL;

    printf("\n");
#endif

    tini_app_end(TINI_APP_EXIT_SUCCESS);
}

void offload_scene_exit(void* data) {}
void offload_scene_events(int event, void* data) {}
void offload_scene_update(double dt, double total, void* data) {}
void offload_scene_inputs(double dt, double total, void* data) {}
void offload_scene_render(double dt, double total, double alpha, void* data) {}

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

static void hex_grid_world_to_axial_vert(float x, float y, float radius, int* out_q, int* out_r)
{
    float qf = ((SQRT3 / 3) * x - (1 / (float)3) * y) / radius;
    float rf = ((2 / (float)3) * y) / radius;

    hex_grid_axial_round(qf, rf, out_q, out_r);
}

static void hex_grid_world_to_axial_horz(float x, float y, float radius, int* out_q, int* out_r)
{
    float qf = (2 / (float)3 * x) / radius;
    float rf = ((-1 / (float)3 * x) + (SQRT3 / 3 * y)) / radius;

    hex_grid_axial_round(qf, rf, out_q, out_r);
}

static bool hex_grid_world_to_qr(const hex_grid_t* grid, float radius, float x, float y, int* q, int* r)
{
    switch (grid->orientation)
    {
        case HEX_GRID_ORIENTATION_HORZ: hex_grid_world_to_axial_horz(x, y, radius, q, r); break;
        case HEX_GRID_ORIENTATION_VERT: hex_grid_world_to_axial_vert(x, y, radius, q, r); break;
    }

    return hex_grid_is_valid_at(*grid, *q, *r);
}

static int view_cb(const hex_grid_t* grid, int q, int r, const void* data)
{
    if (!hex_grid_is_valid_at(*grid, q, r))
    {
        return 0;
    }

    int index = hex_grid_get_index_at(*grid, q, r);

    game_tile_t* tiles = (game_tile_t*)data;

    int type = tiles[index].type;

    if (type == GAME_TILE_TYPE_MOUNTAIN)
    {
        return 1;
    }

    return 0;
}

static int cost_cb(const hex_grid_t* grid, int q, int r, const void* data)
{
    if (!hex_grid_is_valid_at(*grid, q, r))
    {
        return ~(1 << 31);
    }

    int index = hex_grid_get_index_at(*grid, q, r);

    game_tile_t* tiles = (game_tile_t*)data;

    if (tiles[index].type == GAME_TILE_TYPE_WATER)
    {
        return ~(1 << 31);
    }

    return 5;
}

static bool skip_cb_init(const hex_grid_t* grid, int q, int r, const void* data)
{
    if (!hex_grid_is_valid_at(*grid, q, r))
    {
        return true;
    }

    int index = hex_grid_get_index_at(*grid, q, r);

    game_tile_t* tiles = (game_tile_t*)data;

    bool is_water    = tiles[index].type == GAME_TILE_TYPE_WATER;
    bool is_mountain = tiles[index].type == GAME_TILE_TYPE_MOUNTAIN;

    return is_water || is_mountain;
}

static bool skip_cb(const hex_grid_t* grid, int q, int r, const void* data)
{
    if (!hex_grid_is_valid_at(*grid, q, r))
    {
        return true;
    }

    int index = hex_grid_get_index_at(*grid, q, r);

    game_tile_t* tiles = (game_tile_t*)data;

    bool is_water    = tiles[index].type == GAME_TILE_TYPE_WATER;
    bool is_mountain = tiles[index].type == GAME_TILE_TYPE_MOUNTAIN;
    bool is_hidden   = !tiles[index].shown;

    return is_water || is_mountain || is_hidden;
}

typedef struct
{
    int q, r;
    int index;
} anchor_t;

typedef struct
{
    game_actor_type_t type;

    int q, r;
    int index;
} actor_placement_t;

static anchor_t* build_candidates(hex_grid_t grid, const game_tile_t* data, int clear1_q, int clear1_r, int clear1_dist, int clear2_q, int clear2_r, int clear2_dist, size_t* out_count)
{
    size_t    cap   = (size_t)(grid.rows * grid.cols);
    anchor_t* cands = (anchor_t*)MALLOC(sizeof(anchor_t) * cap);

    if (!cands)
    {
        *out_count = 0;
        return NULL;
    }

    size_t n = 0;

    for (int row = 0; row < grid.rows; ++row)
    {
        for (int col = 0; col < grid.cols; ++col)
        {
            int q, r;
            if (grid.orientation == HEX_GRID_ORIENTATION_HORZ) hex_grid_get_axial_horz_at(row, col, &q, &r);
            else hex_grid_get_axial_vert_at(row, col, &q, &r);

            int idx = hex_grid_get_index_at(grid, q, r);
            if (idx < 0) continue;
            if (data[idx].type == GAME_TILE_TYPE_WATER) continue;

            if (clear1_dist >= 0)
            {
                int d1 = hex_grid_get_distance_between(q, r, clear1_q, clear1_r);
                if (d1 < clear1_dist) continue;
            }

            if (clear2_dist >= 0)
            {
                int d2 = hex_grid_get_distance_between(q, r, clear2_q, clear2_r);
                if (d2 < clear2_dist) continue;
            }

            cands[n++] = (anchor_t){q, r, idx};
        }
    }

    *out_count = n;
    return cands;
}

static anchor_t* select_well_spread_anchors(hex_grid_t grid, const anchor_t* candidates, size_t cand_count, size_t K, unsigned rng_seed)
{
    if (cand_count == 0 || K == 0) return NULL;

    if (K > cand_count) K = cand_count;

    anchor_t* out = (anchor_t*)MALLOC(sizeof(anchor_t) * K);

    if (!out) return NULL;

    int* mindist = (int*)MALLOC(sizeof(int) * cand_count);

    if (!mindist)
    {
        FREE(out);
        return NULL;
    }

    unsigned     state     = (rng_seed ? rng_seed : 1U);
    unsigned int next_rand = state * 1664525u + 1013904223u;

    size_t first = (size_t)(next_rand % cand_count);
    out[0]       = candidates[first];

    for (size_t i = 0; i < cand_count; ++i)
    {
        int d      = hex_grid_get_distance_between(candidates[i].q, candidates[i].r, out[0].q, out[0].r);
        mindist[i] = d;
    }

    mindist[first] = -1;

    for (size_t k = 1; k < K; ++k)
    {
        int    best_d = -1;
        size_t best_i = 0;
        for (size_t i = 0; i < cand_count; ++i)
        {
            if (mindist[i] > best_d)
            {
                best_d = mindist[i];
                best_i = i;
            }
        }
        out[k] = candidates[best_i];

        for (size_t i = 0; i < cand_count; ++i)
        {
            if (mindist[i] < 0) continue;
            int d = hex_grid_get_distance_between(candidates[i].q, candidates[i].r, out[k].q, out[k].r);
            if (d < mindist[i]) mindist[i] = d;
        }
        mindist[best_i] = -1;
    }

    FREE(mindist);
    return out;
}

static size_t assign_types_to_anchors(const anchor_t* anchors, size_t K, const size_t* num_actors, size_t type_count, actor_placement_t* out)
{
    size_t total = 0;

    for (size_t i = 0; i < type_count; ++i)
    {
        total += num_actors[i];
    }

    if (total > K)
    {
        total = K;
    }

    uint8_t* used = (uint8_t*)CALLOC(K, 1);

    if (!used)
    {
        return 0;
    }

    size_t placed = 0;

    int* type_order = (int*)MALLOC(sizeof(int) * type_count);

    if (!type_order)
    {
        FREE(used);
        return 0;
    }

    for (size_t t = 0; t < type_count; ++t)
    {
        type_order[t] = (int)t;
    }

    for (size_t i = 0; i + 1 < type_count; ++i)
    {
        size_t best = i;
        for (size_t j = i + 1; j < type_count; ++j)
            if (num_actors[type_order[j]] > num_actors[type_order[best]]) best = j;
        int tmp          = type_order[i];
        type_order[i]    = type_order[best];
        type_order[best] = tmp;
    }

    for (size_t oi = 0; oi < type_count && placed < total; ++oi)
    {
        int    t    = type_order[oi];
        size_t need = num_actors[t];

        int*   placed_idx_this_type = (int*)MALLOC(sizeof(int) * need);
        size_t count_this_type      = 0;

        for (size_t c = 0; c < need && placed < total; ++c)
        {
            int best_anchor = -1;
            int best_score  = -1;

            for (size_t a = 0; a < K; ++a)
            {
                if (used[a]) continue;

                int score = 1 << 30;

                for (size_t pi = 0; pi < count_this_type; ++pi)
                {
                    int ai = placed_idx_this_type[pi];
                    int d  = hex_grid_get_distance_between(anchors[a].q, anchors[a].r, anchors[ai].q, anchors[ai].r);
                    if (d < score) score = d;
                }

                if (count_this_type == 0)
                {
                    score = 1 << 30;

                    for (size_t b = 0; b < K; ++b)
                    {
                        if (!used[b]) continue;
                        int d = hex_grid_get_distance_between(anchors[a].q, anchors[a].r, anchors[b].q, anchors[b].r);
                        if (d < score) score = d;
                    }
                }

                if (score > best_score)
                {
                    best_score  = score;
                    best_anchor = (int)a;
                }
            }

            if (best_anchor >= 0)
            {
                used[best_anchor] = 1;

                out[placed++] = (actor_placement_t){.type = t, .q = anchors[best_anchor].q, .r = anchors[best_anchor].r, .index = anchors[best_anchor].index};

                placed_idx_this_type[count_this_type++] = best_anchor;
            }
            else
            {
                break;
            }
        }

        FREE(placed_idx_this_type);
    }

    FREE(type_order);
    FREE(used);
    return placed;
}

void menu_scene_init(void* data)
{
    menu.curr = (menu_ctx_t){0};
    menu.prev = (menu_ctx_t){0};

    menu.curr.page = MENU_PAGE_TITLE;

    menu.curr.camera = (game_camera_t){
        .yaw      = 270,
        .pitch    = -18,
        .fov      = 45,
        .znear    = 0.1,
        .zfar     = 100,
        .aspect   = app.window.aspect,
        .position = {
            0,
            6,
            16,
        },
    };

    menu.curr.arena = tini_mem_arena_new(DEFAULT_MEMORY_BLOCK_SIZE);

    gfx.light.direction[0] = -0.5;
    gfx.light.direction[1] = -1;
    gfx.light.direction[2] = -0.25;
    gfx.light.color        = TINI_HEX2RGBF(0xFFFFFF);
    gfx.light.ambient      = TINI_HEX2RGBF(0xFFFFFF);

    menu.curr.routines = tini_rt_queue_new(8);

    tini_audio_mixer_find_open_channel(&audio.channels.ambience, TINI_AUDIO_MIXER_FLAGS_NONE);
    tini_audio_channel_sample_play(audio.channels.ambience, audio.samples.daytime.data);
    tini_audio_channel_sample_loop(audio.channels.ambience, true);
    tini_audio_channel_set_volume(audio.channels.ambience, audio.volume.ambience);
}

void menu_scene_exit(void* data)
{
    tini_audio_channel_sample_stop(audio.channels.music);
    tini_audio_channel_sample_stop(audio.channels.ambience);

    tini_rt_queue_free(menu.curr.routines);
    tini_mem_arena_free(menu.curr.arena);
}

void menu_scene_events(int event, void* data)
{
    switch (event)
    {
        case TINI_APP_EVENT_RESIZE:
        {
            menu.curr.camera.aspect = app.window.aspect;
        }
        break;

        default: break;
    }
}

void menu_scene_update(double dt, double total, void* data)
{
    memcpy(&menu.prev.camera, &menu.curr.camera, sizeof(game_camera_t));

    menu.prev.transition  = menu.curr.transition;
    menu.prev.title_alpha = menu.curr.title_alpha;

    tini_rt_queue_update(menu.curr.routines, dt);
}

void menu_scene_inputs(double dt, double total, void* data) {}

void menu_scene_render(double dt, double total, double alpha, void* data)
{
    tini_rgbf_t color = TINI_HEX2RGBF(0x55C5FF);

    game_camera_t camera = {
        .yaw    = glm_lerp(menu.prev.camera.yaw, menu.curr.camera.yaw, alpha),
        .pitch  = glm_lerp(menu.prev.camera.pitch, menu.curr.camera.pitch, alpha),
        .fov    = glm_lerp(menu.prev.camera.fov, menu.curr.camera.fov, alpha),
        .zfar   = glm_lerp(menu.prev.camera.zfar, menu.curr.camera.zfar, alpha),
        .znear  = glm_lerp(menu.prev.camera.znear, menu.curr.camera.znear, alpha),
        .aspect = glm_lerp(menu.prev.camera.aspect, menu.curr.camera.aspect, alpha),
    };

    vec3 target;
    vec3 forward;

    glm_vec3_copy(GLM_VEC3_ZERO, target);
    glm_vec3_copy(GLM_VEC3_ZERO, forward);

    forward[0] = cosf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));
    forward[1] = sinf(glm_rad(camera.pitch));
    forward[2] = sinf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));

    glm_vec3_lerp(menu.prev.camera.position, menu.curr.camera.position, alpha, camera.position);
    glm_vec3_normalize(forward);
    glm_vec3_add(camera.position, forward, target);
    glm_mat4_identity(gfx.matrices.view);
    glm_mat4_identity(gfx.matrices.projection);
    glm_lookat(camera.position, target, GLM_YUP, gfx.matrices.view);
    glm_perspective(glm_rad(camera.fov), camera.aspect, camera.znear, camera.zfar, gfx.matrices.projection);
    glm_mat4_mul(gfx.matrices.projection, gfx.matrices.view, gfx.matrices.vp);
    glm_mat4_inv(gfx.matrices.view, gfx.matrices.inv_view);
    glm_mat4_inv(gfx.matrices.projection, gfx.matrices.inv_projection);

    gfx.passes.deferred.geometry = (tini_gfx_pass_t){
        .name            = "Geometry",
        .shader_pipeline = gfx.shader_pipelines.deferred.geometry.data,
        .render_target   = gfx.targets.deferred.geometry,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.geometry->width,
                gfx.targets.deferred.geometry->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_ALL},
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = false,
        .should_write_depth = true,
    };

    gfx.passes.deferred.lighting = (tini_gfx_pass_t){
        .name = "Lighting",
        .textures =
            (tini_gfx_texture_t[]){
                gfx.targets.deferred.geometry->color_attachments_textures[0],
                gfx.targets.deferred.geometry->color_attachments_textures[1],
                gfx.targets.deferred.geometry->depth_texture,
                gfx.targets.deferred.shadows->depth_texture,
            },
        .textures_count  = 4,
        .shader_pipeline = gfx.shader_pipelines.deferred.lighting.data,
        .render_target   = gfx.targets.deferred.lighting,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.lighting->width,
                gfx.targets.deferred.lighting->height,
            },
        .clear =
            {
                .clear = TINI_GFX_CLEAR_ALL,
                .color =
                    {
                        .r = color.r,
                        .g = color.g,
                        .b = color.b,
                        .a = 1,
                    },
            },
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = true,
        .should_write_depth = true,
    };

    gfx.passes.forward.water = (tini_gfx_pass_t){
        .name            = "Water",
        .textures        = (tini_gfx_texture_t[]){gfx.targets.deferred.geometry->depth_texture},
        .textures_count  = 1,
        .shader_pipeline = gfx.shader_pipelines.forward.water.data,
        .render_target   = gfx.targets.forward.water,
        .viewport =
            {
                0,
                0,
                gfx.targets.forward.water->width,
                gfx.targets.forward.water->height,
            },
        .clear        = {.clear = TINI_GFX_CLEAR_ALL},
        .cull         = TINI_GFX_CULL_BACK,
        .should_clear = true,
    };

    gfx.passes.forward.cloud = (tini_gfx_pass_t){
        .name            = "Clouds",
        .shader_pipeline = gfx.shader_pipelines.forward.cloud.data,
        .render_target   = gfx.targets.forward.cloud,
        .viewport =
            {
                0,
                0,
                gfx.targets.forward.cloud->width,
                gfx.targets.forward.cloud->height,
            },
        .clear        = {.clear = TINI_GFX_CLEAR_ALL},
        .cull         = TINI_GFX_CULL_BACK,
        .depth        = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear = true,
    };

    const tini_gfx_texture_t* texture = gfx.targets.game->color_attachments_textures;

#ifdef DEBUG
    texture = dbg.viewport_active_buffer;

    if (dbg.viewport_fullscreen)
    {
        texture = gfx.targets.game->color_attachments_textures;
    }
#endif

    gfx.passes.backbuffer = (tini_gfx_pass_t){
        .name            = "Backbuffer",
        .textures        = texture,
        .textures_count  = 1,
        .shader_pipeline = gfx.shader_pipelines.transition.data,
        .viewport =
            {
                0,
                0,
                app.window.width,
                app.window.height,
            },
        .cull = TINI_GFX_CULL_BACK,
    };

    if (!gfx.passes.deferred.skip_geometry)
    {
        gfx.passes.active = &gfx.passes.deferred.geometry;

        tini_gfx_pass_begin(&gfx.passes.deferred.geometry);
        tini_gfx_clear(gfx.passes.deferred.geometry.clear);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.geometry.data, "u_view", (float*)gfx.matrices.view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.geometry.data, "u_projection", (float*)gfx.matrices.projection);

        {
            game_model_instances_t* model     = gfx.models.knight_idle.data;
            tini_3d_transform_t     transform = {
                    .position = {0, 0, 0},
                    .rotation = {0, 0, 0},
                    .scale    = {1, 1, 1},
            };

            model->count = 1;

            model->materials[0] |= 1 | 2;

            memcpy(&model->transforms[0], &transform, sizeof(tini_3d_transform_t));

            model_render(MODEL_RENDER_PASS_GEOMETRY, model->model, model->tints, model->materials, model->transforms, model->count);
        }

        {
            game_model_instances_t* model     = gfx.models.grass_tile.data;
            tini_3d_transform_t     transform = {
                    .position = {0, -16, 0},
                    .rotation = {0, 0, 0},
                    .scale    = {TILE_RADIUS, 32, TILE_RADIUS},
            };

            model->count = 1;

            memcpy(&model->transforms[0], &transform, sizeof(tini_3d_transform_t));

            model_render(MODEL_RENDER_PASS_GEOMETRY, model->model, model->tints, model->materials, model->transforms, model->count);
        }

        tini_gfx_pass_end();
    }

    if (!gfx.passes.deferred.skip_lighting)
    {
        gfx.passes.active = &gfx.passes.deferred.lighting;

        tini_gfx_pass_begin(&gfx.passes.deferred.lighting);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_inv_view", (float*)gfx.matrices.inv_view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_inv_projection", (float*)gfx.matrices.inv_projection);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_camera_position", camera.position);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_ambient_color", gfx.light.ambient.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_light_color", gfx.light.color.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_light_direction", (float*)gfx.light.direction);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_normal_buffer", 0);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_albedo_buffer", 1);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_depth_buffer", 2);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_shadows_buffer", 3);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_shadows", (float*)gfx.shadows.vps);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        int src[4] = {
            0,
            0,
            gfx.targets.deferred.lighting->width,
            gfx.targets.deferred.lighting->height,
        };

        int dst[4] = {
            0,
            0,
            gfx.targets.game->width,
            gfx.targets.game->height,
        };

        tini_gfx_render_target_copy(gfx.targets.deferred.lighting, gfx.targets.game, src, dst, TINI_GFX_ATTACHMENT_TYPE_COLOR);
    }

    if (!gfx.passes.forward.skip_cloud)
    {
        int src[4] = {
            0,
            0,
            gfx.targets.deferred.geometry->width,
            gfx.targets.deferred.geometry->height,
        };

        int dst[4] = {
            0,
            0,
            gfx.targets.forward.cloud->width,
            gfx.targets.forward.cloud->height,
        };

        tini_gfx_render_target_copy(gfx.targets.deferred.geometry, gfx.targets.forward.cloud, src, dst, TINI_GFX_ATTACHMENT_TYPE_DEPTH);

        game_model_instances_t* model = gfx.models.cloud.data;

        model->count = 0;

        const int n = 48;

        for (int i = 0; i < n; ++i)
        {
            tini_3d_transform_t transform = {
                .position = {(i - (float)n / 2) * TILE_RADIUS, -2, -64},
                .rotation = {0, 0, 0},
                .scale    = {1, 1, 1},
            };

            glm_vec3_scale(transform.scale, TILE_RADIUS * 0.5, transform.scale);

            memcpy(&model->tints[model->count], GLM_VEC3_ONE, sizeof(vec3));
            memcpy(&model->transforms[model->count], &transform, sizeof(tini_3d_transform_t));
            ++model->count;
        }

        gfx.passes.active = &gfx.passes.forward.cloud;

        tini_gfx_pass_begin(&gfx.passes.forward.cloud);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.cloud.data, "u_time", total);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.cloud.data, "u_scale", 4);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.cloud.data, "u_noise_scale", 0.8);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.cloud.data, "u_view", (float*)gfx.matrices.view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.cloud.data, "u_projection", (float*)gfx.matrices.projection);

        model_render(MODEL_RENDER_PASS_CLOUD, model->model, model->tints, model->materials, model->transforms, model->count);

        tini_gfx_pass_end();

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .name            = "Copy",
            .textures        = gfx.targets.forward.cloud->color_attachments_textures,
            .textures_count  = 1,
            .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
            .render_target   = gfx.targets.game,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.backbuffer.data, "u_texture", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();
    }

    if (!gfx.passes.forward.skip_water)
    {
        gfx.passes.active = &gfx.passes.forward.water;

        tini_gfx_pass_begin(&gfx.passes.forward.water);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_time", total);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_min_depth", 0.8);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_max_depth", 16);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_water_height", -4 + sinf(total * 0.3) * 0.5);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_distortion_scale", 24);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_distortion_speed", 1.2);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_distortion_strength", 0.01);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_specular_pow", 32);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_highlight_pow", 2.1);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_highlight_scale", 0.03);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_specular_intensity", 0.65);
        tini_gfx_shader_pipeline_uniform_update_vec2(
            gfx.shader_pipelines.forward.water.data, "u_resolution",
            (vec2){
                gfx.targets.deferred.geometry->width,
                gfx.targets.deferred.geometry->height,
            }
        );
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_shore_color", TINI_HEX2RGBF(0xFFFFFF).rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_deep_color", TINI_HEX2RGBF(0x41D1D9).rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_base_color", TINI_HEX2RGBF(0x089ECE).rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_ambient_color", gfx.light.ambient.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_camera_position", camera.position);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.water.data, "u_inv_view", (float*)gfx.matrices.inv_view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.water.data, "u_inv_projection", (float*)gfx.matrices.inv_projection);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.forward.water.data, "u_depth_buffer", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .name            = "Copy",
            .textures        = gfx.targets.forward.water->color_attachments_textures,
            .textures_count  = 1,
            .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
            .render_target   = gfx.targets.game,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.backbuffer.data, "u_texture", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();
    }

    {
        tini_ui_input_t input = {
            .mouse = {
                app.input.mouse.screen[0],
                app.input.mouse.screen[1],
            },
        };

        float input_x, input_y;

        tini_kb_keybind_stick_value(&app.input.keybinds.stick, &input_x, &input_y);

        if (tini_app_platform_input_mouse_down(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_HELD;
        if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_CLICKED;
        if (tini_app_platform_input_mouse_up(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_RELEASE;
        if (tini_kb_keybind_button_down(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_HELD;
        if (tini_kb_keybind_button_press(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_PRESSED;
        if (tini_kb_keybind_button_up(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_CONFIRM;
        if (tini_kb_keybind_button_press(&app.input.keybinds.cancel)) input.state = TINI_UI_INPUT_CANCEL;
        if (tini_kb_keybind_axis_press(&app.input.keybinds.stick.x))
        {
            int sign = tini_kb_keybind_axis_sign(&app.input.keybinds.stick.x);

            if (sign < 0) input.state = TINI_UI_INPUT_PREV;
            if (sign > 0) input.state = TINI_UI_INPUT_NEXT;
        }

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .textures        = gfx.fonts.renogare.data->user_data,
            .textures_count  = 1,
            .render_target   = gfx.targets.game,
            .vertex_pipeline = gfx.vertex_pipelines.text,
            .shader_pipeline = gfx.shader_pipelines.text.data,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.text.data, "u_matrix", (float*)gfx.matrices.screen);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.text.data, "u_texture", 0);

        tini_batch_set_pipeline(gfx.batch_pipelines.text);
        tini_batch_set_color0(0x0, 0);
        tini_batch_set_color1(0x0, 0);

        tini_ui_frame_begin(gfx.ui.game, dt);
        tini_ui_frame_set_dpi(app.window.dpi);
        tini_ui_frame_set_input(input);
        tini_ui_frame_set_offset(0, 0);
        tini_ui_frame_set_dimensions(gfx.targets.game->width, gfx.targets.game->height);

        float title_alpha = glm_lerp(menu.prev.title_alpha, menu.curr.title_alpha, alpha);

        static const tini_ui_styles_t root = {
            .base = {
                .layout     = TINI_UI_LAYOUT_VERTICAL,
                .fit        = TINI_UI_FIT_COVER,
                .align      = TINI_UI_ALIGN_CENTER,
                .padding[0] = 64,
                .padding[1] = 64,
            },
        };

        static const tini_ui_styles_t spacer = {
            .base.fit = TINI_UI_FIT_COVER

        };

        const tini_ui_styles_t header = {
            .base = {
                .fit          = TINI_UI_FIT_COVER_X,
                .align        = TINI_UI_ALIGN_CENTER,
                .font_id      = gfx.fonts.renogare.id,
                .font_size    = 2.4 * GAME_SCALE(app.window.width / app.window.dpi),
                .palette.text = 0xFFFFFF,
                .opacity.text = title_alpha,
            },
        };

        const tini_ui_styles_t sub = {
            .base = {
                .fit          = TINI_UI_FIT_COVER_X,
                .align        = TINI_UI_ALIGN_CENTER,
                .margins[3]   = 32,
                .font_id      = gfx.fonts.renogare.id,
                .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                .palette.text = 0xFFFF00,
                .opacity.text = title_alpha,
            },
        };

        const tini_ui_styles_t button = {
            .base =
                {
                    .fit          = TINI_UI_FIT_COVER,
                    .align        = TINI_UI_ALIGN_CENTER,
                    .margins      = {8, 8, 8, 8},
                    .font_id      = gfx.fonts.renogare.id,
                    .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    .palette.text = 0xFFFFFF,
                    .opacity.text = title_alpha,
                },
            .hovered =
                {
                    .fit          = TINI_UI_FIT_COVER,
                    .align        = TINI_UI_ALIGN_CENTER,
                    .margins      = {8, 8, 8, 8},
                    .font_id      = gfx.fonts.renogare.id,
                    .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    .palette.text = 0xAAAAAA,
                    .opacity.text = title_alpha,
                },
            .focused =
                {
                    .fit          = TINI_UI_FIT_COVER,
                    .align        = TINI_UI_ALIGN_CENTER,
                    .margins      = {8, 8, 8, 8},
                    .font_id      = gfx.fonts.renogare.id,
                    .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    .palette.text = 0xFFFF00,
                    .opacity.text = title_alpha,
                },
            .active =
                {
                    .fit          = TINI_UI_FIT_COVER,
                    .align        = TINI_UI_ALIGN_CENTER,
                    .margins      = {8, 8, 8, 8},
                    .font_id      = gfx.fonts.renogare.id,
                    .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    .palette.text = 0xFFFF00,
                    .opacity.text = title_alpha,
                },
            .clicked =
                {
                    .fit          = TINI_UI_FIT_COVER,
                    .align        = TINI_UI_ALIGN_CENTER,
                    .margins      = {8, 8, 8, 8},
                    .font_id      = gfx.fonts.renogare.id,
                    .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    .palette.text = 0xFFFF00,
                    .opacity.text = title_alpha,
                },
            .disabled = {
                .fit          = TINI_UI_FIT_COVER,
                .align        = TINI_UI_ALIGN_CENTER,
                .margins      = {8, 8, 8, 8},
                .font_id      = gfx.fonts.renogare.id,
                .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                .palette.text = 0x666666,
                .opacity.text = title_alpha,
            },
        };

        tini_ui_widget_t* container = tini_ui_widget(TINI_UI_FLAGS_NONE, root, "#container");

        tini_ui_push_parent(container);
        {
            switch (menu.curr.page)
            {
                case MENU_PAGE_TITLE:
                {
                    tini_ui_styles_t text = {
                        .base = {
                            .fit          = TINI_UI_FIT_COVER_X,
                            .align        = TINI_UI_ALIGN_CENTER,
                            .margins[2]   = 32,
                            .margins[3]   = 64,
                            .padding      = {32, 32, 32, 32},
                            .font_id      = gfx.fonts.renogare.id,
                            .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                            .palette.text = 0xFFFFFF,
                            .opacity.text = 1,
                        },
                    };

                    tini_ui_push_id("##MenuTitle");
                    tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "###spacer1");
                    tini_ui_widget(TINI_UI_FLAGS_NONE, text, "Press any key...");
                    tini_ui_pop_id();

                    if (input.state == TINI_UI_INPUT_CLICKED || input.state == TINI_UI_INPUT_CONFIRM)
                    {
                        tini_rt_queue_push(
                            menu.curr.routines,
                            (tini_rt_task_desc_t){
                                .fn        = menu_routines_title_intro_transition,
                                .blocking  = true,
                                .user_data = &ctx,
                            }
                        );
                    }
                }
                break;

                case MENU_PAGE_START:
                {
                    tini_ui_push_id("##MenuStart");

                    tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "###spacer1");
                    tini_ui_widget(TINI_UI_FLAGS_NONE, header, "Loot Quest 64");
                    tini_ui_widget(TINI_UI_FLAGS_NONE, sub, "A Puzzle Adventure");

                    tini_ui_styles_t bar = {
                        .base = {
                            .fit    = TINI_UI_FIT_COVER,
                            .align  = TINI_UI_ALIGN_CENTER,
                            .layout = TINI_UI_LAYOUT_HORIZONTAL,
                        },
                    };

                    tini_ui_widget_t* menubar = tini_ui_widget(TINI_UI_FLAGS_NONE, bar, "###MenuBar");

                    tini_ui_push_parent(menubar);
                    {
                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "###spacer1");

                        tini_ui_widget_t* how_to_play = tini_ui_widget(TINI_UI_BUTTON, button, "Tutorial");
                        tini_ui_widget_t* new_game    = tini_ui_widget(TINI_UI_BUTTON | (!tutorial.completed ? TINI_UI_FLAGS_DISABLED : 0), button, "New Game");
#ifndef __EMSCRIPTEN__
                        tini_ui_widget_t* options = tini_ui_widget(TINI_UI_BUTTON, button, "Options");
                        tini_ui_widget_t* quit    = tini_ui_widget(TINI_UI_BUTTON, button, "Quit");
#endif

                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer4");

                        if (TINI_UI_CLICKED(how_to_play))
                        {
                            tini_rt_queue_pop(menu.curr.routines);
                            tini_rt_queue_push(
                                menu.curr.routines,
                                (tini_rt_task_desc_t){
                                    .fn        = menu_routines_title_outro_transition_tutorial,
                                    .blocking  = true,
                                    .user_data = &ctx,
                                }
                            );
                        }

                        if (TINI_UI_CLICKED(new_game))
                        {
                            tini_rt_queue_pop(menu.curr.routines);
                            tini_rt_queue_push(
                                menu.curr.routines,
                                (tini_rt_task_desc_t){
                                    .fn        = menu_routines_title_outro_transition_game,
                                    .blocking  = true,
                                    .user_data = &ctx,
                                }
                            );
                        }

#ifndef __EMSCRIPTEN__
                        if (TINI_UI_CLICKED(options))
                        {
                            menu.curr.page = MENU_PAGE_OPTNS;
                        }

                        if (TINI_UI_CLICKED(quit))
                        {
                            tini_scene_manager_queue_scene(app.scenes.offload);
                        }
#endif
                    }
                    tini_ui_pop_parent();

                    tini_ui_pop_id();
                }
                break;

                    // case MENU_PAGE_OPTNS:
                    // {
                    //     tini_ui_push_id("##OptionsMenu");
                    //     tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer3");
                    //     tini_ui_widget(TINI_UI_FLAGS_NONE, header, "Options");
                    //
                    //     tini_ui_styles_t spacer = {
                    //         .base.fit = TINI_UI_FIT_COVER_X,
                    //     };
                    //
                    //     tini_ui_styles_t veritcal = {
                    //         .base.fit    = TINI_UI_FIT_COVER_X,
                    //         .base.layout = TINI_UI_LAYOUT_VERTICAL,
                    //     };
                    //
                    //     tini_ui_styles_t text = {
                    //         .base = {
                    //             .align        = TINI_UI_ALIGN_CENTER,
                    //             .margins[2]   = 8,
                    //             .margins[3]   = 8,
                    //             .padding      = {16, 16, 8, 8},
                    //             .font_id      = gfx.fonts.renogare.id,
                    //             .font_size    = 2.4 * GAME_SCALE(app.window.width / app.window.dpi),
                    //             .palette.text = 0xFFFFFF,
                    //             .opacity.text = 1,
                    //         },
                    //     };
                    //
                    //     const tini_ui_styles_t button = {
                    //         .base =
                    //             {
                    //                 .align        = TINI_UI_ALIGN_CENTER,
                    //                 .margins      = {8, 8, 8, 8},
                    //                 .padding      = {16, 16, 8, 8},
                    //                 .font_id      = gfx.fonts.renogare.id,
                    //                 .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    //                 .palette.text = 0xFFFFFF,
                    //                 .opacity.text = 1,
                    //             },
                    //         .hovered =
                    //             {
                    //                 .align        = TINI_UI_ALIGN_CENTER,
                    //                 .margins      = {8, 8, 8, 8},
                    //                 .padding      = {16, 16, 8, 8},
                    //                 .font_id      = gfx.fonts.renogare.id,
                    //                 .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    //                 .palette.text = 0xAAAAAA,
                    //                 .opacity.text = 1,
                    //             },
                    //         .focused =
                    //             {
                    //                 .align        = TINI_UI_ALIGN_CENTER,
                    //                 .margins      = {8, 8, 8, 8},
                    //                 .padding      = {16, 16, 8, 8},
                    //                 .font_id      = gfx.fonts.renogare.id,
                    //                 .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    //                 .palette.text = 0xFFFF00,
                    //                 .opacity.text = 1,
                    //             },
                    //         .active =
                    //             {
                    //                 .align        = TINI_UI_ALIGN_CENTER,
                    //                 .margins      = {8, 8, 8, 8},
                    //                 .padding      = {16, 16, 8, 8},
                    //                 .font_id      = gfx.fonts.renogare.id,
                    //                 .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    //                 .palette.text = 0xFFFF00,
                    //                 .opacity.text = 1,
                    //             },
                    //         .disabled = {
                    //             .align        = TINI_UI_ALIGN_CENTER,
                    //             .margins      = {8, 8, 8, 8},
                    //             .padding      = {16, 16, 8, 8},
                    //             .font_id      = gfx.fonts.renogare.id,
                    //             .font_size    = 1.2 * GAME_SCALE(app.window.width / app.window.dpi),
                    //             .palette.text = 0x666666,
                    //             .opacity.text = 1,
                    //         },
                    //     };
                    //
                    //     tini_ui_widget_t* fullscreen = tini_ui_widget(TINI_UI_BUTTON, button, "Fullscreen: %s", app.window.is_fullscreen ? "On" : "Off");
                    //     tini_ui_widget_t* vsync      = tini_ui_widget(TINI_UI_BUTTON, button, "Vertical Sync: %s", app.window.is_vsync ? "On" : "Off");
                    //
                    //     if (TINI_UI_CLICKED(vsync))
                    //     {
                    //         app.window.is_vsync = !app.window.is_vsync;
                    //
                    //         tini_app_platform_window_vsync(app.window.is_vsync);
                    //     }
                    //
                    //     if (TINI_UI_CLICKED(fullscreen))
                    //     {
                    //         app.window.is_fullscreen = !app.window.is_fullscreen;
                    //
                    //         tini_app_platform_window_fullscreen(app.window.is_fullscreen);
                    //     }
                    //
                    //     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##volume-section"));
                    //     {
                    //         tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer-sliders-1");
                    //         tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, veritcal, "##sliders-parent"));
                    //         {
                    //             {
                    //                 tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##slider-resolution");
                    //
                    //                 tini_ui_push_parent(slider);
                    //                 {
                    //                     static int resolutions[] = {
                    //                         640,
                    //                         960,
                    //                         1920,
                    //                     };
                    //
                    //                     int count      = sizeof(resolutions) / sizeof(int);
                    //                     int selected   = -1;
                    //                     int resolution = app.window.resolution;
                    //
                    //                     for (int i = 0; i < count; ++i)
                    //                     {
                    //                         if (resolution == resolutions[i])
                    //                         {
                    //                             selected = i;
                    //                         }
                    //                     }
                    //
                    //                     assert(selected > -1);
                    //
                    //                     tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (selected <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                    //                     tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", resolution);
                    //                     tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (selected >= count ? TINI_UI_FLAGS_DISABLED : 0), button, ">");
                    //
                    //                     if (TINI_UI_CLICKED(up))
                    //                     {
                    //                         ++selected;
                    //
                    //                         app.window.resolution = resolutions[selected];
                    //                         app_events_resize();
                    //                     }
                    //
                    //                     if (TINI_UI_CLICKED(down))
                    //                     {
                    //                         --selected;
                    //
                    //                         app.window.resolution = resolutions[selected];
                    //                         app_events_resize();
                    //                     }
                    //                 }
                    //                 tini_ui_pop_parent();
                    //             }
                    //
                    //             {
                    //                 tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##slider-sfx");
                    //
                    //                 tini_ui_push_parent(slider);
                    //                 {
                    //                     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##text"));
                    //                     {
                    //                         tini_ui_widget(TINI_UI_FLAGS_NONE, text, "SFX");
                    //                     }
                    //                     tini_ui_pop_parent();
                    //
                    //                     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, (tini_ui_styles_t){0}, "##buttons"));
                    //                     {
                    //                         int volume = audio.volume.sfx * 100;
                    //
                    //                         tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                    //                         tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", volume);
                    //                         tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume >= 100 ? TINI_UI_FLAGS_DISABLED : 0), button, ">");
                    //
                    //                         if (TINI_UI_CLICKED(up))
                    //                         {
                    //                             volume += 10;
                    //                         }
                    //
                    //                         if (TINI_UI_CLICKED(down))
                    //                         {
                    //                             volume -= 10;
                    //                         }
                    //
                    //                         volume = glm_clamp(volume, 0, 100);
                    //
                    //                         audio.volume.sfx = volume / (float)100;
                    //                     }
                    //                     tini_ui_pop_parent();
                    //                 }
                    //                 tini_ui_pop_parent();
                    //             }
                    //
                    //             {
                    //                 tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##slider-music");
                    //
                    //                 tini_ui_push_parent(slider);
                    //                 {
                    //                     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##text"));
                    //                     {
                    //                         tini_ui_widget(TINI_UI_FLAGS_NONE, text, "Music");
                    //                     }
                    //                     tini_ui_pop_parent();
                    //
                    //                     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, (tini_ui_styles_t){0}, "##buttons"));
                    //                     {
                    //                         int volume = audio.volume.music * 100;
                    //
                    //                         tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                    //                         tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", volume);
                    //                         tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume >= 100 ? TINI_UI_FLAGS_DISABLED : 0), button, ">");
                    //
                    //                         if (TINI_UI_CLICKED(up))
                    //                         {
                    //                             volume += 10;
                    //                         }
                    //
                    //                         if (TINI_UI_CLICKED(down))
                    //                         {
                    //                             volume -= 10;
                    //                         }
                    //
                    //                         volume = glm_clamp(volume, 0, 100);
                    //
                    //                         audio.volume.music = volume / (float)100;
                    //
                    //                         tini_audio_channel_set_volume(audio.channels.music, audio.volume.music);
                    //                     }
                    //                     tini_ui_pop_parent();
                    //                 }
                    //                 tini_ui_pop_parent();
                    //             }
                    //
                    //             {
                    //                 tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##slider-ambience");
                    //
                    //                 tini_ui_push_parent(slider);
                    //                 {
                    //                     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##text"));
                    //                     {
                    //                         tini_ui_widget(TINI_UI_FLAGS_NONE, text, "Ambience");
                    //                     }
                    //                     tini_ui_pop_parent();
                    //
                    //                     tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, (tini_ui_styles_t){0}, "##buttons"));
                    //                     {
                    //                         int volume = audio.volume.ambience * 100;
                    //
                    //                         tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                    //                         tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", volume);
                    //                         tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume >= 100 ? TINI_UI_FLAGS_DISABLED : 0), button, ">");
                    //
                    //                         if (TINI_UI_CLICKED(up))
                    //                         {
                    //                             volume += 10;
                    //                         }
                    //
                    //                         if (TINI_UI_CLICKED(down))
                    //                         {
                    //                             volume -= 10;
                    //                         }
                    //
                    //                         volume = glm_clamp(volume, 0, 100);
                    //
                    //                         audio.volume.ambience = volume / (float)100;
                    //
                    //                         tini_audio_channel_set_volume(audio.channels.ambience, audio.volume.ambience);
                    //                     }
                    //                     tini_ui_pop_parent();
                    //                 }
                    //                 tini_ui_pop_parent();
                    //             }
                    //         }
                    //         tini_ui_pop_parent();
                    //         tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer-sliders-2");
                    //     }
                    //     tini_ui_pop_parent();
                    //
                    //     tini_ui_widget_t* back = tini_ui_widget(TINI_UI_BUTTON, button, "Back");
                    //
                    //     if (TINI_UI_CLICKED(back))
                    //     {
                    //         menu.curr.page = MENU_PAGE_START;
                    //     }
                    //
                    //     tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer4");
                    //     tini_ui_pop_id();
                    // }
                    // break;

                default: break;
            }
        }
        tini_ui_pop_parent();
        tini_ui_frame_end();

        size_t            count   = tini_ui_build_get_renders_count(gfx.ui.game);
        tini_ui_render_t* renders = (tini_ui_render_t*)tini_mem_arena_alloc(gfx.arenas.widgets, count * sizeof(tini_ui_render_t));

        tini_ui_build(gfx.ui.game, renders);

        for (int i = 0; i < count; ++i)
        {
            tini_ui_render_t render = renders[i];
            tini_rgbf_t      rgb;

            tini_batch_set_vertex_int_all(7, 1);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_TL, render.radius[0]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_TR, render.radius[1]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_BR, render.radius[2]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_BL, render.radius[3]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_TL, render.border[0]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_TR, render.border[1]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_BR, render.border[2]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_BL, render.border[3]);

            rgb = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_border));

            tini_batch_set_vertex_vec2_all(2, render.border_dst[2] * 0.5, render.border_dst[3] * 0.5);
            tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_border);
            tini_batch_draw_rectangle(render.border_dst);

            rgb = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_background));

            tini_batch_set_vertex_vec2_all(2, render.rect_dst[2] * 0.5, render.rect_dst[3] * 0.5);
            tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_background);
            tini_batch_draw_rectangle(render.rect_dst);

            if (render.text != NULL)
            {
                size_t                  count = tini_font_get_glyphs_count(gfx.fonts.renogare.data, render.text);
                tini_font_atlas_draw_t* draws = (tini_font_atlas_draw_t*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(tini_font_atlas_draw_t));

                tini_font_draw_text(gfx.fonts.renogare.data, render.text_dst[0], render.text_dst[1], render.font_size, render.text, draws);

                for (int i = 0; i < count; ++i)
                {
                    tini_font_atlas_draw_t draw = draws[i];
                    tini_rgbf_t            rgb  = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_text));

                    float src[4] = {
                        draw.src[0] / gfx.fonts.renogare.data->resolution,
                        draw.src[1] / gfx.fonts.renogare.data->resolution,
                        draw.src[2] / gfx.fonts.renogare.data->resolution,
                        draw.src[3] / gfx.fonts.renogare.data->resolution,
                    };

                    float dst[4] = {
                        draw.dst[0],
                        draw.dst[1],
                        draw.dst[2],
                        draw.dst[3],
                    };

                    tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_text);
                    tini_batch_set_vertex_int_all(7, 0);
                    tini_batch_draw_texture(src, dst);
                }
            }
        }

        tini_batch_flush();
        tini_gfx_pass_end();
    }

    tini_gfx_pass_begin(&gfx.passes.backbuffer);
    tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.transition.data, "u_ease", 256);
    tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.transition.data, "u_cutoff", glm_lerp(menu.prev.transition, menu.curr.transition, alpha));
    tini_gfx_shader_pipeline_uniform_update_vec2(
        gfx.shader_pipelines.transition.data, "u_resolution",
        (vec2){
            app.window.width,
            app.window.height,
        }
    );
    tini_gfx_pass_draw((tini_gfx_pass_draw_t){
        .arrays =
            {
                .vertex_count   = 4,
                .instance_count = 1,
                .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
            },
        .mode = TINI_GFX_DRAW_MODE_ARRAYS,
    });
    tini_gfx_pass_end();

    tini_mem_arena_clear(gfx.arenas.render);
    tini_mem_arena_clear(gfx.arenas.widgets);
}

void game_scene_init(void* data)
{
    game.curr = (game_ctx_t){0};
    game.prev = (game_ctx_t){0};

    game.curr.camera = (game_camera_t){
        .yaw      = 270,
        .pitch    = -45,
        .fov      = 45,
        .znear    = 0.1,
        .zfar     = 200,
        .aspect   = app.window.aspect,
        .distance = 48,
        .position = {0, 0, 0},
    };

    game.prev.db       = tini_db_new();
    game.curr.db       = tini_db_new();
    game.curr.bvh      = tini_bvh_tree_new(glm_min(32, MODEL_INSTANCE_COUNT * 4), MODEL_INSTANCE_COUNT * 4);
    game.curr.arena    = tini_mem_arena_new(DEFAULT_MEMORY_BLOCK_SIZE);
    game.curr.routines = tini_rt_queue_new(8);

    tini_db_add_table(game.curr.db, game_actor_t);
    tini_db_add_table(game.curr.db, game_model_t);
    tini_db_add_table(game.curr.db, game_player_t);
    tini_db_add_table(game.curr.db, game_position_t);
    tini_db_add_table(game.curr.db, game_tile_ref_t);
    tini_db_add_table(game.curr.db, game_light_t);
    tini_db_add_table(game.curr.db, game_key_t);
    tini_db_add_table(game.curr.db, game_coin_t);
    tini_db_add_table(game.curr.db, tini_3d_transform_t);
    tini_db_add_table(game.curr.db, tini_3d_model_animator_t);

    gfx.light.direction[0] = -0.5;
    gfx.light.direction[1] = -1;
    gfx.light.direction[2] = -0.25;
    gfx.light.color        = TINI_HEX2RGBF(0xFFFFFF);
    gfx.light.ambient      = TINI_HEX2RGBF(0xFFFFFF);

    hex_grid_t grid = {
        .orientation = HEX_GRID_ORIENTATION_HORZ,
        .rows        = GRID_ROWS_COUNT,
        .cols        = GRID_COLS_COUNT,
    };
    game_tile_t*     grid_data = (game_tile_t*)CALLOC(grid.rows * grid.cols, sizeof(game_tile_t));
    hex_grid_view_t* grid_view = hex_grid_view_new(grid, 2);
    hex_grid_path_t* grid_path = hex_grid_path_new(grid);

    assert(grid_data);

    grid_path->grid = grid;
    grid_view->grid = grid;
    grid_path->data = grid_data;
    grid_view->data = grid_data;

    int player_q = -1;
    int player_r = -1;
    int dragon_q = -1;
    int dragon_r = -1;

    while (true)
    {
        for (int i = 0; i < grid.rows * grid.cols; ++i)
        {
            grid_data[i].child  = TINI_ID_NULL;
            grid_data[i].height = -1;
            grid_data[i].type   = GAME_TILE_TYPE_WATER;
        }

        int seed = rand();

        float off_x = (float)(seed % 10000) / 10;
        float off_y = (float)(seed % 10000) / 10;

        for (int row = 0; row < grid.rows; ++row)
        {
            for (int col = 0; col < grid.cols; ++col)
            {
                int q, r;

                switch (grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(row, col, &q, &r); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(row, col, &q, &r); break;
                }

                float lacunarity = 2;
                float gain       = 0.5;
                int   octaves    = 4;

                float noise_scale = 3;

                int   index  = hex_grid_get_index_at(grid, q, r);
                float shape  = game_utils_map_get_island_height(col, row, grid.cols, grid.rows, off_x, off_y, noise_scale, lacunarity, gain, octaves);
                float height = game_utils_map_get_terrain_height(col, row, grid.cols, grid.rows, off_x, off_y, noise_scale * 4, lacunarity, gain, octaves);

                grid_data[index].height = height;

                if (shape >= 0.5)
                {
                    if (height > 0.66)
                    {
                        grid_data[index].type = GAME_TILE_TYPE_MOUNTAIN;
                    }
                    else if (height < 0.33)
                    {
                        grid_data[index].type = GAME_TILE_TYPE_WATER;
                    }
                    else
                    {
                        grid_data[index].type = GAME_TILE_TYPE_GRASS;
                    }
                }
                else
                {
                    grid_data[index].height = -1;
                    grid_data[index].type   = GAME_TILE_TYPE_WATER;
                }
            }
        }

        int* queue       = (int*)MALLOC(grid.rows * grid.cols * sizeof(int));
        int* visited     = (int*)CALLOC(grid.rows * grid.cols, sizeof(int));
        int* island_id   = (int*)MALLOC(grid.rows * grid.cols * sizeof(int));
        int* island_size = (int*)CALLOC(grid.rows * grid.cols, sizeof(int));

        int island_count = 0;

        assert(queue);
        assert(visited);
        assert(island_id);
        assert(island_size);

        for (int i = 0; i < grid.rows * grid.cols; ++i)
        {
            island_id[i] = -1;
        }

        for (int row = 0; row < grid.rows; ++row)
        {
            for (int col = 0; col < grid.cols; ++col)
            {
                int q, r;

                switch (grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(row, col, &q, &r); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(row, col, &q, &r); break;
                }

                int index = hex_grid_get_index_at(grid, q, r);

                bool valid_island_type = grid_data[index].type == GAME_TILE_TYPE_GRASS || grid_data[index].type == GAME_TILE_TYPE_MOUNTAIN;

                if (valid_island_type && !visited[index])
                {
                    int front = 0;
                    int back  = 0;

                    queue[back++]             = index;
                    visited[index]            = 1;
                    island_id[index]          = island_count;
                    island_size[island_count] = 1;

                    while (front < back)
                    {
                        int current_idx = queue[front++];

                        int current_row = current_idx / grid.cols;
                        int current_col = current_idx % grid.cols;
                        int cq, cr;

                        switch (grid.orientation)
                        {
                            case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(current_row, current_col, &cq, &cr); break;
                            case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(current_row, current_col, &cq, &cr); break;
                        }

                        int neighbors[HEX_GRID_NEIGHBORS_COUNT][2];

                        hex_grid_get_neighbors_at(grid, cq, cr, neighbors);

                        for (int i = 0; i < HEX_GRID_NEIGHBORS_COUNT; ++i)
                        {
                            int nq = neighbors[i][0];
                            int nr = neighbors[i][1];

                            if (!hex_grid_is_valid_at(grid, nq, nr))
                            {
                                continue;
                            }

                            int n_index = hex_grid_get_index_at(grid, nq, nr);

                            bool valid_island_type = grid_data[n_index].type == GAME_TILE_TYPE_GRASS || grid_data[n_index].type == GAME_TILE_TYPE_MOUNTAIN;

                            if (valid_island_type && !visited[n_index])
                            {
                                visited[n_index]   = 1;
                                island_id[n_index] = island_count;
                                island_size[island_count]++;
                                queue[back++] = n_index;
                            }
                        }
                    }

                    ++island_count;
                }
            }
        }

        int largest_island_id = -1;
        int largest_size      = 0;

        for (int i = 0; i < island_count; ++i)
        {
            if (island_size[i] > largest_size)
            {
                largest_size      = island_size[i];
                largest_island_id = i;
            }
        }

        for (int i = 0; i < grid.rows * grid.cols; ++i)
        {
            if (island_id[i] != -1 && island_id[i] != largest_island_id)
            {
                grid_data[i].type = GAME_TILE_TYPE_WATER;
            }
        }

        memset(queue, 0, grid.rows * grid.cols * sizeof(int));
        memset(visited, 0, grid.rows * grid.cols * sizeof(int));
        memset(island_size, 0, grid.rows * grid.cols * sizeof(int));

        int main_island_id = -1;
        int max_size       = 0;

        island_count = 0;

        for (int i = 0; i < grid.rows * grid.cols; ++i)
        {
            island_id[i] = -1;
        }

        for (int row = 0; row < grid.rows; ++row)
        {
            for (int col = 0; col < grid.cols; ++col)
            {
                int q, r;

                switch (grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(row, col, &q, &r); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(row, col, &q, &r); break;
                }

                int index = hex_grid_get_index_at(grid, q, r);

                if (grid_data[index].type == GAME_TILE_TYPE_GRASS && !visited[index])
                {
                    int front = 0;
                    int back  = 0;

                    queue[back++]             = index;
                    visited[index]            = 1;
                    island_id[index]          = island_count;
                    island_size[island_count] = 1;

                    while (front < back)
                    {
                        int curr_idx = queue[front++];

                        int curr_row = curr_idx / grid.cols;
                        int curr_col = curr_idx % grid.cols;

                        int cq, cr;

                        switch (grid.orientation)
                        {
                            case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(curr_row, curr_col, &cq, &cr); break;
                            case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(curr_row, curr_col, &cq, &cr); break;
                        }

                        int neighbors[HEX_GRID_NEIGHBORS_COUNT][2];

                        hex_grid_get_neighbors_at(grid, cq, cr, neighbors);

                        for (int i = 0; i < HEX_GRID_NEIGHBORS_COUNT; ++i)
                        {
                            int nq = neighbors[i][0];
                            int nr = neighbors[i][1];

                            if (!hex_grid_is_valid_at(grid, nq, nr))
                            {
                                continue;
                            }

                            int n_idx = hex_grid_get_index_at(grid, nq, nr);

                            if (grid_data[n_idx].type == GAME_TILE_TYPE_GRASS && !visited[n_idx])
                            {
                                visited[n_idx]   = 1;
                                island_id[n_idx] = island_count;
                                island_size[island_count]++;
                                queue[back++] = n_idx;
                            }
                        }
                    }

                    ++island_count;
                }
            }
        }

        for (int i = 0; i < island_count; ++i)
        {
            if (island_size[i] > max_size)
            {
                max_size       = island_size[i];
                main_island_id = i;
            }
        }

        if (main_island_id > -1 || island_count > 1)
        {
            int* representative_cells = (int*)MALLOC(island_count * sizeof(int));

            for (int i = 0; i < island_count; ++i)
            {
                representative_cells[i] = -1;
            }

            for (int cidx = 0; cidx < grid.rows * grid.cols; ++cidx)
            {
                int iid = island_id[cidx];

                if (iid != -1 && representative_cells[iid] == -1)
                {
                    representative_cells[iid] = cidx;
                }
            }

            for (int i = 0; i < island_count; ++i)
            {
                if (i == main_island_id)
                {
                    continue;
                }

                int rep = representative_cells[i];

                if (rep == -1)
                {
                    continue;
                }

                int rep_row = rep / grid.cols;
                int rep_col = rep % grid.cols;

                int rep_q, rep_r;

                switch (grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(rep_row, rep_col, &rep_q, &rep_r); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(rep_row, rep_col, &rep_q, &rep_r); break;
                }

                bool connected = false;
                int  max_range = grid.rows + grid.cols;

                int (*results)[2] = (int (*)[2])MALLOC(HEX_GRID_RANGE_COUNT(max_range) * sizeof(int));

                for (int n = 1; n < max_range && !connected; ++n)
                {
                    if (hex_grid_is_valid_at(grid, rep_q, rep_r))
                    {
                        continue;
                    }

                    memset(results, 0, HEX_GRID_RANGE_COUNT(n) * sizeof(int));

                    hex_grid_get_range_at(grid, rep_q, rep_r, n, results);

                    for (int k = 0; k < HEX_GRID_RANGE_COUNT(n); ++k)
                    {
                        int tq = results[k][0];
                        int tr = results[k][1];

                        if (tq == 0 && tr == 0 && n > 0)
                        {
                            break;
                        }

                        if (!hex_grid_is_valid_at(grid, tq, tr))
                        {
                            continue;
                        }

                        int t_idx = hex_grid_get_index_at(grid, tq, tr);

                        if (island_id[t_idx] == main_island_id)
                        {
                            bool found_path = hex_grid_find_path_to(grid_path, rep_q, rep_r, tq, tr);

                            if (found_path && grid_path->path_len > 0)
                            {
                                for (int i = 0; i < grid_path->path_len; ++i)
                                {
                                    int qq = grid_path->path[i][0];
                                    int rr = grid_path->path[i][1];

                                    int p_index = hex_grid_get_index_at(grid, qq, rr);

                                    if (grid_data[p_index].type == GAME_TILE_TYPE_MOUNTAIN)
                                    {
                                        grid_data[p_index].height = 0.5;
                                        grid_data[p_index].type   = GAME_TILE_TYPE_GRASS;
                                    }
                                }

                                connected = true;

                                break;
                            }
                            else
                            {
                                break;
                            }
                        }
                    }
                }

                FREE(results);
            }

            grid_path->path_len = 0;

            FREE(representative_cells);
        }

        FREE(queue);
        FREE(visited);
        FREE(island_id);
        FREE(island_size);

        for (int row = 0; row < grid.rows; ++row)
        {
            for (int col = 0; col < grid.cols; ++col)
            {
                int q, r;

                switch (grid.orientation)
                {
                    case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(row, col, &q, &r); break;
                    case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(row, col, &q, &r); break;
                }

                int index = hex_grid_get_index_at(grid, q, r);

                if (grid_data[index].type == GAME_TILE_TYPE_GRASS)
                {
                    game.curr.map.active[0] = q;
                    game.curr.map.active[1] = r;

                    break;
                }
            }
        }

        player_q = game.curr.map.active[0];
        player_r = game.curr.map.active[1];

        {
            int index = hex_grid_get_index_at(grid, player_q, player_r);

            float y = (grid_data[index].height - 0.66) * 8 + 0.5;

            vec2 center;

            switch (game.curr.map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(game.curr.map.active[0], game.curr.map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(game.curr.map.active[0], game.curr.map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
            }

            game.curr.player_id = game_factory_spawn_player(
                game.curr.db,
                &(game_factory_player_desc_t){
                    .player =
                        {
                            .health = 3,
                            .gold   = 0,
                        },
                    .model =
                        {
                            .model    = gfx.models.knight_idle.data,
                            .material = 1 | 2,
                            .transform =
                                {
                                    .position = {0, 0, 0},
                                    .rotation = {0, 0, 0},
                                    .scale    = {1, 1, 1},
                                },
                            .has_shadow = true,
                        },
                    .position =
                        {
                            .q     = game.curr.map.active[0],
                            .r     = game.curr.map.active[1],
                            .index = hex_grid_get_index_at(grid, game.curr.map.active[0], game.curr.map.active[1]),
                        },
                    .transform =
                        {
                            .position = {center[0], y, center[1]},
                            .rotation = {0, 15, 0},
                            .scale    = {1, 1, 1},
                        },
                }
            );
        }

        int sq          = game.curr.map.active[0];
        int sr          = game.curr.map.active[1];
        int start_index = hex_grid_get_index_at(grid, sq, sr);

        int best_q = sq, best_r = sr, best_index = start_index;
        int best_dist = 0;

        for (int row = 0; row < grid.rows; ++row)
        {
            for (int col = 0; col < grid.cols; ++col)
            {
                int q, r;

                if (grid.orientation == HEX_GRID_ORIENTATION_HORZ)
                {
                    hex_grid_get_axial_horz_at(row, col, &q, &r);
                }
                else
                {
                    hex_grid_get_axial_vert_at(row, col, &q, &r);
                }

                int index = hex_grid_get_index_at(grid, q, r);

                if (!hex_grid_is_valid_at(grid, q, r))
                {
                    continue;
                }

                if (grid_data[index].type == GAME_TILE_TYPE_WATER)
                {
                    continue;
                }

                int dist = hex_grid_get_distance_between(sq, sr, q, r);

                if (dist > best_dist)
                {
                    best_dist  = dist;
                    best_q     = q;
                    best_r     = r;
                    best_index = index;
                }
            }
        }

        grid_data[best_index].type = GAME_TILE_TYPE_GRASS;

        dragon_q = best_q;
        dragon_r = best_r;

        int index = best_index;

        game_model_instances_t* model = gfx.models.dragon.data;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(dragon_q, dragon_r, TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(dragon_q, dragon_r, TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_actor(
            game.curr.db,
            &(game_factory_actor_desc_t){
                .actor =
                    {
                        .type   = GAME_ACTOR_TYPE_DRAGON,
                        .health = 10,
                    },
                .model =
                    {
                        .model    = model,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = dragon_q,
                        .r     = dragon_r,
                        .index = index,
                    },
                .transform =
                    {
                        .position =
                            {
                                center[0],
                                (grid_data[index].height - 0.66) * 8,
                                center[1],
                            },
                        .rotation = {0, -120, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        game.curr.dragon_id = id;

        grid_data[index].child = id;

        grid_view->view_cb = view_cb;
        grid_path->cost_cb = cost_cb;
        grid_path->skip_cb = skip_cb_init;

        bool found = hex_grid_find_path_to(grid_path, player_q, player_r, dragon_q, dragon_r);

        if (!found)
        {
            tini_db_free_id(game.curr.db, game.curr.player_id);
            tini_db_free_id(game.curr.db, game.curr.dragon_id);

            continue;
        }

        size_t num_actors[GAME_ACTOR_TYPE_COUNT] = {
            [GAME_ACTOR_TYPE_RAT]     = 6,  //
            [GAME_ACTOR_TYPE_SLIME]   = 2,  //
            [GAME_ACTOR_TYPE_EYEBALL] = 4,  //
            [GAME_ACTOR_TYPE_SPIKE]   = 3,  //
            [GAME_ACTOR_TYPE_CHEST]   = 5,  //
            [GAME_ACTOR_TYPE_HEART]   = 7,  //
        };

        size_t total_needed = 0;

        for (int t = 0; t < GAME_ACTOR_TYPE_COUNT; ++t)
        {
            total_needed += num_actors[t];
        }

        const int clear_start = 3;
        const int clear_goal  = 3;

        size_t cand_count = 0;

        anchor_t* candidates = build_candidates(grid, grid_data, player_q, player_r, clear_start, dragon_q, dragon_r, clear_goal, &cand_count);

        if (candidates && cand_count > 0)
        {
            unsigned  rng_seed = (unsigned)rand();
            anchor_t* anchors  = select_well_spread_anchors(grid, candidates, cand_count, total_needed, rng_seed);

            if (anchors)
            {
                actor_placement_t* placements = (actor_placement_t*)MALLOC(sizeof(actor_placement_t) * total_needed);
                size_t             placed     = assign_types_to_anchors(anchors, (size_t)(total_needed <= cand_count ? total_needed : cand_count), num_actors, GAME_ACTOR_TYPE_COUNT, placements);

                assert(placed == total_needed);

                const int ELIG[3] = {
                    GAME_ACTOR_TYPE_RAT,
                    GAME_ACTOR_TYPE_SLIME,
                    GAME_ACTOR_TYPE_EYEBALL,
                };

                size_t count_by_type[3] = {0, 0, 0};

                for (size_t i = 0; i < placed; ++i)
                {
                    for (int t = 0; t < 3; ++t)
                    {
                        if (placements[i].type == ELIG[t])
                        {
                            ++count_by_type[t];
                            break;
                        }
                    }
                }

                size_t total_elig = count_by_type[0] + count_by_type[1] + count_by_type[2];
                size_t KEYS_N     = 5;

                assert(total_elig >= KEYS_N);

                uint8_t* has_key_flags = (uint8_t*)CALLOC(placed, 1);

                assert(has_key_flags);

                size_t   base[3]  = {0, 0, 0};
                unsigned rem[3]   = {0, 0, 0};
                size_t   base_sum = 0;

                for (int t = 0; t < 3; ++t)
                {
                    unsigned long prod = (unsigned long)KEYS_N * (unsigned long)count_by_type[t];

                    base[t] = (size_t)(prod / total_elig);
                    rem[t]  = (unsigned)(prod % total_elig);

                    base_sum += base[t];
                }

                size_t left = (KEYS_N > base_sum ? KEYS_N - base_sum : 0);

                int order[3] = {0, 1, 2};

                for (int i = 0; i < 2; ++i)
                {
                    int best = i;

                    for (int j = i + 1; j < 3; ++j)
                    {
                        if (rem[order[j]] > rem[order[best]] || (rem[order[j]] == rem[order[best]] && count_by_type[order[j]] > count_by_type[order[best]]))
                        {
                            best = j;
                        }
                    }

                    int tmp = order[i];

                    order[i]    = order[best];
                    order[best] = tmp;
                }

                for (int k = 0; k < 3 && left > 0; ++k)
                {
                    if (base[order[k]] < count_by_type[order[k]])
                    {
                        ++base[order[k]];
                        --left;
                    }
                }

                for (int pass = 0; left > 0 && pass < 3; ++pass)
                {
                    for (int k = 0; k < 3 && left > 0; ++k)
                    {
                        if (base[k] < count_by_type[k])
                        {
                            ++base[k];
                            --left;
                        }
                    }
                }

                int*   idx_lists[3] = {NULL, NULL, NULL};
                size_t curs[3]      = {0, 0, 0};

                for (int t = 0; t < 3; ++t)
                {
                    idx_lists[t] = (int*)MALLOC(sizeof(int) * count_by_type[t]);
                }

                for (size_t i = 0; i < placed; ++i)
                {
                    for (int t = 0; t < 3; ++t)
                    {
                        if (placements[i].type == ELIG[t])
                        {
                            idx_lists[t][curs[t]++] = (int)i;
                            break;
                        }
                    }
                }

                unsigned rng = rng_seed ? rng_seed : (unsigned)rand();

                for (int t = 0; t < 3; ++t)
                {
                    for (size_t n = count_by_type[t]; n > 1; --n)
                    {
                        rng                 = rng * 1664525u + 1013904223u;
                        size_t j            = (size_t)(rng % n);
                        int    tmp          = idx_lists[t][n - 1];
                        idx_lists[t][n - 1] = idx_lists[t][j];
                        idx_lists[t][j]     = tmp;
                    }

                    size_t take = (base[t] <= count_by_type[t]) ? base[t] : count_by_type[t];

                    for (size_t i = 0; i < take; ++i)
                    {
                        has_key_flags[idx_lists[t][i]] = 1;
                    }
                    FREE(idx_lists[t]);
                }

                for (size_t i = 0; i < placed; ++i)
                {
                    const actor_placement_t* p = &placements[i];

                    vec2 center;

                    switch (grid.orientation)
                    {
                        case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(p->q, p->r, TILE_RADIUS, &center[0], &center[1]); break;
                        case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(p->q, p->r, TILE_RADIUS, &center[0], &center[1]); break;
                    }

                    grid_data[p->index].type = GAME_TILE_TYPE_GRASS;

                    bool                    has_shadow = true;
                    float                   health     = 0;
                    game_model_instances_t* model      = NULL;

                    switch (p->type)
                    {
                        case GAME_ACTOR_TYPE_RAT:
                            has_shadow = true;
                            health     = 1;
                            model      = gfx.models.rat.data;
                            break;

                        case GAME_ACTOR_TYPE_SLIME:
                            has_shadow = true;
                            health     = 3;
                            model      = gfx.models.slime.data;
                            break;

                        case GAME_ACTOR_TYPE_EYEBALL:
                            has_shadow = true;
                            health     = 2;
                            model      = gfx.models.eyeball.data;
                            break;

                        case GAME_ACTOR_TYPE_SPIKE:
                            has_shadow = true;
                            model      = gfx.models.spike.data;
                            break;

                        case GAME_ACTOR_TYPE_CHEST:
                            has_shadow = true;
                            model      = gfx.models.chest.data;
                            break;

                        case GAME_ACTOR_TYPE_HEART:
                            has_shadow = false;
                            model      = gfx.models.heart.data;
                            break;

                        case GAME_ACTOR_TYPE_DRAGON:
                            has_shadow = true;
                            model      = gfx.models.dragon.data;
                            break;

                        default:
                        case GAME_ACTOR_TYPE_NONE:
                        case GAME_ACTOR_TYPE_COUNT: break;
                    }

                    const int angles[6] = {
                        0, 60, 120, 180, 240, 300,
                    };

                    float angle = angles[rand() % 6];

                    bool give_key = (has_key_flags && has_key_flags[i] != 0);

                    tini_id_t id = game_factory_spawn_actor(
                        game.curr.db,
                        &(game_factory_actor_desc_t){
                            .actor =
                                {
                                    .type    = p->type,
                                    .health  = health,
                                    .has_key = give_key,
                                },
                            .model =
                                {
                                    .model    = model,
                                    .material = 1 | 2,
                                    .transform =
                                        {
                                            .position = {0, 0, 0},
                                            .rotation = {0, 0, 0},
                                            .scale    = {1, 1, 1},
                                        },
                                    .has_shadow = has_shadow,
                                },
                            .position =
                                {
                                    .q     = p->q,
                                    .r     = p->r,
                                    .index = p->index,
                                },
                            .transform =
                                {
                                    .position =
                                        {
                                            center[0],
                                            -16,
                                            center[1],
                                        },
                                    .rotation = {0, angle, 0},
                                    .scale    = {1, 1, 1},
                                },
                        }
                    );

                    grid_data[p->index].child = id;
                }

                FREE(placements);
                FREE(anchors);
                FREE(has_key_flags);
            }

            FREE(candidates);
        }

        bool all_reachable = true;

        for (int idx = 0; idx < grid.rows * grid.cols && all_reachable; ++idx)
        {
            tini_id_t child = grid_data[idx].child;
            if (!child)
            {
                continue;
            }

            int t_row = idx / grid.cols;
            int t_col = idx % grid.cols;
            int tq, tr;

            switch (grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(t_row, t_col, &tq, &tr); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(t_row, t_col, &tq, &tr); break;
            }

            bool ok = hex_grid_find_path_to(grid_path, player_q, player_r, tq, tr);

            if (!ok)
            {
                all_reachable = false;
            }
        }

        if (!all_reachable)
        {
            tini_db_free_id(game.curr.db, game.curr.player_id);
            tini_db_free_id(game.curr.db, game.curr.dragon_id);

            for (int i = 0; i < grid.rows * grid.cols; ++i)
            {
                if (grid_data[i].child != TINI_ID_NULL)
                {
                    tini_db_free_id(game.curr.db, grid_data[i].child);
                }
            }

            continue;
        }

        break;
    }

    grid_path->skip_cb = skip_cb;

    game.curr.map.grid      = grid;
    game.curr.map.grid_data = grid_data;
    game.curr.map.grid_view = grid_view;
    game.curr.map.grid_path = grid_path;

    for (int row = 0; row < game.curr.map.grid.rows; ++row)
    {
        for (int col = 0; col < game.curr.map.grid.cols; ++col)
        {
            int  q, r;
            vec2 center;

            switch (game.curr.map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_get_axial_horz_at(row, col, &q, &r);
                    hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_get_axial_vert_at(row, col, &q, &r);
                    hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]);
                    break;
            }

            int              index = hex_grid_get_index_at(game.curr.map.grid, q, r);
            game_tile_type_t type  = game.curr.map.grid_data[index].type;

            if (type == GAME_TILE_TYPE_NONE || type == GAME_TILE_TYPE_WATER)
            {
                continue;
            }

            game_model_instances_t* model = NULL;

            switch (type)
            {
                case GAME_TILE_TYPE_GRASS: model = gfx.models.grass_tile.data; break;
                case GAME_TILE_TYPE_MOUNTAIN: model = gfx.models.mountain_tile.data; break;

                default:
                case GAME_TILE_TYPE_NONE:
                case GAME_TILE_TYPE_WATER: break;
            }

            game.curr.map.grid_data[index].q          = q;
            game.curr.map.grid_data[index].r          = r;
            game.curr.map.grid_data[index].index      = index;
            game.curr.map.grid_data[index].shown      = false;
            game.curr.map.grid_data[index].transition = 0;

            tini_id_t id = game_factory_spawn_tile(
                game.curr.db,
                &(game_factory_tile_desc_t){
                    .tile = &game.curr.map.grid_data[index],
                    .model =
                        {
                            .model = model,
                            .transform =
                                {
                                    .position = {0, 0, 0},
                                    .rotation = {0, 0, 0},
                                    .scale    = {1, 1, 1},
                                },
                            .has_shadow = false,
                        },
                    .position =
                        {
                            .q     = q,
                            .r     = r,
                            .index = index,
                        },
                    .transform =
                        {
                            .position =
                                {
                                    center[0],
                                    -32,
                                    center[1],
                                },
                            .rotation = {0, 90, 0},
                            .scale =
                                {
                                    TILE_RADIUS * 2,
                                    32,
                                    TILE_RADIUS * 2,
                                },
                        },
                }
            );

            game.curr.map.grid_data[index].id = id;
        }
    }

    hex_grid_get_visible_range_at(game.curr.map.grid_view, game.curr.map.active[0], game.curr.map.active[1]);

    for (int i = 0; i < game.curr.map.grid_view->view_len; ++i)
    {
        int q = game.curr.map.grid_view->view[i][0];
        int r = game.curr.map.grid_view->view[i][1];

        if (hex_grid_is_valid_at(game.curr.map.grid, q, r))
        {
            int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

            if (!game.curr.map.grid_data[index].shown)
            {
                game.curr.map.grid_data[index].shown      = true;
                game.curr.map.grid_data[index].transition = 0;

                if (tini_db_id_alive(game.curr.db, game.curr.map.grid_data[index].id))
                {
                    tini_3d_transform_t transform = {0};

                    tini_db_val(game.curr.db, game.curr.map.grid_data[index].id, tini_3d_transform_t, &transform);

                    const float base_y = (game.curr.map.grid_data[index].height - 0.66) * 8 - 16;

                    transform.position[1] = glm_lerp(base_y, -32, game.curr.map.grid_data[index].transition / TILE_TRANSITION_TIME);

                    tini_db_add(game.curr.db, game.curr.map.grid_data[index].id, tini_3d_transform_t, transform);
                }
            }
        }
    }

    tini_audio_mixer_find_open_channel(&audio.channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
    tini_audio_channel_sample_play(audio.channels.music, audio.samples.overworld.data);

    tini_audio_mixer_find_open_channel(&audio.channels.ambience, TINI_AUDIO_MIXER_FLAGS_NONE);
    tini_audio_channel_sample_play(audio.channels.ambience, audio.samples.daytime.data);

    tini_audio_channel_sample_loop(audio.channels.music, true);
    tini_audio_channel_sample_loop(audio.channels.ambience, true);
    tini_audio_channel_set_volume(audio.channels.music, audio.volume.music);
    tini_audio_channel_set_volume(audio.channels.ambience, audio.volume.ambience);
}

void game_scene_exit(void* data)
{
    tini_audio_channel_sample_stop(audio.channels.music);
    tini_audio_channel_sample_stop(audio.channels.ambience);

    tini_db_free(game.prev.db);
    tini_db_free(game.curr.db);
    tini_bvh_tree_free(game.curr.bvh);
    tini_mem_arena_free(game.curr.arena);
    tini_rt_queue_free(game.curr.routines);

    FREE(game.curr.map.grid_data);
}

void game_scene_events(int event, void* data)
{
    PROFILE_IN(__FUNCTION__);

    switch (event)
    {
        case TINI_APP_EVENT_RESIZE:
        {
            game.curr.camera.aspect = app.window.aspect;
        }
        break;

        default: break;
    }

    PROFILE_EX;
}

void game_scene_update(double dt, double total, void* data)
{
    PROFILE_IN(__FUNCTION__);

    {
        PROFILE_IN("tini_db_copy");
        tini_db_copy(game.curr.db, game.prev.db);
        PROFILE_EX;
    }

    memcpy(&game.prev.camera, &game.curr.camera, sizeof(game_camera_t));

    game.prev.transition      = game.curr.transition;
    game.prev.game_over_alpha = game.curr.game_over_alpha;

    if (game.curr.paused != GAME_PAUSE_STATE_CLOSED)
    {
        return;
    }

    tini_rt_queue_update(game.curr.routines, dt);

    const tini_3d_transform_t* transform = tini_db_get(game.curr.db, game.curr.player_id, tini_3d_transform_t);

    glm_vec3_copy(
        (vec3){
            transform->position[0] + 8,
            transform->position[1] + 8,
            transform->position[2] + 8,
        },
        gfx.light.position
    );

    if (game.curr.game_over)
    {
        return;
    }

    {
        PROFILE_IN("grid_update_path");

        for (int i = 0; i < game.curr.map.grid_view->view_len; ++i)
        {
            int q = game.curr.map.grid_view->view[i][0];
            int r = game.curr.map.grid_view->view[i][1];

            if (hex_grid_is_valid_at(game.curr.map.grid, q, r))
            {
                int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

                if (game.curr.map.grid_data[index].shown && game.curr.map.grid_data[index].transition > 0)
                {
                    --game.curr.map.grid_data[index].transition;

                    game.curr.map.grid_data[index].transition = glm_max(game.curr.map.grid_data[index].transition, 0);

                    tini_id_t id = game.curr.map.grid_data[index].id;

                    if (id != TINI_ID_NULL)
                    {
                        tini_3d_transform_t transform = {0};

                        tini_db_val(game.curr.db, id, tini_3d_transform_t, &transform);

                        if (game.curr.map.grid_data[index].transition > 0)
                        {
                            const float base_y = (game.curr.map.grid_data[index].height - 0.66) * 8 - 16;

                            transform.position[1] = glm_lerp(base_y, -32, game.curr.map.grid_data[index].transition / TILE_TRANSITION_TIME);
                        }

                        tini_db_add(game.curr.db, id, tini_3d_transform_t, transform);
                    }
                }
            }
        }

        PROFILE_EX;
    }

    game_systems_build_object_bvh(game.curr.db, tini_db_query(game.curr.db, game_model_t, tini_3d_transform_t), &game.curr);
    game_systems_transition_actor(game.curr.db, tini_db_query(game.curr.db, game_actor_t, tini_3d_transform_t), game.curr.map.grid_data);
    game_systems_animation_hearts(game.curr.db, tini_db_query(game.curr.db, game_actor_t, game_model_t), game.curr.map.grid_data);

    PROFILE_EX;
}

void game_scene_inputs(double dt, double total, void* data)
{
    PROFILE_IN(__FUNCTION__);

#ifndef __EMSCRIPTEN__
    if (tini_kb_keybind_button_press(&app.input.keybinds.escape) && !game.curr.game_over)
    {
        if (game.curr.paused == GAME_PAUSE_STATE_CLOSED)
        {
            game.curr.paused = GAME_PAUSE_STATE_OPENED;
        }
        else
        {
            game.curr.paused = GAME_PAUSE_STATE_CLOSED;
        }
    }

    if (game.curr.paused != GAME_PAUSE_STATE_CLOSED)
    {
        return;
    }
#endif

    static float pmx = 0;
    static float pmy = 0;

    float kx = 0;
    float ky = 0;

    if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_RIGHT))
    {
        tini_app_platform_input_mouse_position(&pmx, &pmy);
    }

    if (tini_app_platform_input_mouse_down(TINI_MOUSE_BUTTON_RIGHT) && tini_app_platform_input_mouse_moved())
    {
        float mx, my;

        tini_app_platform_input_mouse_position(&mx, &my);

        float dx = -(mx - pmx) * dt * MOUSE_SENSITIVITY;
        float dy = 0;  // -(my - pmy) * dt * MOUSE_SENSITIVITY;

        pmx = mx;
        pmy = my;

        game.curr.camera.pitch = fmaxf(CAMERA_MIN_PITCH, fminf(game.curr.camera.pitch, CAMERA_MAX_PITCH));

        float theta = glm_rad(game.curr.camera.yaw);
        float phi   = glm_rad(90 - game.curr.camera.pitch);

        theta -= glm_rad(dx);
        phi -= glm_rad(dy);

        phi = fmaxf(glm_rad(45), fminf(glm_rad(150), phi));

        game.curr.camera.yaw   = glm_deg(theta);
        game.curr.camera.pitch = 90 - glm_deg(phi);
    }

    if (tini_kb_keybind_button_down(&app.input.keybinds.left)) --kx;
    if (tini_kb_keybind_button_down(&app.input.keybinds.right)) ++kx;

    if (kx != 0 || ky != 0)
    {
        float dx = kx * KEY_LOOK_SPEED_DEG * dt;
        float dy = ky * KEY_LOOK_SPEED_DEG * dt;

        game.curr.camera.pitch = fmaxf(CAMERA_MIN_PITCH, fminf(game.curr.camera.pitch, CAMERA_MAX_PITCH));

        float theta = glm_rad(game.curr.camera.yaw);
        float phi   = glm_rad(90 - game.curr.camera.pitch);

        theta -= glm_rad(dx);
        phi -= glm_rad(dy);

        phi = fmaxf(glm_rad(45), fminf(glm_rad(150), phi));

        game.curr.camera.yaw   = glm_deg(theta);
        game.curr.camera.pitch = 90 - glm_deg(phi);
    }

    {
        if (game.curr.camera.yaw > 360)
        {
            game.curr.camera.yaw -= 720;
            game.prev.camera.yaw -= 720;
        }

        if (game.curr.camera.yaw < -360)
        {
            game.curr.camera.yaw += 720;
            game.prev.camera.yaw += 720;
        }

        if (game.curr.camera.pitch > 360)
        {
            game.curr.camera.pitch -= 720;
            game.prev.camera.pitch -= 720;
        }

        if (game.curr.camera.pitch < -360)
        {
            game.curr.camera.pitch += 720;
            game.prev.camera.pitch += 720;
        }
    }

    {
        const tini_3d_transform_t* transform = tini_db_get(game.curr.db, game.curr.player_id, tini_3d_transform_t);

        vec3 offset   = {0};
        vec3 position = {0};

        glm_vec3_copy((float*)transform->position, position);
        glm_vec3_add(position, (vec3){0, 2, 0}, position);
        glm_vec3_sub(game.curr.camera.position, position, offset);

        const float base_distance = game.curr.camera.distance;
        const float min_distance  = 0;

        float theta = glm_rad(game.curr.camera.yaw);
        float phi   = glm_rad(90 - game.curr.camera.pitch);

        float pitch    = 90 - glm_deg(phi);
        float distance = base_distance;

        if (pitch > 0)
        {
            float t = (1 - (fabsf(pitch) / 45));

            distance = min_distance + (base_distance - min_distance) * t;
        }

        offset[0] = distance * sinf(phi) * cosf(theta);
        offset[1] = distance * cosf(phi);
        offset[2] = distance * sinf(phi) * sinf(theta);

        glm_vec3_sub(position, offset, game.curr.camera.position);
    }

    if (game.curr.game_over)
    {
        return;
    }

    if (game.curr.dialogue && !game.curr.dialogue->completed)
    {
        return;
    }

    {
        float mx, my;

        tini_app_platform_input_mouse_position(&mx, &my);

#ifndef _WIN32
        mx *= app.window.dpi;
        my *= app.window.dpi;
#endif

        vec2 ndc = {2 * mx / app.window.width - 1, -(2 * my / app.window.height - 1)};
        vec4 clp = {ndc[0], ndc[1], -1, 1};
        vec4 eye;
        vec3 ray;

        glm_mat4_mulv(gfx.matrices.inv_projection, clp, eye);

        eye[2] = -1;
        eye[3] = 0;

        glm_mat4_mulv3(gfx.matrices.inv_view, eye, 0, ray);
        glm_vec3_normalize(ray);

        float denom = ray[1];

        if (fabsf(denom) >= 1e-6)
        {
            float t = -game.curr.camera.position[1] / denom;

            if (t >= 0)
            {
                vec3 hit;

                glm_vec3_scale(ray, t, hit);
                glm_vec3_add(game.curr.camera.position, hit, hit);

                int q, r;

                hex_grid_world_to_qr(&game.curr.map.grid, TILE_RADIUS, hit[0], hit[2], &q, &r);

                int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

                float y = game.curr.map.grid_data[index].height;

                t = (y - game.curr.camera.position[1]) / denom;

                if (t >= 0)
                {
                    glm_vec3_scale(ray, t, hit);
                    glm_vec3_add(game.curr.camera.position, hit, hit);

                    if (hex_grid_is_valid_at(game.curr.map.grid, q, r))
                    {
                        int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

                        bool is_water    = game.curr.map.grid_data[index].type == GAME_TILE_TYPE_WATER;
                        bool is_mountain = game.curr.map.grid_data[index].type == GAME_TILE_TYPE_MOUNTAIN;
                        bool is_hidden   = !game.curr.map.grid_data[index].shown;

                        bool is_valid_tile    = !is_water && !is_mountain && !is_hidden;
                        bool already_has_path = game.curr.map.is_traveling;

                        if (!already_has_path)
                        {
                            if (is_valid_tile)
                            {
                                int pq = game.curr.map.hovered[0];
                                int pr = game.curr.map.hovered[1];

                                if (pq != q || pr != r)
                                {
                                    game.curr.map.hovered[0] = q;
                                    game.curr.map.hovered[1] = r;

                                    game.curr.map.is_hovered = true;

                                    int qa = game.curr.map.active[0];
                                    int ra = game.curr.map.active[1];
                                    int qb = q;
                                    int rb = r;

                                    hex_grid_find_path_to(game.curr.map.grid_path, qa, ra, qb, rb);
                                }

                                if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_LEFT))
                                {
                                    if (game.curr.map.grid_path->path_len > 1)
                                    {
                                        game.curr.map.path_step    = 1;
                                        game.curr.map.is_traveling = true;
                                        game.curr.map.is_hovered   = false;
                                        game.curr.map.hovered[0]   = -1;
                                        game.curr.map.hovered[1]   = -1;

                                        tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

                                        if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
                                        {
                                            tini_audio_channel_synth_play(channel, audio.synths.move);
                                            tini_audio_channel_set_volume(channel, audio.volume.sfx);
                                        }

                                        for (int i = 1; i < game.curr.map.grid_path->path_len; ++i)
                                        {
                                            int q = game.curr.map.grid_path->path[i][0];
                                            int r = game.curr.map.grid_path->path[i][1];

                                            int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

                                            if (game.curr.map.grid_data[index].child != TINI_ID_NULL)
                                            {
                                                const game_actor_t* actor = tini_db_get(game.curr.db, game.curr.map.grid_data[index].child, game_actor_t);

                                                switch (actor->type)
                                                {
                                                    case GAME_ACTOR_TYPE_RAT:
                                                    case GAME_ACTOR_TYPE_SLIME:
                                                    case GAME_ACTOR_TYPE_EYEBALL:
                                                    {
                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_attack,
                                                                .blocking  = true,
                                                                .user_data = &ctx,
                                                            }
                                                        );

                                                        for (int i = 0; i < actor->health; ++i)
                                                        {
                                                            tini_rt_queue_push(
                                                                game.curr.routines,
                                                                (tini_rt_task_desc_t){
                                                                    .fn        = game_routines_player_pickup_gold,
                                                                    .blocking  = true,
                                                                    .user_data = &ctx,
                                                                }
                                                            );
                                                        }

                                                        if (actor->has_key)
                                                        {
                                                            tini_rt_queue_push(
                                                                game.curr.routines,
                                                                (tini_rt_task_desc_t){
                                                                    .fn        = game_routines_player_pickup_key,
                                                                    .blocking  = true,
                                                                    .user_data = &ctx,
                                                                }
                                                            );
                                                        }
                                                    }
                                                    break;

                                                    case GAME_ACTOR_TYPE_DRAGON:
                                                    {
                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_slay_dragon,
                                                                .blocking  = true,
                                                                .user_data = &ctx,
                                                            }
                                                        );

                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_victory,
                                                                .blocking  = true,
                                                                .user_data = &ctx,
                                                            }
                                                        );
                                                    }
                                                    break;

                                                    case GAME_ACTOR_TYPE_CARDBOARD:
                                                    {
                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_slay_cardboard,
                                                                .blocking  = true,
                                                                .user_data = &ctx,
                                                            }
                                                        );
                                                    }
                                                    break;

                                                    default: break;
                                                }
                                            }

                                            tini_rt_queue_push(
                                                game.curr.routines,
                                                (tini_rt_task_desc_t){
                                                    .fn        = game_routines_traverse_path,
                                                    .blocking  = true,
                                                    .user_data = &ctx,
                                                }
                                            );

                                            if (game.curr.map.grid_data[index].child != TINI_ID_NULL)
                                            {
                                                const game_actor_t* actor = tini_db_get(game.curr.db, game.curr.map.grid_data[index].child, game_actor_t);

                                                switch (actor->type)
                                                {
                                                    case GAME_ACTOR_TYPE_HEART:
                                                    {
                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_pickup_heart,
                                                                .blocking  = false,
                                                                .user_data = &ctx,
                                                            }
                                                        );
                                                    }
                                                    break;

                                                    case GAME_ACTOR_TYPE_CHEST:
                                                    {
                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_pickup_chest,
                                                                .blocking  = true,
                                                                .user_data = &ctx,
                                                            }
                                                        );
                                                    }
                                                    break;

                                                    case GAME_ACTOR_TYPE_SPIKE:
                                                    {
                                                        tini_rt_queue_push(
                                                            game.curr.routines,
                                                            (tini_rt_task_desc_t){
                                                                .fn        = game_routines_player_stepon_spike,
                                                                .blocking  = true,
                                                                .user_data = &ctx,
                                                            }
                                                        );
                                                    }
                                                    break;

                                                    default: break;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            else
                            {
                                game.curr.map.path_step           = 0;
                                game.curr.map.grid_path->path_len = 0;

                                game.curr.map.hovered[0] = -1;
                                game.curr.map.hovered[1] = -1;

                                game.curr.map.is_hovered = false;
                            }
                        }
                    }
                }
            }
        }
    }

    PROFILE_EX;
}

void game_scene_render(double dt, double total, double alpha, void* data)
{
    PROFILE_IN(__FUNCTION__);

#ifdef DEBUG
    gfx.draw_calls_count = 0;
    gfx.indices_count    = 0;
    gfx.vertices_count   = 0;
    gfx.indices_size     = 0;
    gfx.vertices_size    = 0;
#endif

    if (game.curr.paused == GAME_PAUSE_STATE_CLOSED)
    {
        game.curr.accumulator += dt;
    }

    total = game.curr.accumulator;

    game_camera_t camera = {
        .yaw    = glm_lerp(game.prev.camera.yaw, game.curr.camera.yaw, alpha),
        .pitch  = glm_lerp(game.prev.camera.pitch, game.curr.camera.pitch, alpha),
        .fov    = glm_lerp(game.prev.camera.fov, game.curr.camera.fov, alpha),
        .zfar   = glm_lerp(game.prev.camera.zfar, game.curr.camera.zfar, alpha),
        .znear  = glm_lerp(game.prev.camera.znear, game.curr.camera.znear, alpha),
        .aspect = glm_lerp(game.prev.camera.aspect, game.curr.camera.aspect, alpha),
    };

    {
        PROFILE_IN("compute_camera_matrix");

        vec3 target;
        vec3 forward;

        glm_vec3_copy(GLM_VEC3_ZERO, target);
        glm_vec3_copy(GLM_VEC3_ZERO, forward);

        forward[0] = cosf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));
        forward[1] = sinf(glm_rad(camera.pitch));
        forward[2] = sinf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));

        glm_vec3_lerp(game.prev.camera.position, game.curr.camera.position, alpha, camera.position);
        glm_vec3_normalize(forward);
        glm_vec3_add(camera.position, forward, target);
        glm_mat4_identity(gfx.matrices.view);
        glm_mat4_identity(gfx.matrices.projection);
        glm_lookat(camera.position, target, GLM_YUP, gfx.matrices.view);
        glm_perspective(glm_rad(camera.fov), camera.aspect, camera.znear, camera.zfar, gfx.matrices.projection);
        glm_mat4_mul(gfx.matrices.projection, gfx.matrices.view, gfx.matrices.vp);
        glm_mat4_inv(gfx.matrices.view, gfx.matrices.inv_view);
        glm_mat4_inv(gfx.matrices.projection, gfx.matrices.inv_projection);

        PROFILE_EX;
    }

    PROFILE_IN("query_renderables");

    tini_iter_t       query            = tini_db_query(game.curr.db, game_model_t, tini_3d_transform_t);
    tini_bvh_index_t* in_frustum       = (tini_bvh_index_t*)tini_mem_arena_alloc(gfx.arenas.render, query.count * sizeof(tini_bvh_index_t));
    size_t            in_frustum_count = 0;

    PROFILE_EX;

    PROFILE_IN("update_passes");

    gfx.passes.forward.water = (tini_gfx_pass_t){
        .name            = "Water",
        .textures        = (tini_gfx_texture_t[]){gfx.targets.deferred.geometry->depth_texture},
        .textures_count  = 1,
        .shader_pipeline = gfx.shader_pipelines.forward.water.data,
        .render_target   = gfx.targets.forward.water,
        .viewport =
            {
                0,
                0,
                gfx.targets.forward.water->width,
                gfx.targets.forward.water->height,
            },
        .clear        = {.clear = TINI_GFX_CLEAR_ALL},
        .cull         = TINI_GFX_CULL_BACK,
        .should_clear = true,
    };

    gfx.passes.forward.cloud = (tini_gfx_pass_t){
        .name            = "Clouds",
        .shader_pipeline = gfx.shader_pipelines.forward.cloud.data,
        .render_target   = gfx.targets.forward.cloud,
        .viewport =
            {
                0,
                0,
                gfx.targets.forward.cloud->width,
                gfx.targets.forward.cloud->height,
            },
        .clear        = {.clear = TINI_GFX_CLEAR_ALL},
        .cull         = TINI_GFX_CULL_BACK,
        .depth        = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear = true,
    };

    gfx.passes.forward.damage = (tini_gfx_pass_t){
        .name            = "Damage",
        .textures        = gfx.textures.sprite->user_data,
        .textures_count  = 1,
        .shader_pipeline = gfx.shader_pipelines.forward.damage.data,
        .render_target   = gfx.targets.forward.damage,
        .viewport =
            {
                0,
                0,
                gfx.targets.forward.damage->width,
                gfx.targets.forward.damage->height,
            },
        .clear        = {.clear = TINI_GFX_CLEAR_ALL},
        .cull         = TINI_GFX_CULL_BACK,
        .blend        = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        .depth        = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear = true,
    };

    gfx.passes.forward.inventory = (tini_gfx_pass_t){
        .name            = "Inventory",
        .shader_pipeline = gfx.shader_pipelines.forward.inventory.data,
        .render_target   = gfx.targets.forward.inventory,
        .viewport =
            {
                0,
                0,
                gfx.targets.forward.inventory->width,
                gfx.targets.forward.inventory->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_ALL},
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = false,
        .should_write_depth = true,
    };

    gfx.passes.deferred.shadows = (tini_gfx_pass_t){
        .name            = "Shadows",
        .shader_pipeline = gfx.shader_pipelines.deferred.shadows.data,
        .render_target   = gfx.targets.deferred.shadows,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.shadows->width,
                gfx.targets.deferred.shadows->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_DEPTH},
        .cull               = TINI_GFX_CULL_FRONT,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = false,
        .should_write_depth = true,
    };

    gfx.passes.deferred.geometry = (tini_gfx_pass_t){
        .name            = "Geometry",
        .shader_pipeline = gfx.shader_pipelines.deferred.geometry.data,
        .render_target   = gfx.targets.deferred.geometry,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.geometry->width,
                gfx.targets.deferred.geometry->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_ALL},
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = false,
        .should_write_depth = true,
    };

    gfx.passes.deferred.lighting = (tini_gfx_pass_t){
        .name = "Lighting",
        .textures =
            (tini_gfx_texture_t[]){
                gfx.targets.deferred.geometry->color_attachments_textures[0],
                gfx.targets.deferred.geometry->color_attachments_textures[1],
                gfx.targets.deferred.geometry->depth_texture,
                gfx.targets.deferred.shadows->depth_texture,
            },
        .textures_count  = 4,
        .shader_pipeline = gfx.shader_pipelines.deferred.lighting.data,
        .render_target   = gfx.targets.deferred.lighting,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.lighting->width,
                gfx.targets.deferred.lighting->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_ALL},
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = true,
        .should_write_depth = true,
    };

    const tini_gfx_texture_t* texture = gfx.targets.game->color_attachments_textures;

#ifdef DEBUG
    texture = dbg.viewport_active_buffer;

    if (dbg.viewport_fullscreen)
    {
        texture = gfx.targets.game->color_attachments_textures;
    }
#endif

    gfx.passes.backbuffer = (tini_gfx_pass_t){
        .name            = "Backbuffer",
        .textures        = texture,
        .textures_count  = 1,
        .shader_pipeline = gfx.shader_pipelines.transition.data,
        .viewport =
            {
                0,
                0,
                app.window.width,
                app.window.height,
            },
        .cull = TINI_GFX_CULL_BACK,
    };

    PROFILE_EX;

    if (!gfx.passes.deferred.skip_shadows)
    {
        PROFILE_IN("render_deferred_shadows");

        static uint64_t frame = 1;

        ++frame;

        if (frame % SHADOW_FRAME_PER_DRAW == 0)
        {
            PROFILE_IN("compute_shadow_matrices");

            bool shadow_in_frustum = false;

            float size = 24;

            vec3 target;
            vec3 direction;

            glm_vec3_normalize_to(gfx.light.direction, direction);
            glm_vec3_add(gfx.light.position, direction, target);

            glm_ortho(-size, size, -size, size, camera.znear, camera.zfar, gfx.shadows.projections);
            glm_lookat(gfx.light.position, target, GLM_YUP, gfx.shadows.views);
            glm_mat4_mul(gfx.shadows.projections, gfx.shadows.views, gfx.shadows.vps);

            if (frustum_bounds_vs_frustum(gfx.shadows.vps, gfx.matrices.vp))
            {
                shadow_in_frustum = frustum_vs_frustum(gfx.shadows.vps, gfx.matrices.vp);
            }

            PROFILE_EX;

            gfx.passes.active = &gfx.passes.deferred.shadows;

            tini_gfx_pass_begin(&gfx.passes.deferred.shadows);
            tini_gfx_clear(gfx.passes.deferred.shadows.clear);

            if (shadow_in_frustum)
            {
                int index    = 0 % (SHADOWMAP_PER_ROW * SHADOWMAP_PER_ROW);
                int row      = index / SHADOWMAP_PER_ROW;
                int col      = index % SHADOWMAP_PER_ROW;
                int offset_x = col * SHADOWMAP_TEX_SIZE;
                int offset_y = row * SHADOWMAP_TEX_SIZE;

                PROFILE_IN("frustum_get_visible_shadows");
                frustum_get_visible(game.curr.bvh, gfx.shadows.vps, in_frustum, &in_frustum_count);
                PROFILE_EX;

                for (tini_asset_t* ptr = (tini_asset_t*)tini_asset_importer_begin(app.assets.models); ptr != tini_asset_importer_end(app.assets.models); ++ptr)
                {
                    game_model_instances_t* model = (game_model_instances_t*)ptr->data;

                    model->count = 0;
                }

                for (int i = 0; i < in_frustum_count; ++i)
                {
                    tini_bvh_data_t* data = tini_bvh_tree_get_data_at(game.curr.bvh, in_frustum[i]);

                    const tini_id_t* id = (const tini_id_t*)data;

                    if (!tini_db_id_alive(game.curr.db, *id) || !tini_db_id_alive(game.prev.db, *id))
                    {
                        continue;
                    }

                    if (tini_db_has(game.curr.db, *id, game_position_t))
                    {
                        const game_position_t* position = tini_db_get(game.curr.db, *id, game_position_t);

                        if (!game.curr.map.grid_data[position->index].shown)
                        {
                            continue;
                        }
                    }

                    const game_model_t*        model          = tini_db_get(game.curr.db, *id, game_model_t);
                    const tini_3d_transform_t* curr_transform = tini_db_get(game.curr.db, *id, tini_3d_transform_t);
                    const tini_3d_transform_t* prev_transform = tini_db_get(game.prev.db, *id, tini_3d_transform_t);

                    if (!model->has_shadow)
                    {
                        continue;
                    }

                    tini_3d_transform_t transform = {0};

                    PROFILE_IN("compute_model_shadow_transform");

                    glm_vec3_lerp((float*)prev_transform->position, (float*)curr_transform->position, alpha, transform.position);
                    glm_vec3_lerp((float*)prev_transform->rotation, (float*)curr_transform->rotation, alpha, transform.rotation);
                    glm_vec3_lerp((float*)prev_transform->scale, (float*)curr_transform->scale, alpha, transform.scale);

                    tini_3d_vqs_t world    = tini_3d_transform_to_vqs(&transform);
                    tini_3d_vqs_t local    = tini_3d_transform_to_vqs(&model->transform);
                    tini_3d_vqs_t absolute = tini_3d_vqs_absolute_transform(&local, &world);

                    tini_3d_transform_t final = tini_3d_vqs_to_transform(&absolute);

                    memcpy(&model->model->transforms[model->model->count], &final, sizeof(tini_3d_transform_t));
                    ++model->model->count;

                    PROFILE_EX;
                }

                tini_gfx_viewport(offset_x, offset_y, SHADOWMAP_TEX_SIZE, SHADOWMAP_TEX_SIZE);
                tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.shadows.data, "u_view", (float*)gfx.shadows.views);
                tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.shadows.data, "u_projection", (float*)gfx.shadows.projections);

                for (tini_asset_t* ptr = (tini_asset_t*)tini_asset_importer_begin(app.assets.models); ptr != tini_asset_importer_end(app.assets.models); ++ptr)
                {
                    const game_model_instances_t* model = (game_model_instances_t*)ptr->data;

                    if (model->count > 0)
                    {
                        model_render(MODEL_RENDER_PASS_SHADOW, model->model, model->tints, model->materials, model->transforms, model->count);
                    }
                }
            }

            tini_gfx_pass_end();
        }

        PROFILE_EX;
    }

    if (!gfx.passes.deferred.skip_geometry)
    {
        PROFILE_IN("render_deferred_geometry");

        PROFILE_IN("frustum_get_visible_geometry");
        frustum_get_visible(game.curr.bvh, gfx.matrices.vp, in_frustum, &in_frustum_count);
        PROFILE_EX;

        for (tini_asset_t* ptr = (tini_asset_t*)tini_asset_importer_begin(app.assets.models); ptr != tini_asset_importer_end(app.assets.models); ++ptr)
        {
            game_model_instances_t* model = (game_model_instances_t*)ptr->data;

            model->count = 0;
        }

        for (int i = 0; i < in_frustum_count; ++i)
        {
            tini_bvh_data_t* data = tini_bvh_tree_get_data_at(game.curr.bvh, in_frustum[i]);

            const tini_id_t* id = (const tini_id_t*)data;

            if (!tini_db_id_alive(game.curr.db, *id) || !tini_db_id_alive(game.prev.db, *id))
            {
                continue;
            }

            if (tini_db_has(game.curr.db, *id, game_position_t))
            {
                const game_position_t* position = tini_db_get(game.curr.db, *id, game_position_t);

                if (!game.curr.map.grid_data[position->index].shown)
                {
                    continue;
                }
            }

            const game_model_t*        model          = tini_db_get(game.curr.db, *id, game_model_t);
            const tini_3d_transform_t* curr_transform = tini_db_get(game.curr.db, *id, tini_3d_transform_t);
            const tini_3d_transform_t* prev_transform = tini_db_get(game.prev.db, *id, tini_3d_transform_t);

            tini_3d_transform_t transform = {0};

            PROFILE_IN("compute_model_geometry_transform");

            glm_vec3_lerp((float*)prev_transform->position, (float*)curr_transform->position, alpha, transform.position);
            glm_vec3_lerp((float*)prev_transform->rotation, (float*)curr_transform->rotation, alpha, transform.rotation);
            glm_vec3_lerp((float*)prev_transform->scale, (float*)curr_transform->scale, alpha, transform.scale);

            tini_3d_vqs_t world    = tini_3d_transform_to_vqs(&transform);
            tini_3d_vqs_t local    = tini_3d_transform_to_vqs(&model->transform);
            tini_3d_vqs_t absolute = tini_3d_vqs_absolute_transform(&local, &world);

            tini_3d_transform_t final = tini_3d_vqs_to_transform(&absolute);

            memcpy(&model->model->transforms[model->model->count], &final, sizeof(tini_3d_transform_t));
            glm_vec3_copy((float*)model->tint, model->model->tints[model->model->count]);
            model->model->materials[model->model->count] = model->material;
            ++model->model->count;

            PROFILE_EX;
        }

        gfx.passes.active = &gfx.passes.deferred.geometry;

        tini_gfx_pass_begin(&gfx.passes.deferred.geometry);
        tini_gfx_clear(gfx.passes.deferred.geometry.clear);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.geometry.data, "u_view", (float*)gfx.matrices.view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.geometry.data, "u_projection", (float*)gfx.matrices.projection);

        for (tini_asset_t* ptr = (tini_asset_t*)tini_asset_importer_begin(app.assets.models); ptr != tini_asset_importer_end(app.assets.models); ++ptr)
        {
            const game_model_instances_t* model = (game_model_instances_t*)ptr->data;

            if (model->count > 0)
            {
                model_render(MODEL_RENDER_PASS_GEOMETRY, model->model, model->tints, model->materials, model->transforms, model->count);
            }
        }

        if (game.curr.map.is_hovered)
        {
            game_model_instances_t* flag   = gfx.models.flag.data;
            game_model_instances_t* arrow  = gfx.models.arrow.data;
            game_model_instances_t* sphere = gfx.models.sphere.data;

            game_model_instances_t* indicator = game.curr.map.is_traveling ? flag : arrow;

            int q = game.curr.map.hovered[0];
            int r = game.curr.map.hovered[1];

            int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

            vec2 center;

            switch (game.curr.map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            }

            float y     = game.curr.map.is_traveling ? (game.curr.map.grid_data[index].height - 0.66) - 1 : (game.curr.map.grid_data[index].height - 0.66) * 8 + 3 + (0.5 + 0.5 * sinf(total) * 1);
            float scale = game.curr.map.is_traveling ? 1 : 5;

            glm_vec3_copy((vec3){center[0], y, center[1]}, indicator->transforms[0].position);
            glm_vec3_copy((vec3){game.curr.map.is_traveling ? 0 : 180, game.curr.map.is_traveling ? 0 : total * 180 * 0.5, 0}, indicator->transforms[0].rotation);
            glm_vec3_copy((vec3){scale, scale, scale}, indicator->transforms[0].scale);

            // flag->materials[0]      = 4;
            // indicator->materials[0] = 4;

            if (game.curr.map.grid_path->path_len > 0)
            {
                for (int i = 1; i < game.curr.map.grid_path->path_len - 1; ++i)
                {
                    int q = game.curr.map.grid_path->path[i][0];
                    int r = game.curr.map.grid_path->path[i][1];

                    int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

                    vec2 center;

                    switch (game.curr.map.grid.orientation)
                    {
                        case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                        case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
                    }

                    float y = (game.curr.map.grid_data[index].height - 0.66) * 8 + 2;

                    glm_vec3_copy((vec3){center[0], y, center[1]}, sphere->transforms[i - 1].position);
                    glm_vec3_copy((vec3){0, 0, 0}, sphere->transforms[i - 1].rotation);
                    glm_vec3_copy((vec3){1, 1, 1}, sphere->transforms[i - 1].scale);

                    glm_vec3_copy((vec3){1, 1, 1}, sphere->tints[i - 1]);

                    // sphere->materials[i - 1] = 4;
                }

                if (game.curr.map.grid_path->path_len > 1)
                {
                    gfx.passes.deferred.geometry.depth = TINI_GFX_DEPTH_ALWAYS;

                    model_render(MODEL_RENDER_PASS_GEOMETRY, sphere->model, sphere->tints, sphere->materials, sphere->transforms, game.curr.map.grid_path->path_len - 2);

                    gfx.passes.deferred.geometry.depth = TINI_GFX_DEPTH_LESS_EQUAL;
                }
            }

            model_render(MODEL_RENDER_PASS_GEOMETRY, indicator->model, indicator->tints, indicator->materials, indicator->transforms, 1);
        }

        tini_gfx_pass_end();

        PROFILE_EX;
    }

    if (!gfx.passes.deferred.skip_lighting)
    {
        PROFILE_IN("render_deferred_lighting");

        gfx.passes.active = &gfx.passes.deferred.lighting;

        tini_gfx_pass_begin(&gfx.passes.deferred.lighting);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_inv_view", (float*)gfx.matrices.inv_view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_inv_projection", (float*)gfx.matrices.inv_projection);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_camera_position", camera.position);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_ambient_color", gfx.light.ambient.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_light_color", gfx.light.color.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_light_direction", (float*)gfx.light.direction);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_normal_buffer", 0);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_albedo_buffer", 1);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_depth_buffer", 2);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_shadows_buffer", 3);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_shadows", (float*)gfx.shadows.vps);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        int src[4] = {
            0,
            0,
            gfx.targets.deferred.lighting->width,
            gfx.targets.deferred.lighting->height,
        };

        int dst[4] = {
            0,
            0,
            gfx.targets.game->width,
            gfx.targets.game->height,
        };

        tini_gfx_render_target_copy(gfx.targets.deferred.lighting, gfx.targets.game, src, dst, TINI_GFX_ATTACHMENT_TYPE_COLOR);

        PROFILE_EX;
    }

    if (!gfx.passes.forward.skip_water)
    {
        PROFILE_IN("render_forward_water");

        gfx.passes.active = &gfx.passes.forward.water;

        tini_gfx_pass_begin(&gfx.passes.forward.water);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_time", total);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_min_depth", 0.8);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_max_depth", 16);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_water_height", -4 + sinf(total * 0.3) * 0.5);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_distortion_scale", 24);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_distortion_speed", 1.2);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_distortion_strength", 0.01);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_specular_pow", 32);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_highlight_pow", 2.1);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_highlight_scale", 0.03);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.water.data, "u_specular_intensity", 0.65);
        tini_gfx_shader_pipeline_uniform_update_vec2(
            gfx.shader_pipelines.forward.water.data, "u_resolution",
            (vec2){
                gfx.targets.deferred.geometry->width,
                gfx.targets.deferred.geometry->height,
            }
        );
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_shore_color", TINI_HEX2RGBF(0xFFFFFF).rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_deep_color", TINI_HEX2RGBF(0x41D1D9).rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_base_color", TINI_HEX2RGBF(0x089ECE).rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_ambient_color", gfx.light.ambient.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.water.data, "u_camera_position", camera.position);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.water.data, "u_inv_view", (float*)gfx.matrices.inv_view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.water.data, "u_inv_projection", (float*)gfx.matrices.inv_projection);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.forward.water.data, "u_depth_buffer", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .name            = "Copy",
            .textures        = gfx.targets.forward.water->color_attachments_textures,
            .textures_count  = 1,
            .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
            .render_target   = gfx.targets.game,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.backbuffer.data, "u_texture", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        PROFILE_EX;
    }

    if (!gfx.passes.forward.skip_cloud)
    {
        PROFILE_IN("render_forward_clouds");

        int src[4] = {
            0,
            0,
            gfx.targets.deferred.geometry->width,
            gfx.targets.deferred.geometry->height,
        };

        int dst[4] = {
            0,
            0,
            gfx.targets.forward.cloud->width,
            gfx.targets.forward.cloud->height,
        };

        tini_gfx_render_target_copy(gfx.targets.deferred.geometry, gfx.targets.forward.cloud, src, dst, TINI_GFX_ATTACHMENT_TYPE_DEPTH);

        game_model_instances_t* model = gfx.models.cloud.data;

        model->count = 0;

        for (int i = 0; i < in_frustum_count; ++i)
        {
            tini_bvh_data_t* data = tini_bvh_tree_get_data_at(game.curr.bvh, in_frustum[i]);

            const tini_id_t* id = (const tini_id_t*)data;

            if (!tini_db_id_alive(game.curr.db, *id))
            {
                continue;
            }

            if (!tini_db_has(game.curr.db, *id, game_tile_ref_t))
            {
                continue;
            }

            const game_tile_ref_t*     tile      = tini_db_get(game.curr.db, *id, game_tile_ref_t);
            const tini_3d_transform_t* transform = tini_db_get(game.curr.db, *id, tini_3d_transform_t);

            if (!tile->ref->shown || tile->ref->transition > 0)
            {
                tini_3d_transform_t t = {
                    .position = {0, 0, 0},
                    .rotation = {0, 0, 0},
                    .scale    = {1, 1, 1},
                };

                glm_vec3_copy((float*)transform->position, t.position);
                glm_vec3_copy((float*)transform->scale, t.scale);

                t.position[1] = 2;
                t.scale[1]    = t.scale[0];

                glm_vec3_scale(t.scale, 0.5, t.scale);

                vec3 scale = {1, 1, 1};

                if (tile->ref->transition > 0)
                {
                    glm_vec3_lerp(scale, GLM_VEC3_ZERO, 1 - tile->ref->transition / TILE_TRANSITION_TIME, scale);
                    glm_vec3_lerp(t.scale, GLM_VEC3_ZERO, 1 - tile->ref->transition / TILE_TRANSITION_TIME, t.scale);
                }

                memcpy(&model->tints[model->count], scale, sizeof(vec3));
                memcpy(&model->transforms[model->count], &t, sizeof(tini_3d_transform_t));
                ++model->count;

                continue;
            }
        }

        gfx.passes.active = &gfx.passes.forward.cloud;

        tini_gfx_pass_begin(&gfx.passes.forward.cloud);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.cloud.data, "u_time", total);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.cloud.data, "u_scale", 4);
        tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.forward.cloud.data, "u_noise_scale", 0.8);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.cloud.data, "u_view", (float*)gfx.matrices.view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.cloud.data, "u_projection", (float*)gfx.matrices.projection);

        if (model->count > 0)
        {
            model_render(MODEL_RENDER_PASS_CLOUD, model->model, model->tints, model->materials, model->transforms, model->count);
        }

        tini_gfx_pass_end();

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .name            = "Copy",
            .textures        = gfx.targets.forward.cloud->color_attachments_textures,
            .textures_count  = 1,
            .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
            .render_target   = gfx.targets.game,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.backbuffer.data, "u_texture", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        PROFILE_EX;
    }

    if (!gfx.passes.forward.skip_damage)
    {
        PROFILE_IN("render_forward_damage");

        int src[4] = {
            0,
            0,
            gfx.targets.deferred.geometry->width,
            gfx.targets.deferred.geometry->height,
        };

        int dst[4] = {
            0,
            0,
            gfx.targets.forward.damage->width,
            gfx.targets.forward.damage->height,
        };

        tini_gfx_render_target_copy(gfx.targets.deferred.geometry, gfx.targets.forward.damage, src, dst, TINI_GFX_ATTACHMENT_TYPE_DEPTH);

        gfx.passes.active = &gfx.passes.forward.damage;

        tini_gfx_pass_begin(&gfx.passes.forward.damage);

        if (game.curr.map.is_hovered)
        {
            int q = game.curr.map.hovered[0];
            int r = game.curr.map.hovered[1];

            int       index = hex_grid_get_index_at(game.curr.map.grid, q, r);
            tini_id_t id    = game.curr.map.grid_data[index].child;

            if (id != TINI_ID_NULL && tini_db_id_alive(game.curr.db, id))
            {
                const game_actor_t*        actor     = tini_db_get(game.curr.db, id, game_actor_t);
                const tini_3d_transform_t* transform = tini_db_get(game.curr.db, id, tini_3d_transform_t);

                game_model_instances_t* model = gfx.models.plane.data;

                glm_vec3_copy((float*)transform->position, model->transforms[0].position);
                model->transforms[0].position[1] += 8;
                glm_vec3_copy((vec3){-camera.pitch, -camera.yaw - 90, 0}, model->transforms[0].rotation);
                glm_vec3_copy((vec3){4, 4, 4}, model->transforms[0].scale);

                tini_texture_src_t* src = NULL;

                switch (actor->type)
                {
                    case GAME_ACTOR_TYPE_RAT: tini_asset_importer_find_ptr(app.assets.textures, "damage_1", (void**)&src); break;
                    case GAME_ACTOR_TYPE_SLIME: tini_asset_importer_find_ptr(app.assets.textures, "damage_3", (void**)&src); break;
                    case GAME_ACTOR_TYPE_EYEBALL: tini_asset_importer_find_ptr(app.assets.textures, "damage_2", (void**)&src); break;
                    case GAME_ACTOR_TYPE_DRAGON: tini_asset_importer_find_ptr(app.assets.textures, "damage_10", (void**)&src); break;
                    case GAME_ACTOR_TYPE_CHEST: tini_asset_importer_find_ptr(app.assets.textures, "need_key", (void**)&src); break;

                    default: src = NULL; break;
                }

                if (src != NULL)
                {
                    tini_gfx_shader_pipeline_uniform_update_vec2(
                        gfx.shader_pipelines.forward.damage.data, "u_atlas_size",
                        (vec2){
                            gfx.textures.sprite->width,
                            gfx.textures.sprite->height,
                        }
                    );
                    tini_gfx_shader_pipeline_uniform_update_vec4(
                        gfx.shader_pipelines.forward.damage.data, "u_atlas_rect",
                        (vec4){
                            (float)((*src)[0]),
                            (float)((*src)[1]),
                            (float)((*src)[2]),
                            (float)((*src)[3]),
                        }
                    );
                    tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.damage.data, "u_view", (float*)gfx.matrices.view);
                    tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.damage.data, "u_projection", (float*)gfx.matrices.projection);
                    tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.forward.damage.data, "u_texture", 0);

                    model_render(MODEL_RENDER_PASS_DAMAGE, model->model, model->tints, model->materials, model->transforms, 1);
                }
            }
        }

        tini_gfx_pass_end();

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .name            = "Copy",
            .textures        = gfx.targets.forward.damage->color_attachments_textures,
            .textures_count  = 1,
            .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
            .render_target   = gfx.targets.game,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NORMAL,
        });
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.backbuffer.data, "u_texture", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        PROFILE_EX;
    }

    if (!gfx.passes.forward.skip_inventory)
    {
        PROFILE_IN("render_forward_inventory");

        gfx.passes.active = &gfx.passes.forward.inventory;

        tini_gfx_pass_begin(&gfx.passes.forward.inventory);
        tini_gfx_clear(gfx.passes.forward.inventory.clear);

        {
            game_model_instances_t* arrow   = gfx.models.arrow.data;
            game_model_instances_t* compass = gfx.models.compass.data;

            float half_height = (12 * 0.5) / (GAME_SCALE(app.window.width / app.window.dpi));
            float half_width  = half_height * camera.aspect;

            vec3 camera = {0, 0, 1};
            mat4 view;
            mat4 projection;

            float x = -half_width + 1.2;
            float y = -half_height + 1.2;

            const tini_3d_transform_t* player = tini_db_get(game.curr.db, game.curr.player_id, tini_3d_transform_t);
            const tini_3d_transform_t* dragon = tini_db_get(game.curr.db, game.curr.dragon_id, tini_3d_transform_t);

            vec3 distance = {dragon->position[0] - player->position[0], 0, dragon->position[2] - player->position[2]};

            float angle = 0;

            if (glm_vec3_norm2(distance) > 0)
            {
                glm_vec3_normalize(distance);

                vec4 dir_world = {distance[0], 0, distance[2], 0};
                vec4 dir_cam;

                glm_mat4_mulv(gfx.matrices.view, dir_world, dir_cam);

                float angle_rad = atan2f(dir_cam[0], -dir_cam[2]);

                angle = -glm_deg(angle_rad);
            }

            glm_mat4_identity(view);
            glm_lookat(camera, GLM_VEC3_ZERO, GLM_YUP, view);
            glm_ortho(-half_width, half_width, -half_height, half_height, 0.1, 100, projection);

            glm_vec3_copy((vec3){x, y, 0.04}, arrow->transforms[0].position);
            glm_vec3_copy((vec3){0, 0, angle}, arrow->transforms[0].rotation);
            glm_vec3_copy((vec3){1, 1, 1}, arrow->transforms[0].scale);

            glm_vec3_copy((vec3){x, y, 0}, compass->transforms[0].position);
            glm_vec3_copy((vec3){0, 0, 0}, compass->transforms[0].rotation);
            glm_vec3_copy((vec3){1, 1, 1}, compass->transforms[0].scale);

            tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.inventory.data, "u_light_direction", (vec3){0.4, 0.6, 0.9});
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_view", (float*)view);
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_projection", (float*)projection);

            model_render(MODEL_RENDER_PASS_INVENTORY, arrow->model, arrow->tints, arrow->materials, arrow->transforms, 1);
            model_render(MODEL_RENDER_PASS_INVENTORY, compass->model, compass->tints, compass->materials, compass->transforms, 1);
        }

        const game_player_t* player = tini_db_get(game.curr.db, game.curr.player_id, game_player_t);

        {
            game_model_instances_t* heart = gfx.models.heart.data;

            float half_height = (24 * 0.5) / (GAME_SCALE(app.window.width / app.window.dpi));
            float half_width  = half_height * camera.aspect;

            vec3 camera = {0, 0, 1};
            mat4 view;
            mat4 projection;

            int count = player->health;

            for (int i = 0; i < count; ++i)
            {
                float x = -half_width + 1.2 + i * 2;
                float y = half_height - 2;

                float scale = (0.5 + 0.5 * sinf(2 * total - i * 1000)) * 0.15 + 0.85;

                glm_vec3_copy((vec3){x, y, 0}, heart->transforms[i].position);
                glm_vec3_copy((vec3){0, 0, 0}, heart->transforms[i].rotation);
                glm_vec3_copy((vec3){scale, scale, scale}, heart->transforms[i].scale);
            }

            glm_mat4_identity(view);
            glm_lookat(camera, GLM_VEC3_ZERO, GLM_YUP, view);
            glm_ortho(-half_width, half_width, -half_height, half_height, 0.1, 100, projection);

            tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.inventory.data, "u_light_direction", (vec3){0.4, 0.6, 0.9});
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_view", (float*)view);
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_projection", (float*)projection);

            model_render(MODEL_RENDER_PASS_INVENTORY, heart->model, heart->tints, heart->materials, heart->transforms, count);
        }

        {
            game_model_instances_t* coin = gfx.models.coin.data;

            float half_height = (24 * 0.5) / (GAME_SCALE(app.window.width / app.window.dpi));
            float half_width  = half_height * camera.aspect;

            vec3 camera = {0, 0, 4};
            mat4 view;
            mat4 projection;

            int count = player->gold;

            for (int i = 0; i < count; ++i)
            {
                float x = -half_width + 1.2 + i * 2;
                float y = half_height - 4;

                float scale = 0.8;

                glm_vec3_copy((vec3){x, y, 0}, coin->transforms[i].position);
                glm_vec3_copy((vec3){0, i * 30 + total * 100, 0}, coin->transforms[i].rotation);
                glm_vec3_copy((vec3){scale, scale, scale}, coin->transforms[i].scale);
            }

            glm_mat4_identity(view);
            glm_lookat(camera, GLM_VEC3_ZERO, GLM_YUP, view);
            glm_ortho(-half_width, half_width, -half_height, half_height, 0.1, 100, projection);

            tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.inventory.data, "u_light_direction", (vec3){0.8, 0.8, 1.4});
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_view", (float*)view);
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_projection", (float*)projection);

            model_render(MODEL_RENDER_PASS_INVENTORY, coin->model, coin->tints, coin->materials, coin->transforms, count);
        }

        {
            game_model_instances_t* key = gfx.models.key.data;

            float half_height = (24 * 0.5) / (GAME_SCALE(app.window.width / app.window.dpi));
            float half_width  = half_height * camera.aspect;

            vec3 camera = {0, 0, 4};
            mat4 view;
            mat4 projection;

            int count = player->keys;

            for (int i = 0; i < count; ++i)
            {
                float x = -half_width + 1.2 + i * 2;
                float y = half_height - 5;

                float scale = 0.8;

                glm_vec3_copy((vec3){x, y, 0}, key->transforms[i].position);
                glm_vec3_copy((vec3){0, i * 30 + total * 100, -45}, key->transforms[i].rotation);
                glm_vec3_copy((vec3){scale, scale, scale}, key->transforms[i].scale);
            }

            glm_mat4_identity(view);
            glm_lookat(camera, GLM_VEC3_ZERO, GLM_YUP, view);
            glm_ortho(-half_width, half_width, -half_height, half_height, 0.1, 100, projection);

            tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.forward.inventory.data, "u_light_direction", (vec3){0.8, 0.8, 1.4});
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_view", (float*)view);
            tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.forward.inventory.data, "u_projection", (float*)projection);

            model_render(MODEL_RENDER_PASS_INVENTORY, key->model, key->tints, key->materials, key->transforms, count);
        }

        tini_gfx_pass_end();

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .name            = "Copy",
            .textures        = gfx.targets.forward.inventory->color_attachments_textures,
            .textures_count  = 1,
            .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
            .render_target   = gfx.targets.game,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.backbuffer.data, "u_texture", 0);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        PROFILE_EX;
    }

    PROFILE_IN("render_backbuffer");

    tini_gfx_pass_begin(&gfx.passes.backbuffer);
    tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.transition.data, "u_ease", 256);
    tini_gfx_shader_pipeline_uniform_update_float(gfx.shader_pipelines.transition.data, "u_cutoff", glm_lerp(game.prev.transition, game.curr.transition, alpha));
    tini_gfx_shader_pipeline_uniform_update_vec2(
        gfx.shader_pipelines.transition.data, "u_resolution",
        (vec2){
            app.window.width,
            app.window.height,
        }
    );
    tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.transition.data, "u_texture", 0);
    tini_gfx_pass_draw((tini_gfx_pass_draw_t){
        .arrays =
            {
                .vertex_count   = 4,
                .instance_count = 1,
                .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
            },
        .mode = TINI_GFX_DRAW_MODE_ARRAYS,
    });
    tini_gfx_pass_end();

    PROFILE_EX;

    {
        PROFILE_IN("render_ui");

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .textures        = gfx.fonts.renogare.data->user_data,
            .textures_count  = 1,
            .vertex_pipeline = gfx.vertex_pipelines.text,
            .shader_pipeline = gfx.shader_pipelines.text.data,
            .viewport        = {0, 0, app.window.width, app.window.height},
            .cull            = TINI_GFX_CULL_BACK,
            .blend           = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.text.data, "u_matrix", (float*)gfx.matrices.screen);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.text.data, "u_texture", 0);
        tini_batch_set_pipeline(gfx.batch_pipelines.text);
        tini_batch_set_color0(0x0, 0);
        tini_batch_set_color1(0x0, 0);

#ifndef __EMSCRIPTEN__
        tini_ui_input_t input = {
            .mouse = {
                app.input.mouse.screen[0],
                app.input.mouse.screen[1],
            },
        };

        float input_x, input_y;

        tini_kb_keybind_stick_value(&app.input.keybinds.stick, &input_x, &input_y);

        if (tini_app_platform_input_mouse_down(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_HELD;
        if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_CLICKED;
        if (tini_app_platform_input_mouse_up(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_RELEASE;
        if (tini_kb_keybind_button_down(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_HELD;
        if (tini_kb_keybind_button_press(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_PRESSED;
        if (tini_kb_keybind_button_up(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_CONFIRM;
        if (tini_kb_keybind_button_press(&app.input.keybinds.cancel)) input.state = TINI_UI_INPUT_CANCEL;
        if (tini_kb_keybind_axis_press(&app.input.keybinds.stick.x))
        {
            int sign = tini_kb_keybind_axis_sign(&app.input.keybinds.stick.x);

            if (sign < 0) input.state = TINI_UI_INPUT_PREV;
            if (sign > 0) input.state = TINI_UI_INPUT_NEXT;
        }

        tini_mem_arena_clear(gfx.arenas.widgets);
        tini_ui_frame_begin(gfx.ui.game, dt);
        tini_ui_frame_set_dpi(app.window.dpi);
        tini_ui_frame_set_input(input);
        tini_ui_frame_set_offset(0, 0);
        tini_ui_frame_set_dimensions(gfx.targets.game->width, gfx.targets.game->height);

        if (game.curr.paused != GAME_PAUSE_STATE_CLOSED)
        {
            tini_ui_styles_t root   = tini_ui_styles("vertical fit-y align-centerp-x-64 bg-color-#0 bg-opacity-0.6");
            tini_ui_styles_t spacer = tini_ui_styles("fit-cover");

            tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles_merge(spacer, "bg-color-#0 bg-opacity-0.6"), "##spacer1");
            tini_ui_widget_t* container = tini_ui_widget(TINI_UI_FLAGS_NONE, root, "#container");
            tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles_merge(spacer, "bg-color-#0 bg-opacity-0.6"), "##spacer2");

            tini_ui_push_parent(container);
            {
                tini_ui_styles_t header = tini_ui_styles("fit-x center font-%d font-size-%f p-32 m-y-32 text-color-#ffffff", gfx.fonts.renogare.id, 1.2);
                tini_ui_styles_t button = tini_ui_styles(
                    "fit-x center font-%d font-size-%f p-y-8 m-y-8 text-color-#ffffff "
                    "hover:text-color-#aaaaaa "
                    "focus:text-color-#ffff00 "
                    "active:text-color-#ffff00 "
                    "disabled:text-color-#666666",
                    gfx.fonts.renogare.id, 0.6
                );

                switch (game.curr.paused)
                {
                    case GAME_PAUSE_STATE_OPENED:
                    {
                        tini_ui_push_id("##PauseMenu");
                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer3");
                        tini_ui_widget(TINI_UI_FLAGS_NONE, header, "Paused");

                        tini_ui_widget_t* resume  = tini_ui_widget(TINI_UI_BUTTON, button, "Resume");
                        tini_ui_widget_t* options = tini_ui_widget(TINI_UI_BUTTON, button, "Options");

                        if (TINI_UI_CLICKED(resume))
                        {
                            game.curr.paused = GAME_PAUSE_STATE_CLOSED;
                        }

                        if (TINI_UI_CLICKED(options))
                        {
                            game.curr.paused = GAME_PAUSE_STATE_OPTION;
                        }

                        tini_ui_widget_t* menu = tini_ui_widget(TINI_UI_BUTTON, button, "Menu");
                        tini_ui_widget_t* exit = tini_ui_widget(TINI_UI_BUTTON, button, "Exit");

                        if (TINI_UI_CLICKED(menu))
                        {
                            tini_scene_manager_queue_scene(app.scenes.menu);
                        }

                        if (TINI_UI_CLICKED(exit))
                        {
                            game.curr.paused = GAME_PAUSE_STATE_QUIT;
                        }

                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer4");
                        tini_ui_pop_id();
                    }
                    break;

                    case GAME_PAUSE_STATE_OPTION:
                    {
                        tini_ui_push_id("##OptionsMenu");
                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer3");
                        tini_ui_widget(TINI_UI_FLAGS_NONE, header, "Options");

                        tini_ui_widget_t* fullscreen = tini_ui_widget(TINI_UI_BUTTON, button, "Fullscreen: %s", app.window.is_fullscreen ? "On" : "Off");
                        tini_ui_widget_t* vsync      = tini_ui_widget(TINI_UI_BUTTON, button, "Vertical Sync: %s", app.window.is_vsync ? "On" : "Off");

                        if (TINI_UI_CLICKED(vsync))
                        {
                            app.window.is_vsync = !app.window.is_vsync;

                            tini_app_platform_window_vsync(app.window.is_vsync);
                        }

                        if (TINI_UI_CLICKED(fullscreen))
                        {
                            app.window.is_fullscreen = !app.window.is_fullscreen;

                            tini_app_platform_window_fullscreen(app.window.is_fullscreen);
                        }

                        {
                            tini_ui_styles_t text   = tini_ui_styles("align-center font-%d font-size-%f p-x-16 p-y-8 m-y-8 text-color-#ffffff", gfx.fonts.renogare.id, 0.6);
                            tini_ui_styles_t button = tini_ui_styles(
                                "center font-%d font-size-%f p-x-16 p-y-8 m-y-8 text-color-#ffffff "
                                "hover:text-color-#aaaaaa "
                                "focus:text-color-#ffff00 "
                                "active:text-color-#ffff00 "
                                "disabled:text-color-#666666",
                                gfx.fonts.renogare.id, 0.6
                            );

                            {
                                tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##slider-resolution");

                                tini_ui_push_parent(slider);
                                {
                                    static int resolutions[] = {
                                        640,
                                        960,
                                        1920,
                                    };

                                    int count      = sizeof(resolutions) / sizeof(int);
                                    int selected   = -1;
                                    int resolution = app.window.resolution;

                                    for (int i = 0; i < count; ++i)
                                    {
                                        if (resolution == resolutions[i])
                                        {
                                            selected = i;
                                        }
                                    }

                                    assert(selected > -1);

                                    tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (selected <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                                    tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", resolution);
                                    tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (selected >= count ? TINI_UI_FLAGS_DISABLED : 0), button, ">");

                                    if (TINI_UI_CLICKED(up))
                                    {
                                        ++selected;

                                        app.window.resolution = resolutions[selected];
                                        app_events_resize();
                                    }

                                    if (TINI_UI_CLICKED(down))
                                    {
                                        --selected;

                                        app.window.resolution = resolutions[selected];
                                        app_events_resize();
                                    }
                                }
                                tini_ui_pop_parent();
                            }

                            {
                                tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##slider-sfx");

                                tini_ui_push_parent(slider);
                                {
                                    tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##text"));
                                    {
                                        tini_ui_widget(TINI_UI_FLAGS_NONE, text, "SFX");
                                    }
                                    tini_ui_pop_parent();

                                    tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles(""), "##buttons"));
                                    {
                                        int volume = audio.volume.sfx * 100;

                                        tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                                        tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", volume);
                                        tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume >= 100 ? TINI_UI_FLAGS_DISABLED : 0), button, ">");

                                        if (TINI_UI_CLICKED(up))
                                        {
                                            volume += 10;
                                        }

                                        if (TINI_UI_CLICKED(down))
                                        {
                                            volume -= 10;
                                        }

                                        volume = glm_clamp(volume, 0, 100);

                                        audio.volume.sfx = volume / (float)100;
                                    }
                                    tini_ui_pop_parent();
                                }
                                tini_ui_pop_parent();
                            }

                            {
                                tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##slider-music");

                                tini_ui_push_parent(slider);
                                {
                                    tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##text"));
                                    {
                                        tini_ui_widget(TINI_UI_FLAGS_NONE, text, "Music");
                                    }
                                    tini_ui_pop_parent();

                                    tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles(""), "##buttons"));
                                    {
                                        int volume = audio.volume.music * 100;

                                        tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                                        tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", volume);
                                        tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume >= 100 ? TINI_UI_FLAGS_DISABLED : 0), button, ">");

                                        if (TINI_UI_CLICKED(up))
                                        {
                                            volume += 10;
                                        }

                                        if (TINI_UI_CLICKED(down))
                                        {
                                            volume -= 10;
                                        }

                                        volume = glm_clamp(volume, 0, 100);

                                        audio.volume.music = volume / (float)100;

                                        tini_audio_channel_set_volume(audio.channels.music, audio.volume.music);
                                    }
                                    tini_ui_pop_parent();
                                }
                                tini_ui_pop_parent();
                            }

                            {
                                tini_ui_widget_t* slider = tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##slider-ambience");

                                tini_ui_push_parent(slider);
                                {
                                    tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("fit-x"), "##text"));
                                    {
                                        tini_ui_widget(TINI_UI_FLAGS_NONE, text, "Ambience");
                                    }
                                    tini_ui_pop_parent();

                                    tini_ui_push_parent(tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles(""), "##buttons"));
                                    {
                                        int volume = audio.volume.ambience * 100;

                                        tini_ui_widget_t* down = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume <= 0 ? TINI_UI_FLAGS_DISABLED : 0), button, "<");
                                        tini_ui_widget(TINI_UI_FLAGS_NONE, text, "%d", volume);
                                        tini_ui_widget_t* up = tini_ui_widget(TINI_UI_BUTTON | TINI_UI_FLAGS_HOLD_DOWN | (volume >= 100 ? TINI_UI_FLAGS_DISABLED : 0), button, ">");

                                        if (TINI_UI_CLICKED(up))
                                        {
                                            volume += 10;
                                        }

                                        if (TINI_UI_CLICKED(down))
                                        {
                                            volume -= 10;
                                        }

                                        volume = glm_clamp(volume, 0, 100);

                                        audio.volume.ambience = volume / (float)100;

                                        tini_audio_channel_set_volume(audio.channels.ambience, audio.volume.ambience);
                                    }
                                    tini_ui_pop_parent();
                                }
                                tini_ui_pop_parent();
                            }
                        }

                        tini_ui_widget_t* back = tini_ui_widget(TINI_UI_BUTTON, button, "Back");

                        if (TINI_UI_CLICKED(back))
                        {
                            game.curr.paused = GAME_PAUSE_STATE_OPENED;
                        }

                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer4");
                        tini_ui_pop_id();
                    }
                    break;

                    case GAME_PAUSE_STATE_QUIT:
                    {
                        tini_ui_push_id("##QuitMenu");
                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer3");
                        tini_ui_widget(TINI_UI_FLAGS_NONE, header, "Are you sure?");

                        tini_ui_widget_t* flex = tini_ui_widget(TINI_UI_FLAGS_NONE, tini_ui_styles("horizontal fit-x"), "#flex");

                        tini_ui_push_parent(flex);
                        {
                            tini_ui_widget_t* yes = tini_ui_widget(TINI_UI_BUTTON, tini_ui_styles_merge(button, "m-r-16"), "Yes");
                            tini_ui_widget_t* no  = tini_ui_widget(TINI_UI_BUTTON, tini_ui_styles_merge(button, "m-l-16"), "No");

                            if (TINI_UI_CLICKED(yes))
                            {
                                tini_scene_manager_queue_scene(app.scenes.offload);
                            }

                            if (TINI_UI_CLICKED(no))
                            {
                                game.curr.paused = GAME_PAUSE_STATE_OPENED;
                            }
                        }
                        tini_ui_pop_parent();

                        tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "##spacer4");
                        tini_ui_pop_id();
                    }
                    break;

                    default: break;
                }
            }
            tini_ui_pop_parent();
        }

        tini_ui_frame_end();

        size_t            count   = tini_ui_build_get_renders_count(gfx.ui.game);
        tini_ui_render_t* renders = (tini_ui_render_t*)tini_mem_arena_alloc(gfx.arenas.widgets, count * sizeof(tini_ui_render_t));

        tini_ui_build(gfx.ui.game, renders);

        for (int i = 0; i < count; ++i)
        {
            tini_ui_render_t render = renders[i];
            tini_rgbf_t      rgb;

            tini_batch_set_vertex_int_all(7, 1);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_TL, render.radius[0]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_TR, render.radius[1]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_BR, render.radius[2]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_BL, render.radius[3]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_TL, render.border[0]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_TR, render.border[1]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_BR, render.border[2]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_BL, render.border[3]);

            rgb = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_border));

            tini_batch_set_vertex_vec2_all(2, render.border_dst[2] * 0.5, render.border_dst[3] * 0.5);
            tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_border);
            tini_batch_draw_rectangle(render.border_dst);

            rgb = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_background));

            tini_batch_set_vertex_vec2_all(2, render.rect_dst[2] * 0.5, render.rect_dst[3] * 0.5);
            tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_background);
            tini_batch_draw_rectangle(render.rect_dst);

            if (render.text != NULL)
            {
                size_t                  count = tini_font_get_glyphs_count(gfx.fonts.renogare.data, render.text);
                tini_font_atlas_draw_t* draws = (tini_font_atlas_draw_t*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(tini_font_atlas_draw_t));

                tini_font_draw_text(gfx.fonts.renogare.data, render.text_dst[0], render.text_dst[1], render.font_size, render.text, draws);

                for (int i = 0; i < count; ++i)
                {
                    tini_font_atlas_draw_t draw = draws[i];
                    tini_rgbf_t            rgb  = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_text));

                    float src[4] = {
                        draw.src[0] / gfx.fonts.renogare.data->resolution,
                        draw.src[1] / gfx.fonts.renogare.data->resolution,
                        draw.src[2] / gfx.fonts.renogare.data->resolution,
                        draw.src[3] / gfx.fonts.renogare.data->resolution,
                    };

                    float dst[4] = {
                        draw.dst[0],
                        draw.dst[1],
                        draw.dst[2],
                        draw.dst[3],
                    };

                    tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_text);
                    tini_batch_set_vertex_int_all(7, 0);
                    tini_batch_draw_texture(src, dst);
                }
            }
        }
#endif

        if (game.curr.game_over)
        {
            const tini_font_atlas_t* font = gfx.fonts.renogare.data;
            const char*              text = "Game Over";

            float game_over_alpha = glm_lerp(game.prev.game_over_alpha, game.curr.game_over_alpha, alpha);

            float tw, th;

            float x = gfx.targets.game->width / 2.0;
            float y = gfx.targets.game->height / 2.0;

            float base_font_size = 2.4 * GAME_SCALE(app.window.width / app.window.dpi);
            float font_size      = base_font_size * gfx.targets.game->width / (float)app.window.width;

            tini_font_measure_text(font, font_size, text, &tw, &th);

            x -= tw / 2;
            y -= th / 2;

            size_t                  count = tini_font_get_glyphs_count(font, text);
            tini_font_atlas_draw_t* draws = (tini_font_atlas_draw_t*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(tini_font_atlas_draw_t));

            tini_font_draw_text(font, x, y, font_size, text, draws);

            for (int i = 0; i < count; ++i)
            {
                tini_font_atlas_draw_t draw = draws[i];
                tini_rgbf_t            rgb  = TINI_HEX2RGBF(0xFFFFFF);

                float src[4] = {
                    draw.src[0] / gfx.fonts.renogare.data->resolution,
                    draw.src[1] / gfx.fonts.renogare.data->resolution,
                    draw.src[2] / gfx.fonts.renogare.data->resolution,
                    draw.src[3] / gfx.fonts.renogare.data->resolution,
                };

                float dst[4] = {
                    draw.dst[0],
                    draw.dst[1],
                    draw.dst[2],
                    draw.dst[3],
                };

                tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, game_over_alpha);
                tini_batch_set_vertex_int_all(7, 0);
                tini_batch_draw_texture(src, dst);
            }
        }

        if (game.curr.dialogue && !game.curr.dialogue->completed)
        {
            const tini_font_atlas_t* font = gfx.fonts.renogare.data;

            static float prev_tw = 0, prev_th = 0;

            float tw, th;

            float x = gfx.targets.game->width / 2.0;
            float y = gfx.targets.game->height / 2.0;

            const float border         = 4;
            const float padding        = 32;
            const float offset_y       = 12;
            const float base_font_size = 0.8 * GAME_SCALE(app.window.width / app.window.dpi);
            const float text_speed     = 24;
            const float fixed_w        = gfx.targets.game->width * 0.6;

            float font_size   = base_font_size * gfx.targets.game->width / (float)app.window.width;
            float line_height = tini_font_atlas_get_line_height(font, font_size);

            const char* buffer = game.curr.dialogue->text;
            char        text[1024];

            size_t len = strlen(buffer);

            int prev_revealed = (int)floorf(game.curr.dialogue->progress);

            bool all_chars_shown = game.curr.dialogue->progress >= len;

            if (!all_chars_shown)
            {
                game.curr.dialogue->progress += text_speed * dt;

                if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_LEFT))
                {
                    game.curr.dialogue->skipped  = true;
                    game.curr.dialogue->progress = len - dt;
                }
            }
            else
            {
                game.curr.dialogue->progress = len;

                if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_LEFT))
                {
                    game.curr.dialogue->completed = true;

                    tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

                    if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
                    {
                        tini_audio_channel_synth_play(channel, audio.synths.select);
                        tini_audio_channel_set_volume(channel, audio.volume.sfx);
                    }
                }
            }

            int curr_revealed = (int)floorf(game.curr.dialogue->progress);

            if (!game.curr.dialogue->skipped && curr_revealed > prev_revealed)
            {
                tini_audio_channel_id_t channel = TINI_AUDIO_CHANNEL_NULL;

                if (tini_audio_mixer_find_open_channel(&channel, TINI_AUDIO_MIXER_FLAGS_REJECT) != TINI_AUDIO_CHANNEL_NULL)
                {
                    tini_audio_channel_synth_play(channel, audio.synths.dialogue);
                    tini_audio_channel_set_volume(channel, audio.volume.sfx - 0.6);
                }
            }

            sprintf(text, "%.*s", (int)ceilf(game.curr.dialogue->progress), buffer);

            char wrapped[1024];

            size_t out        = 0;
            int    last_space = -1;
            int    line_start = 0;

            wrapped[0] = 0;

            for (int i = 0; text[i] && out < sizeof(wrapped) - 1; ++i)
            {
                char c = text[i];

                wrapped[out++] = c;
                wrapped[out]   = 0;

                if (c == '\n')
                {
                    last_space = -1;
                    line_start = (int)out;
                    continue;
                }

                if (c == ' ')
                {
                    last_space = (int)out - 1;
                }

                float ltw, lth;

                tini_font_measure_text(font, font_size, wrapped + line_start, &ltw, &lth);

                float max_w = fixed_w - padding * 2;

                if (ltw > max_w)
                {
                    if (last_space >= line_start)
                    {
                        wrapped[last_space] = '\n';
                        line_start          = last_space + 1;
                        last_space          = -1;
                    }
                    else
                    {
                        char cc = wrapped[out - 1];
                        --out;
                        wrapped[out++] = '\n';
                        wrapped[out++] = cc;
                        wrapped[out]   = 0;
                        line_start     = (int)out - 1;
                    }
                }
            }

            wrapped[out] = 0;

            tini_font_measure_text(font, font_size, wrapped, &tw, &th);

            x -= fixed_w / 2;
            y -= prev_th / 2;

            float w = fixed_w;
            float h = prev_th + padding * 2;

            size_t                  count = tini_font_get_glyphs_count(font, wrapped);
            tini_font_atlas_draw_t* draws = (tini_font_atlas_draw_t*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(tini_font_atlas_draw_t));

            tini_font_draw_text(font, x, y, font_size, wrapped, draws);

            tini_rgbf_t fill = TINI_HEX2RGBF(0x192142);
            tini_rgbf_t edge = TINI_HEX2RGBF(0xffb500);

            tini_batch_set_vertex_int_all(7, 1);
            tini_batch_set_vertex_vec4_all(4, edge.r, edge.g, edge.b, 1);
            tini_batch_draw_rectangle((float[4]){
                x - border - padding,
                y - border - padding,
                w + border * 2,
                h + border * 2,
            });

            tini_batch_set_vertex_int_all(7, 1);
            tini_batch_set_vertex_vec4_all(4, fill.r, fill.g, fill.b, 1);
            tini_batch_draw_rectangle((float[4]){
                x - padding,
                y - padding,
                w,
                h,
            });

            char* ptr = wrapped;

            for (int i = 0, j = 0; *ptr && i < count; ++ptr)
            {
                if (*ptr == '\n')
                {
                    ++j;
                    continue;
                }

                if (tini_font_atlas_has_glyph(font, *ptr))
                {
                    tini_font_atlas_draw_t draw = draws[i];
                    tini_rgbf_t            rgb  = TINI_HEX2RGBF(0xFFFFFF);

                    float t = 0;

                    int revealed_glyphs = (int)floor(game.curr.dialogue->progress);

                    if (j < revealed_glyphs)
                    {
                        t = 1;
                    }
                    else if (j == revealed_glyphs)
                    {
                        t = game.curr.dialogue->progress - revealed_glyphs;
                    }

                    float src[4] = {
                        draw.src[0] / gfx.fonts.renogare.data->resolution,
                        draw.src[1] / gfx.fonts.renogare.data->resolution,
                        draw.src[2] / gfx.fonts.renogare.data->resolution,
                        draw.src[3] / gfx.fonts.renogare.data->resolution,
                    };

                    float dst[4] = {
                        draw.dst[0],
                        draw.dst[1] - (1 - t) * offset_y,
                        draw.dst[2],
                        draw.dst[3],
                    };

                    tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, t);
                    tini_batch_set_vertex_int_all(7, 0);
                    tini_batch_set_vertex_float_all(9, 0);
                    tini_batch_draw_texture(src, dst);

                    ++i;
                }

                ++j;
            }

            if (all_chars_shown)
            {
                th += line_height;
                y += prev_th;

                float ntw, nth;

                const char* text = "Click to continue...";

                tini_font_measure_text(font, font_size * 0.8, text, &ntw, &nth);

                size_t                  count = tini_font_get_glyphs_count(font, text);
                tini_font_atlas_draw_t* draws = (tini_font_atlas_draw_t*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(tini_font_atlas_draw_t));

                x += w - ntw - padding - padding * 0.5 - border;

                tini_font_draw_text(font, x, y, font_size * 0.8, text, draws);

                for (int i = 0; i < count; ++i)
                {
                    tini_font_atlas_draw_t draw = draws[i];
                    tini_rgbf_t            rgb  = TINI_HEX2RGBF(0xFFFFFF);

                    float src[4] = {
                        draw.src[0] / gfx.fonts.renogare.data->resolution,
                        draw.src[1] / gfx.fonts.renogare.data->resolution,
                        draw.src[2] / gfx.fonts.renogare.data->resolution,
                        draw.src[3] / gfx.fonts.renogare.data->resolution,
                    };

                    float dst[4] = {
                        draw.dst[0],
                        draw.dst[1],
                        draw.dst[2],
                        draw.dst[3],
                    };

                    float alpha = (0.5 + 0.5 * sinf(total * 4)) * 0.3 + 0.3;

                    tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, alpha);
                    tini_batch_set_vertex_int_all(7, 0);
                    tini_batch_draw_texture(src, dst);
                }
            }

            prev_tw = glm_lerp(prev_tw, tw, 0.3);
            prev_th = glm_lerp(prev_th, th, 0.3);

            if (game.curr.dialogue->completed)
            {
                game.curr.dialogue = game.curr.dialogue->next;
            }
        }

        tini_batch_flush();
        tini_gfx_pass_end();

        PROFILE_EX;
    }

    tini_mem_arena_clear(gfx.arenas.render);
    tini_mem_arena_clear(gfx.arenas.widgets);

    PROFILE_EX;
}

void tutorial_scene_init(void* data)
{
    tutorial = (tutorial_ctx_t){0};

    game.curr = (game_ctx_t){0};
    game.prev = (game_ctx_t){0};

    game.curr.camera = (game_camera_t){
        .yaw      = 0,
        .pitch    = -45,
        .fov      = 45,
        .znear    = 0.1,
        .zfar     = 200,
        .aspect   = app.window.aspect,
        .distance = 48,
        .position = {0, 0, 0},
    };

    game.prev.db       = tini_db_new();
    game.curr.db       = tini_db_new();
    game.curr.bvh      = tini_bvh_tree_new(glm_min(32, MODEL_INSTANCE_COUNT * 4), MODEL_INSTANCE_COUNT * 4);
    game.curr.arena    = tini_mem_arena_new(DEFAULT_MEMORY_BLOCK_SIZE);
    game.curr.routines = tini_rt_queue_new(8);

    tini_db_add_table(game.curr.db, game_actor_t);
    tini_db_add_table(game.curr.db, game_model_t);
    tini_db_add_table(game.curr.db, game_player_t);
    tini_db_add_table(game.curr.db, game_position_t);
    tini_db_add_table(game.curr.db, game_tile_ref_t);
    tini_db_add_table(game.curr.db, game_light_t);
    tini_db_add_table(game.curr.db, game_key_t);
    tini_db_add_table(game.curr.db, game_coin_t);
    tini_db_add_table(game.curr.db, tini_3d_transform_t);
    tini_db_add_table(game.curr.db, tini_3d_model_animator_t);

    gfx.light.direction[0] = -0.5;
    gfx.light.direction[1] = -1;
    gfx.light.direction[2] = -0.25;
    gfx.light.color        = TINI_HEX2RGBF(0xFFFFFF);
    gfx.light.ambient      = TINI_HEX2RGBF(0xFFFFFF);

    hex_grid_t grid = {
        .orientation = HEX_GRID_ORIENTATION_HORZ,
        .rows        = GRID_ROWS_COUNT,
        .cols        = GRID_COLS_COUNT,
    };
    game_tile_t*     grid_data = (game_tile_t*)CALLOC(grid.rows * grid.cols, sizeof(game_tile_t));
    hex_grid_view_t* grid_view = hex_grid_view_new(grid, 2);
    hex_grid_path_t* grid_path = hex_grid_path_new(grid);

    assert(grid_data);

    grid_path->grid = grid;
    grid_view->grid = grid;
    grid_path->data = grid_data;
    grid_view->data = grid_data;

    for (int row = 0; row < grid.rows; ++row)
    {
        for (int col = 0; col < grid.cols; ++col)
        {
            int q, r;

            switch (grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ: hex_grid_get_axial_horz_at(row, col, &q, &r); break;
                case HEX_GRID_ORIENTATION_VERT: hex_grid_get_axial_vert_at(row, col, &q, &r); break;
            }

            int index = hex_grid_get_index_at(grid, q, r);

            grid_data[index].height = -1;
            grid_data[index].type   = GAME_TILE_TYPE_WATER;
        }
    }

    game.curr.map.active[0] = 0;
    game.curr.map.active[1] = grid.cols / 2;

    size_t tiles = 16;

    for (int i = 0; i < tiles; ++i)
    {
        int q = game.curr.map.active[0] + i;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        grid_data[index].type   = GAME_TILE_TYPE_GRASS;
        grid_data[index].height = 0.5;
    }

    {
        int q = game.curr.map.active[0] + 3;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        grid_data[index].type   = GAME_TILE_TYPE_MOUNTAIN;
        grid_data[index].height = 0.5;
    }

    {
        int q = game.curr.map.active[0] + 3;
        int r = game.curr.map.active[1] + 1;

        int index = hex_grid_get_index_at(grid, q, r);

        grid_data[index].type   = GAME_TILE_TYPE_GRASS;
        grid_data[index].height = 0.5;
    }

    {
        int q = game.curr.map.active[0] + 2;
        int r = game.curr.map.active[1] + 1;

        int index = hex_grid_get_index_at(grid, q, r);

        grid_data[index].type   = GAME_TILE_TYPE_GRASS;
        grid_data[index].height = 0.5;
    }

    {
        int q = game.curr.map.active[0];
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        float y = (grid_data[index].height - 0.66) * 8 + 0.5;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(game.curr.map.active[0], game.curr.map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(game.curr.map.active[0], game.curr.map.active[1], TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_player(
            game.curr.db,
            &(game_factory_player_desc_t){
                .player =
                    {
                        .health = 3,
                        .gold   = 0,
                    },
                .model =
                    {
                        .model    = gfx.models.knight_idle.data,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = game.curr.map.active[0],
                        .r     = game.curr.map.active[1],
                        .index = hex_grid_get_index_at(grid, game.curr.map.active[0], game.curr.map.active[1]),
                    },
                .transform =
                    {
                        .position = {center[0], y, center[1]},
                        .rotation = {0, 15, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        game.curr.player_id = id;
    }

    {
        int q = game.curr.map.active[0] + 5;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        game_model_instances_t* model = gfx.models.rat.data;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_actor(
            game.curr.db,
            &(game_factory_actor_desc_t){
                .actor =
                    {
                        .type   = GAME_ACTOR_TYPE_RAT,
                        .health = 1,
                    },
                .model =
                    {
                        .model    = model,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = q,
                        .r     = r,
                        .index = index,
                    },
                .transform =
                    {
                        .position =
                            {
                                center[0],
                                (grid_data[index].height - 0.66) * 8,
                                center[1],
                            },
                        .rotation = {0, -120, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        grid_data[index].child = id;
    }

    {
        int q = game.curr.map.active[0] + 7;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        game_model_instances_t* model = gfx.models.heart.data;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_actor(
            game.curr.db,
            &(game_factory_actor_desc_t){
                .actor =
                    {
                        .type   = GAME_ACTOR_TYPE_HEART,
                        .health = 1,
                    },
                .model =
                    {
                        .model    = model,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = q,
                        .r     = r,
                        .index = index,
                    },
                .transform =
                    {
                        .position =
                            {
                                center[0],
                                (grid_data[index].height - 0.66) * 8,
                                center[1],
                            },
                        .rotation = {0, -120, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        grid_data[index].child = id;
    }

    {
        int q = game.curr.map.active[0] + 9;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        game_model_instances_t* model = gfx.models.eyeball.data;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_actor(
            game.curr.db,
            &(game_factory_actor_desc_t){
                .actor =
                    {
                        .type    = GAME_ACTOR_TYPE_EYEBALL,
                        .health  = 2,
                        .has_key = true,
                    },
                .model =
                    {
                        .model    = model,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = q,
                        .r     = r,
                        .index = index,
                    },
                .transform =
                    {
                        .position =
                            {
                                center[0],
                                (grid_data[index].height - 0.66) * 8,
                                center[1],
                            },
                        .rotation = {0, -120, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        grid_data[index].child = id;
    }

    {
        int q = game.curr.map.active[0] + 11;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        game_model_instances_t* model = gfx.models.chest.data;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_actor(
            game.curr.db,
            &(game_factory_actor_desc_t){
                .actor =
                    {
                        .type = GAME_ACTOR_TYPE_CHEST,
                    },
                .model =
                    {
                        .model    = model,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = q,
                        .r     = r,
                        .index = index,
                    },
                .transform =
                    {
                        .position =
                            {
                                center[0],
                                (grid_data[index].height - 0.66) * 8,
                                center[1],
                            },
                        .rotation = {0, -120, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        grid_data[index].child = id;
    }

    {
        int q = game.curr.map.active[0] + tiles - 1;
        int r = game.curr.map.active[1];

        int index = hex_grid_get_index_at(grid, q, r);

        game_model_instances_t* model = gfx.models.cardboard.data;

        vec2 center;

        switch (game.curr.map.grid.orientation)
        {
            case HEX_GRID_ORIENTATION_HORZ: hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]); break;
            case HEX_GRID_ORIENTATION_VERT: hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]); break;
        }

        tini_id_t id = game_factory_spawn_actor(
            game.curr.db,
            &(game_factory_actor_desc_t){
                .actor =
                    {
                        .type   = GAME_ACTOR_TYPE_CARDBOARD,
                        .health = 10,
                    },
                .model =
                    {
                        .model    = model,
                        .material = 1 | 2,
                        .transform =
                            {
                                .position = {0, 0, 0},
                                .rotation = {0, 0, 0},
                                .scale    = {1, 1, 1},
                            },
                        .has_shadow = true,
                    },
                .position =
                    {
                        .q     = q,
                        .r     = r,
                        .index = index,
                    },
                .transform =
                    {
                        .position =
                            {
                                center[0],
                                (grid_data[index].height - 0.66) * 8,
                                center[1],
                            },
                        .rotation = {0, -120, 0},
                        .scale    = {1, 1, 1},
                    },
            }
        );

        game.curr.dragon_id = id;

        grid_data[index].child = id;
    }

    grid_view->view_cb = view_cb;
    grid_path->cost_cb = cost_cb;
    grid_path->skip_cb = skip_cb;

    game.curr.map.grid      = grid;
    game.curr.map.grid_data = grid_data;
    game.curr.map.grid_view = grid_view;
    game.curr.map.grid_path = grid_path;

    for (int row = 0; row < game.curr.map.grid.rows; ++row)
    {
        for (int col = 0; col < game.curr.map.grid.cols; ++col)
        {
            int  q, r;
            vec2 center;

            switch (game.curr.map.grid.orientation)
            {
                case HEX_GRID_ORIENTATION_HORZ:
                    hex_grid_get_axial_horz_at(row, col, &q, &r);
                    hex_grid_axial_to_world_horz(q, r, TILE_RADIUS, &center[0], &center[1]);
                    break;

                case HEX_GRID_ORIENTATION_VERT:
                    hex_grid_get_axial_vert_at(row, col, &q, &r);
                    hex_grid_axial_to_world_vert(q, r, TILE_RADIUS, &center[0], &center[1]);
                    break;
            }

            int              index = hex_grid_get_index_at(game.curr.map.grid, q, r);
            game_tile_type_t type  = game.curr.map.grid_data[index].type;

            if (type == GAME_TILE_TYPE_NONE || type == GAME_TILE_TYPE_WATER)
            {
                continue;
            }

            game_model_instances_t* model = NULL;

            switch (type)
            {
                case GAME_TILE_TYPE_GRASS: model = gfx.models.grass_tile.data; break;
                case GAME_TILE_TYPE_MOUNTAIN: model = gfx.models.mountain_tile.data; break;

                default:
                case GAME_TILE_TYPE_NONE:
                case GAME_TILE_TYPE_WATER: break;
            }

            game.curr.map.grid_data[index].q          = q;
            game.curr.map.grid_data[index].r          = r;
            game.curr.map.grid_data[index].index      = index;
            game.curr.map.grid_data[index].shown      = false;
            game.curr.map.grid_data[index].transition = 0;

            tini_id_t id = game_factory_spawn_tile(
                game.curr.db,
                &(game_factory_tile_desc_t){
                    .tile = &game.curr.map.grid_data[index],
                    .model =
                        {
                            .model = model,
                            .transform =
                                {
                                    .position = {0, 0, 0},
                                    .rotation = {0, 0, 0},
                                    .scale    = {1, 1, 1},
                                },
                            .has_shadow = false,
                        },
                    .position =
                        {
                            .q     = q,
                            .r     = r,
                            .index = index,
                        },
                    .transform =
                        {
                            .position =
                                {
                                    center[0],
                                    -32,
                                    center[1],
                                },
                            .rotation = {0, 90, 0},
                            .scale =
                                {
                                    TILE_RADIUS * 2,
                                    32,
                                    TILE_RADIUS * 2,
                                },
                        },
                }
            );

            game.curr.map.grid_data[index].id = id;
        }
    }

    hex_grid_get_visible_range_at(game.curr.map.grid_view, game.curr.map.active[0], game.curr.map.active[1]);

    for (int i = 0; i < game.curr.map.grid_view->view_len; ++i)
    {
        int q = game.curr.map.grid_view->view[i][0];
        int r = game.curr.map.grid_view->view[i][1];

        if (hex_grid_is_valid_at(game.curr.map.grid, q, r))
        {
            int index = hex_grid_get_index_at(game.curr.map.grid, q, r);

            if (!game.curr.map.grid_data[index].shown)
            {
                game.curr.map.grid_data[index].shown      = true;
                game.curr.map.grid_data[index].transition = 0;

                if (tini_db_id_alive(game.curr.db, game.curr.map.grid_data[index].id))
                {
                    tini_3d_transform_t transform = {0};

                    tini_db_val(game.curr.db, game.curr.map.grid_data[index].id, tini_3d_transform_t, &transform);

                    const float base_y = (game.curr.map.grid_data[index].height - 0.66) * 8 - 16;

                    transform.position[1] = glm_lerp(base_y, -32, game.curr.map.grid_data[index].transition / TILE_TRANSITION_TIME);

                    tini_db_add(game.curr.db, game.curr.map.grid_data[index].id, tini_3d_transform_t, transform);
                }
            }
        }
    }

    tini_audio_mixer_find_open_channel(&audio.channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
    tini_audio_channel_sample_play(audio.channels.music, audio.samples.tutorial.data);

    tini_audio_channel_sample_loop(audio.channels.music, true);
    tini_audio_channel_set_volume(audio.channels.music, audio.volume.music);

    tutorial.dialogues.welcome_1 = (game_dialogue_t){
        .text = "Welcome!\n\nIn Loot Quest 64, you play as a brave knight on a quest to kill a dragon.",
        .next = &tutorial.dialogues.welcome_2,
    };

    tutorial.dialogues.welcome_2 = (game_dialogue_t){
        .text = "Use the arrow keys or right-click and drag to look around.",
        .next = &tutorial.dialogues.welcome_3,
    };

    tutorial.dialogues.welcome_3 = (game_dialogue_t){
        .text = "Use your mouse and left-click to move the knight.",
    };

    tutorial.dialogues.combat_1 = (game_dialogue_t){
        .text = "Look out, a monster!",
        .next = &tutorial.dialogues.combat_2,
    };

    tutorial.dialogues.combat_2 = (game_dialogue_t){
        .text = "Fighting monsters subtracts their health from yours.\n\nYou will win the fight if you have more hearts than they do.",
        .next = &tutorial.dialogues.combat_3,
    };

    tutorial.dialogues.combat_3 = (game_dialogue_t){
        .text = "Hover your mouse over a monster to see how much health they have.",
        .next = &tutorial.dialogues.combat_4,
    };

    tutorial.dialogues.combat_4 = (game_dialogue_t){
        .text = "When you are ready, left-click on the monster to fight.",
    };

    tutorial.dialogues.combat_5 = (game_dialogue_t){
        .text = "Did you see? Enemies drop gold equal to their health.",
    };

    tutorial.dialogues.keys_1 = (game_dialogue_t){
        .text = "That monster dropped a key!",
        .next = &tutorial.dialogues.keys_2,
    };

    tutorial.dialogues.keys_2 = (game_dialogue_t){
        .text = "Keys can open chests, which give you 3 gold.",
        .next = &tutorial.dialogues.keys_3,
    };

    tutorial.dialogues.keys_3 = (game_dialogue_t){
        .text = "Every map has 5 chests, and each monster has a 40% chance of having a key.",
    };

    tutorial.dialogues.levelup_1 = (game_dialogue_t){
        .text = "Congratulations!\n\nYou earned enough gold to level up!",
        .next = &tutorial.dialogues.levelup_2,
    };

    tutorial.dialogues.levelup_2 = (game_dialogue_t){
        .text = "Every 5 gold will \"level up\" your health, and increase your hearts by +3.",
        .next = &tutorial.dialogues.levelup_3,
    };

    tutorial.dialogues.levelup_3 = (game_dialogue_t){
        .text = "As an adventurer, gold is life, and vice versa. You will need both to survive.\n\nHey, who said slaying dragons would be cheap?",
    };

    tutorial.dialogues.dragon_1 = (game_dialogue_t){
        .text = "Look over there, it's the dragon!",
        .next = &tutorial.dialogues.dragon_2,
    };

    tutorial.dialogues.dragon_2 = (game_dialogue_t){
        .text = "Go show him what you've learned.",
        .next = &tutorial.dialogues.dragon_3,
    };

    tutorial.dialogues.dragon_3 = (game_dialogue_t){
        .text = "(Look on the bottom-left of the screen. In a real game, your compass will point you towards the dragon's whereabouts.)",
    };

    game.curr.dialogue = &tutorial.dialogues.welcome_1;
}

void tutorial_scene_exit(void* data) { game_scene_exit(data); }

void tutorial_scene_events(int event, void* data) { game_scene_events(event, data); }

void tutorial_scene_update(double dt, double total, void* data)
{
    game_scene_update(dt, total, data);

    const game_player_t* player = tini_db_get(game.curr.db, game.curr.player_id, game_player_t);

    if (game.curr.map.active[0] >= 3 && !tutorial.dialogues.combat_1.completed)
    {
        game.curr.dialogue = &tutorial.dialogues.combat_1;
    }

    if (game.curr.map.active[0] >= 5 && !tutorial.dialogues.combat_5.completed)
    {
        game.curr.dialogue = &tutorial.dialogues.combat_5;
    }

    if (game.curr.map.active[0] >= 8 && player->keys >= 1 && !tutorial.dialogues.keys_1.completed)
    {
        game.curr.dialogue = &tutorial.dialogues.keys_1;
    }

    if (game.curr.map.active[0] >= 11 && player->health >= 4 && !tutorial.dialogues.levelup_1.completed)
    {
        game.curr.dialogue = &tutorial.dialogues.levelup_1;
    }

    if (game.curr.map.active[0] >= 13 && !tutorial.dialogues.dragon_1.completed)
    {
        game.curr.dialogue = &tutorial.dialogues.dragon_1;
    }
}

void tutorial_scene_inputs(double dt, double total, void* data) { game_scene_inputs(dt, total, data); }

void tutorial_scene_render(double dt, double total, double alpha, void* data) { game_scene_render(dt, total, alpha, data); }

void credits_scene_init(void* data)
{
    gfx.light.direction[0] = 0;
    gfx.light.direction[1] = -1;
    gfx.light.direction[2] = 1;
    gfx.light.color        = TINI_HEX2RGBF(0xFFFFFF);
    gfx.light.ambient      = TINI_HEX2RGBF(0x00);

    tini_audio_mixer_find_open_channel(&audio.channels.music, TINI_AUDIO_MIXER_FLAGS_NONE);
    tini_audio_channel_sample_play(audio.channels.music, audio.samples.outro.data);
    tini_audio_channel_sample_loop(audio.channels.music, true);
    tini_audio_channel_set_volume(audio.channels.music, audio.volume.music);
}

void credits_scene_exit(void* data) {}
void credits_scene_events(int event, void* data) {}
void credits_scene_update(double dt, double total, void* data) {}
void credits_scene_inputs(double dt, double total, void* data) {}

void credits_scene_render(double dt, double total, double alpha, void* data)
{
    game_camera_t camera = {
        .yaw      = 270,
        .pitch    = -18,
        .fov      = 45,
        .znear    = 0.1,
        .zfar     = 100,
        .aspect   = app.window.aspect,
        .position = {
            0,
            6,
            16,
        },
    };

    vec3 target;
    vec3 forward;

    glm_vec3_copy(GLM_VEC3_ZERO, target);
    glm_vec3_copy(GLM_VEC3_ZERO, forward);

    forward[0] = cosf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));
    forward[1] = sinf(glm_rad(camera.pitch));
    forward[2] = sinf(glm_rad(camera.yaw)) * cosf(glm_rad(camera.pitch));

    glm_vec3_normalize(forward);
    glm_vec3_add(camera.position, forward, target);
    glm_mat4_identity(gfx.matrices.view);
    glm_mat4_identity(gfx.matrices.projection);
    glm_lookat(camera.position, target, GLM_YUP, gfx.matrices.view);
    glm_perspective(glm_rad(camera.fov), camera.aspect, camera.znear, camera.zfar, gfx.matrices.projection);
    glm_mat4_mul(gfx.matrices.projection, gfx.matrices.view, gfx.matrices.vp);
    glm_mat4_inv(gfx.matrices.view, gfx.matrices.inv_view);
    glm_mat4_inv(gfx.matrices.projection, gfx.matrices.inv_projection);

    gfx.passes.deferred.geometry = (tini_gfx_pass_t){
        .name            = "Geometry",
        .shader_pipeline = gfx.shader_pipelines.deferred.geometry.data,
        .render_target   = gfx.targets.deferred.geometry,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.geometry->width,
                gfx.targets.deferred.geometry->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_ALL},
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = false,
        .should_write_depth = true,
    };

    gfx.passes.deferred.lighting = (tini_gfx_pass_t){
        .name = "Lighting",
        .textures =
            (tini_gfx_texture_t[]){
                gfx.targets.deferred.geometry->color_attachments_textures[0],
                gfx.targets.deferred.geometry->color_attachments_textures[1],
                gfx.targets.deferred.geometry->depth_texture,
                gfx.targets.deferred.shadows->depth_texture,
            },
        .textures_count  = 4,
        .shader_pipeline = gfx.shader_pipelines.deferred.lighting.data,
        .render_target   = gfx.targets.deferred.lighting,
        .viewport =
            {
                0,
                0,
                gfx.targets.deferred.lighting->width,
                gfx.targets.deferred.lighting->height,
            },
        .clear              = {.clear = TINI_GFX_CLEAR_ALL},
        .cull               = TINI_GFX_CULL_BACK,
        .depth              = TINI_GFX_DEPTH_LESS_EQUAL,
        .should_clear       = true,
        .should_write_depth = true,
    };

    const tini_gfx_texture_t* texture = gfx.targets.game->color_attachments_textures;

#ifdef DEBUG
    texture = dbg.viewport_active_buffer;

    if (dbg.viewport_fullscreen)
    {
        texture = gfx.targets.game->color_attachments_textures;
    }
#endif

    gfx.passes.backbuffer = (tini_gfx_pass_t){
        .name            = "Backbuffer",
        .textures        = texture,
        .textures_count  = 1,
        .shader_pipeline = gfx.shader_pipelines.backbuffer.data,
        .viewport =
            {
                0,
                0,
                app.window.width,
                app.window.height,
            },
        .cull = TINI_GFX_CULL_BACK,
    };

    if (!gfx.passes.deferred.skip_geometry)
    {
        gfx.passes.active = &gfx.passes.deferred.geometry;

        tini_gfx_pass_begin(&gfx.passes.deferred.geometry);
        tini_gfx_clear(gfx.passes.deferred.geometry.clear);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.geometry.data, "u_view", (float*)gfx.matrices.view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.geometry.data, "u_projection", (float*)gfx.matrices.projection);

        {
            game_model_instances_t* model     = gfx.models.knight_attk.data;
            tini_3d_transform_t     transform = {
                    .position = {0, 0, 0},
                    .rotation = {0, fmodf(total * 60, 360), 0},
                    .scale    = {1, 1, 1},
            };

            model->count        = 1;
            model->materials[0] = 0;

            memcpy(&model->transforms[0], &transform, sizeof(tini_3d_transform_t));

            model_render(MODEL_RENDER_PASS_GEOMETRY, model->model, model->tints, model->materials, model->transforms, model->count);
        }

        tini_gfx_pass_end();
    }

    if (!gfx.passes.deferred.skip_lighting)
    {
        gfx.passes.active = &gfx.passes.deferred.lighting;

        tini_gfx_pass_begin(&gfx.passes.deferred.lighting);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_inv_view", (float*)gfx.matrices.inv_view);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_inv_projection", (float*)gfx.matrices.inv_projection);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_camera_position", camera.position);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_ambient_color", gfx.light.ambient.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_light_color", gfx.light.color.rgb);
        tini_gfx_shader_pipeline_uniform_update_vec3(gfx.shader_pipelines.deferred.lighting.data, "u_light_direction", (float*)gfx.light.direction);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_normal_buffer", 0);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_albedo_buffer", 1);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_depth_buffer", 2);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.deferred.lighting.data, "u_shadows_buffer", 3);
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.deferred.lighting.data, "u_shadows", (float*)gfx.shadows.vps);
        tini_gfx_pass_draw((tini_gfx_pass_draw_t){
            .arrays =
                {
                    .vertex_count   = 4,
                    .instance_count = 1,
                    .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
                },
            .mode = TINI_GFX_DRAW_MODE_ARRAYS,
        });
        tini_gfx_pass_end();

        int src[4] = {
            0,
            0,
            gfx.targets.deferred.lighting->width,
            gfx.targets.deferred.lighting->height,
        };

        int dst[4] = {
            0,
            0,
            gfx.targets.game->width,
            gfx.targets.game->height,
        };

        tini_gfx_render_target_copy(gfx.targets.deferred.lighting, gfx.targets.game, src, dst, TINI_GFX_ATTACHMENT_TYPE_COLOR);
    }

    {
        tini_ui_input_t input = {
            .mouse = {
                app.input.mouse.screen[0],
                app.input.mouse.screen[1],
            },
        };

        float input_x, input_y;

        tini_kb_keybind_stick_value(&app.input.keybinds.stick, &input_x, &input_y);

        if (tini_app_platform_input_mouse_down(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_HELD;
        if (tini_app_platform_input_mouse_press(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_CLICKED;
        if (tini_app_platform_input_mouse_up(TINI_MOUSE_BUTTON_LEFT)) input.state = TINI_UI_INPUT_RELEASE;
        if (tini_kb_keybind_button_down(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_HELD;
        if (tini_kb_keybind_button_press(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_PRESSED;
        if (tini_kb_keybind_button_up(&app.input.keybinds.interact)) input.state = TINI_UI_INPUT_CONFIRM;
        if (tini_kb_keybind_button_press(&app.input.keybinds.cancel)) input.state = TINI_UI_INPUT_CANCEL;
        if (tini_kb_keybind_axis_press(&app.input.keybinds.stick.x))
        {
            int sign = tini_kb_keybind_axis_sign(&app.input.keybinds.stick.x);

            if (sign < 0) input.state = TINI_UI_INPUT_PREV;
            if (sign > 0) input.state = TINI_UI_INPUT_NEXT;
        }

        tini_gfx_pass_begin(&(tini_gfx_pass_t){
            .textures        = gfx.fonts.renogare.data->user_data,
            .textures_count  = 1,
            .render_target   = gfx.targets.game,
            .vertex_pipeline = gfx.vertex_pipelines.text,
            .shader_pipeline = gfx.shader_pipelines.text.data,
            .viewport =
                {
                    0,
                    0,
                    gfx.targets.game->width,
                    gfx.targets.game->height,
                },
            .cull  = TINI_GFX_CULL_BACK,
            .blend = TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED,
        });
        tini_gfx_shader_pipeline_uniform_update_mat4(gfx.shader_pipelines.text.data, "u_matrix", (float*)gfx.matrices.screen);
        tini_gfx_shader_pipeline_uniform_update_sampler2d(gfx.shader_pipelines.text.data, "u_texture", 0);

        tini_batch_set_pipeline(gfx.batch_pipelines.text);
        tini_batch_set_color0(0x0, 0);
        tini_batch_set_color1(0x0, 0);

        tini_ui_frame_begin(gfx.ui.game, dt);
        tini_ui_frame_set_dpi(app.window.dpi);
        tini_ui_frame_set_input(input);
        tini_ui_frame_set_offset(0, 0);
        tini_ui_frame_set_dimensions(gfx.targets.game->width, gfx.targets.game->height);

        tini_ui_styles_t root   = tini_ui_styles("vertical fit-cover align-center p-x-64");
        tini_ui_styles_t spacer = tini_ui_styles("fit-cover");

        tini_ui_widget_t* container = tini_ui_widget(TINI_UI_FLAGS_NONE, root, "#container");

        tini_ui_push_parent(container);
        {
            tini_ui_styles_t header = tini_ui_styles("cover center font-%d font-size-%f p-32 m-y-32 text-color-#ffffff", gfx.fonts.renogare.id, 1.8);

            tini_ui_widget(TINI_UI_FLAGS_NONE, spacer, "###spacer1");
            tini_ui_widget(TINI_UI_FLAGS_NONE, header, "Thank you for playing!");
        }
        tini_ui_pop_parent();
        tini_ui_frame_end();

        size_t            count   = tini_ui_build_get_renders_count(gfx.ui.game);
        tini_ui_render_t* renders = (tini_ui_render_t*)tini_mem_arena_alloc(gfx.arenas.widgets, count * sizeof(tini_ui_render_t));

        tini_ui_build(gfx.ui.game, renders);

        for (int i = 0; i < count; ++i)
        {
            tini_ui_render_t render = renders[i];
            tini_rgbf_t      rgb;

            tini_batch_set_vertex_int_all(7, 1);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_TL, render.radius[0]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_TR, render.radius[1]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_BR, render.radius[2]);
            tini_batch_set_vertex_float(8, TINI_BATCH_CORNER_BL, render.radius[3]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_TL, render.border[0]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_TR, render.border[1]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_BR, render.border[2]);
            tini_batch_set_vertex_float(9, TINI_BATCH_CORNER_BL, render.border[3]);

            rgb = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_border));

            tini_batch_set_vertex_vec2_all(2, render.border_dst[2] * 0.5, render.border_dst[3] * 0.5);
            tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_border);
            tini_batch_draw_rectangle(render.border_dst);

            rgb = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_background));

            tini_batch_set_vertex_vec2_all(2, render.rect_dst[2] * 0.5, render.rect_dst[3] * 0.5);
            tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_background);
            tini_batch_draw_rectangle(render.rect_dst);

            if (render.text != NULL)
            {
                size_t                  count = tini_font_get_glyphs_count(gfx.fonts.renogare.data, render.text);
                tini_font_atlas_draw_t* draws = (tini_font_atlas_draw_t*)tini_mem_arena_alloc(gfx.arenas.render, count * sizeof(tini_font_atlas_draw_t));

                tini_font_draw_text(gfx.fonts.renogare.data, render.text_dst[0], render.text_dst[1], render.font_size, render.text, draws);

                for (int i = 0; i < count; ++i)
                {
                    tini_font_atlas_draw_t draw = draws[i];
                    tini_rgbf_t            rgb  = tini_color_rgb_to_rgbf(tini_color_hex_to_rgb(render.color_text));

                    float src[4] = {
                        draw.src[0] / gfx.fonts.renogare.data->resolution,
                        draw.src[1] / gfx.fonts.renogare.data->resolution,
                        draw.src[2] / gfx.fonts.renogare.data->resolution,
                        draw.src[3] / gfx.fonts.renogare.data->resolution,
                    };

                    float dst[4] = {
                        draw.dst[0],
                        draw.dst[1],
                        draw.dst[2],
                        draw.dst[3],
                    };

                    tini_batch_set_vertex_vec4_all(4, rgb.r, rgb.g, rgb.b, render.opacity_text);
                    tini_batch_set_vertex_int_all(7, 0);
                    tini_batch_draw_texture(src, dst);
                }
            }
        }

        tini_batch_flush();
        tini_gfx_pass_end();
    }

    tini_gfx_pass_begin(&gfx.passes.backbuffer);
    tini_gfx_pass_draw((tini_gfx_pass_draw_t){
        .arrays =
            {
                .vertex_count   = 4,
                .instance_count = 1,
                .primitive      = TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP,
            },
        .mode = TINI_GFX_DRAW_MODE_ARRAYS,
    });
    tini_gfx_pass_end();

    tini_mem_arena_clear(gfx.arenas.render);
    tini_mem_arena_clear(gfx.arenas.widgets);
}

#ifdef DEBUG

static void debug_render_gui_menubar(void)
{
    igBeginMainMenuBar();

    if (igBeginMenu("File", true))
    {
        if (igMenuItem_Bool("Play", "", false, true))
        {
            dbg.viewport_fullscreen = true;
        }

        if (igMenuItem_Bool("Rebuild", "", false, true))
        {
        }

        igSeparator();

        if (igMenuItem_Bool("Exit", "", false, true))
        {
            tini_scene_manager_queue_scene(app.scenes.offload);
        }

        igEndMenu();
    }

    igEndMainMenuBar();
}

static void debug_render_gui_viewport(void)
{
    igBegin(ICON_MD_VISIBILITY " Viewport", NULL, ImGuiWindowFlags_None);

    ImVec2 region;

    igGetContentRegionAvail(&region);

    float region_ratio = region.x / region.y;
    float image_ratio  = gfx.targets.game->width / (float)gfx.targets.game->height;

    float new_width, new_height;

    if (image_ratio > region_ratio)
    {
        new_width  = region.x;
        new_height = region.x / image_ratio;
    }
    else
    {
        new_width  = region.y * image_ratio;
        new_height = region.y;
    }

    new_width  = fmax(new_width, GAME_BASE_RESOLUTION * 0.5);
    new_height = fmax(new_height, GAME_BASE_RESOLUTION / GAME_BASE_ASPECT * 0.5);

    float offset_x = (region.x - new_width) * 0.5;
    float offset_y = (region.y - new_height) * 0.5;

    ImVec2 cursor_start;

    igGetCursorPos(&cursor_start);
    igSetCursorPos((ImVec2){cursor_start.x + offset_x, cursor_start.y + offset_y});
    igImage((ImTextureID)*dbg.viewport_active_buffer, (ImVec2){new_width, new_height}, (ImVec2){0, 1}, (ImVec2){1, 0}, IMVEC4_WHITE, IMVEC4_WHITE);
    dbg.viewport_is_hovered = igIsWindowHovered(ImGuiHoveredFlags_None);
    igEnd();
}

static void debug_render_gui_rendering(void)
{
    igBegin(ICON_MD_FORMAT_PAINT " Render", NULL, ImGuiWindowFlags_None);

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_VIDEOCAM " Camera", ImGuiTreeNodeFlags_None))
    {
        igIndent(0);
        igSliderFloat3("Position", (float*)&game.curr.camera.position, -1024, 1024, "%.2f", ImGuiSliderFlags_None);
        igSeparator();
        igSliderFloat("FoV", &game.curr.camera.fov, 15, 120, "%.0f", ImGuiSliderFlags_None);
        igSeparator();
        igSliderFloat("Yaw", &game.curr.camera.yaw, -360, 360, "%.0f", ImGuiSliderFlags_None);
        igSliderFloat("Pitch", &game.curr.camera.pitch, -360, 360, "%.0f", ImGuiSliderFlags_None);
        igUnindent(0);
        igNewLine();
    }

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_LIGHTBULB " Lights", ImGuiTreeNodeFlags_None))
    {
        igIndent(0);
        igUnindent(0);
    }

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_FORMAT_SHAPES " Passes", ImGuiTreeNodeFlags_None))
    {
        igIndent(0);

        debug_render_gui_rendering_pass(&gfx.passes.deferred.shadows, &gfx.passes.deferred.skip_shadows);
        debug_render_gui_rendering_pass(&gfx.passes.deferred.geometry, &gfx.passes.deferred.skip_geometry);
        debug_render_gui_rendering_pass(&gfx.passes.deferred.lighting, &gfx.passes.deferred.skip_lighting);
        debug_render_gui_rendering_pass(&gfx.passes.forward.water, &gfx.passes.forward.skip_water);
        debug_render_gui_rendering_pass(&gfx.passes.forward.cloud, &gfx.passes.forward.skip_cloud);
        debug_render_gui_rendering_pass(&gfx.passes.forward.damage, &gfx.passes.forward.skip_damage);
        debug_render_gui_rendering_pass(&gfx.passes.forward.inventory, &gfx.passes.forward.skip_inventory);
        debug_render_gui_rendering_pass(&gfx.passes.backbuffer, NULL);

        igUnindent(0);
    }

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_STAR " Shaders", ImGuiTreeNodeFlags_None))
    {
        igIndent(0);

        for (tini_asset_t* ptr = (tini_asset_t*)tini_asset_importer_begin(app.assets.shaders); ptr != tini_asset_importer_end(app.assets.shaders); ++ptr)
        {
            const tini_gfx_shader_pipeline_t* shader = (tini_gfx_shader_pipeline_t*)ptr->data;

            if (igCollapsingHeader_TreeNodeFlags(shader->name, ImGuiTreeNodeFlags_None))
            {
                igIndent(0);

                bool no_shaders = true;

                for (int i = 0; i < shader->uniforms_count; ++i)
                {
                    const tini_gfx_uniform_binding_t* uniform = &shader->uniforms[i];

                    size_t count = glm_max(1, uniform->count);

                    igText(uniform->name);

                    if (uniform->count > 1)
                    {
                        igIndent(0);
                    }

                    for (int j = 0; j < count; ++j)
                    {
                        char name[256];

                        sprintf(name, "%s #%d", uniform->name, j);

                        ptrdiff_t offset = uniform->stride * j;
                        void*     data   = shader->uniforms_data + uniform->offset + offset;

                        switch (uniform->type)
                        {
                            case TINI_GFX_UNIFORM_TYPE_BOOL:
                            {
                                bool v = *(bool*)data;

                                if (igCheckbox(name, &v))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_bools(shader, uniform->name, offset, 1, &v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_INT:
                            {
                                int v = *(int*)data;

                                if (igInputInt(name, &v, 1, 10, ImGuiInputTextFlags_None))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_ints(shader, uniform->name, offset, 1, &v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_FLOAT:
                            {
                                float v = *(float*)data;

                                if (igInputFloat(name, &v, 1, 10, "%f", ImGuiInputTextFlags_None))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_floats(shader, uniform->name, offset, 1, &v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_VEC2:
                            {
                                float* v = (float*)data;

                                if (igInputFloat2(name, v, "%f", ImGuiInputTextFlags_None))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_vec2s(shader, uniform->name, offset, 1, (float**)v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_VEC3:
                            {
                                float* v = (float*)data;

                                bool changed = false;

                                changed |= igColorEdit3(name, v, ImGuiColorEditFlags_None);
                                changed |= igInputFloat3(name, v, "%f", ImGuiColorEditFlags_None);

                                if (changed)
                                {
                                    tini_gfx_shader_pipeline_uniform_update_vec3s(shader, uniform->name, offset, 1, (float**)v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_VEC4:
                            {
                                float* v = (float*)data;

                                bool changed = false;

                                changed |= igColorEdit4(name, v, ImGuiColorEditFlags_None);
                                changed |= igInputFloat4(name, v, "%f", ImGuiColorEditFlags_None);

                                if (changed)
                                {
                                    tini_gfx_shader_pipeline_uniform_update_vec4s(shader, uniform->name, offset, 1, (float**)v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_IVEC2:
                            {
                                int* v = (int*)data;

                                if (igInputInt2(name, v, ImGuiInputTextFlags_None))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_ivec2s(shader, uniform->name, offset, 1, (int**)v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_IVEC3:
                            {
                                int* v = (int*)data;

                                if (igInputInt3(name, v, ImGuiInputTextFlags_None))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_ivec3s(shader, uniform->name, offset, 1, (int**)v);
                                }

                                no_shaders = false;
                            }
                            break;

                            case TINI_GFX_UNIFORM_TYPE_IVEC4:
                            {
                                int* v = (int*)data;

                                if (igInputInt4(name, v, ImGuiInputTextFlags_None))
                                {
                                    tini_gfx_shader_pipeline_uniform_update_ivec4s(shader, uniform->name, offset, 1, (int**)v);
                                }

                                no_shaders = false;
                            }
                            break;

                            default:
                            case TINI_GFX_UNIFORM_TYPE_NONE:
                            case TINI_GFX_UNIFORM_TYPE_MAT4:
                            case TINI_GFX_UNIFORM_TYPE_SAMPLER2D: break;
                        }
                    }

                    if (uniform->count > 1)
                    {
                        igUnindent(0);
                    }
                }

                if (no_shaders)
                {
                    igTextDisabled("No editable uniforms.");
                }

                igUnindent(0);
            }
        }

        igUnindent(0);
    }

    igEnd();
}

static void debug_render_gui_rendering_pass(const tini_gfx_pass_t* pass, bool* skip)
{
    if (!pass || !pass->render_target)
    {
        return;
    }

    const ImVec2 size = {
        128,
        128,
    };

    const size_t num_attachments = pass->render_target->color_attachments_count + pass->render_target->has_depth + pass->render_target->has_stencil;

    char buffer[256] = {0};

    igText("%s Pass", pass->name);
    igTextDisabled("%d Outputs", num_attachments);
    igPushID_Str(pass->name);

    if (skip != NULL)
    {
        igCheckbox("Skip?", skip);
    }

    igPopID();
    igText("Click to Preview");

    for (int i = 0; i < pass->render_target->color_attachments_count; ++i)
    {
        sprintf(buffer, "###BUTTON_RENDER_PASS_%s_BUFFER_%d", pass->name, i);

        if (igImageButton(buffer, (ImTextureID)pass->render_target->color_attachments_textures[i], size, (ImVec2){0, 1}, (ImVec2){1, 0}, IMVEC4_BLACK, IMVEC4_WHITE))
        {
            if (dbg.viewport_active_buffer != &pass->render_target->color_attachments_textures[i])
            {
                dbg.viewport_active_buffer = &pass->render_target->color_attachments_textures[i];
            }
            else
            {
                dbg.viewport_active_buffer = gfx.targets.game->color_attachments_textures;
            }
        }

        if (i < pass->render_target->color_attachments_count - 1 || (pass->render_target->has_depth || pass->render_target->has_stencil))
        {
            igSameLine(0, 0);
        }
        else if (!(pass->render_target->has_depth || pass->render_target->has_stencil))
        {
            igNewLine();
        }
    }

    if (pass->render_target->has_depth || pass->render_target->has_stencil)
    {
        if (pass->render_target->has_depth && !pass->render_target->has_stencil)
        {
            sprintf(buffer, "###BUTTON_RENDER_PASS_%s_BUFFER_%s", pass->name, "depth");

            if (igImageButton(buffer, (ImTextureID)pass->render_target->depth_texture, size, (ImVec2){0, 1}, (ImVec2){1, 0}, IMVEC4_BLACK, IMVEC4_WHITE))
            {
                if (dbg.viewport_active_buffer != &pass->render_target->depth_texture)
                {
                    dbg.viewport_active_buffer = (tini_gfx_texture_t*)&pass->render_target->depth_texture;
                }
                else
                {
                    dbg.viewport_active_buffer = gfx.targets.game->color_attachments_textures;
                }
            }

            igSameLine(0, 0);
        }

        if (pass->render_target->has_stencil && !pass->render_target->has_depth)
        {
            sprintf(buffer, "###BUTTON_RENDER_PASS_%s_BUFFER_%s", pass->name, "stencil");

            if (igImageButton(buffer, (ImTextureID)pass->render_target->stencil_texture, size, (ImVec2){0, 1}, (ImVec2){1, 0}, IMVEC4_BLACK, IMVEC4_WHITE))
            {
                if (dbg.viewport_active_buffer != &pass->render_target->stencil_texture)
                {
                    dbg.viewport_active_buffer = (tini_gfx_texture_t*)&pass->render_target->stencil_texture;
                }
                else
                {
                    dbg.viewport_active_buffer = gfx.targets.game->color_attachments_textures;
                }
            }
        }

        if (pass->render_target->has_depth && pass->render_target->has_stencil)
        {
            sprintf(buffer, "###BUTTON_RENDER_PASS_%s_BUFFER_%s", pass->name, "depth_stencil");

            if (igImageButton(buffer, (ImTextureID)pass->render_target->depth_stencil_texture, size, (ImVec2){0, 1}, (ImVec2){1, 0}, IMVEC4_BLACK, IMVEC4_WHITE))
            {
                if (dbg.viewport_active_buffer != &pass->render_target->depth_stencil_texture)
                {
                    dbg.viewport_active_buffer = (tini_gfx_texture_t*)&pass->render_target->depth_stencil_texture;
                }
                else
                {
                    dbg.viewport_active_buffer = gfx.targets.game->color_attachments_textures;
                }
            }
        }

        igNewLine();
    }
}

static void debug_render_gui_performance(const char* name, size_t len, ptrdiff_t ptr, const float* prev, float lower, float upper)
{
    if (!prev)
    {
        return;
    }

    float min = prev[0];
    float max = prev[0];
    float avg = 0;

    for (int j = 1; j < len; ++j)
    {
        if (prev[j] < min)
        {
            min = prev[j];
        }

        if (prev[j] > max)
        {
            max = prev[j];
        }
    }

    for (int i = 0; i < len; ++i)
    {
        float value = prev[i];

        avg += value;

        if (value < min)
        {
            min = value;
        }

        if (value > max)
        {
            max = value;
        }
    }

    avg /= len;

    igPlotLines_FloatPtr(name, prev, len, ptr, NULL, lower, upper, (ImVec2){0, 80}, sizeof(float));
    igSameLine(0, 8);
    igBeginGroup();
    igTextColored(avg > upper ? IMVEC4_RED : avg > upper * 0.75 ? IMVEC4_YELLOW : IMVEC4_GREEN, "Avg: %.2f ms", avg);
    igTextColored(min > upper ? IMVEC4_RED : min > upper * 0.75 ? IMVEC4_YELLOW : IMVEC4_GREEN, "Min: %.2f ms", min);
    igTextColored(max > upper ? IMVEC4_RED : max > upper * 0.75 ? IMVEC4_YELLOW : IMVEC4_GREEN, "Max: %.2f ms", max);
    igEndGroup();
}

static void debug_render_gui_application(void)
{
    igBegin(ICON_MD_SETTINGS " Application", NULL, ImGuiWindowFlags_None);

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_TIMER " Performance", ImGuiTreeNodeFlags_DefaultOpen))
    {
        static float fps_prev[100] = {0};
        static float cpu_prev[100] = {0};
        static float gpu_prev[100] = {0};

        static size_t ptr = 0;

        fps_prev[ptr] = 1 / tini_app_get_delta_time();
        cpu_prev[ptr] = tini_app_get_perf_cpu();
        gpu_prev[ptr] = tini_app_get_perf_gpu();

        ptr = (ptr + 1) % 100;

        debug_render_gui_performance("FPS", 100, ptr, fps_prev, 0, 144);
        igSeparator();
        debug_render_gui_performance("CPU", 100, ptr, cpu_prev, 0, 16);
        debug_render_gui_performance("GPU", 100, ptr, gpu_prev, 0, 16);
        igNewLine();
    }

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_MEMORY " Memory", ImGuiTreeNodeFlags_DefaultOpen))
    {
        const tini_leak_usage_t* usage = tini_leak_get_memory_usage();

        igText("Used Memory:            \t%zu", usage->allocations_current);
        igText("Free Memory:            \t%zu", usage->allocations_total - usage->allocations_current);
        igSeparator();
        igText("Peak Usage:               \t%zu (%0.2fMB)", usage->usage_peak, TINI_BYTES_TO_MB(usage->usage_peak));
        igText("Total Usage:              \t%zu (%0.2fMB)", usage->usage_total, TINI_BYTES_TO_MB(usage->usage_total));
        igText("Current Usage:          \t%zu (%0.2fMB)", usage->usage_current, TINI_BYTES_TO_MB(usage->usage_current));
    }

    if (igCollapsingHeader_TreeNodeFlags(ICON_MD_SETTINGS " Settings", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (igCheckbox("Vsync", &app.window.is_vsync))
        {
            tini_app_platform_window_vsync(app.window.is_vsync);
        }

        if (igCheckbox("Fullscreen", &app.window.is_fullscreen))
        {
            tini_app_platform_window_fullscreen(app.window.is_fullscreen);
        }
    }

    igEnd();
}

#endif
