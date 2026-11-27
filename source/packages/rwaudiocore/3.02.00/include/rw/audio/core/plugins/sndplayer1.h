// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SndPlayer1, the sample player plug-in: plays queued requests from RAM or streamed from file through the registered decoders.

#ifndef RW_AUDIO_CORE_PLUGINS_SNDPLAYER1_H
#define RW_AUDIO_CORE_PLUGINS_SNDPLAYER1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"
#include "rw/core/filesys/stream.h"

namespace rw {
namespace audio {
namespace core {

class Decoder;
class DecoderRegistry;
class Mixer;
class StreamPool;

/// Sample player plug-in. EVENT_PLAY / EVENT_PLAY1 (PlayParams, PlayParams1 with a seek time and seek table) queue
/// a request to play a sample from RAM (pRamData) or streamed from a file through a StreamPool; requests play one
/// after the other (up to ConstructorParams::maxRequests queued), each through the decoder its header's codec
/// selects, fed chunk by chunk through the mFeedDesc slots. EVENT_STOP, EVENT_ISREQUESTDONE,
/// EVENT_GETREQUESTBUFFERED and EVENT_MODIFYSTARTTIME query and control requests; the attributes give the current
/// request, its sample position and its length. The nested types are its parameters, the commands it queues to
/// the mixer thread and its per-request and per-feed state.
class SndPlayer1 : public PlugIn
{
public:
    struct ConstructorParams
    {
        float maxRequests;
    };

    enum Attribute
    {
        ATTRIBUTE_GETCURRENTREQUEST = 0,
        ATTRIBUTE_GETSAMPLEPOSITION = 1,
        ATTRIBUTE_GETSAMPLELENGTH = 2,
        ATTRIBUTE_MAX = 3,
    };

    enum EventId
    {
        EVENT_PLAY = 0,
        EVENT_STOP = 1,
        EVENT_ISREQUESTDONE = 2,
        EVENT_GETREQUESTBUFFERED = 3,
        EVENT_MODIFYSTARTTIME = 4,
        EVENT_PLAY1 = 5,
    };

    enum ExpelMode
    {
        EXPELMODE_LIVE = 0,
        EXPELMODE_DIE = 1,
        EXPELMODE_MAX = 2,
    };

    struct PlayParams
    {
        double startTime;
        double streamFileOffset;
        const char *pStreamFilePath;
        void *pRamData;
        unsigned int streamPoolGuid;
        float expelMode;
        float requestHandle;
    };

    struct PlayParams1
    {
        double startTime;
        double streamFileOffset;
        double seekTime;
        const char *pStreamFilePath;
        void *pRamData;
        void *pSeekTable;
        unsigned int streamPoolGuid;
        float expelMode;
        float requestHandle;
    };

    enum Boolean
    {
        BOOLEAN_FALSE = 0,
        BOOLEAN_TRUE = 1,
        BOOLEAN_MAX = 2,
    };

    struct IsRequestDoneParams
    {
        float requestHandle;
        float isRequestDone;
    };

    struct GetRequestBufferedParams
    {
        float requestHandle;
        float streamBytesBuffered;
        float isFullyBuffered;
    };

    struct ModifyStartTimeParams
    {
        double newStartTime;
        float requestHandle;
    };

    /// What GetFileInfo reads from the header of a sample in RAM.
    struct FileInfo
    {
        unsigned char numChannels;
        int sampleRate;
        int numSamples;
    };

    enum RequestState
    {
        REQUESTSTATE_FREE = 0,
        REQUESTSTATE_QUEUED = 1,
        REQUESTSTATE_FEEDING = 2,
        REQUESTSTATE_FEEDCOMPLETE = 3,
        REQUESTSTATE_COMPLETE = 4,
    };

    enum FeedState
    {
        FEEDSTATE_FREE = 0,
        FEEDSTATE_FED = 1,
        FEEDSTATE_DECODECOMPLETED = 2,
    };

    struct PlayCommand : public Command
    {
        double startTime;
        double streamFileOffset;
        double seekTime;
        unsigned int streamPoolGuid;
        void *pRamData;
        void *pSeekTable;
        unsigned short sizeOfCommand;
        unsigned char expelMode;
        char pad;
        float requestHandle;
    };

    struct ModifyStartTimeCommand : public Command
    {
        double startTime;
        float requestHandle;
    };

    /// Decoder GUID of each codec index a sample header can name (sDecoderGuidLut). The PDB (the game's view of
    /// this header) has pName; the prebuilt library's table has 4-byte entries, guid only (indexed with a stride
    /// of 4 at 0x83162020 and 0x8318CD90; Skate It's 4.04.00 library: 4 bytes too), so the library was built
    /// without it (RWAUDIOCORE_LIBRARY: a reconstructed switch name, set for the library sources in
    /// pkgflags.json).
    struct DecoderIndexToGuidDesc
    {
        unsigned int guid;
#if !defined RWAUDIOCORE_LIBRARY
        const char *pName;
#endif
    };

    /// Per-request state the mixer thread uses; an array of mMaxRequests sits at mRequestInternalOffset in the
    /// instance (see GetRequestInternal).
    struct RequestInternal
    {
        double startTime;
        Decoder *pDecoder;
        float requestHandle;
        float sampleRate;
        int numSamples;
        int loopStart;
        int playerSkipRemaining;
        int decoderSkip;
        int streamSkip;
        unsigned short decoderInstanceSize;
        unsigned char state;
        unsigned char numChannels;
    };

