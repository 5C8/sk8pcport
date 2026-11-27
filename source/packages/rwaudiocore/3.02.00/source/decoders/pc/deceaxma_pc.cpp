// PC twin of decoders/deceaxma.cpp (Skate 1 PC port).

/// \file
/// EaXmaDec ('EXm0') on PC: the same decoder plug-in, with the Xbox 360 XMA hardware contexts replaced by the
/// sk8xma software decoder (port/audio/xma: FFmpeg's XMA decoder in a replaceable library, loaded at run time).
/// As on the console there is one decoder per stereo pair (the last one mono for an odd channel count), each EA
/// XMA block is split among the pairs by its per-pair header words (big-endian, read a byte at a time here; the
/// console read them natively) and each pair's part goes to its decoder in 2048-byte XMA packets.
///
/// Timing: the console's hardware dropped XMA_INVALID_SAMPLES at the start of a stream and padded the last
/// frame of each request; the software decoder has its own start delay (sk8xma drops it) and lags the hardware by
/// part of a frame, so a request's last samples need the start of the next block: blocks are fed as far ahead as
/// the requests queued allow (Feed slots), and the end of a stream (a next request that starts a new stream, or
/// none queued) drains the decoder. A request plays exactly its sample count; what a stream decodes past its last
/// request is dropped when the next stream starts. A request's decoder skip (seek / loop into a block) is
/// dropped from its first samples. Without the library (or with a decoder error that loses data) the request
/// plays silence, as the console's failed state does.

#include "rw/audio/core/decoders/deceaxma.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "../../cmn/ibase.h"

#include "sk8xma_loader.h"

#include <new>
#include <stdio.h>
#include <malloc.h>

#include "sk8pc/log.h"  // MemCounterAdd: the FIFOs in RE_PC_MEMLOG
#include <string.h>

namespace rw {
namespace audio {
namespace core {

enum
{
    /// Decoded frames a pair keeps at first: one request piece (kMaxStep) plus what one XMA packet of a streamed
    /// block produces (10 frames + the drain frame). A packet of a RAM sound can hold far more frames (silence
    /// codes in a few bits), so the buffer grows when a packet does not fit (up to kFifoMaxFrames).
    kFifoFrames = 8192,
    kFifoMaxFrames = 1 << 20,
    /// Samples copied out per step of DecodeEvent.
    kMaxStep = 1024,
    /// Blocks (feed requests) a pair can have queued.
    kMaxSegments = 32,
};

/// One stereo pair (EaXmaDec::StereoPair on PC).
struct Sk8XmaPairState
{
    struct Segment
    {
        const unsigned char *pData;
        unsigned int bytes;
    };

