#ifdef DEBUG

#define CIMGUI_USE_SDL3
#define CIMGUI_USE_OPENGL3
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS (1)
#include "cimgui.h"
#include "cimgui_impl.h"

#include "debug/imgui.h"
#include "debug/font.h"
#include "debug/icons.h"

#define BASE_FONT_SIZE (21)
#define ICON_FONT_SIZE (21 - 2)

static void debug_imgui_theme(void);
static void debug_imgui_fonts(void);

void debug_imgui_init(void* window, void* context)
{
    igCreateContext(NULL);

    ImGuiIO* io = igGetIO();

    io->IniFilename = NULL;
    io->LogFilename = NULL;
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;

    ImGui_ImplSDL3_InitForOpenGL(window, context);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    debug_imgui_theme();
    debug_imgui_fonts();
}

static void debug_imgui_theme(void)
{
    ImGuiStyle* style  = igGetStyle();
    ImVec4*     colors = style->Colors;

    ImVec4 bg_color            = (ImVec4){0.1, 0.105, 0.11, 1};
    ImVec4 light_bg_color      = (ImVec4){0.15, 0.16, 0.17, 1};
    ImVec4 panel_color         = (ImVec4){0.17, 0.18, 0.19, 1};
    ImVec4 panel_hover_color   = (ImVec4){0.20, 0.22, 0.24, 1};
    ImVec4 panel_active_color  = (ImVec4){0.23, 0.26, 0.29, 1};
    ImVec4 text_color          = (ImVec4){0.86, 0.87, 0.88, 1};
    ImVec4 text_disabled_color = (ImVec4){0.50, 0.50, 0.50, 1};
    ImVec4 border_color        = (ImVec4){0.14, 0.16, 0.18, 1};

    colors[ImGuiCol_Text]                 = text_color;
    colors[ImGuiCol_TextDisabled]         = text_disabled_color;
    colors[ImGuiCol_WindowBg]             = bg_color;
    colors[ImGuiCol_ChildBg]              = bg_color;
    colors[ImGuiCol_PopupBg]              = bg_color;
    colors[ImGuiCol_Border]               = border_color;
    colors[ImGuiCol_BorderShadow]         = border_color;
    colors[ImGuiCol_Header]               = panel_color;
    colors[ImGuiCol_HeaderHovered]        = panel_hover_color;
    colors[ImGuiCol_HeaderActive]         = panel_active_color;
    colors[ImGuiCol_Button]               = panel_color;
    colors[ImGuiCol_ButtonHovered]        = panel_hover_color;
    colors[ImGuiCol_ButtonActive]         = panel_active_color;
    colors[ImGuiCol_FrameBg]              = light_bg_color;
    colors[ImGuiCol_FrameBgHovered]       = panel_hover_color;
    colors[ImGuiCol_FrameBgActive]        = panel_active_color;
    colors[ImGuiCol_Tab]                  = panel_color;
    colors[ImGuiCol_TabHovered]           = panel_hover_color;
    colors[ImGuiCol_TabSelected]          = panel_active_color;
    colors[ImGuiCol_TabDimmed]            = panel_color;
    colors[ImGuiCol_TabDimmedSelected]    = panel_hover_color;
    colors[ImGuiCol_TitleBg]              = bg_color;
    colors[ImGuiCol_TitleBgActive]        = bg_color;
    colors[ImGuiCol_TitleBgCollapsed]     = bg_color;
    colors[ImGuiCol_ScrollbarBg]          = bg_color;
    colors[ImGuiCol_ScrollbarGrab]        = panel_color;
    colors[ImGuiCol_ScrollbarGrabHovered] = panel_hover_color;
    colors[ImGuiCol_ScrollbarGrabActive]  = panel_active_color;
    colors[ImGuiCol_CheckMark]            = (ImVec4){0.26, 0.59, 0.98, 1};
    colors[ImGuiCol_SliderGrab]           = panel_hover_color;
    colors[ImGuiCol_SliderGrabActive]     = panel_active_color;
    colors[ImGuiCol_ResizeGrip]           = panel_color;
    colors[ImGuiCol_ResizeGripHovered]    = panel_hover_color;
    colors[ImGuiCol_ResizeGripActive]     = panel_active_color;
    colors[ImGuiCol_Separator]            = border_color;
    colors[ImGuiCol_SeparatorHovered]     = panel_hover_color;
    colors[ImGuiCol_SeparatorActive]      = panel_active_color;
    colors[ImGuiCol_PlotLines]            = text_color;
    colors[ImGuiCol_PlotLinesHovered]     = panel_active_color;
    colors[ImGuiCol_PlotHistogram]        = text_color;
    colors[ImGuiCol_PlotHistogramHovered] = panel_active_color;
    colors[ImGuiCol_TextSelectedBg]       = panel_active_color;
    colors[ImGuiCol_ModalWindowDimBg]     = (ImVec4){0.10, 0.105, 0.11, 0.5};
    colors[ImGuiCol_TableHeaderBg]        = panel_color;
    colors[ImGuiCol_TableBorderStrong]    = border_color;
    colors[ImGuiCol_TableBorderLight]     = border_color;
    colors[ImGuiCol_TableRowBg]           = bg_color;
    colors[ImGuiCol_TableRowBgAlt]        = light_bg_color;

    style->FrameBorderSize   = 1.0f;
    style->FrameRounding     = 2.0f;
    style->WindowBorderSize  = 1.0f;
    style->PopupBorderSize   = 1.0f;
    style->ScrollbarSize     = 12.0f;
    style->ScrollbarRounding = 2.0f;
    style->GrabMinSize       = 7.0f;
    style->GrabRounding      = 2.0f;
    style->TabBorderSize     = 1.0f;
    style->TabRounding       = 2.0f;
    style->WindowPadding     = (ImVec2){5, 5};
    style->FramePadding      = (ImVec2){4, 3};
    style->ItemSpacing       = (ImVec2){6, 4};
    style->ItemInnerSpacing  = (ImVec2){4, 4};
}

