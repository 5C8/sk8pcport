/* sk8xma: C API over FFmpeg's WMA Pro / XMA decoder core. LGPL-2.1-or-later (the library is FFmpeg code).
 *
 * The decoder is FFmpeg 8.0's libavcodec/wmaprodec.c, compiled unmodified into this file (#include below):
 * its frame decoder (decode_frame, save_bits, the IMDCT and windowing) is used directly, one XMA frame at a
 * time. FFmpeg's own xma2 packet layer (xma_decode_packet / decode_packet) is not used: it fails on a packet
 * whose first frame starts right at the packet start after the previous frame ended exactly on the packet
 * boundary (emitters.big Church_Bells.abk: "broken frame", about 5,000 samples lost). Frames are cut out of the
 * packet stream here instead, as Xenia does (15-bit length prefix; frames continue across packets after the
 * 32-bit packet header), and each whole frame goes to decode_frame.
 *
 * Output timing is the one of FFmpeg's xma2 decoder, whose length equals EA's header sample counts: the first
 * frame's output is dropped (decode_init's skip_frame), then 64 more samples (xma_decode_packet's skip_samples);
 * at the end of a stream sk8xma_drain emits the last frame's IMDCT overlap (decode_packet's empty-packet path)
 * and returns the end trim the stream codes (trim_start + trim_end - 192, as xma_decode_packet applies at EOF).
 */
#define SK8XMA_BUILD 1
#include "sk8xma.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* The frame decoder never allocates its output through libavcodec here (decode_frame writes into the
 * caller's frame); ff_get_buffer is only named by the packet-level entry points this library does not call,
 * so it binds to a local function instead of pulling in libavcodec's decode framework. */
#define ff_get_buffer sk8xma_unused_get_buffer
#include "libavcodec/wmaprodec.c"
#undef ff_get_buffer

#include "libavutil/ffversion.h"

int sk8xma_unused_get_buffer(AVCodecContext *avctx, AVFrame *frame, int flags)
{
    (void)avctx; (void)frame; (void)flags;
    return AVERROR(ENOSYS);
}

#define XMA_FRAME_LEN_BITS 15
#define XMA_FRAME_LEN_END 0x7FFF
#define XMA_MAX_FRAME_BYTES 4096
#define XMA_FRAME_SAMPLES 512
#define XMA_SKIP_SAMPLES 64           /* xma_decode_packet: avctx->internal->skip_samples */
#define XMA_EOF_TRIM_BIAS (128 + 64)  /* xma_decode_packet: trim_end + trim_start - 128 - 64 at EOF */

struct Sk8Xma
{
    AVCodecContext *ctx;     /* only for decode_init's parameters and av_log */
    WMAProDecodeCtx *dec;
    int channels;
    int rate;
    /* frame assembly */
    unsigned char fbuf[XMA_MAX_FRAME_BYTES + AV_INPUT_BUFFER_PADDING_SIZE];
    int have;          /* bits of the current frame collected */
    int need;          /* its length in bits once the 15-bit prefix is in, else 0 */
    int synced;        /* 0: wait for a packet header's first-frame offset */
    int skip_out;      /* output samples still to drop */
    int trim_start;    /* last nonzero trims the stream coded (FFmpeg keeps them the same way) */
    int trim_end;
    int drained;
    int frames;        /* frames cut from the packets */
    int frames_out;    /* frames the decoder returned */
    int errors;
    float out[2][XMA_FRAME_SAMPLES];
};

int sk8xma_api_version(void) { return SK8XMA_API_VERSION; }
const char *sk8xma_ffmpeg_version(void) { return FFMPEG_VERSION; }

static void close_dec(Sk8Xma *x)
{
    if (x->dec)
    {
        decode_end(x->dec);
        av_freep(&x->dec);
    }
    if (x->ctx)
    {
        av_freep(&x->ctx->extradata);
        av_channel_layout_uninit(&x->ctx->ch_layout);
        av_freep(&x->ctx);
    }
}