    Sk8Xma *pXma;
    float *pFifo[2];
    unsigned int fifoSize;
    unsigned int fifoRead;
    unsigned int fifoCount;
    unsigned int numChannels;
    unsigned int segHead;
    unsigned int segCount;
    unsigned int overflow;
    int skip;               ///< samples still to drop from the output (the request's decoder skip)
    bool drained;
    Segment seg[kMaxSegments];
};

DecoderDesc EaXmaDec::sDecoderDesc = {
    GetSize,
    CreateInstanceEvent,
    ReleaseEvent,
    DecodeEvent,
    0,
    GUID,
    0
};

bool EaXmaDec::bXmaResourcesAllocated;

static const Sk8XmaApi *spXmaApi;

/// The pairs' output FIFOs come from the CRT heap, not the game's audio allocator: they are a PC addition (the
/// console decoded into the XMA contexts' own buffers), sized for software decoding (32 KB per channel, growing
/// for RAM packets of many frames), and the console-sized AudioHeap cannot hold them for every voice: in free skate
/// the banks alone hold 28.4-28.6 MB of its 32 MB, the FIFOs peaked at 3.9 MB in a 10-minute soak (one at 512 KB
/// per channel), and an overrun was the OUT OF MEMORY (AudioHeap) crash in CreateInstanceEvent on the Dac thread.
/// The console's own XMA buffers (AllocateResources, 256 contexts) were PhysicalAllocs outside the voices' path.
/// _aligned_malloc is thread-safe: instances are made and released on the Dac (sink pull) thread, as on the console.
static float *AllocFifo(unsigned int frames)
{
    float *p = static_cast<float *>(_aligned_malloc(frames * sizeof(float), 16));
    if (p)
        sk8pc::MemCounterAdd(sk8pc::kMemXmaFifo, static_cast<long>(frames * sizeof(float)));
    return p;
}

static void FreeFifo(float *p)
{
    if (p)
        sk8pc::MemCounterAdd(sk8pc::kMemXmaFifo, -static_cast<long>(_aligned_msize(p, 16, 0)));
    _aligned_free(p);
}

static unsigned int ReadBigEndian32(const void *p)
{
    const unsigned char *b = static_cast<const unsigned char *>(p);
    return (static_cast<unsigned int>(b[0]) << 24) | (static_cast<unsigned int>(b[1]) << 16) |
           (static_cast<unsigned int>(b[2]) << 8) | b[3];
}

/// Doubles a pair's FIFO, keeping its contents (from the start of the new buffers).
static bool GrowFifo(Sk8XmaPairState *pPair)
{
    if (pPair->fifoSize >= kFifoMaxFrames)
        return false;
    const unsigned int newSize = pPair->fifoSize * 2;
    float *pNew[2] = { 0, 0 };
    for (unsigned int c = 0; c < pPair->numChannels; ++c)
    {
        pNew[c] = AllocFifo(newSize);
        if (!pNew[c])
        {
            if (c)
                FreeFifo(pNew[0]);
            return false;
        }
    }
    for (unsigned int c = 0; c < pPair->numChannels; ++c)
    {
        for (unsigned int i = 0; i < pPair->fifoCount; ++i)
            pNew[c][i] = pPair->pFifo[c][(pPair->fifoRead + i) % pPair->fifoSize];
        FreeFifo(pPair->pFifo[c]);
        pPair->pFifo[c] = pNew[c];
    }
    pPair->fifoRead = 0;
    pPair->fifoSize = newSize;
    return true;
}

/// sk8xma's output callback: appends to the pair's FIFO, dropping the decoder skip first.
static void PairSink(void *pUser, const float *const *pPlanes, int channels, int samples)
{
    Sk8XmaPairState *pPair = static_cast<Sk8XmaPairState *>(pUser);
    int first = 0;
    if (pPair->skip > 0)
    {
        first = pPair->skip < samples ? pPair->skip : samples;
        pPair->skip -= first;
    }
    for (int i = first; i < samples; ++i)
    {
        if (pPair->fifoCount == pPair->fifoSize && !GrowFifo(pPair))
        {
            pPair->overflow += samples - i;
            return;
        }
        unsigned int w = (pPair->fifoRead + pPair->fifoCount) % pPair->fifoSize;
        for (int c = 0; c < channels && c < 2; ++c)
            pPair->pFifo[c][w] = pPlanes[c][i];
        ++pPair->fifoCount;
    }
}

DecoderDesc *EaXmaDec::GetDecoderDesc()
{
    AllocateResources();
    return &sDecoderDesc;
}

/**
  \brief Loads the decoder library once (the console allocated its pool of XMA contexts here).
*/
void EaXmaDec::AllocateResources()
{
    if (!bXmaResourcesAllocated)
    {
        bXmaResourcesAllocated = true;
        spXmaApi = sk8xma_api();
        if (!spXmaApi)
            printf("rw::audio::core::EaXmaDec: XMA decoder library not available (%s): EA-XMA sounds are silent\n",
                   sk8xma_load_error());
    }
}

void EaXmaDec::DeallocateResources()
{
    bXmaResourcesAllocated = false;
}

unsigned int EaXmaDec::GetSize(unsigned int numChannels, unsigned int *pAlignment)
{
    *pAlignment = 16;
    return sizeof(EaXmaDec) + ((numChannels + 1) >> 1) * sizeof(StereoPair);
}

bool EaXmaDec::CreateInstanceEvent(Decoder *pDecoder)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);
    unsigned int channelsLeft = pThis->GetChannels();

    new (pThis) EaXmaDec;

