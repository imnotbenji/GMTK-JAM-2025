#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "spall.h"

#include "debug/profile.h"

#if defined DEBUG && defined PROFILE

typedef struct ctx_t
{
    SpallProfile spall_ctx;
    SpallBuffer  spall_buffer;
} ctx_t;

static ctx_t ctx;

static inline uint64_t get_time_in_nanos(void);

int debug_profile_init(void)
{
    char filename[256];

    time_t     now     = time(NULL);
    struct tm* timenow = localtime(&now);

    strftime(filename, sizeof(filename), "bin/%Y-%m-%d_%H-%M-%S.spall", timenow);

    if (!spall_init_file(filename, 1, &ctx.spall_ctx))
    {
        printf("Failed to setup spall?\n");
        return 1;
    }

    int buffer_size = 1 * 1024 * 1024;

    unsigned char* buffer = malloc(buffer_size);

    ctx.spall_buffer = (SpallBuffer){
        .length = buffer_size,
        .data   = buffer,
    };

    if (!spall_buffer_init(&ctx.spall_ctx, &ctx.spall_buffer))
    {
        printf("Failed to init spall buffer?\n");
        return 1;
    }

    return 0;
}

void debug_profile_exit(void)
{
    spall_buffer_quit(&ctx.spall_ctx, &ctx.spall_buffer);

    free(ctx.spall_buffer.data);

    spall_quit(&ctx.spall_ctx);
}

void debug_profile_new_frame(const char* fn, size_t len) { spall_buffer_begin(&ctx.spall_ctx, &ctx.spall_buffer, fn, len, get_time_in_nanos()); }

void debug_profile_end_frame(void) { spall_buffer_end(&ctx.spall_ctx, &ctx.spall_buffer, get_time_in_nanos()); }

#if _WIN32
#include <Windows.h>
static inline uint64_t get_time_in_nanos(void)
{
    static double invfreq;
    if (!invfreq)
    {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        invfreq = 1000000000.0 / frequency.QuadPart;
    }
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    uint64_t ts = (uint64_t)((double)counter.QuadPart * invfreq);
    return ts;
}
#else
#include <unistd.h>
static inline uint64_t get_time_in_nanos(void)
{
    struct timespec spec;
    clock_gettime(CLOCK_MONOTONIC, &spec);
    uint64_t ts = ((uint64_t)spec.tv_sec * 1000000000ull) + (uint64_t)spec.tv_nsec;
    return ts;
}
#endif

#else

int  debug_profile_init(void) { return 0; }
void debug_profile_exit(void) {}
void debug_profile_new_frame(const char *fn, size_t len) {}
void debug_profile_end_frame(void) {}

#endif
