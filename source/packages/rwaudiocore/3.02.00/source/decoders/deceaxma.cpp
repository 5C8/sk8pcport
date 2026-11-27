// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EaXmaDec, the EA XMA decoder: EA XMA blocks are fed to the Xbox 360 XMA hardware decoder through a shared pool of
/// XMA contexts (one per stereo pair of channels), whose 16-bit output is converted to float samples.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name, the names of the stall handler, threshold and stall types, and the function order come from the
/// Skate 2 PDB (rwaudiocore 4.04.00, deceaxma.cpp lines 71 to 1929) and EAAudioCore's deceaxma.cpp. Skate 2 has no
/// DetectContextError, DisableOtherContexts or ReEnableAllContexts; they are placed after the stall handler, where
/// their run of the unit puts them (UNPROVEN). The functions sit in three emission runs of the unit (0x83148C10,
/// 0x8316E850, 0x8317F558).

#include "rw/audio/core/decoders/deceaxma.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "eathread/eathread_mutex.h"
#include "coreallocator/icoreallocator_interface.h"
#include "../cmn/ibase.h"

#include <new>
#include <stdio.h>
#include <string.h>
#include <xtl.h>
#include <xmadecoder.h>

namespace rw {
namespace audio {
namespace core {

/// Why DecodeEvent gave up waiting for an XMA context and reset the decoder.
enum HardwareStallEventType
{
    STALL_NONE,
    STALL_TIMEOUT_EXPIRED,
    STALL_CONTEXT_IN_ERROR_STATE,
};

enum
{
    /// Bytes of the work buffer of one XMA context.
    kXmaWorkBufferSize = 512,
    /// Output buffer of one XMA context, in subframes (XMADECODER_SUBFRAME_SIZE_IN_BYTES each).
    kXmaOutputBufferSubframes = 24,
    /// Bytes of the output buffer of one XMA context.
    kXmaOutputBufferSize = kXmaOutputBufferSubframes * 256,
    /// Subframes the hardware decodes per call.
    kXmaSubframesToDecode = 4,
};

// Number of XMA contexts (and so of stereo pairs, over all EaXmaDec instances) the pool holds.
unsigned int EaXmaDec::mNumContexts = 256;
EaXmaDec::SndXmaContext *EaXmaDec::sndXmaContexts;
ListDQueue EaXmaDec::mXmaContextFreeList;
ListDStack EaXmaDec::mXmaContextAllocatedList;
bool EaXmaDec::bXmaResourcesAllocated;
EA::Thread::Mutex *EaXmaDec::mpXmaMutex;
char *EaXmaDec::mpMainResourceBlock;
char *EaXmaDec::mpOutputBufferBlock;

/**
  \brief The default stall event handler: prints the stall when warnings are enabled.
  \param pThis      The decoder whose context stalled.
  \param context    The context.
  \param time       How long the context stalled, in milliseconds.
  \param tries      How often the decoder retried.
  \param type       Why the decoder gave up.
*/
// 0x83148C10
void DefaultStallEventHandler(EaXmaDec *pThis, int context, int time, int tries, HardwareStallEventType type)
{
    if (System::GetInstance()->IsDebugFeatureEnabled(System::DEBUGFEATURE_PRINTWARNINGS))
    {
        printf("rw::audio::core::DefaultStallEventHandler(): pThis: 0x%X, context: %d, stalltime: %d, retries: %d, type: %d\n",
               pThis, context, time, tries, type);
    }
}

// Called when the decoder had to recover from a stalled context, so that users can detect it without changing the
// library: they extern this global and set it. (Nothing in this version calls it.)
void (*spXmaStallEventFn)(EaXmaDec *, int, int, int, HardwareStallEventType) = DefaultStallEventHandler;

// How long DecodeEvent waits for a context before it considers it hung, in milliseconds.
unsigned int sXmaStallTimeoutThresholdMs = 4;

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc EaXmaDec::sDecoderDesc = {
    GetSize,
    CreateInstanceEvent,
    ReleaseEvent,
    DecodeEvent,
    0,
    GUID,
    0
};

/**
  \brief Tells whether an XMA context is missing or the hardware flags an error in it.
  \param pContext  The context.
  \return          true for no context or an error bit (the top bit of the context's third or fourth word) set.
*/
// 0x83148C50
inline bool DetectContextError(IXMAContext *pContext)
{
    const unsigned char *pContextData = reinterpret_cast<const unsigned char *>(pContext);
    return !pContextData || (pContextData[8] & 0x80) != 0 || (pContextData[12] & 0x80) != 0;
}

/**
  \brief Disables every allocated XMA context but one.
  \param pSndXmaContext  The context to leave running.
*/
// 0x83148CD8
void EaXmaDec::DisableOtherContexts(EaXmaDec::SndXmaContext *pSndXmaContext)
{
    mpXmaMutex->Lock();
    for (ListDNode *pNode = mXmaContextAllocatedList.GetHead(); pNode; pNode = pNode->GetNext())
    {
        SndXmaContext *pContext = RWAUDIOCORE_GETOBJECTFROMMEMBER(pNode, SndXmaContext, listNode);
        if (pContext != pSndXmaContext)
            XMADisableContext(pContext->pXmaContext, FALSE);
    }
    mpXmaMutex->Unlock();
}

/**
  \brief Enables every allocated XMA context again (after DisableOtherContexts).
*/
// 0x83148D50
void EaXmaDec::ReEnableAllContexts()
{
    mpXmaMutex->Lock();
    for (ListDNode *pNode = mXmaContextAllocatedList.GetHead(); pNode; pNode = pNode->GetNext())
    {
        SndXmaContext *pContext = RWAUDIOCORE_GETOBJECTFROMMEMBER(pNode, SndXmaContext, listNode);
        XMAEnableContext(pContext->pXmaContext);
    }
    mpXmaMutex->Unlock();
}

/**
  \brief Returns the decoder's registration record, allocating the shared XMA resources on first use.
*/
// 0x8317F558
DecoderDesc *EaXmaDec::GetDecoderDesc()
{
    AllocateResources();
    return &sDecoderDesc;
}

/**
  \brief Allocates the pool of XMA contexts shared by all instances: input buffers (two packets each) and work
         buffers in write-combined physical memory, output buffers in physical memory, the contexts and their mutex.
*/
// 0x8316E850
void EaXmaDec::AllocateResources()
{
    if (!bXmaResourcesAllocated)
    {
        bXmaResourcesAllocated = true;

        System *pSystem = System::GetInstance();
        mpMainResourceBlock = 0;

        const unsigned int inputBlockSize = mNumContexts * (2 * XMA_PACKET_SIZE_BYTES + kXmaWorkBufferSize);
        const unsigned int outputBlockSize = mNumContexts * kXmaOutputBufferSize;
        mpMainResourceBlock = static_cast<char *>(pSystem->PhysicalAlloc(inputBlockSize, XMA_PACKET_SIZE_BYTES, PAGE_READWRITE | PAGE_WRITECOMBINE, "XMA input buffers"));
        mpOutputBufferBlock = static_cast<char *>(pSystem->PhysicalAlloc(outputBlockSize, XMA_PACKET_SIZE_BYTES, PAGE_READWRITE, "XMA output buffers"));

        // The mutex, then the contexts.
        void *pResources = pSystem->Alloc(mNumContexts * sizeof(SndXmaContext) + sizeof(EA::Thread::Mutex), "Snd Xma Resources", 16);
        mpXmaMutex = pResources ? new (pResources) EA::Thread::Mutex(0, true) : 0;

        EA::Thread::MutexParameters mutexParameters(true, 0);
        mpXmaMutex->Init(&mutexParameters);

        sndXmaContexts = reinterpret_cast<SndXmaContext *>(static_cast<char *>(pResources) + sizeof(EA::Thread::Mutex));
        mXmaContextFreeList.Reset();
        mXmaContextAllocatedList.Reset();

        // The input buffers of all contexts come first in the main block, then their work buffers.
        for (unsigned int i = 0; i < mNumContexts; ++i)
        {
            sndXmaContexts[i].pXmaContext = 0;
            XMACreateContext(&sndXmaContexts[i].pXmaContext);
            sndXmaContexts[i].pInputBuffer0 = mpMainResourceBlock + i * 2 * XMA_PACKET_SIZE_BYTES;
            sndXmaContexts[i].pInputBuffer1 = mpMainResourceBlock + i * 2 * XMA_PACKET_SIZE_BYTES + XMA_PACKET_SIZE_BYTES;
            sndXmaContexts[i].pWorkBuffer = mpMainResourceBlock + (mNumContexts * 8 + i) * kXmaWorkBufferSize;
            sndXmaContexts[i].pOutputBuffer = mpOutputBufferBlock + i * kXmaOutputBufferSize;
            XMADisableContext(sndXmaContexts[i].pXmaContext, TRUE);
            mXmaContextFreeList.PushTail(&sndXmaContexts[i].listNode);
        }
    }
}

/**
  \brief Releases the XMA contexts and frees the resources AllocateResources allocated.
*/
// 0x8316EB00
void EaXmaDec::DeallocateResources()
{
    if (bXmaResourcesAllocated)
    {
        bXmaResourcesAllocated = false;

        for (unsigned int i = 0; i < mNumContexts; ++i)
            XMAReleaseContext(sndXmaContexts[i].pXmaContext);

        mpXmaMutex->~Mutex();
        System *pSystem = System::GetInstance();
        pSystem->Free(mpXmaMutex);
        mpXmaMutex = 0;
        sndXmaContexts = 0;

        pSystem->PhysicalFree(mpMainResourceBlock);
        pSystem->PhysicalFree(mpOutputBufferBlock);
        mpMainResourceBlock = 0;
        mpOutputBufferBlock = 0;
    }
}

/**
  \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize): the decoder and one StereoPair per two
         channels.
  \param numChannels  Number of channels.
  \param pAlignment   Receives the alignment of the instance.
  \return             The instance size.
*/
// 0x8316EBD8
unsigned int EaXmaDec::GetSize(unsigned int numChannels, unsigned int *pAlignment)
{
    *pAlignment = 16;
    return sizeof(EaXmaDec) + ((numChannels + 1) >> 1) * sizeof(StereoPair);
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent): takes one XMA context from the pool for each
         stereo pair of channels (the last pair is mono for an odd channel count).
  \param pDecoder  The decoder instance (an EaXmaDec).
  \return          true, or false (with the contexts it took given back) when the pool ran out.
*/
// 0x8316EC00
bool EaXmaDec::CreateInstanceEvent(Decoder *pDecoder)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);
    unsigned int channelsLeft = pThis->GetChannels();

