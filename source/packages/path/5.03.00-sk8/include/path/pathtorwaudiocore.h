// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path's sound implementation over the RenderWare audio core library: PathToRWAudioCore (the
/// IPathToSnd that creates tracks) and its stream and bank tracks.

#ifndef PATH_PATHTORWAUDIOCORE_H
#define PATH_PATHTORWAUDIOCORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ipathtosnd.h"
#include "ipathtrack.h"     // IPathTrack, ChannelNormalization
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/system.h"

namespace Path {

class Pan2D1ChannelSet;     // declared in source/cmn/imps/pathrwaudiocore.cpp

/// One entry of PathToRWAudioCore's list of FX submix plug-ins: the plug-in that mixes the sends of
/// one FX bus (SetFXSubmixPlugin / UnsetFXSubmixPlugin).
struct FXSubmixPlugin
{
    FXSubmixPlugin *pNext;
    rw::audio::core::PlugIn *pSubmixPlugin;
    int fxbus;

    FXSubmixPlugin()
    : pNext(NULL),
          pSubmixPlugin(NULL),
          fxbus(0)
    {
    }
};

/// The audio system timer task of PathToRWAudioCore: RwAudioCoreTimer runs Path's service timer
/// (PATHI_servicetimer) every 10 ms of audio time.
class RWAudioCoreTask : public rw::audio::core::ITask
{
    float lastTimerCall;
    float timeOfThisCall;

public:
    RWAudioCoreTask()
    : lastTimerCall(0.0),
          timeOfThisCall(0.0)
    {
    }

private:
    virtual void RwAudioCoreTimer(float timeToNextCall);
};

/// Path's sound implementation over the audio core library: creates stream and bank tracks
/// (PathTrackRWAudioCoreStream / PathTrackRWAudioCoreBank) and keeps the dry and FX submix plug-ins
/// the tracks send to. Its RWAudioCoreTask drives Path's timer.
class PathToRWAudioCore : public IPathToSnd
{
    RWAudioCoreTask pTaskObject;
    rw::audio::core::PlugIn *pDrySubmixPlugin;
    FXSubmixPlugin *pSubmixPlugins;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);

    PathToRWAudioCore();

    virtual ~PathToRWAudioCore();

    virtual int CreateStreamTrack(IPathTrack **ppPathTrack, int maxRequests, float bufferTime, int byteRate);

    virtual int CreateBankTrack(IPathTrack **ppPathTrack, int maxsubbanks);

    virtual void GetDefaultPlayOpts(void *playopts)
    {
    }

    virtual void SetDrySubmixPlugin(rw::audio::core::PlugIn *pSubmixPlugin)
    {
        pDrySubmixPlugin = pSubmixPlugin;
    }

    virtual rw::audio::core::PlugIn *GetDrySubmixPlugin()
    {
        return pDrySubmixPlugin;
    }

    virtual int SetFXSubmixPlugin(int fxbus, rw::audio::core::PlugIn *pSubmixPlugin);

    virtual rw::audio::core::PlugIn *GetFXSubmixPlugin(int fxbus);

    virtual int UnsetFXSubmixPlugin(int fxbus);

    virtual FXSubmixPlugin *GetFXSubmixPlugins()
    {
        return pSubmixPlugins;
    }
};

/// The common part of Path's tracks over the audio core library: the voices (VoiceData: a voice and
/// its plug-ins, player, rechannel, resample, send, FX sends), the plug-in configuration they are
/// created with, the channel sets (Pan2D1ChannelSet) and the levels, pitch and stretch Path sets.
/// PathTrackRWAudioCoreStream plays streams, PathTrackRWAudioCoreBank bank samples.
class PathTrackRWAudioCore : public IPathTrack
{
public:
    enum PlugInIndex
    {
        PLUGIN_PLAYER_INDEX = 0,
        PLUGIN_RECHANNEL_INDEX = 1,
        PLUGIN_RESAMPLE_INDEX = 2,
        PLUGIN_SEND_INDEX = 3,
        PLUGIN_FXSEND_INDEX = 4,
    };

    enum ChannelSetPlugInIndex
    {
        CHANNELSETPLUGIN_SUBMIX_INDEX = 0,
        CHANNELSETPLUGIN_PAND2D1_INDEX = 1,
        CHANNELSETPLUGIN_SEND_INDEX = 2,
        CHANNELSETPLUGIN_MAX_INDEX = 3,
    };

