/* sk8xma: a small C API over FFmpeg's XMA decoder (FFmpeg 8.0 libavcodec/wmaprodec.c), built as its own
 * shared library so the LGPL code stays replaceable by the user (LGPL 2.1 section 6). The game loads it at
 * run time (sk8xma_loader.h) and sees only this header; nothing of FFmpeg leaks through it.
 *
 * One instance decodes one XMA stream of 1 or 2 channels (one EA-XMA "pair"). Input is a sequence of XMA
 * packets (2048 bytes; EA shortens the last one of every block). Output is planar float in [-1, 1] (XMA can
 * overshoot slightly). A whole stream decodes, with the end trim sk8xma_drain returns, to the same length as
 * FFmpeg's xma2 decoder, which is the EA header's sample count.
 */
#ifndef SK8XMA_H
#define SK8XMA_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(SK8XMA_STATIC)
  #define SK8XMA_API
#elif defined(_WIN32)
  #if defined(SK8XMA_BUILD)
    #define SK8XMA_API __declspec(dllexport)
  #else
    #define SK8XMA_API __declspec(dllimport)
  #endif
#else
  #define SK8XMA_API __attribute__((visibility("default")))
#endif

#define SK8XMA_PACKET_BYTES 2048
/* 2: FFmpeg 8 core; sk8xma_drain emits the tail and returns the end trim. */
#define SK8XMA_API_VERSION 2

typedef struct Sk8Xma Sk8Xma;

/* Callback receiving decoded samples: planar channel pointers, sample count. */
typedef void (*Sk8XmaSink)(void *user, const float *const *planes, int channels, int samples);

SK8XMA_API int     sk8xma_api_version(void);
SK8XMA_API Sk8Xma *sk8xma_open(int channels, int sample_rate);
/* Feeds one packet (<= 2048 bytes); decoded output goes to the sink. Returns 0 or a negative error. */
SK8XMA_API int     sk8xma_feed(Sk8Xma *x, const unsigned char *packet, int bytes, Sk8XmaSink sink, void *user);
/* End of the stream: emits one more frame (512 samples: the last IMDCT overlap, then zeros) and returns how
   many samples at the end of everything emitted are past the stream's coded end (the caller drops them). */
SK8XMA_API int     sk8xma_drain(Sk8Xma *x, Sk8XmaSink sink, void *user);
/* Drops all state (new stream, seek, loop restart). */
SK8XMA_API void    sk8xma_reset(Sk8Xma *x);
SK8XMA_API void    sk8xma_close(Sk8Xma *x);
/* Packets that did not continue the frame being assembled, frames the decoder rejected. */
SK8XMA_API int     sk8xma_errors(Sk8Xma *x);
/* Frames cut from the packets / frames the decoder returned (one fewer: the first frame only primes it). */
SK8XMA_API void    sk8xma_stats(Sk8Xma *x, int *frames_in, int *frames_out);
SK8XMA_API const char *sk8xma_ffmpeg_version(void);

#ifdef __cplusplus
}
#endif

#endif
