#ifndef DEBUG_IMGUI_H
#define DEBUG_IMGUI_H

#ifdef __cplusplus
extern "C"
{
#endif

    void debug_imgui_init(void* window, void* context);
    void debug_imgui_shutdown(void);

    void debug_imgui_events(void* event);

    void debug_imgui_new_frame(void);
    void debug_imgui_end_frame(void);

#ifdef __cplusplus
}
#endif

#endif  // DEBUG_IMGUI_H