    new (pThis) EaXmaDec;

    const unsigned int numPairs = (channelsLeft + 1) >> 1;
    unsigned int cursor = reinterpret_cast<unsigned int>(pThis) + sizeof(EaXmaDec);
    LinearAlloc(pThis->mpPairs, cursor, numPairs * sizeof(StereoPair), 8);

    bool outOfContexts = false;
    pThis->mSamplesLeftThisFeedDesc = 0;
    pThis->totalBytesRemainingThisFeedDesc = 0;
    pThis->mNumPaddingSamples = 0;
    pThis->mbUninitialised = true;
    pThis->mbIsFailedState = false;
    pThis->mNumPairs = numPairs;
    memset(pThis->mpPairs, 0, numPairs * sizeof(StereoPair));

    for (unsigned int i = 0; i < numPairs; ++i)
    {
        mpXmaMutex->Lock();
        ListDNode *pNode = mXmaContextFreeList.Pop();
        if (!pNode)
        {
            mpXmaMutex->Unlock();
            outOfContexts = true;
        }
        else
        {
            mXmaContextAllocatedList.Push(pNode);
            mpXmaMutex->Unlock();

            pThis->mpPairs[i].pSndXmaContext = RWAUDIOCORE_GETOBJECTFROMMEMBER(pNode, SndXmaContext, listNode);
            if (channelsLeft > 1)
            {
                channelsLeft -= 2;
                pThis->mpPairs[i].mNumChannels = 2;
            }
            else
            {
                pThis->mpPairs[i].mNumChannels = 1;
            }
        }
    }

