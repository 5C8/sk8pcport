/* Run-time binding of the sk8xma decoder library (sk8xma.dll / libsk8xma.so).
 *
 * The game never links sk8xma: it loads it on first use, so the LGPL library stays a separate, replaceable
 * file (LGPL 2.1 section 6(b)). Search order: the directory of the executable, then the system's default
 * library search. A missing or incompatible library leaves XMA sounds silent (logged once).
 */
#ifndef SK8XMA_LOADER_H
#define SK8XMA_LOADER_H

#include "sk8xma.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Sk8XmaApi
{
    int     (*api_version)(void);
    Sk8Xma *(*open)(int channels, int sample_rate);
    int     (*feed)(Sk8Xma *x, const unsigned char *packet, int bytes, Sk8XmaSink sink, void *user);
    int     (*drain)(Sk8Xma *x, Sk8XmaSink sink, void *user);
    void    (*reset)(Sk8Xma *x);
    void    (*close)(Sk8Xma *x);
    int     (*errors)(Sk8Xma *x);
    void    (*stats)(Sk8Xma *x, int *frames_in, int *frames_out);
    const char *(*ffmpeg_version)(void);
} Sk8XmaApi;

/* The library's entry points, or NULL when it cannot be loaded (thread-safe; loads once). */
const Sk8XmaApi *sk8xma_api(void);
/* Why sk8xma_api() returned NULL (empty string when it did not). */
const char *sk8xma_load_error(void);

#ifdef __cplusplus
}
#endif

#endif