    const unsigned int numPairs = (channelsLeft + 1) >> 1;
    uintptr_t cursor = reinterpret_cast<uintptr_t>(pThis) + sizeof(EaXmaDec);
    cursor = (cursor + 7) & ~static_cast<uintptr_t>(7);
    pThis->mpPairs = reinterpret_cast<StereoPair *>(cursor);
    pThis->mpCurrentRequest = 0;
    pThis->mpPendingNewRequest = 0;
    pThis->mNumChannels = channelsLeft;
    pThis->mNumPairs = numPairs;
    pThis->mSamplesLeftThisFeedDesc = 0;
    pThis->mSamplesToSkip = 0;
    pThis->mSampleRate = 0;
    pThis->mNextRateNote = 0;
    memset(pThis->mRateNotes, 0, sizeof(pThis->mRateNotes));
    pThis->mbIsFailedState = false;
    memset(pThis->mpPairs, 0, numPairs * sizeof(StereoPair));

    bool ok = true;
    for (unsigned int i = 0; i < numPairs; ++i)
    {
        StereoPair *pPair = &pThis->mpPairs[i];
        pPair->numChannels = channelsLeft > 1 ? 2 : 1;
        pPair->fifoSize = kFifoFrames;
        channelsLeft -= pPair->numChannels;
        for (unsigned int c = 0; c < pPair->numChannels; ++c)
        {
            pPair->pFifo[c] = AllocFifo(kFifoFrames);
            ok = ok && pPair->pFifo[c];
        }
    }
    if (!ok)
    {
        ReleaseEvent(pThis);
        return false;
    }
    return true;
}

void EaXmaDec::ReleaseEvent(Decoder *pDecoder)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);
    for (unsigned int i = 0; i < pThis->mNumPairs; ++i)
    {
        StereoPair *pPair = &pThis->mpPairs[i];
        if (pPair->pXma && spXmaApi)
        {
            int framesIn = 0, framesOut = 0;
            spXmaApi->stats(pPair->pXma, &framesIn, &framesOut);
            const int errors = spXmaApi->errors(pPair->pXma);
            if (errors || pPair->overflow)
                printf("rw::audio::core::EaXmaDec: pair %u: %d XMA frames, %d packet / frame errors, %u samples lost\n",
                       i, framesIn, errors, pPair->overflow);
            spXmaApi->close(pPair->pXma);
        }
        pPair->pXma = 0;
        for (unsigned int c = 0; c < 2; ++c)
        {
            if (pPair->pFifo[c])
                FreeFifo(pPair->pFifo[c]);
            pPair->pFifo[c] = 0;
        }
    }
}

void EaXmaDec::NoteFeedSampleRate(Decoder *pDecoder, const void *pSrc, int sampleRate)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);
    const unsigned int numNotes = sizeof(pThis->mRateNotes) / sizeof(pThis->mRateNotes[0]);
    // A looping RAM sound resubmits its loop chunk for every feed slot: one note per block, or the loop's notes
    // push the intro block's out of the ring before it is decoded (Loading_Screens.abk: 22,050 Hz decoded as
    // 48 kHz, every frame in error).
    for (unsigned int i = 0; i < numNotes; ++i)
    {
        if (pThis->mRateNotes[i].pSrc == pSrc)
        {
            pThis->mRateNotes[i].sampleRate = sampleRate;
            return;
        }
    }
    RateNote &note = pThis->mRateNotes[pThis->mNextRateNote++ % numNotes];
    note.pSrc = pSrc;
    note.sampleRate = sampleRate;
}

/**
  \brief A request was fed: nothing to do at once (the console started the hardware here); the data is decoded
         when DecodeEvent needs it.
*/
void EaXmaDec::FeedEvent(unsigned char requestHandle)
{
    (void)requestHandle;
}

/**
  \brief Queues each pair's part of a request's EA XMA block on that pair.
*/
void EaXmaDec::QueueRequestData(const Decoder::RequestDesc *pRequestDesc)
{
    const unsigned char *pBlock = static_cast<const unsigned char *>(pRequestDesc->pSrc);
    for (unsigned int i = 0; i < mNumPairs; ++i)
    {
        StereoPair *pPair = &mpPairs[i];
        // The pair's data size including this word, over the decoder table bits.
        const unsigned int pairBytes = ReadBigEndian32(pBlock) >> EAXMA_HEADER_DECODER_TABLE_BITS;
        if (pairBytes < sizeof(unsigned int) || pPair->segCount == kMaxSegments)
        {
            mbIsFailedState = true;
            return;
        }
        Sk8XmaPairState::Segment &s = pPair->seg[(pPair->segHead + pPair->segCount) % kMaxSegments];
        s.pData = pBlock + sizeof(unsigned int);
        s.bytes = pairBytes - sizeof(unsigned int);
        ++pPair->segCount;
        // Data after an underrun drain continues a stream the decoder already ended: start it over.
        if (pPair->drained && pPair->pXma)
        {
            spXmaApi->reset(pPair->pXma);
            pPair->drained = false;
        }
        pBlock += pairBytes;
    }
}

