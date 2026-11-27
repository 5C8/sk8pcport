// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SndPlayer1: the sample player plug-in's descriptions, creation and release, its events and
/// command handlers, and the feeding of its requests to their decoders (the mixing is in sndplayer1process.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB (SndPlayer1ChunkParser and
/// GetDecoderHandle, which 4.04.00 does not have, placed by the emission runs), and the names of the locals are
/// reconstructions (Skate 2's where it has them). The descriptions are the binary's data
/// (BB_runtime.rwaudiocore.obj .data 0x8447C1B8-0x8447C21F, 0x8447D110-0x8447D46F). The 27-entry run-time parameter
/// array sits at the end of the library's .data, apart from the others: the compiler places large aggregate
/// initializers that way, so its position in the file follows the run-time descriptions. The tool-side descriptions
/// are in sndplayer1toolside.cpp (strip103: Skate 2's file list names it; tool-side code goes there).

#include <stddef.h>
#include <string.h>
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"
#if !defined(EA_PLATFORM_XENON)
#include "rw/audio/core/decoders/deceaxma.h"
#endif
#include "rw/audio/core/private/bitgetter.h"
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/core/filesys/stream.h"
#include "../cmn/ibase.h"
#include "../cmn/seektable.h"

namespace rw {
namespace audio {
namespace core {

// Sample header bit fields, most significant bit first (names from rwaudiocore 4.04.00's sndplayerfileformat.h,
// Skate 2 PDB): version, codec, channels - 1, sample rate, play type, loop flag, sample count, then the loop start
// if the loop flag is set, the samples held in RAM for a gigasample, and the loop start's stream offset.
const int SNDPLAYER_VERSION_BITS = 4;
const int SNDPLAYER_CODEC_BITS = 4;
const int SNDPLAYER_NUMCHANNELS_BITS = 6;
const int SNDPLAYER_SAMPLERATE_BITS = 18;
const int SNDPLAYER_PLAYTYPE_BITS = 2;
const int SNDPLAYER_LOOPFLAG_BITS = 1;
const int SNDPLAYER_NUMSAMPLES_BITS = 29;
const int SNDPLAYER_LOOPSTART_BITS = 32;
const int SNDPLAYER_GIGA_RESIDENT_NUMSAMPLES_BITS = 32;
const int SNDPLAYER_STREAM_OFFSET_LOOPSTART_BITS = 32;

// Codec field values (index into sDecoderGuidLut; 4.04.00's SndPlayerCodec, of which 3.02.00 has the first six).
enum
{
    SNDPLAYER_CODEC_XAS_INT = 0,
    SNDPLAYER_CODEC_EALAYER3_INT = 1,
    SNDPLAYER_CODEC_SIGN16BIG_INT = 2,
    SNDPLAYER_CODEC_EAXMA = 3,
    SNDPLAYER_CODEC_XAS1_INT = 4,
    SNDPLAYER_CODEC_EALAYER31_INT = 5
};

// Play type field values (4.04.00's SndPlayerPlayType): all in RAM, all streamed, or a gigasample (the start in
// RAM, the rest streamed).
enum
{
    SNDPLAYER_PLAYTYPE_RAM = 0,
    SNDPLAYER_PLAYTYPE_STREAM = 1,
    SNDPLAYER_PLAYTYPE_GIGASAMPLE = 2
};

// How many copies of a streamed loop PlayHandler queues ahead (the stream plays the loop from its start).
enum
{
    kQueuedLoopCopies = 2
};

/**
  \brief Copies a 32-bit value a byte at a time (the chunk headers in the stream data need not be aligned).
  \param pDst  Where the value goes.
  \param pSrc  Where it is.
*/
static inline void CopyUnaligned32(void *pDst, const void *pSrc)
{
    unsigned char *pDstBytes = static_cast<unsigned char *>(pDst);
    const unsigned char *pSrcBytes = static_cast<const unsigned char *>(pSrc);
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    // The chunk words are big-endian in the data (the console's native order): every use copies between the data
    // and a native value, so a little-endian host reverses the bytes in both directions.
    pDstBytes[0] = pSrcBytes[3];
    pDstBytes[1] = pSrcBytes[2];
    pDstBytes[2] = pSrcBytes[1];
    pDstBytes[3] = pSrcBytes[0];
#else
    pDstBytes[0] = pSrcBytes[0];
    pDstBytes[1] = pSrcBytes[1];
    pDstBytes[2] = pSrcBytes[2];
    pDstBytes[3] = pSrcBytes[3];
#endif
}

/// Decoder GUID of each codec field value.
const SndPlayer1::DecoderIndexToGuidDesc SndPlayer1::sDecoderGuidLut[] =
{
    { 0x58617330 },         // 'Xas0' XasDec
    { 0x454C3330 },         // 'EL30' EaLayer3Dec
    { 0x50364230 },         // 'P6B0' Pcm16BigDec
    { 0x45586D30 },         // 'EXm0' EaXmaDec
    { 0x58617331 },         // 'Xas1' Xas1Dec
    { 0x454C3331 }          // 'EL31' EaLayer31Dec
};

/// Channel configurations: no input, any number of output channels.
ChannelMapPair SndPlayer1::sChannelMaps[] =
{
    { 0, CHANNELMAPVALUE_ANY },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the constructor parameter, the three attributes and the parameters of the six events
/// in event order (PlayParams, IsRequestDoneParams, GetRequestBufferedParams, ModifyStartTimeParams, PlayParams1).
/// The tool-side pointers are filled in by GetPlugInDescToolSide.
ParameterDescRunTime SndPlayer1::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 1.0, 255.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTERTOSTRING, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_GUID, 0.0, 4294967295.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTERTOSTRING, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_GUID, 0.0, 4294967295.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 4194304.0, NULL }
};

/// Run-time descriptions of the events: the number of parameters of each (EventId order).
EventDescRunTime SndPlayer1::sEventDescRunTime[] =
{
    { 7, NULL },            // EVENT_PLAY: PlayParams
    { 0, NULL },            // EVENT_STOP
    { 2, NULL },            // EVENT_ISREQUESTDONE: IsRequestDoneParams
    { 3, NULL },            // EVENT_GETREQUESTBUFFERED: GetRequestBufferedParams
    { 2, NULL },            // EVENT_MODIFYSTARTTIME: ModifyStartTimeParams
    { 9, NULL }             // EVENT_PLAY1: PlayParams1
};

/// Run-time description of the plug-in type.
PlugInDescRunTime SndPlayer1::sPlugInDescRunTime =
{
    "SndPlayer1",
    SndPlayer1::GetSize,
    SndPlayer1::CreateInstance,
    SndPlayer1::PreProcess,
    SndPlayer1::Process,
    SndPlayer1::sChannelMaps,
    SndPlayer1::sParameterDescRunTime,
    SndPlayer1::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    SndPlayer1::GUID,
    PLUGINTYPE_INPUT_SOURCE,
    1,                      // constructor parameters
    ATTRIBUTE_MAX,
    6,                      // events
    0,
    1,                      // any number of output channels
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83161F68
PlugInDescRunTime *SndPlayer1::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Reads the channel count, sample rate and sample count from the header of a sample in RAM.
  \param pRamData   The sample (its header first).
  \param pFileInfo  Receives the values.
*/
// 0x83161F78
void SndPlayer1::GetFileInfo(void *pRamData, SndPlayer1::FileInfo *pFileInfo)
{
    BitGetter bitGetter;
    bitGetter.SetBitBuffer(pRamData);

    bitGetter.GetBits(SNDPLAYER_VERSION_BITS);
    bitGetter.GetBits(SNDPLAYER_CODEC_BITS);
    pFileInfo->numChannels = static_cast<unsigned char>(bitGetter.GetBits(SNDPLAYER_NUMCHANNELS_BITS) + 1);
    pFileInfo->sampleRate = bitGetter.GetBits(SNDPLAYER_SAMPLERATE_BITS);
    bitGetter.GetBits(SNDPLAYER_PLAYTYPE_BITS + SNDPLAYER_LOOPFLAG_BITS);
    pFileInfo->numSamples = bitGetter.GetBits(SNDPLAYER_NUMSAMPLES_BITS);
}

/**
  \brief Stream parse function of the player's stream requests: splits the data into the sample's chunks. Each
  chunk starts with its size, whose top bit marks the last chunk of the request (cleared in the data).
  \param pData           The buffered data, at the start of a chunk.
  \param dataSize        Bytes buffered.
  \param requestId       The stream request (unused).
  \param pParseContext   The player (unused).
  \param pFilterFunc     Chunk filter (unused).
  \param pFilterContext  The filter's context (unused).
  \param pBlockSize      Receives the chunk's size.
  \return                PARSE_RETURN_MORE_DATA_NEEDED until the whole chunk is buffered, then PARSE_RETURN_CHUNK,
                         or PARSE_RETURN_CHUNK_END_REQ for the last chunk.
*/
// 0x83183538
rw::core::filesys::Stream::ParseReturnValue SndPlayer1::SndPlayer1ChunkParser(
    void *pData, unsigned int dataSize,
    rw::core::filesys::Stream::RequestId requestId, void *pParseContext,
    rw::core::filesys::Stream::FILTERFUNC *pFilterFunc,
    void *pFilterContext, unsigned int *pBlockSize)
{
    (void)requestId;
    (void)pParseContext;
    (void)pFilterFunc;
    (void)pFilterContext;

    // A chunk has at least its size and sample count.
    if (dataSize < 8)
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;

    // The data need not be aligned.
    unsigned int chunkSize;
    CopyUnaligned32(&chunkSize, pData);
    unsigned int isLastChunk = chunkSize >> 31;
    chunkSize &= 0x7FFFFFFF;
    if (chunkSize > dataSize)
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;

    *pBlockSize = chunkSize;
    if (isLastChunk == 1)
    {
        CopyUnaligned32(pData, &chunkSize);
        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
    }
    return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
}

/**
  \brief Frees the requests that have completed, in queue order.
*/
// 0x831835C0
void SndPlayer1::RequestCleanup()
{
    while (GetRequestInternal(mNextRequestToFree)->state == REQUESTSTATE_COMPLETE)
    {
        RemoveRequest(mNextRequestToFree);
        mNextRequestToFree = IncrementCircularIndex(mNextRequestToFree, mMaxRequests);
    }
}

/**
  \brief Timer client, run every mixer frame: frees finished feeds and requests, updates the output attributes, and
  starts and feeds the queued requests from the current one on while feed slots are free.
  \param pContext  The player.
*/
// 0x83193AF0
void SndPlayer1::RwacTimerClient(void *pContext, float)
{
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pContext);
    if (pThis->GetVoice()->IsExpelled())
        return;

    pThis->FeedCleanup();
    pThis->RequestCleanup();

    unsigned char requestIndex = pThis->mCurrentRequest;
    RequestInternal *pRequestInternal = pThis->GetRequestInternal(requestIndex);
    bool isActive = pThis->IsRequestActive(pRequestInternal->state);
    pThis->mAttribute[ATTRIBUTE_GETCURRENTREQUEST].f32 = pThis->mCurrentRequestHandle;
    if (!isActive)
    {
        pThis->mAttribute[ATTRIBUTE_GETSAMPLELENGTH].f64 = 0.0;
        pThis->mAttribute[ATTRIBUTE_GETSAMPLEPOSITION].f64 = 0.0;
        return;
    }
    pThis->mAttribute[ATTRIBUTE_GETSAMPLELENGTH].f64 =
        static_cast<double>(pThis->mCurrentRequestNumSamples) / pThis->mCurrentRequestSampleRate;
    pThis->mAttribute[ATTRIBUTE_GETSAMPLEPOSITION].f64 =
        static_cast<double>(pThis->mCurrentRequestSamplesPlayed) / pThis->mCurrentRequestSampleRate;

    // Skip the requests with nothing left to play (a failed request has its sample count cleared).
    while (pRequestInternal->numSamples == 0)
    {
        requestIndex = IncrementCircularIndex(requestIndex, pThis->mMaxRequests);
        pRequestInternal = pThis->GetRequestInternal(requestIndex);
        if (!pThis->IsRequestActive(pRequestInternal->state))
            return;
    }

    while (pThis->IsRequestActive(pRequestInternal->state)
           && pThis->mFeedDesc[pThis->mNextFeedSlotToFill].feedState == FEEDSTATE_FREE)
    {
        RequestExternal *pRequestExternal = &pThis->mpRequestExternal[requestIndex];

        // A streamed request's stream follows the voice's priority.
        if (pRequestExternal->streamHandle)
            pRequestExternal->pStreamPool->SetStreamPriority(pRequestExternal->streamHandle, pThis->GetVoice()->GetPriority());

        if (pRequestInternal->state == REQUESTSTATE_QUEUED)
        {
            if (!pThis->StartRequest(requestIndex))
                return;
            pRequestInternal->state = REQUESTSTATE_FEEDING;

            // An EA XMA request that is to play at once (and is the current one) is moved one mixer frame
            // ahead (presumably the XMA decoder's latency).
            if (pRequestExternal->codec == SNDPLAYER_CODEC_EAXMA && pRequestInternal->startTime == 0.0
                && requestIndex == pThis->mCurrentRequest)
            {
                pRequestInternal->startTime = static_cast<float>(MIXER_FRAME_SIZE) / pThis->GetSystem()->GetSampleRate()
                                              + pThis->GetSystem()->GetTime();
            }
        }

        if (pRequestInternal->state == REQUESTSTATE_FEEDING
            && pThis->mFeedDesc[pThis->mNextFeedSlotToFill].feedState == FEEDSTATE_FREE)
        {
            if (pRequestExternal->numSamplesFed == pRequestInternal->loopStart)
            {
                if (!pThis->HandleLoopStart(requestIndex))
                    return;
                continue;
            }
            if (pRequestExternal->numSamplesFed != pRequestInternal->numSamples)
            {
                if (!pThis->StreamNextChunk(requestIndex, false, false))
                    return;
                continue;
            }

            bool requestCompleted;
            if (!pThis->HandleSampleEnd(requestIndex, &requestCompleted))
                return;
            if (!requestCompleted)
                continue;

            // All fed: go on with the next request.
            pRequestInternal->state = REQUESTSTATE_FEEDCOMPLETE;
        }

        requestIndex = IncrementCircularIndex(requestIndex, pThis->mMaxRequests);
        if (requestIndex == pThis->mCurrentRequest)
            return;
        pRequestInternal = pThis->GetRequestInternal(requestIndex);
    }
}

/**
  \brief Stream-lost callback of the player's streams (StreamPool::AcquireStream) and part of the release: removes
  every request and empties the queue.
  \param pContext  The player.
*/
// 0x83183668
void SndPlayer1::StreamLostCallback(void *pContext)
{
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pContext);
    for (unsigned int requestIndex = 0; requestIndex < pThis->mMaxRequests; ++requestIndex)
    {
        if (pThis->GetRequestInternal(requestIndex)->state != REQUESTSTATE_FREE)
            pThis->RemoveRequest(requestIndex);
    }
    pThis->mCurrentRequest = 0;
    pThis->mNextFreeRequest = 0;
    pThis->mNextRequestToFree = 0;
}

/**
  \brief Gives the size of a player instance: the plug-in, its declick buffer (a sample per output channel) and the
  per-request state of maxRequests requests (one when there are no constructor parameters).
  \param pPlugInConfig  The constructor parameters and output channel count.
  \return               The size in bytes.
*/
// 0x83174F00
unsigned int SndPlayer1::GetSize(PlugInConfig *pPlugInConfig)
{
    unsigned int maxRequests;
    if (pPlugInConfig->pConstructorParams)
        maxRequests = static_cast<unsigned int>(static_cast<ConstructorParams *>(pPlugInConfig->pConstructorParams)->maxRequests);
    else
        maxRequests = 1;

    unsigned int size = sizeof(SndPlayer1);
    LinearAllocAddSize(size, pPlugInConfig->outputChannels * sizeof(float), 8);
    LinearAllocAddSize(size, maxRequests * sizeof(RequestInternal), 8);
    return size;
}

/**
  \brief Frees the feed slots whose chunks the decoder has used up: gives the stream chunk back and takes its bytes
  off the request's buffered count.
*/
// 0x83174F50
void SndPlayer1::FeedCleanup()
{
    for (unsigned int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; ++feedIndex)
    {
        if (mFeedDesc[feedIndex].feedState == FEEDSTATE_DECODECOMPLETED
            && GetRequestInternal(mFeedDesc[feedIndex].requestIndex)->pDecoder->GetSamplesRemaining(mFeedDesc[feedIndex].decoderRequestHandle) == 0)
        {
            mFeedDesc[feedIndex].feedState = FEEDSTATE_FREE;
            if (mFeedDesc[feedIndex].pChunkInfo)
            {
                mpRequestExternal[mFeedDesc[feedIndex].requestIndex].numBytesFed -= mFeedDesc[feedIndex].pChunkInfo->size;
                if (mFeedDesc[feedIndex].pRwCoreStream)
                    mFeedDesc[feedIndex].pRwCoreStream->ReleaseChunk(mFeedDesc[feedIndex].pChunkInfo);
                mFeedDesc[feedIndex].pChunkInfo = NULL;
            }
        }
    }
}

/**
  \brief Takes the next feed slot if it is free.
  \param pSlot  Receives the slot.
  \return       False when the slot is still in use.
*/
// 0x83175048
bool SndPlayer1::GetFeedSlot(int *pSlot)
{
    if (mFeedDesc[mNextFeedSlotToFill].feedState == FEEDSTATE_FREE)
    {
        *pSlot = mNextFeedSlotToFill;
        mNextFeedSlotToFill = IncrementCircularIndex(mNextFeedSlotToFill, MAX_DECODERFEEDS);
        return true;
    }
    return false;
}

/**
  \brief Constructs a player: lays out the declick buffer and the per-request state after the plug-in, allocates
  the request handle counter and the per-request source state, clears the queue, the feed slots and the attributes,
  and registers the timer client.
  \param pPlugIn             The plug-in's memory (GetSize bytes).
  \param pConstructorParams  ConstructorParams, or NULL for one request.
  \return                    False when the allocation failed.
*/
// 0x83193E48
bool SndPlayer1::CreateInstance(PlugIn *pPlugIn, void *pConstructorParams)
{
    unsigned int maxRequests;
    if (pConstructorParams)
        maxRequests = static_cast<unsigned int>(static_cast<ConstructorParams *>(pConstructorParams)->maxRequests);
    else
        maxRequests = 1;

    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pPlugIn);
    Initialize(pThis, offsetof(SndPlayer1, mAttribute));

