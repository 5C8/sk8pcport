// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EaXmaDec, the EA XMA decoder on the Xbox 360 XMA hardware ('EXm0').
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// rwaudiocore 2.11.00's header of the same name (Burnout Headers), the types themselves are the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_DECODERS_DECEAXMA_H
#define RW_AUDIO_CORE_DECODERS_DECEAXMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/decoders/eaxmafileformat.h"

namespace rw {
namespace audio {
namespace core {

#if !defined(EA_PLATFORM_XENON)
/// PC: one decoder of the sk8xma library (port/audio/xma) per stereo pair.
struct Sk8XmaPairState;
#endif

/// Decoder of EA XMA data on the XMA hardware contexts (contexts shared by all instances, one per stereo pair).
/// PC (decoders/pc/deceaxma_pc.cpp): the same plug-in on the sk8xma software decoder, one per stereo pair.
class EaXmaDec : public Decoder
{
public:
#if defined(EA_PLATFORM_XENON)
    struct SndXmaContext
    {
        IXMAContext *pXmaContext;
        void *pInputBuffer0;
        void *pInputBuffer1;
        void *pOutputBuffer;
        void *pWorkBuffer;
        ListDNode listNode;
    };

    struct StereoPair
    {
        EaXmaDec::SndXmaContext *pSndXmaContext;
        unsigned int bytesRemainingThisFeedDesc;
        unsigned int outputBufferByteOffset;
        unsigned char mNumChannels;
        unsigned char nextBufferToService;
        unsigned int mNumSamplesToSkip;
        char *pFeedData;
    };

    // In-class values (their storage comes from codegen.obj in the map, the first game unit that uses them): 'EXm0'.
    static const unsigned int GUID = ((static_cast<int>('E') << 24) | (static_cast<int>('X') << 16) | (static_cast<int>('m') << 8) | static_cast<int>('0'));
private:
    static DecoderDesc sDecoderDesc;
    static unsigned int mNumContexts;
    static EaXmaDec::SndXmaContext *sndXmaContexts;
    static ListDQueue mXmaContextFreeList;
    static ListDStack mXmaContextAllocatedList;
    static bool bXmaResourcesAllocated;
    static EA::Thread::Mutex *mpXmaMutex;
    static char *mpMainResourceBlock;
    static char *mpOutputBufferBlock;
    EaXmaDec::StereoPair *mpPairs;
    const Decoder::RequestDesc *mpCurrentRequest;
    unsigned int totalBytesRemainingThisFeedDesc;
    unsigned int mNumChannels;
    unsigned int mNumPairs;
    int mSamplesLeftThisFeedDesc;
    unsigned int mNumPaddingSamples;
    unsigned int mCurrentDecoderTable;
    bool mbIsFailedState;
    bool mbUninitialised;

public:
    static DecoderDesc *GetDecoderDesc();

    static void DeallocateResources();

private:
    // System::RegisterStandardRunTime and the DecoderRegistry registration functions call the private
    // AllocateResources (symbol C = private static).
    friend class System;
    friend class DecoderRegistry;

    static int DecodeEvent(Decoder *, SampleBuffer *, int);

    virtual void FeedEvent(unsigned char);

    void EnterRecoveryMode();

    // __restrict per the mangled names (PIA): the generator dropped it.
    void XMAmemcpy(void *__restrict, void *__restrict, int);

    void CopySamplesOut(float *__restrict, float *__restrict, void *__restrict, int, int, int, int);

    void Service();

    void Reset(unsigned int);

    void DisableOtherContexts(EaXmaDec::SndXmaContext *);

    void ReEnableAllContexts();

    static unsigned int GetSize(unsigned int, unsigned int *);

    static bool CreateInstanceEvent(Decoder *);

    static void ReleaseEvent(Decoder *);

    static void AllocateResources();
#else // !EA_PLATFORM_XENON
    /// One stereo pair (or the trailing mono channel): its sk8xma decoder, its feed queue (the pair's part of
    /// each fed EA XMA block) and the decoded samples not yet copied out (deceaxma_pc.cpp).
    typedef Sk8XmaPairState StereoPair;

    static const unsigned int GUID = ((static_cast<int>('E') << 24) | (static_cast<int>('X') << 16) | (static_cast<int>('m') << 8) | static_cast<int>('0'));
private:
    static DecoderDesc sDecoderDesc;
    static bool bXmaResourcesAllocated;
    EaXmaDec::StereoPair *mpPairs;
    const Decoder::RequestDesc *mpCurrentRequest;
    /// A request taken from the prepare slot that starts a new stream: fed only once decoding reaches it.
    Decoder::RequestDesc *mpPendingNewRequest;
    unsigned int mNumChannels;
    unsigned int mNumPairs;
    int mSamplesLeftThisFeedDesc;
    int mSamplesToSkip;
    /// Sample rate the pairs' decoders are open for (the XMA band layout depends on it; the Xenon hardware takes
    /// it from the stream, a software decoder must be told: SndPlayer1 notes it per fed block).
    int mSampleRate;
    struct RateNote
    {
        const void *pSrc;
        int sampleRate;
    };
    RateNote mRateNotes[8];
    unsigned int mNextRateNote;
    bool mbIsFailedState;

public:
    static DecoderDesc *GetDecoderDesc();

    static void DeallocateResources();

    /// PC: the sample rate of the sound whose block pSrc is about to be fed (SndPlayer1::SubmitChunk, EA-XMA
    /// requests only).
    static void NoteFeedSampleRate(Decoder *pDecoder, const void *pSrc, int sampleRate);

private:
    friend class System;
    friend class DecoderRegistry;

    static int DecodeEvent(Decoder *, SampleBuffer *, int);

    virtual void FeedEvent(unsigned char);

    bool FetchNextRequest();

    void QueueRequestData(const Decoder::RequestDesc *pRequestDesc);

    bool FillPair(unsigned int pairIndex, int samplesNeeded);

    void StartNewStream(const Decoder::RequestDesc *pRequestDesc);

    static unsigned int GetSize(unsigned int, unsigned int *);

    static bool CreateInstanceEvent(Decoder *);

    static void ReleaseEvent(Decoder *);

    static void AllocateResources();
#endif // EA_PLATFORM_XENON
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODERS_DECEAXMA_H
