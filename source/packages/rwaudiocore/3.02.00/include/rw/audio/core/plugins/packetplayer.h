// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore types: the packet player plug-in and, in one header, the plug-in and parameter descriptions and
/// timers the library declares (the MPEG layer 3 core is in private/mpegcommon.h, the decoders in decoders/*.h,
/// the encoders in encoders/*.h, Profiler in profiler.h, Allpass in private/allpass.h; all included at the end).

#ifndef RW_AUDIO_CORE_PLUGINS_PACKETPLAYER_H
#define RW_AUDIO_CORE_PLUGINS_PACKETPLAYER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/base.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/encoder.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/linklist.h"
#include "rw/audio/core/private/collection.h"
#include "rw/audio/core/private/pbase.h"

struct IXMAContext;

namespace EA {
namespace Thread {

class Mutex;

} // namespace Thread
} // namespace EA

namespace rw {
namespace audio {
namespace core {

class Dac;
class DecoderRegistry;
class Mixer;
class SampleBuffer;
class SubMix;
class System;
class Voice;
struct EnumMemberDesc;
struct EventDescToolSide;
struct ParameterDescRunTime;
struct ParameterDescToolSide;
struct PlugInDescToolSide;
struct VoiceListNode;

/// One input/output channel count pair a plug-in supports (ChannelMapValue wildcards allowed); a list of them
/// ends with CHANNELMAPVALUE_TERMINATOR.
struct ChannelMapPair
{
    signed char input;
    signed char output;
};

/// Wildcard channel counts of a ChannelMapPair.
enum ChannelMapValue
{
    CHANNELMAPVALUE_ANY = -2,
    CHANNELMAPVALUE_STANDARD = -3,
    CHANNELMAPVALUE_SAMEASINPUT = -4,
    CHANNELMAPVALUE_TERMINATOR = -1,
};

/// A block of data: pointer and size.
struct DataDescriptor
{
    void *pData;
    int size;

    // 0x831287B8
    DataDescriptor()
        : pData(0),
          size(0)
    {
    }
};

/// Registration record of a decoder type: instance size and event callbacks, GUID and largest block size.
struct DecoderDesc
{
    unsigned int (*pGetSize)(unsigned int, unsigned int *);
    bool (*pCreateInstanceEvent)(Decoder *);
    void (*pReleaseEvent)(Decoder *);
    int (*pDecodeEvent)(Decoder *, SampleBuffer *, int);
    void *listNode;
    unsigned int guid;
    unsigned short maxBlockSize;
};

/// Standalone decoder for application code: feeds encoded data to a Decoder and decodes into 16-bit or float buffers.
class DecoderExtended
{
    Decoder *mpDecoder;
    SampleBuffer *mpSampleBuffer;
    void *mpSampleBufferStorage;

public:
    int GetSamplesRemaining(unsigned char);

    unsigned char Feed(void *pSrc, int numSamples, Decoder::FeedType feedType);

    // Array parameters (mangled Q), declared in the 2.11.00 reference's order (the PDB lists overloads reversed).
    int Decode(float *pDst[], int numSamples);

    int Decode(float *pDecodedSample, int numSamples);

    int Decode(short *pDecodedSample, int numSamples);

    int Decode(short *pDecodedSample[], int numSamples);

    void Release();

private:
    friend class DecoderRegistry;

    static DecoderExtended *CreateInstance(System *pSystem, unsigned int numChannels);

    ~DecoderExtended();

    // 0x83128178
    void SetDecoder(Decoder *decoder)
    {
        mpDecoder = decoder;
    }

    Decoder *GetDecoder();

    static void TranslateF32ToS16(void *pSrc, void *pDst, int numSamples);
};

/// A callback the TimerManager calls at one stage of each mixer frame.
class TimerClient
{
public:
    enum TimerStage
    {
        STAGE_BEFORE_EVENTS = 0,
        STAGE_BEFORE_PROCESS = 1,
        STAGE_AFTER_PROCESS = 2,
        STAGE_MAX = 3,
        STAGE_NONE = 4,
    };

    typedef void (*CallBackFunc)(void *, float);
private:
    friend class TimerManager;

    Collection::ItemHandle mItemHandle;
    void (*mpCallback)(void *, float);
    void *mpContext;
    TimerClient::TimerStage mStage;

public:
    TimerClient();

    ~TimerClient();

    // 0x83127A88
    void SetCallback(CallBackFunc f)
    {
        mpCallback = f;
    }