    unsigned int cursor = reinterpret_cast<unsigned int>(pThis) + sizeof(SndPlayer1);
    float *pDeclickBuffer;
    LinearAlloc(pDeclickBuffer, cursor, pThis->GetOutputChannels() * sizeof(float), 8);
    RequestInternal *pRequestInternal;
    LinearAlloc(pRequestInternal, cursor, maxRequests * sizeof(RequestInternal), 8);
    pThis->mDeclickBufferOffset = static_cast<unsigned short>(reinterpret_cast<unsigned int>(pDeclickBuffer) - reinterpret_cast<unsigned int>(pThis));
    pThis->mRequestInternalOffset = static_cast<unsigned short>(reinterpret_cast<unsigned int>(pRequestInternal) - reinterpret_cast<unsigned int>(pThis));

    // The request handle counter, followed by the per-request source state.
    pThis->mpRequestHandle = static_cast<float *>(pThis->GetSystem()->Alloc(maxRequests * sizeof(RequestExternal) + sizeof(float),
                                                                           "SndPlayer1 RequestHandle and RequestExternal array"));
    if (!pThis->mpRequestHandle)
        return false;
    pThis->mMaxRequests = static_cast<unsigned char>(maxRequests);
    pThis->mpRequestExternal = reinterpret_cast<RequestExternal *>(pThis->mpRequestHandle + 1);