    if (!outOfContexts)
        return true;

    for (unsigned int i = 0; i < numPairs; ++i)
    {
        if (pThis->mpPairs[i].pSndXmaContext)
        {
            mpXmaMutex->Lock();
            mXmaContextAllocatedList.Remove(&pThis->mpPairs[i].pSndXmaContext->listNode);
            mXmaContextFreeList.PushTail(&pThis->mpPairs[i].pSndXmaContext->listNode);
            mpXmaMutex->Unlock();
        }
    }
    return false;
}

/**
  \brief Releases a decoder instance (DecoderDesc::pReleaseEvent): gives its XMA contexts back to the pool.
  \param pDecoder  The decoder instance (an EaXmaDec).
*/
// 0x83148DF0
void EaXmaDec::ReleaseEvent(Decoder *pDecoder)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);

    mpXmaMutex->Lock();
    for (unsigned int i = 0; i < pThis->mNumPairs; ++i)
    {
        mXmaContextAllocatedList.Remove(&pThis->mpPairs[i].pSndXmaContext->listNode);
        mXmaContextFreeList.PushTail(&pThis->mpPairs[i].pSndXmaContext->listNode);
    }
    mpXmaMutex->Unlock();
}

/**
  \brief Initializes the XMA contexts of all pairs for a new stream and starts them.
  \param decoderTable  The XMA decoder table of the stream (from the EA XMA block header).
*/
// 0x83148F00
void EaXmaDec::Reset(unsigned int decoderTable)
{
    mCurrentDecoderTable = decoderTable;

    for (unsigned int i = 0; i < mNumPairs; ++i)
    {
        XMACONTEXTINIT contextInit;
        memset(&contextInit, 0, sizeof(contextInit));

        StereoPair *pPair = &mpPairs[i];
        contextInit.NumSubframesToDecode = kXmaSubframesToDecode;
        // Decoding starts after the packet header.
        contextInit.InputBufferReadOffset = XMA_PACKET_HEADER_SIZE_BITS;
        contextInit.DecoderTable = decoderTable;
        contextInit.NumChannels = pPair->mNumChannels - 1;
        contextInit.pOutputBuffer = pPair->pSndXmaContext->pOutputBuffer;
        contextInit.OutputBufferSize = kXmaOutputBufferSubframes;
        contextInit.InputBuffer0Size = 1;
        contextInit.InputBuffer1Size = 1;
        contextInit.pWorkBuffer = pPair->pSndXmaContext->pWorkBuffer;
        contextInit.pInputBuffer0 = pPair->pSndXmaContext->pInputBuffer0;
        contextInit.pInputBuffer1 = pPair->pSndXmaContext->pInputBuffer1;

        XMADisableContext(pPair->pSndXmaContext->pXmaContext, TRUE);
        XMAInitializeContext(mpPairs[i].pSndXmaContext->pXmaContext, &contextInit);
        XMASetOutputBufferValid(mpPairs[i].pSndXmaContext->pXmaContext);
        XMASetInputBuffer0(mpPairs[i].pSndXmaContext->pXmaContext, mpPairs[i].pSndXmaContext->pInputBuffer0, 1);
        XMASetInputBuffer1(mpPairs[i].pSndXmaContext->pXmaContext, mpPairs[i].pSndXmaContext->pInputBuffer1, 1);
        XMAEnableContext(mpPairs[i].pSndXmaContext->pXmaContext);
    }
}

/**
  \brief Copies into an XMA input buffer: whole 128-byte lines with unaligned vector loads, the rest with memcpy.
  \param pDst   The input buffer (128-byte aligned).
  \param pSrc   The source data (any alignment).
  \param bytes  Bytes to copy.
*/
// 0x83149048
inline void EaXmaDec::XMAmemcpy(void *__restrict pDst, void *__restrict pSrc, int bytes)
{
    char *__restrict pDest = static_cast<char *>(pDst);
    const char *__restrict pSource = static_cast<const char *>(pSrc);

    __dcbt(0, pSource);
    __dcbt(128, pSource);

    if (bytes >= 128)
    {
        unsigned int lines = static_cast<unsigned int>(bytes) >> 7;
        bytes -= lines << 7;

        do
        {
            __vector4 l0 = __lvlx(pSource, 0);
            __vector4 r0 = __lvrx(pSource, 16);
            __vector4 l1 = __lvlx(pSource, 16);
            __vector4 r1 = __lvrx(pSource, 32);
            __vector4 l2 = __lvlx(pSource, 32);
            __vector4 r2 = __lvrx(pSource, 48);
            __vector4 l3 = __lvlx(pSource, 48);
            __vector4 r3 = __lvrx(pSource, 64);
            __vector4 l4 = __lvlx(pSource, 64);
            __vector4 r4 = __lvrx(pSource, 80);
            __vector4 l5 = __lvlx(pSource, 80);
            __vector4 r5 = __lvrx(pSource, 96);
            __vector4 l6 = __lvlx(pSource, 96);
            __vector4 r6 = __lvrx(pSource, 112);
            __vector4 l7 = __lvlx(pSource, 112);
            __vector4 r7 = __lvrx(pSource, 128);
            pSource += 128;
            __dcbt(128, pSource);
            __vector4 v0 = __vor(l0, r0);
            __vector4 v1 = __vor(l1, r1);
            __vector4 v2 = __vor(l2, r2);
            __vector4 v3 = __vor(l3, r3);
            __vector4 v4 = __vor(l4, r4);
            __vector4 v5 = __vor(l5, r5);
            __vector4 v6 = __vor(l6, r6);
            __vector4 v7 = __vor(l7, r7);

            __stvx(v0, pDest, 0);
            __stvx(v1, pDest, 16);
            __stvx(v2, pDest, 32);
            __stvx(v3, pDest, 48);
            __stvx(v4, pDest, 64);
            __stvx(v5, pDest, 80);
            __stvx(v6, pDest, 96);
            __stvx(v7, pDest, 112);
            pDest += 128;
        }
        while (--lines != 0);
    }

    if (bytes != 0)
        memcpy(pDest, pSource, bytes);
}