static void debug_imgui_fonts(void)
{
    ImGuiIO* io = igGetIO();

    io->IniFilename = NULL;

    const ImWchar ICONS_RANGE[] = {ICON_MIN_MD, ICON_MAX_16_MD, 0};

    ImFontConfig* font_config = ImFontConfig_ImFontConfig();

    font_config->FontDataOwnedByAtlas = false;
    font_config->GlyphOffset.y        = -2;

    ImFontConfig* icons_config = ImFontConfig_ImFontConfig();

    icons_config->MergeMode        = true;
    icons_config->PixelSnapH       = true;
    icons_config->OversampleH      = 2;
    icons_config->OversampleV      = 2;
    icons_config->GlyphOffset.x    = -1;
    icons_config->GlyphOffset.y    = 1;
    icons_config->GlyphMinAdvanceX = ICON_FONT_SIZE;

    ImFontAtlas* fonts = io->Fonts;

    ImFontAtlas_AddFontFromMemoryCompressedTTF(fonts, po_data, po_size, BASE_FONT_SIZE, font_config, NULL);
    ImFontAtlas_AddFontFromMemoryCompressedTTF(fonts, md_data, md_size, ICON_FONT_SIZE, icons_config, ICONS_RANGE);
    ImFontAtlas_Build(fonts);

    unsigned char* font_pixels;
    int            font_width, font_height;
    int            bytes_per_pixel;

    ImFontAtlas_GetTexDataAsRGBA32(fonts, &font_pixels, &font_width, &font_height, &bytes_per_pixel);
}

void debug_imgui_shutdown(void)
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();

    igDestroyContext(NULL);
}

void debug_imgui_events(void* event) { ImGui_ImplSDL3_ProcessEvent((SDL_Event*)event); }

void debug_imgui_new_frame(void)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();

    igNewFrame();
}

void debug_imgui_end_frame(void)
{
    igRender();
    ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData());
}

#else

void debug_imgui_init(void* window, void* context) {}

void debug_imgui_shutdown(void) {}

void debug_imgui_events(void* event) {}

void debug_imgui_new_frame(void) {}

void debug_imgui_end_frame(void) {}

#endif