    for (unsigned int requestIndex = 0; requestIndex < maxRequests; ++requestIndex)
        pThis->GetRequestInternal(requestIndex)->state = REQUESTSTATE_FREE;

    pThis->mMaxChannels = pThis->GetOutputChannels();
    pThis->mAttribute[ATTRIBUTE_GETCURRENTREQUEST].f32 = 0.0f;
    pThis->mAttribute[ATTRIBUTE_GETSAMPLELENGTH].f64 = 0.0;
    pThis->mAttribute[ATTRIBUTE_GETSAMPLEPOSITION].f64 = 0.0;
    *pThis->mpRequestHandle = 0.0f;
    pThis->mLastRequestHandleProcessed = 0.0f;
    pThis->mCurrentRequest = 0;
    pThis->mLastRequestHandleSuccessfullyProcessed = 0.0f;
    pThis->mNextRequestToFree = 0;
    pThis->mCurrentRequestHandle = 0.0f;
    pThis->mNextFreeRequest = 0;
    pThis->mCurrentRequestSampleRate = pThis->GetSystem()->GetSampleRate();
    pThis->mCurrentRequestSamplesPlayed = 0;
    pThis->mCurrentRequestNumSamples = 0;
    pThis->mNumDeclickSamples = 0;
    pThis->mDcOffsetsGathered = 0;
    pThis->mPreviousSampleRate = pThis->GetSystem()->GetSampleRate();
    pThis->mNextFeedSlotToFill = 0;
    pThis->mNextFeedSlotToFree = 0;