    // 0x83127A90
    void SetContext(void *pContext)
    {
        mpContext = pContext;
    }
};

/// Tool-side description of an enumerated plug-in parameter and its members.
struct EnumDesc
{
    char *name;
    char *help;
    int numMembers;
    EnumMemberDesc *pEnumMemberDesc;
};

/// One member of an enumerated plug-in parameter.
struct EnumMemberDesc
{
    char *pNameCpp;
    char *pNameSaf;
    char *help;
    int value;
};

/// Run-time description of a plug-in event (parameter count, tool-side description).
struct EventDescRunTime
{
    int numParameters;
    EventDescToolSide *pEventDescToolSide;
};

/// Tool-side description of a plug-in event.
struct EventDescToolSide
{
    char *pNameCppEnum;
    char *pNameCppStruct;
    char *pNameSaf;
    char *help;
};

/// Header of an FFT instance: order, length and the offsets of its tables.
struct FFTInstanceHeader
{
    int nOrder;
    int tableLength;
    int nLength;
    int cosTableOffset;
    int sinTableOffset;
    int bitRevTableOffset;
};

/// Parameters of one mixer execution: system time, voices to mix and output sample rate.
struct MixerExecuteParams
{
    double systemTime;
    VoiceListNode *pVoiceListNodes;
    float outputSampleRate;
    unsigned short numVoices;
    unsigned char numPlugInsRegistered;
    unsigned char verifyFloats;
};

/// A block of PCM samples an application submits to a PacketPlayer.
class Packet
{
    friend class PacketQueue;
    friend class PacketPlayer;

    unsigned int mNumSamples;
    void *mUserContext;
    void *mpData;
    Packet *mNext;

public:
    Packet()
    : mNumSamples(0),
          mUserContext(NULL),
          mpData(NULL),
          mNext(NULL)
    {
    }

    // 0x83128700
    unsigned int GetNumSamples() const
    {
        return mNumSamples;
    }

    // 0x83128708
    void *GetData() const
    {
        return mpData;
    }

    void SetData(unsigned int numSamples, void *data, void *userContext)
    {
        mNumSamples = numSamples;
        mpData = data;
        mUserContext = userContext;
    }

    void *GetUserContext() const;

private:
    // 0x83128710
    Packet *GetNext() const
    {
        return mNext;
    }

    // 0x83128718
    void SetNext(Packet *next)
    {
        mNext = next;
    }
};

/// Queue of packets linked through Packet::mNext (the packets submitted to a PacketPlayer).
class PacketQueue
{
    friend class PacketPlayer;

    Packet *pQueueHead;
    Packet *pQueueTail;

    // 0x83128720
    PacketQueue()
        : pQueueHead(0),
          pQueueTail(0)
    {
    }

    // 0x83128730
    void Reset()
    {
        pQueueHead = 0;
        pQueueTail = 0;
    }

    // 0x83128740
    Packet *Head() const
    {
        return pQueueHead;
    }

    Packet *Tail() const;

    void Enqueue(Packet *);

    Packet *Dequeue();
};

/// Source plug-in that plays the packets of PCM samples an application submits, through a decoder, with declicking.
class PacketPlayer : public PlugIn
{
public:
    enum Attribute
    {
        ATTRIBUTE_GETTIMEPLAYED = 0,
        ATTRIBUTE_MAX = 1,
    };

    enum EventId
    {
        EVENT_PLAY = 0,
        EVENT_STOP = 1,
        EVENT_SUBMIT = 2,
        EVENT_ISPACKETDONE = 3,
        EVENT_MAX_ = 4,
    };

    enum Format
    {
        FORMAT_16BIT_INT_LE = 0,
        FORMAT_MAX = 1,
    };

    struct PlayParams
    {
        float sampleFormat;
        float sampleRate;
        float numChannels;
    };

    struct SubmitParams
    {
        Packet *packet;
    };

    enum Boolean
    {
        BOOLEAN_FALSE = 0,
        BOOLEAN_TRUE = 1,
        BOOLEAN_MAX = 2,
    };

    struct IsPacketDoneParams
    {
        Packet *packet;
        float isPacketDone;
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
        float sampleFormat;
        float sampleRate;
        float numChannels;
    };

    struct SubmitCommand : public Command
    {
        Packet *packet;
    };

    /// Decoder GUID of each codec index (sDecoderGuidLut). The PDB (the game's view) has pName; the prebuilt
    /// library indexes its table with a stride of 4 (0x8315DC50, 0x831822D4), so it was built without it
    /// (RWAUDIOCORE_LIBRARY, see SndPlayer1::DecoderIndexToGuidDesc).
    struct DecoderIndexToGuidDesc
    {
        unsigned int guid;
#if !defined RWAUDIOCORE_LIBRARY
        const char *pName;
#endif
    };

    struct PlayRequestInfo
    {
        Decoder *pDecoder;
        float sampleRate;
        unsigned short decoderInstanceSize;
        unsigned char state;
        unsigned char numChannels;
        unsigned char sampleFormat;
    };