static int open_dec(Sk8Xma *x)
{
    /* decode_init reads codec_id, extradata, channel count, block_align, sample_rate, flags, debug. WMAPRO
       with XMA's stream parameters: 16-bit, decode flags 0x10d6, 512-sample frames (decode_init takes the
       512 of the XMA path for every codec id other than WMAPRO, so the id is XMA2 with a 34-byte
       XMA2WAVEFORMATEX-sized extradata whose stream config gives the channel count). */
    AVCodecContext *c = (AVCodecContext *)av_mallocz(sizeof(AVCodecContext));
    if (!c)
        return -1;
    x->ctx = c;
    c->codec_type = AVMEDIA_TYPE_AUDIO;
    c->codec_id = AV_CODEC_ID_XMA2;
    c->sample_rate = x->rate;
    av_channel_layout_default(&c->ch_layout, x->channels);
    c->block_align = SK8XMA_PACKET_BYTES;
    c->extradata = (uint8_t *)av_mallocz(34 + AV_INPUT_BUFFER_PADDING_SIZE);
    if (!c->extradata)
        return -1;
    c->extradata_size = 34;
    c->extradata[0] = 1;     /* one stream */
    x->dec = (WMAProDecodeCtx *)av_mallocz(sizeof(WMAProDecodeCtx));
    if (!x->dec)
        return -1;
    if (decode_init(x->dec, c, 0) < 0)
        return -2;
    return 0;
}

static void reset_state(Sk8Xma *x)
{
    x->have = 0;
    x->need = 0;
    x->synced = 0;
    x->skip_out = XMA_SKIP_SAMPLES;
    x->trim_start = 0;
    x->trim_end = 0;
    x->drained = 0;
}

Sk8Xma *sk8xma_open(int channels, int sample_rate)
{
    Sk8Xma *x;
    if (channels < 1 || channels > 2 || sample_rate <= 0)
        return NULL;
    x = (Sk8Xma *)av_mallocz(sizeof(*x));
    if (!x)
        return NULL;
    x->channels = channels;
    x->rate = sample_rate;
    reset_state(x);
    if (open_dec(x) < 0)
    {
        sk8xma_close(x);
        return NULL;
    }
    return x;
}

static int get_bit(const unsigned char *b, int pos) { return (b[pos >> 3] >> (7 - (pos & 7))) & 1; }

static void put_bit(unsigned char *b, int pos, int v)
{
    if (v)
        b[pos >> 3] |= (unsigned char)(0x80 >> (pos & 7));
}

static void emit(Sk8Xma *x, int n, Sk8XmaSink sink, void *user)
{
    const float *p[2];
    int c, skip = x->skip_out < n ? x->skip_out : n;
    x->skip_out -= skip;
    n -= skip;
    if (n <= 0)
        return;
    for (c = 0; c < x->channels; c++)
        p[c] = x->out[c] + skip;
    if (sink)
        sink(user, p, x->channels, n);
}

/* The decoder writes a frame's samples into frame->extended_data[ch]; data[] points at our buffers. */
static void bind_frame(Sk8Xma *x, AVFrame *f)
{
    int c;
    memset(f, 0, sizeof(*f));
    for (c = 0; c < x->channels; c++)
        f->data[c] = (uint8_t *)x->out[c];
    f->extended_data = f->data;
    f->nb_samples = XMA_FRAME_SAMPLES;
}

/* Decodes the assembled frame (x->fbuf from bit 0, x->need bits). */
static int decode_one(Sk8Xma *x, Sk8XmaSink sink, void *user)
{
    WMAProDecodeCtx *s = x->dec;
    GetBitContext gb;
    AVFrame frame;
    int got = 0;
    memset(x->fbuf + ((x->need + 7) >> 3), 0, AV_INPUT_BUFFER_PADDING_SIZE);
    init_get_bits(&gb, x->fbuf, x->need);
    s->packet_loss = 0;
    s->buf_bit_size = x->need;
    save_bits(s, &gb, x->need, 0);
    x->frames++;
    if (s->packet_loss)
        return -1;
    bind_frame(x, &frame);
    decode_frame(s, &frame, &got);
    if (s->packet_loss)
    {
        s->packet_loss = 0;
        return -2;
    }
    if (s->trim_start)
        x->trim_start = s->trim_start;
    if (s->trim_end)
        x->trim_end = s->trim_end;
    if (got)
    {
        x->frames_out++;
        emit(x, XMA_FRAME_SAMPLES, sink, user);
    }
    return 0;
}