    for (unsigned int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; ++feedIndex)
    {
        pThis->mFeedDesc[feedIndex].feedState = FEEDSTATE_FREE;
        pThis->mFeedDesc[feedIndex].pChunkInfo = NULL;
    }

    pThis->mTimerClient.SetContext(pThis);
    pThis->mTimerClient.SetCallback(RwacTimerClient);
    pThis->GetSystem()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    return true;
}

/**
  \brief Releases the player: removes every request, the timer client and frees the request arrays.
*/
// 0x831836E0
void SndPlayer1::ReleaseEvent()
{
    StreamLostCallback(this);
    GetSystem()->RemoveTimerClient(&mTimerClient);
    if (mpRequestHandle)
        GetSystem()->Free(mpRequestHandle);
}

/**
  \brief Handles an event (Event): queues a play, stop or start time change for the mixer thread, or answers
  whether a request is done or how much of it is buffered.
  \param event             The event (EventId).
  \param pParameterBuffer  The event's parameters (PlayParams, PlayParams1, IsRequestDoneParams, ...).
*/
// 0x831962C8
void SndPlayer1::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_PLAY || event == EVENT_PLAY1)
    {
        // EVENT_PLAY's parameters are PlayParams1's without the seek.
        PlayParams1 playParams1;
        PlayParams1 *pPlayParams1;
        if (event == EVENT_PLAY)
        {
            PlayParams *pPlayParams = static_cast<PlayParams *>(pParameterBuffer);
            playParams1.startTime = pPlayParams->startTime;
            playParams1.streamFileOffset = pPlayParams->streamFileOffset;
            playParams1.pStreamFilePath = pPlayParams->pStreamFilePath;
            playParams1.expelMode = pPlayParams->expelMode;
            playParams1.pRamData = pPlayParams->pRamData;
            playParams1.requestHandle = pPlayParams->requestHandle;
            playParams1.streamPoolGuid = pPlayParams->streamPoolGuid;
            playParams1.seekTime = 0.0;
            playParams1.pSeekTable = NULL;
            pPlayParams1 = &playParams1;
        }
        else
        {
            pPlayParams1 = static_cast<PlayParams1 *>(pParameterBuffer);
        }

        // Give the request the next handle, 1 to MAX_REQUEST_HANDLE_VALUE.
        *mpRequestHandle += 1.0f;
        if (*mpRequestHandle > static_cast<float>(MAX_REQUEST_HANDLE_VALUE))
            *mpRequestHandle = 1.0f;
        pPlayParams1->requestHandle = *mpRequestHandle;
        if (event == EVENT_PLAY)
            static_cast<PlayParams *>(pParameterBuffer)->requestHandle = *mpRequestHandle;

        // The stream file path is copied after the command.
        unsigned int pathSize = pPlayParams1->pStreamFilePath ? strlen(pPlayParams1->pStreamFilePath) + 1 : 1;
        unsigned int sizeOfCommand = (sizeof(PlayCommand) + pathSize + 3) & ~3;
        PlayCommand *pCommand = static_cast<PlayCommand *>(pSystem->GetCommandSlot(sizeOfCommand));
        pCommand->pObject = this;
        pCommand->handler = PlayHandler;
        pCommand->requestHandle = *mpRequestHandle;
        pCommand->startTime = pPlayParams1->startTime;
        pCommand->streamFileOffset = pPlayParams1->streamFileOffset;
        pCommand->seekTime = pPlayParams1->seekTime;
        pCommand->pRamData = pPlayParams1->pRamData;
        pCommand->pSeekTable = pPlayParams1->pSeekTable;
        pCommand->streamPoolGuid = pPlayParams1->streamPoolGuid;
        pCommand->sizeOfCommand = static_cast<unsigned short>(sizeOfCommand);
        pCommand->expelMode = static_cast<unsigned char>(pPlayParams1->expelMode);

        char *pPath = reinterpret_cast<char *>(pCommand + 1);
        if (pathSize == 1)
            pPath[0] = '\0';
        else
            strcpy(pPath, pPlayParams1->pStreamFilePath);
    }
    else if (event == EVENT_STOP)
    {
        pSystem->SetHandler(StopHandler, this);
    }
    else if (event == EVENT_ISREQUESTDONE)
    {
        IsRequestDoneParams *pParams = static_cast<IsRequestDoneParams *>(pParameterBuffer);
        float currentRequest = mAttribute[ATTRIBUTE_GETCURRENTREQUEST].f32;
        float isRequestDone = 0.0f;
        if (pParams->requestHandle < currentRequest)
        {
            // Handles count up: an earlier request has played.
            isRequestDone = 1.0f;
        }
        else if (pParams->requestHandle == currentRequest
                 || (pParams->requestHandle <= mLastRequestHandleProcessed
                     && pParams->requestHandle > mLastRequestHandleSuccessfullyProcessed))
        {
            // The current request, or one the mixer thread could not queue: done when nothing plays.
            if (mAttribute[ATTRIBUTE_GETSAMPLELENGTH].f64 == 0.0)
                isRequestDone = 1.0f;
        }
        pParams->isRequestDone = isRequestDone;
    }
    else if (event == EVENT_GETREQUESTBUFFERED)
    {
        GetRequestBufferedParams *pParams = static_cast<GetRequestBufferedParams *>(pParameterBuffer);
        for (unsigned int requestIndex = 0; requestIndex < mMaxRequests; ++requestIndex)
        {
            RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
            if (pRequestInternal->requestHandle == pParams->requestHandle && IsRequestActive(pRequestInternal->state))
            {
                RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];
                if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_STREAM || pRequestExternal->playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE)
                {
                    pParams->isFullyBuffered = 0.0f;
                    pParams->streamBytesBuffered = static_cast<float>(pRequestExternal->numBytesFed);
                    if (pRequestExternal->pRwCoreStream)
                    {
                        // Note: compares the request index with the current request handle.
                        int bytesBuffered;
                        if (pRequestInternal->loopStart >= 0
                            && static_cast<float>(requestIndex) == mAttribute[ATTRIBUTE_GETCURRENTREQUEST].f32)
                        {
                            bytesBuffered = pRequestExternal->pRwCoreStream->Gettable();
                        }
                        else
                        {
                            bytesBuffered = pRequestExternal->pRwCoreStream->Gettable(pRequestExternal->streamerRequestId);
                        }
                        pParams->streamBytesBuffered = static_cast<float>(bytesBuffered) + pParams->streamBytesBuffered;

                        if (pRequestExternal->pRwCoreStream->GetRequestState(pRequestExternal->streamerRequestId) != rw::core::filesys::Stream::REQUESTSTATE_COMPLETED
                            && pRequestExternal->pRwCoreStream->GetState() != rw::core::filesys::Stream::STATE_STOPPED)
                        {
                            return;
                        }
                    }
                    pParams->isFullyBuffered = 1.0f;
                    return;
                }
                else if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_RAM)
                {
                    pParams->streamBytesBuffered = 0.0f;
                    pParams->isFullyBuffered = 1.0f;
                    return;
                }
            }
            pParams->streamBytesBuffered = 0.0f;
            pParams->isFullyBuffered = 0.0f;
        }
    }
    else if (event == EVENT_MODIFYSTARTTIME)
    {
        ModifyStartTimeParams *pParams = static_cast<ModifyStartTimeParams *>(pParameterBuffer);
        ModifyStartTimeCommand *pCommand =
            static_cast<ModifyStartTimeCommand *>(pSystem->GetCommandSlot(sizeof(ModifyStartTimeCommand)));
        pCommand->handler = ModifyStartTimeHandler;
        pCommand->pObject = this;
        pCommand->startTime = pParams->newStartTime;
        pCommand->requestHandle = pParams->requestHandle;
    }
}