/**
  \brief Keeps the XMA contexts fed: refills each pair's free input buffer from the current feed data, and when
         all of it is in the hardware, takes the next request and splits its EA XMA block among the pairs.
*/
// 0x8316EE98
void EaXmaDec::Service()
{
    for (;;)
    {
        for (unsigned int i = 0; i < mNumPairs; ++i)
        {
            StereoPair *pPair = &mpPairs[i];

            if (XMAIsInputBuffer0Valid(pPair->pSndXmaContext->pXmaContext) && XMAIsInputBuffer1Valid(pPair->pSndXmaContext->pXmaContext))
            {
                // Both buffers still hold data: just make sure the context runs.
                XMAEnableContext(pPair->pSndXmaContext->pXmaContext);
            }
            else
            {
                // Fill the buffers in turn, one packet at a time.
                while (pPair->bytesRemainingThisFeedDesc != 0)
                {
                    unsigned int bytes;
                    if (pPair->nextBufferToService != 0)
                    {
                        if (XMAIsInputBuffer1Valid(pPair->pSndXmaContext->pXmaContext))
                            break;

                        bytes = pPair->bytesRemainingThisFeedDesc;
                        if (bytes >= XMA_PACKET_SIZE_BYTES)
                            bytes = XMA_PACKET_SIZE_BYTES;

                        XMAmemcpy(pPair->pSndXmaContext->pInputBuffer1, pPair->pFeedData, bytes);
                        XMADisableContext(pPair->pSndXmaContext->pXmaContext, TRUE);
                        XMASetInputBuffer1Valid(pPair->pSndXmaContext->pXmaContext);
                        XMAEnableContext(pPair->pSndXmaContext->pXmaContext);
                        pPair->bytesRemainingThisFeedDesc -= bytes;
                        totalBytesRemainingThisFeedDesc -= bytes;
                        pPair->pFeedData += bytes;
                        pPair->nextBufferToService = 0;
                    }
                    else
                    {
                        if (XMAIsInputBuffer0Valid(pPair->pSndXmaContext->pXmaContext))
                            break;

                        bytes = pPair->bytesRemainingThisFeedDesc;
                        if (bytes >= XMA_PACKET_SIZE_BYTES)
                            bytes = XMA_PACKET_SIZE_BYTES;

                        XMAmemcpy(pPair->pSndXmaContext->pInputBuffer0, pPair->pFeedData, bytes);
                        XMADisableContext(pPair->pSndXmaContext->pXmaContext, TRUE);
                        XMASetInputBuffer0Valid(pPair->pSndXmaContext->pXmaContext);
                        XMAEnableContext(pPair->pSndXmaContext->pXmaContext);
                        pPair->bytesRemainingThisFeedDesc -= bytes;
                        totalBytesRemainingThisFeedDesc -= bytes;
                        pPair->pFeedData += bytes;
                        pPair->nextBufferToService = 1;
                    }
                }
            }
        }

        if (totalBytesRemainingThisFeedDesc != 0)
            return;

        RequestDesc *pRequestDesc = GetCurrentRequestDesc();
        if (!pRequestDesc)
            return;

        // The block holds each pair's data after a header word: the data size including the header word, shifted
        // up by EAXMA_HEADER_DECODER_TABLE_BITS, over the decoder table.
        unsigned int *pBlock = static_cast<unsigned int *>(pRequestDesc->pSrc);
        if (mbUninitialised)
        {
            Reset(*pBlock & EAXMA_HEADER_DECODER_TABLE_BITMASK);
            mbUninitialised = false;
        }

        for (unsigned int i = 0; i < mNumPairs; ++i)
        {
            StereoPair *pPair = &mpPairs[i];
            pPair->bytesRemainingThisFeedDesc = (*pBlock >> EAXMA_HEADER_DECODER_TABLE_BITS) - sizeof(unsigned int);
            totalBytesRemainingThisFeedDesc += pPair->bytesRemainingThisFeedDesc;
            pPair->pFeedData = reinterpret_cast<char *>(pBlock + 1);
            pBlock = reinterpret_cast<unsigned int *>(reinterpret_cast<char *>(pBlock) + pPair->bytesRemainingThisFeedDesc + sizeof(unsigned int));
        }
    }
}