    /// Per-request source and streaming state (array at mpRequestExternal).
    struct RequestExternal
    {
        double streamFileOffset;
        char *pSampleData;
        int loopStartStreamOffset;
        int gigaSamplesInRam;
        int numSamplesFed;
        int numBytesFed;
        char *pStreamLoopFileName;
        StreamPool *pStreamPool;
        void *streamHandle;
        rw::core::filesys::Stream *pRwCoreStream;
        int streamerRequestId;
        unsigned char codec;
        unsigned char playType;
        unsigned char feedSlotLatest;
        unsigned char expelMode;
        char *pNextChunk;
        char *pLoopStartChunk;
        void *pSeekData;
        int playerSkip;
        unsigned int seekChunkOffset;
        int seekDataVersion;
        bool seekChunkIsNewFeed;
    };

    /// One decoder feed slot: the stream chunk handed to the decoder, its request and decode state.
    struct SndPlayer1FeedDesc
    {
        rw::core::filesys::Stream::ChunkInfo *pChunkInfo;
        rw::core::filesys::Stream *pRwCoreStream;
        int chunkSamplesPlayed;
        unsigned char decoderRequestHandle;
        unsigned char feedState;
        unsigned char requestIndex;
    };

    static const unsigned int GUID = ((static_cast<int>('S') << 24) | (static_cast<int>('n') << 16) | (static_cast<int>('P') << 8) | static_cast<int>('1'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    // Initialized in-class as in the 2.11.00 reference (the Skate 1 map has both emitted by the game's codegen.obj).
    static const int MAX_REQUEST_HANDLE_VALUE = 1 << (24 - 2);
    static const unsigned char MAX_DECODERFEEDS = 20;
    static const SndPlayer1::DecoderIndexToGuidDesc sDecoderGuidLut[];
    PlugIn::Attribute_t mAttribute[3];
    TimerClient mTimerClient;
    SndPlayer1::RequestExternal *mpRequestExternal;
    SndPlayer1::SndPlayer1FeedDesc mFeedDesc[20];
    Decoder *mpLoadedDecoder;
    float mCurrentRequestHandle;
    float mCurrentRequestSampleRate;
    int mCurrentRequestSamplesPlayed;
    int mCurrentRequestNumSamples;
    float *mpRequestHandle;
    float mLastRequestHandleProcessed;
    float mLastRequestHandleSuccessfullyProcessed;
    float mPreviousSampleRate;
    unsigned short mSamplesRequested;
    unsigned short mDeclickBufferOffset;
    unsigned short mRequestInternalOffset;
    unsigned char mMaxChannels;
    unsigned char mNextFreeRequest;
    unsigned char mNextRequestToFree;
    unsigned char mCurrentRequest;
    unsigned char mMaxRequests;
    unsigned char mDcOffsetsGathered;
    unsigned char mNumDeclickSamples;
    unsigned char mNextFeedSlotToFill;
    unsigned char mNextFeedSlotToFree;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

    static void GetFileInfo(void *pRamData, SndPlayer1::FileInfo *pFileInfo);

private:
    static void RwacTimerClient(void *pContext, float timeToNextCall);

    static unsigned int GetSize(PlugInConfig *pPlugInConfig);

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static int PreProcess(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity, int outputSamplesRequested);

    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    virtual void EventEvent(int event, void *pParameterBuffer);

    static int PlayHandler(Command *pCommand);

    static int StopHandler(Command *pCommand);

    static int ModifyStartTimeHandler(Command *pCommand);

    static rw::core::filesys::Stream::ParseReturnValue SndPlayer1ChunkParser(
        void *pData, unsigned int dataSize,
        rw::core::filesys::Stream::RequestId reqid, void *pParseContext,
        rw::core::filesys::Stream::FILTERFUNC *pFilterFunc,
        void *pFilterContext, unsigned int *pBlockSize);

    static void StreamLostCallback(void *pContext);

    // 0x83128860
    SndPlayer1::RequestInternal *GetRequestInternal(unsigned int index)
    {
        RequestInternal *pArray = reinterpret_cast<RequestInternal *>(reinterpret_cast<uintptr_t>(this) + mRequestInternalOffset);
        return &pArray[index];
    }

    // 0x83128880
    float *GetDeclickBuffer()
    {
        return reinterpret_cast<float *>(reinterpret_cast<uintptr_t>(this) + mDeclickBufferOffset);
    }

    void *GetDecoderHandle(DecoderRegistry *pDecoderRegistry, int codec);

    bool StreamNextChunk(unsigned int requestIndex, bool resetDecoder, bool isSeekChunk);

    char *SubmitChunk(char *pChunk, unsigned int requestIndex, bool resetDecoder, bool isSeekChunk);

    void UnpackHeader(unsigned int requestIndex, void *pPackedHeader);

    bool HandleLoopStart(unsigned int requestIndex);

    bool HandleSampleEnd(unsigned int requestIndex, bool *requestCompleted);

    bool StartRequest(unsigned int requestIndex);

    void RemoveRequest(unsigned int requestIndex);

    void SetSeekData(unsigned int requestIndex, void *pSeekTable, int seekSample);

    BufferStatus Declick(Mixer *pMixer);

    bool WaitForStartTime(Mixer *pMixer, double startTime, unsigned int *pSilentSamples);

    // 0x83128890
    bool IsRequestActive(unsigned char inputState)
    {
        RequestState state = static_cast<RequestState>(inputState);
        if ((state == REQUESTSTATE_COMPLETE) || (state == REQUESTSTATE_FREE))
            return false;
        return true;
    }

    void FeedCleanup();

    void RequestCleanup();

    bool GetFeedSlot(int *pSlot);

    void AdvanceCurrentRequest();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_SNDPLAYER1_H