/**
  \brief Command handler of EVENT_PLAY / EVENT_PLAY1, run by the mixer thread: queues the request in the next free
  slot. Reads the sample header, applies the seek, and for a streamed request acquires a stream from the pool,
  keeps a copy of the file path for the loop and queues the file (and, for a loop, two more reads from the loop
  start). A request that cannot be queued is dropped.
  \param pCommand  The PlayCommand (the stream file path follows it).
  \return          Size of the command.
*/
// 0x83195D90
int SndPlayer1::PlayHandler(Command *pCommand)
{
    PlayCommand *pPlayCommand = static_cast<PlayCommand *>(pCommand);
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pPlayCommand->pObject);
    System *pSystem = pThis->GetSystem();

    pThis->mLastRequestHandleProcessed = pPlayCommand->requestHandle;

    RequestInternal *pRequestInternal = pThis->GetRequestInternal(pThis->mNextFreeRequest);
    if (pRequestInternal->state != REQUESTSTATE_FREE)
        return pPlayCommand->sizeOfCommand;

    RequestExternal *pRequestExternal = &pThis->mpRequestExternal[pThis->mNextFreeRequest];
    pRequestInternal->requestHandle = pPlayCommand->requestHandle;
    pRequestInternal->pDecoder = NULL;
    pRequestInternal->startTime = pPlayCommand->startTime;
    pRequestExternal->streamFileOffset = pPlayCommand->streamFileOffset;
    pRequestExternal->expelMode = pPlayCommand->expelMode;
    pRequestInternal->state = REQUESTSTATE_QUEUED;
    pRequestExternal->numSamplesFed = 0;
    pRequestExternal->numBytesFed = 0;
    pRequestExternal->streamHandle = NULL;
    pRequestExternal->streamerRequestId = 0;
    pRequestExternal->pStreamLoopFileName = NULL;
    pThis->UnpackHeader(pThis->mNextFreeRequest, pPlayCommand->pRamData);

    int seekSample = static_cast<int>(pRequestInternal->sampleRate * pPlayCommand->seekTime);
    seekSample = seekSample > 0 ? seekSample : 0;

    if (pRequestInternal->numSamples > seekSample)
    {
        pThis->SetSeekData(pThis->mNextFreeRequest, pPlayCommand->pSeekTable, seekSample);

        if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_STREAM || pRequestExternal->playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE)
        {
            pRequestExternal->pStreamPool = StreamPool::GetInstance(pPlayCommand->streamPoolGuid);
            pRequestExternal->streamHandle = pRequestExternal->pStreamPool->AcquireStream(pThis->GetVoice()->GetPriority(), StreamLostCallback, pThis);
            if (!pRequestExternal->streamHandle)
            {
                pRequestInternal->numSamples = 0;
                pRequestInternal->state = REQUESTSTATE_FREE;
                return pPlayCommand->sizeOfCommand;
            }
            pRequestExternal->pRwCoreStream = pRequestExternal->pStreamPool->GetRwCoreStream(pRequestExternal->streamHandle);

            // A looping request reopens the file at the loop start, after this command is gone.
            const char *pStreamFilePath = reinterpret_cast<const char *>(pPlayCommand + 1);
            if (pRequestInternal->loopStart >= 0)
            {
                unsigned int pathSize = strlen(pStreamFilePath) + 1;
                pRequestExternal->pStreamLoopFileName = static_cast<char *>(pSystem->Alloc(pathSize, "SndPlayer1 StreamLoopFileName"));
                if (!pRequestExternal->pStreamLoopFileName)
                {
                    pRequestInternal->numSamples = 0;
                    pRequestInternal->state = REQUESTSTATE_FREE;
                    return pPlayCommand->sizeOfCommand;
                }
                MemCpy(pRequestExternal->pStreamLoopFileName, pStreamFilePath, pathSize);
            }

            // Stream from the seek chunk, unless the loop of a gigasample is in RAM.
            bool streamFromSeekChunk = true;
            if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE && pRequestInternal->loopStart >= 0
                && pRequestExternal->gigaSamplesInRam > pRequestInternal->loopStart)
            {
                streamFromSeekChunk = false;
            }
            if (streamFromSeekChunk)
            {
                pRequestExternal->streamerRequestId = pRequestExternal->pRwCoreStream->QueueFile(pStreamFilePath,
                    static_cast<__int64>(pRequestExternal->streamFileOffset) + pRequestExternal->seekChunkOffset,
                    SndPlayer1ChunkParser, pThis);
            }

            // Queue the loop ahead, unless a gigasample holds all of it in RAM.
            if (pRequestInternal->loopStart >= 0)
            {
                bool loopIsStreamed = !(pRequestExternal->playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE
                                        && pRequestExternal->gigaSamplesInRam >= pRequestInternal->numSamples);
                if (loopIsStreamed)
                {
                    for (int copy = 0; copy < kQueuedLoopCopies; ++copy)
                    {
                        int streamerRequestId = pRequestExternal->pRwCoreStream->QueueFile(pStreamFilePath,
                            static_cast<__int64>(pRequestExternal->streamFileOffset + pRequestExternal->loopStartStreamOffset),
                            SndPlayer1ChunkParser, pThis);
                        if (pRequestExternal->streamerRequestId == 0)
                            pRequestExternal->streamerRequestId = streamerRequestId;
                    }
                }
            }
        }

        pRequestInternal->state = REQUESTSTATE_QUEUED;
        pThis->mNextFreeRequest = IncrementCircularIndex(pThis->mNextFreeRequest, pThis->mMaxRequests);
        pThis->mLastRequestHandleSuccessfullyProcessed = pPlayCommand->requestHandle;
        return pPlayCommand->sizeOfCommand;
    }

    // A request that cannot be queued is dropped: it gets no samples and its slot stays free.
    pRequestInternal->numSamples = 0;
    pRequestInternal->state = REQUESTSTATE_FREE;
    return pPlayCommand->sizeOfCommand;
}