int sk8xma_feed(Sk8Xma *x, const unsigned char *packet, int bytes, Sk8XmaSink sink, void *user)
{
    unsigned int hdr;
    int first, pos, end, no_new_frame, ret = 0;
    if (bytes <= 4 || bytes > SK8XMA_PACKET_BYTES)
        return -1;
    hdr = ((unsigned)packet[0] << 24) | ((unsigned)packet[1] << 16) | ((unsigned)packet[2] << 8) | packet[3];
    first = (int)((hdr >> 11) & 0x7FFF);          /* bits of the previous frame at the packet start */
    pos = 32;
    end = bytes * 8;
    /* an offset past the payload: no frame begins in this packet, all of it continues the frame being assembled
       (FFmpeg's decode_packet: num_bits_prev_frame >= remaining bits -> packet_done); the bits after that frame's
       end are not a frame (FE_Start_Screen.abk, Loading_Screens.abk, arena_cheers.abk: "would have to skip") */
    no_new_frame = first >= end - 32;

    if (x->synced)
    {
        /* bits the frame being assembled still needs: must equal the header's continuation count */
        int expect = x->have == 0 ? 0 : (x->need ? x->need - x->have : -1);
        if (expect < 0 && first == 0)
        {
            /* a few bits after the last whole frame of a shortened packet (EA cuts every chunk's last
               packet after its 10th frame, to the byte): byte padding, not a frame */
            x->have = 0;
            expect = 0;
        }
        /* the header field is the bit offset of the first frame that begins in this packet; a value past
           the payload (seen: 0x4000 in EA's short last packets) means no frame begins in it */
        if (expect >= 0 && first >= end - 32 && expect <= end - 32)
            expect = first;
        if (expect >= 0 && expect != first)
        {
            x->errors++;
            x->synced = 0;   /* resync on this packet */
        }
    }
    if (!x->synced)
    {
        x->have = x->need = 0;
        pos += first;
        x->synced = 1;
    }

    while (pos < end)
    {
        if (x->have == 0)
            memset(x->fbuf, 0, sizeof(x->fbuf));
        /* collect the length prefix, then the rest of the frame */
        while (pos < end && (x->need == 0 ? x->have < XMA_FRAME_LEN_BITS : x->have < x->need))
        {
            put_bit(x->fbuf, x->have, get_bit(packet, pos));
            x->have++;
            pos++;
        }
        if (x->need == 0 && x->have == XMA_FRAME_LEN_BITS)
        {
            int len = 0, i;
            for (i = 0; i < XMA_FRAME_LEN_BITS; i++)
                len = (len << 1) | get_bit(x->fbuf, i);
            if (len == XMA_FRAME_LEN_END || len <= XMA_FRAME_LEN_BITS || len > XMA_MAX_FRAME_BYTES * 8)
            {
                /* padding to the end of the packet (or the end of the stream): the next packet's
                   header says where its first frame starts */
                x->have = x->need = 0;
                x->synced = 0;
                break;
            }
            x->need = len;
            continue;
        }
        if (x->need && x->have == x->need)
        {
            if (decode_one(x, sink, user) < 0)
            {
                x->errors++;
                ret = -2;
            }
            x->have = x->need = 0;
            if (no_new_frame)
            {
                /* the next packet's header says where its first frame starts */
                x->synced = 0;
                break;
            }
        }
    }
    return ret;
}

int sk8xma_drain(Sk8Xma *x, Sk8XmaSink sink, void *user)
{
    int c, trim;
    if (x->drained || x->frames == 0)
        return 0;
    x->drained = 1;
    /* decode_packet with an empty packet: one more 512-sample frame holding the second half of the last
       IMDCT (256 samples) and zeros; the end trim below removes what is past the coded end */
    for (c = 0; c < x->channels; c++)
    {
        memset(x->out[c], 0, sizeof(x->out[c]));
        memcpy(x->out[c], x->dec->channel[c].out, (XMA_FRAME_SAMPLES / 2) * sizeof(float));
    }
    emit(x, XMA_FRAME_SAMPLES, sink, user);
    trim = x->trim_end + x->trim_start - XMA_EOF_TRIM_BIAS;
    return trim > 0 ? trim : 0;
}

void sk8xma_reset(Sk8Xma *x)
{
    close_dec(x);
    reset_state(x);
    if (open_dec(x) < 0)
        x->errors++;
}

int sk8xma_errors(Sk8Xma *x) { return x->errors; }
void sk8xma_stats(Sk8Xma *x, int *frames_in, int *frames_out) { *frames_in = x->frames; *frames_out = x->frames_out; }

void sk8xma_close(Sk8Xma *x)
{
    if (!x)
        return;
    close_dec(x);
    av_free(x);
}