    enum RouteSwitch
    {
        ROUTE_CONNECT = 0,
        ROUTE_DISCONNECT = 1,
    };

    struct FXSendInfo
    {
        int fxbus;
        int fxlevel;
    };

    struct VoiceData
    {
        enum
        {
            DONT_CREATE_VOICE = 0,
            CREATE_VOICE = 1,
        };

        rw::audio::core::PlugIn **pPlugInPtrs;
        rw::audio::core::Voice *pVoicePtr;
        PathTrackRWAudioCore::FXSendInfo *pFXSendInfo;

        VoiceData();

        /**
          \brief Forgets the voice and its plug-ins and clears the FX send slots (bus and level -1).
          \param numFXSends  Number of FX send slots.
        */
        void Reset(int numFXSends)
        {
            pPlugInPtrs = NULL;
            pVoicePtr = NULL;

            for (int sendIndex = 0; pFXSendInfo != NULL && sendIndex < numFXSends; ++sendIndex)
            {
                pFXSendInfo[sendIndex].fxlevel = -1;
                pFXSendInfo[sendIndex].fxbus = -1;
            }
        }
    };

    int mMaxChannelSets;
    int mNumChannelSets;
    int mRoutePluginIndex;
    Pan2D1ChannelSet *pChannelSets;
protected:
    char mName[16];
    char mPath[128];
    int mPitchMult;
    int mStretchMult;
    int mSavedPitchMult;
    char *mBuffer;
    PATHQUEUEINFO *mRequests;
    PathTrackRWAudioCore::VoiceData *pVoiceData;
    rw::audio::core::SndPlayer1::ConstructorParams mPlayerConstructorParams;
    rw::audio::core::PlugInConfig *mPluginsConfig;
    int mMaxVoices;
    int mFXBus;
    int mMaxFXSends;
    char mNumPlugins;
    unsigned char mNumChannels;
    bool mAllowRechannel;
    char mPluginIndex_Player;
    char mPluginIndex_Rechannel;
    char mPluginIndex_Resample;
    char mPluginIndex_TimeStretch;
    char mPluginIndex_Pitch;
    char mPluginIndex_Send;
    char mPluginIndex_FxSends;
    char mPluginIndex_Routes;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);

    PathTrackRWAudioCore(int maxrequests, int maxvoices, int maxfxsends, int maxchannelsets);

    virtual ~PathTrackRWAudioCore();

    virtual void UpdateStatus()
    {
        mUpdateStatus = 1;
    }

    virtual int GetPathStatus(PATHSTATUS *psps);

    virtual void StreamCache(char *pcache, int cachesize)
    {
    }

    virtual void GetStreamCache(char *&pmem, int &bytes, int &relinquish)
    {
    }

    virtual int ReadyForNewRequest();

    virtual int TimeBuffered();

    virtual int Pause(int pause);

    virtual int ModifyHold(int holdtime)
    {
        return -1;
    }

    virtual void SetName(const char *inName);

    virtual int SetVolume(int volume);

    virtual int SetGain(float gain);

    virtual int SetDryLevel(int drylevel);

    virtual int SetFXSendLevel(int fxbus, int level);

    virtual int GetPitchMult();

    virtual int SetPitchMult(int pitchmult);

    virtual int GetStretchMult();

    virtual int SetStretchMult(int stretchmult);

    virtual void SetNumChannels(unsigned char numChannels)
    {
        mNumChannels = numChannels;
    }

    virtual void SetMaxFXSends(int maxFxSends)
    {
        mMaxFXSends = maxFxSends;
    }

    virtual int GetMaxFXSends()
    {
        return mMaxFXSends;
    }

    virtual int GetFXSendIndex(int fxbus, PathTrackRWAudioCore::VoiceData *voice, bool connect);

    virtual void GetChannelsVolume(short channelset, int &sendvolume, int &mainlevel, int &centrelevel, int &lfelevel);

    virtual void GetChannelsPosition(short channelset, int &angle, int &distance, int &pansize, int &pantwist);

    virtual int SetChannelsVolume(short channelset, int sendvolume, int mainlevel, int centrelevel, int lfelevel);

    virtual int SetChannelsPosition(short channelset, int angle, int distance, int pansize, int pantwist);

    virtual void RouteChannels(PathTrackRWAudioCore::VoiceData &voiceData, PathTrackRWAudioCore::RouteSwitch routeSwitch);

    virtual void RouteChannels(short channelset, int channel, ...);

    virtual void RemoveChannelSet(short channelset);

    virtual void AddChannelSet(short channelset, short numchannels, float frontAngle, float rearAngle, ChannelNormalization normalization);

    virtual void SetupChannelVoice(short channelset);

    virtual void AllowRechannel(bool allow);

    virtual int GetMaxChannelSets()
    {
        return mMaxChannelSets;
    }