/**
  \brief Command handler of EVENT_STOP, run by the mixer thread: removes every request and resets the queue, the
  feed slots and the play position.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83183748
int SndPlayer1::StopHandler(Command *pCommand)
{
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pCommand->pObject);
    for (unsigned int requestIndex = 0; requestIndex < pThis->mMaxRequests; ++requestIndex)
    {
        if (pThis->GetRequestInternal(requestIndex)->state != REQUESTSTATE_FREE)
            pThis->RemoveRequest(requestIndex);
    }
    pThis->mCurrentRequest = 0;
    pThis->mNextFreeRequest = 0;
    pThis->mNextRequestToFree = 0;
    pThis->mCurrentRequestSamplesPlayed = 0;
    pThis->mCurrentRequestNumSamples = 0;
    pThis->mNextFeedSlotToFill = 0;
    pThis->mNextFeedSlotToFree = 0;
    // Process fades the output out over this many samples.
    pThis->mNumDeclickSamples = 16;
    return sizeof(Command);
}

/**
  \brief Command handler of EVENT_MODIFYSTARTTIME, run by the mixer thread: moves the start time of a request
  that has not started yet.
  \param pCommand  The ModifyStartTimeCommand.
  \return          Size of the command.
*/
// 0x83175098
int SndPlayer1::ModifyStartTimeHandler(Command *pCommand)
{
    ModifyStartTimeCommand *pModifyStartTimeCommand = static_cast<ModifyStartTimeCommand *>(pCommand);
    SndPlayer1 *pThis = static_cast<SndPlayer1 *>(pModifyStartTimeCommand->pObject);
    for (unsigned int requestIndex = 0; requestIndex < pThis->mMaxRequests; ++requestIndex)
    {
        RequestInternal *pRequestInternal = pThis->GetRequestInternal(requestIndex);
        if (pRequestInternal->requestHandle == pModifyStartTimeCommand->requestHandle && pThis->IsRequestActive(pRequestInternal->state))
        {
            if (pRequestInternal->startTime > pThis->GetSystem()->GetTime())
                pRequestInternal->startTime = pModifyStartTimeCommand->startTime;
            break;
        }
    }
    return sizeof(ModifyStartTimeCommand);
}

/**
  \brief Takes the next chunk the request's stream has buffered and feeds it to the decoder in the next feed slot.
  \param requestIndex   The request.
  \param resetDecoder   True to start a new decoder feed.
  \param isSeeking      True for the seek chunk (SubmitChunk).
  \return               False when no chunk or no feed slot was available, or the stream request failed.
*/
// 0x8318C7C8
bool SndPlayer1::StreamNextChunk(unsigned int requestIndex, bool resetDecoder, bool isSeeking)
{
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];

    if (pRequestInternal->state == REQUESTSTATE_QUEUED && pRequestExternal->streamerRequestId != 0
        && pRequestExternal->pRwCoreStream->GetRequestState(pRequestExternal->streamerRequestId) == rw::core::filesys::Stream::REQUESTSTATE_FREE)
    {
        // A queued request whose stream request is gone gets nothing to play.
        pRequestInternal->numSamples = 0;
    }
    else
    {
        rw::core::filesys::Stream::ChunkInfo *pChunkInfo = pRequestExternal->pRwCoreStream->GetChunk();
        if (pChunkInfo)
        {
            int slot;
            bool gotSlot = GetFeedSlot(&slot);
            pRequestExternal->numBytesFed += pChunkInfo->size;
            if (gotSlot)
            {
                pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
                mFeedDesc[slot].pChunkInfo = pChunkInfo;
                SubmitChunk(static_cast<char *>(pChunkInfo->pData), requestIndex, resetDecoder, isSeeking);
                return true;
            }
        }
    }
    return false;
}

/**
  \brief Feeds one chunk of sample data (its size, its sample count, then the coded data) to the request's decoder
  through the feed slot pRequestExternal->feedSlotLatest.
  \param pChunk        The chunk.
  \param requestIndex  The request.
  \param resetDecoder  True to start a new decoder feed (FEEDTYPE_NEW).
  \param isSeeking     True for the seek chunk: the decoder skips the request's decoder skip, with the seek data.
  \return              The next chunk.
*/
// 0x831837D8
char *SndPlayer1::SubmitChunk(char *pChunk, unsigned int requestIndex, bool resetDecoder, bool isSeeking)
{
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);

    // The chunk need not be aligned.
    int numBytes;
    int numSamples;
    CopyUnaligned32(&numBytes, pChunk);
    CopyUnaligned32(&numSamples, pChunk + 4);

    SndPlayer1FeedDesc *pFeedDesc = &mFeedDesc[pRequestExternal->feedSlotLatest];
    pFeedDesc->feedState = FEEDSTATE_FED;
    pFeedDesc->requestIndex = static_cast<unsigned char>(requestIndex);
    pFeedDesc->chunkSamplesPlayed = 0;
    pFeedDesc->pRwCoreStream = pRequestExternal->pRwCoreStream;

#if !defined(EA_PLATFORM_XENON)
    // The software EA-XMA decoder needs the sound's sample rate (the hardware read it from the stream).
    if (pRequestExternal->codec == SNDPLAYER_CODEC_EAXMA)
        EaXmaDec::NoteFeedSampleRate(pRequestInternal->pDecoder, pChunk + 8, static_cast<int>(pRequestInternal->sampleRate));