    struct RequestExternal
    {
        int numSamplesFed;
        unsigned char codec;
        unsigned char feedSlotLatest;
    };

    struct PlayFeedDesc
    {
        Packet *pPacket;
        int packetSamplesPlayed;
        unsigned char decoderRequestHandle;
        unsigned char feedState;
    };

    enum DecoderReset
    {
        DONT_RESET_DECODER = 0,
        RESET_DECODER = 1,
    };

    static const unsigned int GUID = ((static_cast<int>('P') << 24) | (static_cast<int>('P') << 16) | (static_cast<int>('l') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    static EnumMemberDesc sBooleanEnumMemberDesc[];
    static EnumDesc sBooleanEnumDesc;
    static EnumMemberDesc sFormatEnumMemberDesc[];
    static EnumDesc sFormatEnumDesc;
    static const unsigned char MAX_DECODERFEEDS = 20;
    static const PacketPlayer::DecoderIndexToGuidDesc sDecoderGuidLut[];
    PlugIn::Attribute_t mAttribute[1];
    TimerClient mTimerClient;
    PacketPlayer::RequestExternal *mpRequestExternal;
    PacketPlayer::PlayFeedDesc mFeedDesc[20];
    Decoder *mpLoadedDecoder;
    PacketQueue mSubmittedPackets;
    PacketPlayer::PlayRequestInfo mPlayRequestInfo;
    int mCurrentSamplesPlayed;
    float mPreviousSampleRate;
    unsigned short mSamplesRequested;
    unsigned short mDeclickBufferOffset;
    unsigned char mMaxChannels;
    unsigned char mDcOffsetsGathered;
    unsigned char mNumDeclickSamples;
    unsigned char mNextFeedSlotToFill;
    unsigned char mNextFeedSlotToFree;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    static void RwacTimerClient(void *, float);

    static unsigned int GetSize(PlugInConfig *);

    static bool CreateInstance(PlugIn *, void *);

public:
    static int PreProcess(PlugIn *, Mixer *, bool, int);

    static BufferStatus Process(PlugIn *, Mixer *, bool);

private:
    virtual void ReleaseEvent();

    virtual void EventEvent(int, void *);

    static int PlayHandler(Command *);

    static int StopHandler(Command *);

    static int SubmitHandler(Command *);

    /// The declick buffer, at mDeclickBufferOffset in the plug-in's instance block.
    // 0x83128748
    float *GetDeclickBuffer()
    {
        return reinterpret_cast<float *>(reinterpret_cast<uintptr_t>(this) + mDeclickBufferOffset);
    }

    void *GetDecoderHandle(DecoderRegistry *, int);

    bool SubmitNextPacket(PacketPlayer::DecoderReset);

    bool StartPlaying();

    BufferStatus Declick(Mixer *);

    /**
      \brief Whether a play request in a given state is playing.
      \param state  A RequestState.
      \return       False for a free or completed request, true otherwise.
    */
    // 0x83128758
    static bool IsPlaying(unsigned char state)
    {
        RequestState requestState = static_cast<RequestState>(state);
        if (requestState == REQUESTSTATE_COMPLETE || requestState == REQUESTSTATE_FREE)
            return false;
        return true;
    }

    void FeedCleanup();

    bool GetFeedSlot(int *);
};

/// Whether a plug-in parameter is an input or an output.
enum ParameterDirection
{
    PARAMETERDIRECTION_INPUT = 0,
    PARAMETERDIRECTION_OUTPUT = 1,
};

/// Value type of a plug-in parameter.
enum ParameterType
{
    PARAMETERTYPE_ENUM = 0,
    PARAMETERTYPE_FLOAT32 = 1,
    PARAMETERTYPE_FLOAT64 = 2,
    PARAMETERTYPE_POINTERTOSTRING = 3,
    PARAMETERTYPE_POINTER = 4,
    PARAMETERTYPE_GUID = 5,
};

/// Run-time description of a plug-in parameter: direction, type and extreme values.
struct ParameterDescRunTime
{
    ParameterDirection parameterDirection;
    ParameterType parameterType;
    double minExtremeValue;
    double maxExtremeValue;
    ParameterDescToolSide *pParameterDescToolSide;
};

/// Tool-side description of a plug-in parameter: names, help, units, default and range.
struct ParameterDescToolSide
{
    char *pNameCpp;
    char *pNameSaf;
    char *help;
    char *units;
    double defaultValue;
    double minValue;
    double maxValue;
    EnumDesc *pEnumDesc;
};

/// Configuration a plug-in instance is created with: constructor parameters, plug-in type and output channels.
struct PlugInConfig
{
    void *pConstructorParams;
    PlugInDescRunTime *plugInHandle;
    unsigned char outputChannels;
};

/// Registration record of a plug-in type: size and process callbacks, channel maps, parameters, events and GUID.
struct PlugInDescRunTime
{
    char *name;
    unsigned int (*GetSize)(PlugInConfig *);
    bool (*CreateInstance)(PlugIn *, void *);
    int (*pPreProcess)(PlugIn *, Mixer *, bool, int);
    BufferStatus (*pProcess)(PlugIn *, Mixer *, bool);
    ChannelMapPair *pChannelMaps;
    ParameterDescRunTime *pParameterDescRunTime;
    EventDescRunTime *pEventDescRunTime;
    PlugInDescToolSide *pPlugInDescToolSide;
    void *listNode;
    unsigned int guid;
    unsigned char plugInType;
    unsigned char numConstructorParameters;
    unsigned char numAttributes;
    unsigned char numEvents;
    unsigned char isVariableInputChannels;
    unsigned char isVariableOutputChannels;
    unsigned char registryIndex;
};

/// Tool-side description of a plug-in type.
struct PlugInDescToolSide
{
    char *help;
};

/// Process entry points and instance size of a plug-in.
struct PlugInLocationDesc
{
    int (*pPreProcess)(PlugIn *, Mixer *, bool, int);
    BufferStatus (*pProcess)(PlugIn *, Mixer *, bool);
    unsigned short instanceSize;
};

/// Where a plug-in sits in a voice's chain.
enum PlugInType
{
    PLUGINTYPE_INPUT_SOURCE = 0,
    PLUGINTYPE_INPUT_RECHANNEL = 1,
    PLUGINTYPE_INPUT_RESAMPLE = 2,
    PLUGINTYPE_INPUT_PROCESS = 3,
    PLUGINTYPE_STANDARD = 4,
    PLUGINTYPE_MAX = 5,
};

/// Connects a voice's output to the input buffer of a submix.
class SubMixConnector
{
    ListDNode mListNode;
    float *mpSubMixBuffer;
    SubMix *mpSubMix;
    unsigned char mNumSubMixChannels;

public:
    // 0x831287D0
    SubMixConnector()
    {
        mpSubMixBuffer = 0;
        mpSubMix = 0;
        mNumSubMixChannels = 0;
    }

    void Connect(Voice *, SubMix *);

    void Disconnect(float *);

    /// The connector a submix list node belongs to (the node is the connector's first member).
    // 0x831287E8
    static SubMixConnector *GetConnectorFromNode(void *pNode)
    {
        return reinterpret_cast<SubMixConnector *>(pNode);
    }

    // 0x831287F0
    ListDNode *GetNode()
    {
        return &mListNode;
    }

    ListDNode *GetNext();

    // 0x831287F8
    float *GetSubMixBuffer()
    {
        return mpSubMixBuffer;
    }

    // 0x83128800
    int GetNumSubMixChannels()
    {
        return mNumSubMixChannels;
    }
};

/// Runs the TimerClients registered for each stage of the mixer frame.
class TimerManager
{
    Collection mTimerCollection[3];
    float mTimerPeriod;
    TimerClient *mpClientIterator;
    TimerClient::TimerStage mDeferredRemovalStage;
    Collection::ItemNode *mpDeferredRemovalNode;

public:
    TimerManager();

    // 0x83127A98
    void SetTimerPeriod(float period)
    {
        mTimerPeriod = period;
    }

    float GetTimerPeriod();

    void ExecuteTimers(TimerClient::TimerStage);

    bool AddTimerClient(TimerClient *, TimerClient::TimerStage);

    void RemoveTimerClient(TimerClient *);

    void Defragment();

    void Release();
};

/// Gain and pitch conversions, and the basic mastering voice.
class Util
{
public:
    static float GainLinearToDb(float);

    static float GainDbToLinear(float);

    static float PitchLinearToCents(float);

    static float PitchCentsToLinear(float);

    static Dac *CreateBasicMasteringVoice();
};

/// A voice in the mixer's voice list, with its size.
struct VoiceListNode
{
private:
    friend class System;
    friend class Mixer;
    friend class CpuLoadBalancer;
    friend class Voice;

    Voice *pVoice;
    unsigned int size;
};


} // namespace core
} // namespace audio
} // namespace rw

// Classes moved out of this dump into their own headers; included here so users of this header still see
// them.
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/private/allpass.h"
#include "rw/audio/core/profiler.h"
#include "rw/audio/core/encoders/encpcm16big.h"
#include "rw/audio/core/encoders/encxas1.h"
#include "rw/audio/core/encoders/encxas.h"
#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/decoders/decpcm16big.h"
#include "rw/audio/core/decoders/decpcm16little.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/decoders/deceaxma.h"

#endif // RW_AUDIO_CORE_PLUGINS_PACKETPLAYER_H
