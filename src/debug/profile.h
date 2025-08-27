
#ifndef DEBUG_SPALL_H
#define DEBUG_SPALL_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

    int  debug_profile_init(void);
    void debug_profile_exit(void);

    void debug_profile_new_frame(const char *fn, size_t len);
    void debug_profile_end_frame(void);

#define PROFILE_IN(fn) debug_profile_new_frame(fn, sizeof(fn) - 1)
#define PROFILE_EX     debug_profile_end_frame()

#ifdef __cplusplus
}
#endif

#endif  // DEBUG_SPALL_H