protected:
    virtual void CheckStatus();

    virtual void AllocateVoiceData();

    virtual PathTrackRWAudioCore::VoiceData *GetVoice(bool) = 0;

    virtual void UpdateSendGain();

    virtual void DisconnectFXSubmix(int fxbus, PathTrackRWAudioCore::VoiceData *voice);

    virtual int ConnectFXSubmix(int fxbus, PathTrackRWAudioCore::VoiceData *voice);

    virtual void SetupPluginsConfig();

    virtual bool CreateVoice(PathTrackRWAudioCore::VoiceData &voiceData);

    void ReleaseExpelledVoices();
};

/// Path track that plays the samples of sound banks through the RenderWare audio core: it keeps a table of up to maxsubbanks sub
/// banks (PATHSUBBANKSTATUS; AttachSubBank takes an already loaded bank handle, AddSubBank, AddSubBankDone and RemoveSubBank
/// manage loaded ones). Play takes the sub bank from the high word of offset and the patch (mPatchNum) from its low word plus the
/// beat, looks the sample up in the sub bank's header (FindSampleOffsets) and starts it on a voice from GetVoice; Stop sends the
/// player plug-in its stop event.
class PathTrackRWAudioCoreBank : public PathTrackRWAudioCore
{
    int mPatchNum;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);

    PathTrackRWAudioCoreBank(int maxsubbanks, int maxrequests);

    virtual ~PathTrackRWAudioCoreBank();

    virtual int AttachSubBank(int subbanknum, int bankhandle);

    virtual int DetachSubBank(int subbanknum);

    virtual PATHSUBBANKSTATUS *GetSubBankPtr(int subbanknum);

    virtual PATHSUBBANKSTATUS *GetAvailSubBankPtr();

    virtual int AddSubBank(int subbanknum, void *pbank);

    virtual int AddSubBankDone(int subbanknum);

    virtual int RemoveSubBank(int subbanknum);

    virtual int DetachSubBankHeader(int subbanknum, int status);

    virtual int TimeRemaining(int request);

    virtual int Play(int node, unsigned int offset, int beat, int holdtime, unsigned int duration);

    virtual int Stop();

private:
    bool FindSampleOffsets(int subbanknum, int patch, int beat, void *outStruct);

    virtual PathTrackRWAudioCore::VoiceData *GetVoice(bool createVoice);
};

/// A stream track: plays the requests of one stream file through the audio library's stream pool,
/// from a stream cache it owns or is given (StreamCache).
class PathTrackRWAudioCoreStream : public PathTrackRWAudioCore
{
    rw::audio::core::StreamPool *mStreamPool;
    char *mCacheMem;
    int mCacheSize;
    int mFileOp;
    bool mOwnCacheMem;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);

    PathTrackRWAudioCoreStream(int maxrequests);

    virtual ~PathTrackRWAudioCoreStream();

    virtual int AttachStreamInstance(int streamhandle, char *buffer);

    virtual int DetachStreamInstance(char *&buffer);

    virtual void SetFilePath(char *path);

    virtual int TimeRemaining(int request);

    virtual void StreamCache(char *pcache, int cachesize);

    virtual void GetStreamCache(char *&pcache, int &cachesize, int &relinquish);

    virtual int Play(int node, unsigned int offset, int nodebeat, int holdtime, unsigned int duration);

    virtual int Stop();

    virtual void CheckStatus();

    virtual void SetStreamPool(rw::audio::core::StreamPool *streamPool)
    {
        mStreamPool = streamPool;
    }

private:
    bool FindSampleOffsets(int offset, void *outStruct);

    virtual PathTrackRWAudioCore::VoiceData *GetVoice(bool createVoice);
};

/// Whether Path loads files synchronously or asynchronously (IPathToReal's synchmode).
enum SynchMode
{
    FILELOAD_SYNC = 0,
    FILELOAD_ASYNC = 1,
};

} // namespace Path

#endif // PATH_PATHTORWAUDIOCORE_H