/**
  \brief Takes the next request from the prepare slot: a continuation of the stream is queued at once, a request
         that starts a new stream waits (mpPendingNewRequest) until decoding reaches it.
  \return  true when data was queued.
*/
bool EaXmaDec::FetchNextRequest()
{
    if (mpPendingNewRequest)
        return false;
    RequestDesc *pRequestDesc = GetCurrentRequestDesc();
    if (!pRequestDesc)
        return false;
    if (pRequestDesc->feedType == FEEDTYPE_NEW)
    {
        mpPendingNewRequest = pRequestDesc;
        return false;
    }
    QueueRequestData(pRequestDesc);
    return true;
}

/**
  \brief Decodes until the pair holds samplesNeeded samples: packet by packet from its queued blocks, taking more
         requests when they run out, draining the decoder at the end of the stream.
  \return  false when the samples cannot be had (no more data queued).
*/
bool EaXmaDec::FillPair(unsigned int pairIndex, int samplesNeeded)
{
    StereoPair *pPair = &mpPairs[pairIndex];
    while (static_cast<int>(pPair->fifoCount) < samplesNeeded)
    {
        if (pPair->segCount)
        {
            Sk8XmaPairState::Segment &s = pPair->seg[pPair->segHead];
            const unsigned int bytes = s.bytes < static_cast<unsigned int>(XMA_PACKET_SIZE_BYTES) ? s.bytes : XMA_PACKET_SIZE_BYTES;
            if (bytes > 4)
                spXmaApi->feed(pPair->pXma, s.pData, static_cast<int>(bytes), PairSink, pPair);
            s.pData += bytes;
            s.bytes -= bytes;
            if (s.bytes == 0)
            {
                pPair->segHead = (pPair->segHead + 1) % kMaxSegments;
                --pPair->segCount;
            }
        }
        else if (FetchNextRequest())
        {
            continue;
        }
        else if (!pPair->drained)
        {
            // End of the stream (or of what is queued of it): the decoder's last frame. Its end trim is not
            // needed, the requests' sample counts end the stream.
            spXmaApi->drain(pPair->pXma, PairSink, pPair);
            pPair->drained = true;
        }
        else
        {
            return false;
        }
    }
    return true;
}

/**
  \brief Starts a request that begins a new stream: fresh decoders (at the sound's sample rate) and the new data.
*/
void EaXmaDec::StartNewStream(const Decoder::RequestDesc *pRequestDesc)
{
    // The request may be the one held back, or still in the prepare slot (with requests before it that were
    // never needed: skipped).
    if (mpPendingNewRequest != pRequestDesc)
    {
        mpPendingNewRequest = 0;
        for (;;)
        {
            RequestDesc *pNext = GetCurrentRequestDesc();
            if (!pNext || pNext == pRequestDesc)
                break;
        }
    }
    mpPendingNewRequest = 0;

    // The block's noted rate; without one (evicted) the latest noted rate, which belongs to a block queued after
    // this one and so to the same sound or a later one, rather than the previous stream's.
    const unsigned int numNotes = sizeof(mRateNotes) / sizeof(mRateNotes[0]);
    int sampleRate = 0;
    for (unsigned int i = 0; i < numNotes; ++i)
        if (mRateNotes[i].pSrc == pRequestDesc->pSrc && mRateNotes[i].sampleRate > 0)
            sampleRate = mRateNotes[i].sampleRate;
    if (sampleRate <= 0 && mNextRateNote)
        sampleRate = mRateNotes[(mNextRateNote - 1) % numNotes].sampleRate;
    if (sampleRate <= 0)
        sampleRate = mSampleRate;
    if (sampleRate <= 0)
        sampleRate = 48000;

    mbIsFailedState = !spXmaApi;
    for (unsigned int i = 0; i < mNumPairs && !mbIsFailedState; ++i)
    {
        StereoPair *pPair = &mpPairs[i];
        if (pPair->pXma && sampleRate != mSampleRate)
        {
            spXmaApi->close(pPair->pXma);
            pPair->pXma = 0;
        }
        if (!pPair->pXma)
            pPair->pXma = spXmaApi->open(static_cast<int>(pPair->numChannels), sampleRate);
        else
            spXmaApi->reset(pPair->pXma);
        if (!pPair->pXma)
            mbIsFailedState = true;
        pPair->fifoRead = 0;
        pPair->fifoCount = 0;
        pPair->segHead = 0;
        pPair->segCount = 0;
        pPair->skip = 0;
        pPair->drained = false;
    }
    mSampleRate = sampleRate;
    if (!mbIsFailedState)
        QueueRequestData(pRequestDesc);
}