#endif

    if (!isSeeking)
    {
        pFeedDesc->decoderRequestHandle = pRequestInternal->pDecoder->Feed(pChunk + 8, numSamples,
            resetDecoder ? Decoder::FEEDTYPE_NEW : Decoder::FEEDTYPE_CONTINUE, 0, NULL, 0);
    }
    else
    {
        pFeedDesc->chunkSamplesPlayed = pRequestInternal->decoderSkip;
        pFeedDesc->decoderRequestHandle = pRequestInternal->pDecoder->Feed(pChunk + 8, numSamples,
            resetDecoder ? Decoder::FEEDTYPE_NEW : Decoder::FEEDTYPE_CONTINUE, pRequestInternal->decoderSkip,
            pRequestExternal->pSeekData, pRequestExternal->seekDataVersion);
    }

    pRequestExternal->numSamplesFed += numSamples;
    return pChunk + numBytes;
}

/**
  \brief Finds the decoder type of a codec field value.
  \param pDecoderRegistry  The system's decoder registry.
  \param codec             The codec field value (index into sDecoderGuidLut).
  \return                  The decoder handle, NULL when that decoder is not registered.
*/
// 0x83162010
void *SndPlayer1::GetDecoderHandle(DecoderRegistry *pDecoderRegistry, int codec)
{
    return pDecoderRegistry->GetDecoderHandle(sDecoderGuidLut[codec].guid);
}

/**
  \brief Reads a sample header into the request's state: codec, channels, sample rate, play type, sample count and
  the loop, and sets the sample data to follow the header.
  \param requestIndex   The request.
  \param pPackedHeader  The header.
*/
// 0x83162050
void SndPlayer1::UnpackHeader(unsigned int requestIndex, void *pPackedHeader)
{
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];
    BitGetter bitGetter;
    bitGetter.SetBitBuffer(pPackedHeader);

    bitGetter.GetBits(SNDPLAYER_VERSION_BITS);
    pRequestExternal->codec = static_cast<unsigned char>(bitGetter.GetBits(SNDPLAYER_CODEC_BITS));
    pRequestInternal->numChannels = static_cast<unsigned char>(bitGetter.GetBits(SNDPLAYER_NUMCHANNELS_BITS) + 1);
    pRequestInternal->sampleRate = static_cast<float>(bitGetter.GetBits(SNDPLAYER_SAMPLERATE_BITS));
    pRequestExternal->playType = static_cast<unsigned char>(bitGetter.GetBits(SNDPLAYER_PLAYTYPE_BITS));
    unsigned char hasLoop = static_cast<unsigned char>(bitGetter.GetBits(SNDPLAYER_LOOPFLAG_BITS));
    pRequestInternal->numSamples = bitGetter.GetBits(SNDPLAYER_NUMSAMPLES_BITS);
    if (hasLoop)
        pRequestInternal->loopStart = bitGetter.GetBits(SNDPLAYER_LOOPSTART_BITS);
    else
        pRequestInternal->loopStart = -1;

    unsigned char playType = pRequestExternal->playType;
    if (playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE)
        pRequestExternal->gigaSamplesInRam = bitGetter.GetBits(SNDPLAYER_GIGA_RESIDENT_NUMSAMPLES_BITS);

    // The loop start's offset in the stream, when the loop is streamed.
    if (hasLoop)
    {
        if (playType == SNDPLAYER_PLAYTYPE_STREAM
            || (playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE && pRequestInternal->loopStart >= pRequestExternal->gigaSamplesInRam))
        {
            pRequestExternal->loopStartStreamOffset = bitGetter.GetBits(SNDPLAYER_STREAM_OFFSET_LOOPSTART_BITS);
        }
        else
        {
            pRequestExternal->loopStartStreamOffset = 0;
        }
    }

    pRequestExternal->pSampleData = static_cast<char *>(pPackedHeader) + bitGetter.GetBitPosition() / 8;
}

/**
  \brief Sets where a request starts: with a seek table and a sample past the start, the seek chunk and the
  stream, decoder and player skips the seek table gives for the sample; else the start of the sample.
  \param requestIndex  The request.
  \param pSeekTable    The sample's seek table, or NULL.
  \param seekSample    The sample to start at.
*/
// 0x831958F8
void SndPlayer1::SetSeekData(unsigned int requestIndex, void *pSeekTable, int seekSample)
{
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];

    if (seekSample > 0 && pSeekTable)
    {
        SeekTableParser seekTableParser;
        seekTableParser.Parse(pSeekTable, seekSample);
        int decoderSkip = seekTableParser.GetDecoderSkip();
        int streamSkip = seekTableParser.GetStreamSkip();
        int playerSkip = seekTableParser.GetPlayerSkip();
        unsigned int seekChunkOffset = seekTableParser.GetChunkOffset();
        void *pSeekData = seekTableParser.GetSeekData();
        int seekDataVersion = seekTableParser.GetSeekDataVersion();
        bool seekChunkIsNewFeed = seekTableParser.IsNewFeedChunk();
        pRequestInternal->decoderSkip = decoderSkip;
        pRequestInternal->streamSkip = streamSkip;
        pRequestExternal->playerSkip = playerSkip;
        pRequestExternal->seekChunkOffset = seekChunkOffset;
        pRequestExternal->pSeekData = pSeekData;
        pRequestExternal->seekDataVersion = seekDataVersion;
        pRequestExternal->seekChunkIsNewFeed = seekChunkIsNewFeed;
        pRequestInternal->playerSkipRemaining = 0;
        // The samples before the seek chunk count as fed.
        pRequestExternal->numSamplesFed = pRequestInternal->streamSkip;
    }
    else
    {
        pRequestInternal->decoderSkip = 0;
        pRequestExternal->playerSkip = 0;
        pRequestExternal->seekChunkOffset = 0;
        pRequestExternal->pSeekData = NULL;
        pRequestExternal->seekChunkIsNewFeed = true;
        pRequestInternal->playerSkipRemaining = 0;
        pRequestInternal->streamSkip = 0;
    }
}

/**
  \brief Feeds the loop start after the request's data up to it was fed: in RAM it resubmits from there (keeping
  the chunk as the loop start), streamed it takes the next chunk.
  \param requestIndex  The request.
  \return              False when nothing could be fed yet.
*/
// 0x8318C8F8
bool SndPlayer1::HandleLoopStart(unsigned int requestIndex)
{
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);

    if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_RAM)
    {
        pRequestExternal->pLoopStartChunk = pRequestExternal->pNextChunk;
        int slot;
        GetFeedSlot(&slot);
        pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
        pRequestExternal->pNextChunk = SubmitChunk(pRequestExternal->pNextChunk, requestIndex, true, false);
    }
    else if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_STREAM)
    {
        if (!StreamNextChunk(requestIndex, true, false))
            return false;
    }
    else if (pRequestInternal->loopStart < pRequestExternal->gigaSamplesInRam)
    {
        // A gigasample's loop start in its RAM part.
        pRequestExternal->pLoopStartChunk = pRequestExternal->pNextChunk;
        int slot;
        GetFeedSlot(&slot);
        pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
        pRequestExternal->pNextChunk = SubmitChunk(pRequestExternal->pNextChunk, requestIndex, true, false);
    }
    else
    {
        if (!StreamNextChunk(requestIndex, true, false))
            return false;
    }
    return true;
}