/**
  \brief Converts the 16-bit XMA output of a pair into float samples, from a read position in the output ring buffer
         to its end and then from its start.
  \param pDst0        Destination of the first (or only) channel.
  \param pDst1        Destination of the second channel (stereo pairs).
  \param pSrc         The pair's output buffer.
  \param offset       Read position in bytes.
  \param numChannels  Channels of the pair (1, else 2: interleaved).
  \param samples1     Samples to convert from the read position.
  \param samples2     Samples to convert from the start of the buffer after that.
*/
// 0x83149190
void EaXmaDec::CopySamplesOut(float *__restrict pDst0, float *__restrict pDst1, void *__restrict pSrc, int offset, int numChannels, int samples1, int samples2)
{
    const float kScale = 1.0f / 32768.0f;

    __dcbt(0, pSrc);
    __dcbt(0, pDst0);

    if (numChannels == 1)
    {
        float *__restrict pDest = pDst0;
        const short *__restrict pSourceShort = static_cast<const short *>(pSrc) + (offset >> 1);

        for (int i = 0; i < samples1; i += 64)
            __dcbt(i * sizeof(short), pSourceShort);
        for (int i = 0; i < samples2; i += 64)
            __dcbt(i * sizeof(short), pSrc);

        // Zero the destination lines when the destination is cache-line aligned (no reads of them).
        if ((reinterpret_cast<unsigned int>(pDest) & 127) == 0 && samples1 + samples2 >= 32)
        {
            int lineOffset = 0;
            for (unsigned int lines = static_cast<unsigned int>(samples1 + samples2) >> 5; lines != 0; --lines)
            {
                __dcbz(lineOffset, pDest);
                lineOffset += 128;
            }
        }

        int samps1 = samples1;
        if (samples1 >= 16)
        {
            unsigned int blocks = static_cast<unsigned int>(samples1) >> 4;
            samps1 = samples1 - (blocks << 4);
            do
            {
                __dcbt(0, pDest);
                __vector4 v0l = __lvlx(pSourceShort, 0);
                __vector4 v0r = __lvrx(pSourceShort, 16);
                __vector4 v1l = __lvlx(pSourceShort, 16);
                __vector4 v1r = __lvrx(pSourceShort, 32);
                pSourceShort += 16;
                __dcbt(0, pSourceShort);
                __dcbt(128, pSourceShort);
                __vector4 v0 = __vor(v0l, v0r);
                __vector4 v1 = __vor(v1l, v1r);

                __vector4 f0 = __vcfsx(__vupkhsh(v0), 15);
                __vector4 f1 = __vcfsx(__vupklsh(v0), 15);
                __vector4 f2 = __vcfsx(__vupkhsh(v1), 15);
                __vector4 f3 = __vcfsx(__vupklsh(v1), 15);
                __stvlx(f0, pDest, 0);
                __stvrx(f0, pDest, 16);
                __stvlx(f1, pDest, 16);
                __stvrx(f1, pDest, 32);
                __stvlx(f2, pDest, 32);
                __stvrx(f2, pDest, 48);
                __stvlx(f3, pDest, 48);
                __stvrx(f3, pDest, 64);
                pDest += 16;
            }
            while (--blocks != 0);
        }
        for (; samps1 != 0; --samps1)
            *pDest++ = static_cast<float>(*pSourceShort++) * kScale;

        // The start of the buffer is aligned.
        pSourceShort = static_cast<const short *>(pSrc);
        int samps2 = samples2;
        if (samples2 >= 16)
        {
            unsigned int blocks = static_cast<unsigned int>(samples2) >> 4;
            samps2 = samples2 - (blocks << 4);
            do
            {
                __dcbt(0, pDest);
                __vector4 v0 = __lvx(pSourceShort, 0);
                __vector4 v1 = __lvx(pSourceShort, 16);

                __vector4 f0 = __vcfsx(__vupkhsh(v0), 15);
                __vector4 f1 = __vcfsx(__vupklsh(v0), 15);
                __vector4 f2 = __vcfsx(__vupkhsh(v1), 15);
                __vector4 f3 = __vcfsx(__vupklsh(v1), 15);
                pSourceShort += 16;
                __stvlx(f0, pDest, 0);
                __stvrx(f0, pDest, 16);
                __stvlx(f1, pDest, 16);
                __stvrx(f1, pDest, 32);
                __stvlx(f2, pDest, 32);
                __stvrx(f2, pDest, 48);
                __stvlx(f3, pDest, 48);
                __stvrx(f3, pDest, 64);
                pDest += 16;
            }
            while (--blocks != 0);
        }
        for (; samps2 != 0; --samps2)
            *pDest++ = static_cast<float>(*pSourceShort++) * kScale;
    }
    else
    {
        float *__restrict pDest_l = pDst0;
        float *__restrict pDest_r = pDst1;
        const short *__restrict pSourceShort = static_cast<const short *>(pSrc) + (offset >> 1);

        for (int i = 0; i < samples1; i += 32)
            __dcbt(i * 2 * sizeof(short), pSourceShort);
        for (int i = 0; i < samples2; i += 32)
            __dcbt(i * 2 * sizeof(short), pSrc);

        // As above; the binary counts lines of 32 sample frames here, so this zeroes twice the left channel's lines
        // (the right channel follows it in the sample buffer). Kept.
        if ((reinterpret_cast<unsigned int>(pDest_l) & 127) == 0 && samples1 + samples2 >= 16)
        {
            int lineOffset = 0;
            for (unsigned int lines = static_cast<unsigned int>(samples1 + samples2) >> 4; lines != 0; --lines)
            {
                __dcbz(lineOffset, pDest_l);
                lineOffset += 128;
            }
        }

        // Moves the left samples (16-bit words 0, 2, 4, 6) of an interleaved vector into its high half, the right
        // ones into its low half.
        __declspec(align(16)) unsigned int permute[4] = { 0x00010405, 0x08090C0D, 0x02030607, 0x0A0B0E0F };
        const __vector4 vPermute = __lvx(permute, 0);

        int samps1 = samples1;
        if (samples1 >= 32)
        {
            unsigned int blocks = static_cast<unsigned int>(samples1) >> 5;
            samps1 = samples1 - (blocks << 5);
            do
            {
                __vector4 v0l = __lvlx(pSourceShort, 0);
                __vector4 v0r = __lvrx(pSourceShort, 16);
                __vector4 v1l = __lvlx(pSourceShort, 16);
                __vector4 v1r = __lvrx(pSourceShort, 32);
                __vector4 v2l = __lvlx(pSourceShort, 32);
                __vector4 v2r = __lvrx(pSourceShort, 48);
                __vector4 v3l = __lvlx(pSourceShort, 48);
                __vector4 v3r = __lvrx(pSourceShort, 64);
                __vector4 v4l = __lvlx(pSourceShort, 64);
                __vector4 v4r = __lvrx(pSourceShort, 80);
                __vector4 v5l = __lvlx(pSourceShort, 80);
                __vector4 v5r = __lvrx(pSourceShort, 96);
                __vector4 v6l = __lvlx(pSourceShort, 96);
                __vector4 v6r = __lvrx(pSourceShort, 112);
                __vector4 v7l = __lvlx(pSourceShort, 112);
                __vector4 v7r = __lvrx(pSourceShort, 128);
                pSourceShort += 64;
                __dcbt(0, pSourceShort);
                __dcbt(128, pSourceShort);
                __vector4 v0 = __vor(v0l, v0r);
                __vector4 v1 = __vor(v1l, v1r);
                __vector4 v2 = __vor(v2l, v2r);
                __vector4 v3 = __vor(v3l, v3r);
                __vector4 v4 = __vor(v4l, v4r);
                __vector4 v5 = __vor(v5l, v5r);
                __vector4 v6 = __vor(v6l, v6r);
                __vector4 v7 = __vor(v7l, v7r);

                v0 = __vperm(v0, v0, vPermute);
                v1 = __vperm(v1, v1, vPermute);
                v2 = __vperm(v2, v2, vPermute);
                v3 = __vperm(v3, v3, vPermute);
                v4 = __vperm(v4, v4, vPermute);
                v5 = __vperm(v5, v5, vPermute);
                v6 = __vperm(v6, v6, vPermute);
                v7 = __vperm(v7, v7, vPermute);

                __vector4 l0 = __vcfsx(__vupkhsh(v0), 15);
                __vector4 l1 = __vcfsx(__vupkhsh(v1), 15);
                __vector4 l2 = __vcfsx(__vupkhsh(v2), 15);
                __vector4 l3 = __vcfsx(__vupkhsh(v3), 15);
                __vector4 l4 = __vcfsx(__vupkhsh(v4), 15);
                __vector4 l5 = __vcfsx(__vupkhsh(v5), 15);
                __vector4 l6 = __vcfsx(__vupkhsh(v6), 15);
                __vector4 l7 = __vcfsx(__vupkhsh(v7), 15);
                __vector4 r0 = __vcfsx(__vupklsh(v0), 15);
                __vector4 r1 = __vcfsx(__vupklsh(v1), 15);
                __vector4 r2 = __vcfsx(__vupklsh(v2), 15);
                __vector4 r3 = __vcfsx(__vupklsh(v3), 15);
                __vector4 r4 = __vcfsx(__vupklsh(v4), 15);
                __vector4 r5 = __vcfsx(__vupklsh(v5), 15);
                __vector4 r6 = __vcfsx(__vupklsh(v6), 15);
                __vector4 r7 = __vcfsx(__vupklsh(v7), 15);

                __stvlx(l0, pDest_l, 0);
                __stvrx(l0, pDest_l, 16);
                __stvlx(l1, pDest_l, 16);
                __stvrx(l1, pDest_l, 32);
                __stvlx(l2, pDest_l, 32);
                __stvrx(l2, pDest_l, 48);
                __stvlx(l3, pDest_l, 48);
                __stvrx(l3, pDest_l, 64);
                __stvlx(l4, pDest_l, 64);
                __stvrx(l4, pDest_l, 80);
                __stvlx(l5, pDest_l, 80);
                __stvrx(l5, pDest_l, 96);
                __stvlx(l6, pDest_l, 96);
                __stvrx(l6, pDest_l, 112);
                __stvlx(l7, pDest_l, 112);
                __stvrx(l7, pDest_l, 128);
                pDest_l += 32;

                __stvlx(r0, pDest_r, 0);
                __stvrx(r0, pDest_r, 16);
                __stvlx(r1, pDest_r, 16);
                __stvrx(r1, pDest_r, 32);
                __stvlx(r2, pDest_r, 32);
                __stvrx(r2, pDest_r, 48);
                __stvlx(r3, pDest_r, 48);
                __stvrx(r3, pDest_r, 64);
                __stvlx(r4, pDest_r, 64);
                __stvrx(r4, pDest_r, 80);
                __stvlx(r5, pDest_r, 80);
                __stvrx(r5, pDest_r, 96);
                __stvlx(r6, pDest_r, 96);
                __stvrx(r6, pDest_r, 112);
                __stvlx(r7, pDest_r, 112);
                __stvrx(r7, pDest_r, 128);
                pDest_r += 32;
            }
            while (--blocks != 0);
        }
        for (; samps1 != 0; --samps1)
        {
            *pDest_l++ = static_cast<float>(pSourceShort[0]) * kScale;
            *pDest_r++ = static_cast<float>(pSourceShort[1]) * kScale;
            pSourceShort += 2;
        }

        // The start of the buffer is aligned.
        pSourceShort = static_cast<const short *>(pSrc);
        int samps2 = samples2;
        if (samples2 >= 32)
        {
            unsigned int blocks = static_cast<unsigned int>(samples2) >> 5;
            samps2 = samples2 - (blocks << 5);
            do
            {
                __vector4 v0 = __vperm(__lvx(pSourceShort, 0), __lvx(pSourceShort, 0), vPermute);
                __vector4 v1 = __vperm(__lvx(pSourceShort, 16), __lvx(pSourceShort, 16), vPermute);
                __vector4 v2 = __vperm(__lvx(pSourceShort, 32), __lvx(pSourceShort, 32), vPermute);
                __vector4 v3 = __vperm(__lvx(pSourceShort, 48), __lvx(pSourceShort, 48), vPermute);
                __vector4 v4 = __vperm(__lvx(pSourceShort, 64), __lvx(pSourceShort, 64), vPermute);
                __vector4 v5 = __vperm(__lvx(pSourceShort, 80), __lvx(pSourceShort, 80), vPermute);
                __vector4 v6 = __vperm(__lvx(pSourceShort, 96), __lvx(pSourceShort, 96), vPermute);
                __vector4 v7 = __vperm(__lvx(pSourceShort, 112), __lvx(pSourceShort, 112), vPermute);
                pSourceShort += 64;

                __vector4 l0 = __vcfsx(__vupkhsh(v0), 15);
                __vector4 l1 = __vcfsx(__vupkhsh(v1), 15);
                __vector4 l2 = __vcfsx(__vupkhsh(v2), 15);
                __vector4 l3 = __vcfsx(__vupkhsh(v3), 15);
                __vector4 l4 = __vcfsx(__vupkhsh(v4), 15);
                __vector4 l5 = __vcfsx(__vupkhsh(v5), 15);
                __vector4 l6 = __vcfsx(__vupkhsh(v6), 15);
                __vector4 l7 = __vcfsx(__vupkhsh(v7), 15);
                __vector4 r0 = __vcfsx(__vupklsh(v0), 15);
                __vector4 r1 = __vcfsx(__vupklsh(v1), 15);
                __vector4 r2 = __vcfsx(__vupklsh(v2), 15);
                __vector4 r3 = __vcfsx(__vupklsh(v3), 15);
                __vector4 r4 = __vcfsx(__vupklsh(v4), 15);
                __vector4 r5 = __vcfsx(__vupklsh(v5), 15);
                __vector4 r6 = __vcfsx(__vupklsh(v6), 15);
                __vector4 r7 = __vcfsx(__vupklsh(v7), 15);

                __stvlx(l0, pDest_l, 0);
                __stvrx(l0, pDest_l, 16);
                __stvlx(l1, pDest_l, 16);
                __stvrx(l1, pDest_l, 32);
                __stvlx(l2, pDest_l, 32);
                __stvrx(l2, pDest_l, 48);
                __stvlx(l3, pDest_l, 48);
                __stvrx(l3, pDest_l, 64);
                __stvlx(l4, pDest_l, 64);
                __stvrx(l4, pDest_l, 80);
                __stvlx(l5, pDest_l, 80);
                __stvrx(l5, pDest_l, 96);
                __stvlx(l6, pDest_l, 96);
                __stvrx(l6, pDest_l, 112);
                __stvlx(l7, pDest_l, 112);
                __stvrx(l7, pDest_l, 128);
                pDest_l += 32;

                __stvlx(r0, pDest_r, 0);
                __stvrx(r0, pDest_r, 16);
                __stvlx(r1, pDest_r, 16);
                __stvrx(r1, pDest_r, 32);
                __stvlx(r2, pDest_r, 32);
                __stvrx(r2, pDest_r, 48);
                __stvlx(r3, pDest_r, 48);
                __stvrx(r3, pDest_r, 64);
                __stvlx(r4, pDest_r, 64);
                __stvrx(r4, pDest_r, 80);
                __stvlx(r5, pDest_r, 80);
                __stvrx(r5, pDest_r, 96);
                __stvlx(r6, pDest_r, 96);
                __stvrx(r6, pDest_r, 112);
                __stvlx(r7, pDest_r, 112);
                __stvrx(r7, pDest_r, 128);
                pDest_r += 32;
            }
            while (--blocks != 0);
        }
        for (; samps2 != 0; --samps2)
        {
            *pDest_l++ = static_cast<float>(pSourceShort[0]) * kScale;
            *pDest_r++ = static_cast<float>(pSourceShort[1]) * kScale;
            pSourceShort += 2;
        }
    }
}