/**
  \brief Decodes samples of the request in the decode slot (DecoderDesc::pDecodeEvent) into the sample buffer,
         two channels per pair; silence in the failed state.
*/
int EaXmaDec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);
    int samplesDecoded = 0;

    while (samplesDecoded < numSamples)
    {
        if (pThis->mSamplesLeftThisFeedDesc == 0)
        {
            const RequestDesc *pRequestDesc = pThis->GetDecodingRequestDesc();
            if (!pRequestDesc)
                break;
            pThis->mpCurrentRequest = pRequestDesc;
            if (pRequestDesc->feedType == FEEDTYPE_NEW || !spXmaApi || !pThis->mpPairs[0].pXma)
                pThis->StartNewStream(pRequestDesc);
            pThis->mSamplesLeftThisFeedDesc = pRequestDesc->numSamples - pRequestDesc->decoderSkip;
            for (unsigned int i = 0; i < pThis->mNumPairs; ++i)
            {
                StereoPair *pPair = &pThis->mpPairs[i];
                int skip = pRequestDesc->decoderSkip;
                // Drop the skip from what is already decoded, the rest as it comes.
                const int have = static_cast<int>(pPair->fifoCount);
                const int now = skip < have ? skip : have;
                pPair->fifoRead = (pPair->fifoRead + now) % pPair->fifoSize;
                pPair->fifoCount -= now;
                pPair->skip += skip - now;
            }
            if (pThis->mSamplesLeftThisFeedDesc <= 0)
            {
                pThis->mSamplesLeftThisFeedDesc = 0;
                break;
            }
        }

        int samples = numSamples - samplesDecoded;
        if (samples > pThis->mSamplesLeftThisFeedDesc)
            samples = pThis->mSamplesLeftThisFeedDesc;
        if (samples > kMaxStep)
            samples = kMaxStep;

        for (unsigned int i = 0; i < pThis->mNumPairs; ++i)
        {
            StereoPair *pPair = &pThis->mpPairs[i];
            int have = 0;
            if (!pThis->mbIsFailedState)
            {
                // The skip is dropped as the decoder produces it (PairSink).
                while (pPair->skip > 0 && pThis->FillPair(i, static_cast<int>(pPair->fifoCount) + 1))
                {
                }
                pThis->FillPair(i, samples);
                have = static_cast<int>(pPair->fifoCount) < samples ? static_cast<int>(pPair->fifoCount) : samples;
            }
            for (unsigned int c = 0; c < pPair->numChannels; ++c)
            {
                float *pDst = pSampleBuffer->LockChannel(i * 2 + c) + samplesDecoded;
                unsigned int r = pPair->fifoRead;
                for (int s = 0; s < have; ++s)
                {
                    pDst[s] = pPair->pFifo[c][r];
                    if (++r == pPair->fifoSize)
                        r = 0;
                }
                // Underrun or failed state: silence for the rest.
                if (have < samples)
                    memset(pDst + have, 0, (samples - have) * sizeof(float));
                pSampleBuffer->UnlockChannel(i * 2 + c);
            }
            pPair->fifoRead = (pPair->fifoRead + have) % pPair->fifoSize;
            pPair->fifoCount -= have;
        }

        samplesDecoded += samples;
        pThis->mSamplesLeftThisFeedDesc -= samples;
        if (pThis->mSamplesLeftThisFeedDesc == 0)
            break;
    }

    return samplesDecoded;
}

} // namespace core
} // namespace audio
} // namespace rw