/**
  \brief Handles the end of a request's data: a request without a loop is complete, one with a loop restarts at the
  loop start (from RAM, or by queueing the file again from the loop's stream offset).
  \param requestIndex      The request.
  \param requestCompleted  Receives true when the request has no loop.
  \return                  False when the loop could not be fed yet.
*/
// 0x8318CA70
bool SndPlayer1::HandleSampleEnd(unsigned int requestIndex, bool *requestCompleted)
{
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];

    if (pRequestInternal->loopStart >= 0)
    {
        *requestCompleted = false;

        if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_RAM)
        {
            if (pRequestInternal->loopStart == 0)
                pRequestExternal->pLoopStartChunk = pRequestExternal->pSampleData;
            int slot;
            GetFeedSlot(&slot);
            pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
            pRequestExternal->numSamplesFed = pRequestInternal->loopStart;
            pRequestExternal->pNextChunk = SubmitChunk(pRequestExternal->pLoopStartChunk, requestIndex, true, false);
        }
        else if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_STREAM)
        {
            pRequestExternal->pRwCoreStream->QueueFile(pRequestExternal->pStreamLoopFileName,
                static_cast<__int64>(pRequestExternal->streamFileOffset + pRequestExternal->loopStartStreamOffset),
                SndPlayer1ChunkParser, this);
            pRequestExternal->numSamplesFed = pRequestInternal->loopStart;
            if (!StreamNextChunk(requestIndex, true, false))
                return false;
        }
        else
        {
            // Gigasample: the loop starts in the RAM part or in the stream.
            pRequestExternal->numSamplesFed = pRequestInternal->loopStart;
            if (pRequestInternal->loopStart < pRequestExternal->gigaSamplesInRam)
            {
                if (pRequestInternal->loopStart == 0)
                    pRequestExternal->pLoopStartChunk = pRequestExternal->pSampleData;
                int slot;
                GetFeedSlot(&slot);
                pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
                pRequestExternal->pNextChunk = SubmitChunk(pRequestExternal->pLoopStartChunk, requestIndex, true, false);
            }
            bool hasStreamedPart = pRequestExternal->gigaSamplesInRam < pRequestInternal->numSamples;
            if (hasStreamedPart)
            {
                pRequestExternal->pRwCoreStream->QueueFile(pRequestExternal->pStreamLoopFileName,
                    static_cast<__int64>(pRequestExternal->streamFileOffset + pRequestExternal->loopStartStreamOffset),
                    SndPlayer1ChunkParser, this);
                if (pRequestInternal->loopStart >= pRequestExternal->gigaSamplesInRam)
                {
                    if (!StreamNextChunk(requestIndex, true, false))
                        return false;
                }
            }
        }
    }
    else
    {
        *requestCompleted = true;
    }
    return true;
}

/**
  \brief Starts a queued request: creates its decoder (from the codec's decoder type) and feeds its first chunk,
  the seek chunk when it seeks.
  \param requestIndex  The request.
  \return              False when the decoder could not be created or nothing could be fed.
*/
// 0x8318CCE8
bool SndPlayer1::StartRequest(unsigned int requestIndex)
{
    System *pSystem = GetSystem();
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];

    pSystem->Lock();

    DecoderRegistry *pDecoderRegistry = GetSystem()->GetDecoderRegistry();
    pRequestInternal->pDecoder = pDecoderRegistry->DecoderFactory(GetDecoderHandle(pDecoderRegistry, pRequestExternal->codec),
                                                                  pRequestInternal->numChannels, MAX_DECODERFEEDS, GetSystem());
    if (pRequestInternal->pDecoder)
    {
        pRequestInternal->decoderInstanceSize = static_cast<unsigned short>(pRequestInternal->pDecoder->GetInstanceSize());
        bool isSeeking = pRequestInternal->streamSkip != 0 || pRequestInternal->decoderSkip != 0 || pRequestExternal->playerSkip != 0;

        if (pRequestExternal->playType == SNDPLAYER_PLAYTYPE_RAM || pRequestExternal->playType == SNDPLAYER_PLAYTYPE_GIGASAMPLE)
        {
            int slot;
            GetFeedSlot(&slot);
            pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
            pRequestExternal->pNextChunk = SubmitChunk(pRequestExternal->pSampleData + pRequestExternal->seekChunkOffset, requestIndex,
                                                       pRequestExternal->seekChunkIsNewFeed, isSeeking);
        }
        else if (!StreamNextChunk(requestIndex, pRequestExternal->seekChunkIsNewFeed, isSeeking))
        {
            if (pRequestInternal->pDecoder)
            {
                pRequestInternal->pDecoder->Release();
                pRequestInternal->pDecoder = NULL;
            }
            pSystem->Unlock();
            return false;
        }

        pSystem->Unlock();
        return true;
    }

    pSystem->Unlock();
    return false;
}

/**
  \brief Removes a request: releases its decoder, frees its feed slots and stream chunks, gives its stream back to
  the pool, frees the loop file name, and expels the voice after the decay when the request asked for it.
  \param requestIndex  The request.
*/
// 0x83175130
void SndPlayer1::RemoveRequest(unsigned int requestIndex)
{
    RequestInternal *pRequestInternal = GetRequestInternal(requestIndex);
    RequestExternal *pRequestExternal = &mpRequestExternal[requestIndex];
    System *pSystem = GetSystem();

    if (pRequestInternal->pDecoder)
    {
        pRequestInternal->pDecoder->Release();
        pRequestInternal->pDecoder = NULL;
    }

    for (unsigned int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; ++feedIndex)
    {
        SndPlayer1FeedDesc *pFeedDesc = &mFeedDesc[feedIndex];
        if (pFeedDesc->requestIndex != requestIndex)
            continue;

        pFeedDesc->feedState = FEEDSTATE_FREE;
        if (pFeedDesc->pChunkInfo)
        {
            pRequestExternal->numBytesFed -= pFeedDesc->pChunkInfo->size;
            if (pRequestExternal->streamHandle)
                pRequestExternal->pRwCoreStream->ReleaseChunk(pFeedDesc->pChunkInfo);
            pFeedDesc->pChunkInfo = NULL;
        }
    }

    if (pRequestExternal->streamHandle)
    {
        pSystem->Lock();
        pRequestExternal->pStreamPool->ReleaseStream(pRequestExternal->streamHandle);
        pSystem->Unlock();
    }

    if (pRequestExternal->pStreamLoopFileName)
        pSystem->Free(pRequestExternal->pStreamLoopFileName);

    pRequestInternal->state = REQUESTSTATE_FREE;
    if (pRequestExternal->expelMode == EXPELMODE_DIE)
        ExpelAfterDecay();
}

} // namespace core
} // namespace audio
} // namespace rw