/**
  \brief A request was fed (Decoder::FeedEvent): passes the new data on to the XMA contexts.
  \param requestHandle  The request's slot (unused).
*/
// 0x8316F128
void EaXmaDec::FeedEvent(unsigned char requestHandle)
{
    (void)requestHandle;
    Service();
}

/**
  \brief Decodes samples (DecoderDesc::pDecodeEvent): waits for each pair's XMA context to have decoded enough output
         and converts it into the sample buffer; a stalled or failed context puts the decoder in its failed state,
         which outputs silence until the next request.
  \param pDecoder       The decoder instance (an EaXmaDec).
  \param pSampleBuffer  The buffer to decode into (two channels per pair).
  \param numSamples     Samples to decode.
  \return               Samples decoded.
*/
// 0x8317F580
int EaXmaDec::DecodeEvent(Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples)
{
    EaXmaDec *pThis = static_cast<EaXmaDec *>(pDecoder);
    int samplesDecoded = 0;
    int samplesCopied = 0;
    HardwareStallEventType stallType = STALL_NONE;
    int samplesRemaining = numSamples;

    if (numSamples == 0)
        return 0;

    do
    {
        if (pThis->mSamplesLeftThisFeedDesc == 0)
        {
            const RequestDesc *pRequestDesc = pThis->GetDecodingRequestDesc();
            if (pRequestDesc->feedType == FEEDTYPE_NEW)
            {
                // A new stream: skip the hardware's invalid samples at its start, and the padding of the stream before.
                for (unsigned int i = 0; i < pThis->mNumPairs; ++i)
                    pThis->mpPairs[i].mNumSamplesToSkip += pThis->mNumPaddingSamples + XMA_INVALID_SAMPLES;
                pThis->mNumPaddingSamples = 0;
            }
            pThis->mSamplesLeftThisFeedDesc = pRequestDesc->numSamples;
            pThis->mpCurrentRequest = pRequestDesc;
            pThis->mbIsFailedState = false;
        }

        const int samples = samplesRemaining > pThis->mSamplesLeftThisFeedDesc ? pThis->mSamplesLeftThisFeedDesc : samplesRemaining;
        unsigned int pairIndex = 0;
        unsigned int needService = 0;

        if (!pThis->mbIsFailedState)
        {
            while (pairIndex < pThis->mNumPairs || needService)
            {
                StereoPair *pPair = &pThis->mpPairs[pairIndex];

                // Decoded bytes waiting in the output ring buffer.
                int bytesAvailable = static_cast<int>(XMAGetOutputBufferWriteOffset(pPair->pSndXmaContext->pXmaContext) * XMADECODER_SUBFRAME_SIZE_IN_BYTES)
                    - static_cast<int>(pPair->outputBufferByteOffset);
                int readOffset = XMAGetOutputBufferReadOffset(pPair->pSndXmaContext->pXmaContext);
                if (bytesAvailable <= 0 && !pThis->mbUninitialised
                    && (bytesAvailable != 0 || !XMAIsOutputBufferValid(pPair->pSndXmaContext->pXmaContext)))
                {
                    bytesAvailable += kXmaOutputBufferSize;
                }

                // Drop the samples still to be skipped.
                unsigned int samplesToSkip = pPair->mNumSamplesToSkip;
                if (samplesToSkip != 0 && bytesAvailable != 0)
                {
                    unsigned int skipBytes = bytesAvailable;
                    unsigned int maxSkipBytes = pPair->mNumChannels * samplesToSkip * XMADECODER_SAMPLE_SIZE_IN_BYTES;
                    if (skipBytes > maxSkipBytes)
                        skipBytes = maxSkipBytes;

                    pPair->outputBufferByteOffset += skipBytes;
                    if (pPair->outputBufferByteOffset >= kXmaOutputBufferSize)
                        pPair->outputBufferByteOffset -= kXmaOutputBufferSize;
                    bytesAvailable -= skipBytes;
                    pPair->mNumSamplesToSkip = samplesToSkip - skipBytes / (pPair->mNumChannels * XMADECODER_SAMPLE_SIZE_IN_BYTES);
                }

                if (bytesAvailable >= pPair->mNumChannels * samples * static_cast<int>(XMADECODER_SAMPLE_SIZE_IN_BYTES) && samples != 0)
                {
                    needService = 0;

                    // Up to the end of the ring buffer, then from its start.
                    int samples2 = 0;
                    int samples1 = samples;
                    int samplesToEnd = (kXmaOutputBufferSize - pPair->outputBufferByteOffset) / (pPair->mNumChannels * XMADECODER_SAMPLE_SIZE_IN_BYTES);
                    if (samples > samplesToEnd)
                    {
                        samples2 = samples - samplesToEnd;
                        samples1 = samplesToEnd;
                    }

                    float *pChannelDst[2];
                    for (unsigned int channel = 0; channel < pPair->mNumChannels; ++channel)
                        pChannelDst[channel] = pSampleBuffer->LockChannel(pairIndex * 2 + channel);

                    pThis->CopySamplesOut(pChannelDst[0], pChannelDst[1], pPair->pSndXmaContext->pOutputBuffer, pPair->outputBufferByteOffset,
                                          pPair->mNumChannels, samples1, samples2);
                    if (samples2 != 0)
                        pPair->outputBufferByteOffset = pPair->mNumChannels * samples2 * XMADECODER_SAMPLE_SIZE_IN_BYTES;
                    else
                        pPair->outputBufferByteOffset += pPair->mNumChannels * samples1 * XMADECODER_SAMPLE_SIZE_IN_BYTES;
                    samplesCopied = samples;
                }
                else
                {
                    // Not enough output yet: feed the context and wait for it.
                    needService = 1;
                    pThis->Service();
                }

                // Hand the whole frames read back to the hardware.
                int newReadOffset;
                if (pPair->outputBufferByteOffset == kXmaOutputBufferSize)
                {
                    newReadOffset = 0;
                    pPair->outputBufferByteOffset = 0;
                }
                else
                {
                    const unsigned int frameBytes = pPair->mNumChannels * XMA_NUM_SAMPLES_PER_FRAME * XMADECODER_SAMPLE_SIZE_IN_BYTES;
                    newReadOffset = pPair->outputBufferByteOffset / frameBytes * pPair->mNumChannels
                        * (XMA_NUM_SAMPLES_PER_FRAME / XMA_NUM_SAMPLES_PER_SUBFRAME);
                }
                if (readOffset != newReadOffset)
                {
                    XMADisableContext(pPair->pSndXmaContext->pXmaContext, TRUE);
                    XMASetOutputBufferReadOffset(pPair->pSndXmaContext->pXmaContext, newReadOffset);
                    XMASetOutputBufferValid(pPair->pSndXmaContext->pXmaContext);
                    XMAEnableContext(pPair->pSndXmaContext->pXmaContext);
                }

                if (!needService)
                {
                    ++pairIndex;
                    continue;
                }

                // Binary bug, kept: the stall time subtracts the wait flag (1), not a start time, so it is about the
                // tick count itself and the first wait already counts as a timeout.
                unsigned int stallTime = GetTickCount() - needService;
                XMAEnableContext(pPair->pSndXmaContext->pXmaContext);
                if (DetectContextError(pPair->pSndXmaContext->pXmaContext))
                    stallType = STALL_CONTEXT_IN_ERROR_STATE;
                else if (stallTime >= sXmaStallTimeoutThresholdMs)
                    stallType = STALL_TIMEOUT_EXPIRED;
                else if (stallType == STALL_NONE)
                    continue;

                // Once a stall was seen, every later wait recovers at once.
                pThis->EnterRecoveryMode();
                break;
            }
        }

        if (pThis->mbIsFailedState)
        {
            // Silence for the failed request.
            samplesCopied = samples;
            for (unsigned int channel = 0; channel < pThis->GetChannels(); ++channel)
                memset(pSampleBuffer->LockChannel(channel) + samplesDecoded, 0, samples * sizeof(float));
        }

        samplesDecoded += samplesCopied;
        samplesRemaining -= samples;
        pThis->mSamplesLeftThisFeedDesc -= samples;
        if (pThis->mSamplesLeftThisFeedDesc == 0 && samples != 0)
        {
            // The request is done: the hardware pads its last frame, so skip the padding at the start of the next.
            const RequestDesc *pRequestDesc = pThis->mpCurrentRequest;
            int requestSamples = pRequestDesc->numSamples;
            if (pRequestDesc->feedType == FEEDTYPE_NEW)
                requestSamples += XMA_INVALID_SAMPLES;

            unsigned int partialFrame = requestSamples & (XMA_NUM_SAMPLES_PER_FRAME - 1);
            if (partialFrame != 0)
                pThis->mNumPaddingSamples = XMA_NUM_SAMPLES_PER_FRAME - partialFrame;
            if (pThis->mbIsFailedState)
                pThis->mNumPaddingSamples = 0;
        }

        pThis->Service();
    }
    while (samplesRemaining != 0);

    return samplesDecoded;
}

/**
  \brief Recovers from a stalled or failed context: restarts the contexts, drops the data in flight and the requests
         being prepared, and feeds again from the request after the one being decoded.
*/
// 0x8316F130
void EaXmaDec::EnterRecoveryMode()
{
    mbIsFailedState = true;
    Reset(mCurrentDecoderTable);

    for (StereoPair *pPair = mpPairs; pPair < mpPairs + mNumPairs; ++pPair)
    {
        pPair->bytesRemainingThisFeedDesc = 0;
        pPair->outputBufferByteOffset = 0;
        pPair->nextBufferToService = 0;
        pPair->mNumSamplesToSkip = 0;
        pPair->pFeedData = 0;
    }

    ResetPrepareSlot();
    totalBytesRemainingThisFeedDesc = 0;
    Service();
}

} // namespace core
} // namespace audio
} // namespace rw
