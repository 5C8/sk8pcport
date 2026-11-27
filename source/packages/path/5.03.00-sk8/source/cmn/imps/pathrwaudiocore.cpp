// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path's sound implementation on the RenderWare audio core (PathToRWAudioCore): the timer task, the
/// FX submix plug-ins, and the tracks that play Path's streams and sound banks through audio core
/// voices (player, rechannel, resample, route, send and FX send plug-ins, 2D panned channel sets).

#include "path/pathtorwaudiocore.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/voice.h"
#include "source/cmn/pathi.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const float IirPI = 3.14159274f;

namespace Path {

int debugchannels = kPathDebugWarnings;
int timercallsinarow;

} // namespace Path

/// GUID of the next stream pool CreateStreamTrack creates (also the first stream instance's ID).
static unsigned int guid = 'PTHO';

/// CheckStatus prints its request table when this counter's value modulo 50 equals -1, which
/// never happens: the trace is switched off.
static unsigned __int64 debugcount;

/// Scoped lock of the RenderWare audio core system (rw::audio::core::System): the constructor locks it at once when lockNow is
/// true, Lock locks it later (only once), and the destructor unlocks it if it was locked.
class AudioCoreLock
{
public:
    rw::audio::core::System *pSystem;

    AudioCoreLock(bool lockNow);

    void Lock();

    ~AudioCoreLock();
};

namespace Path {

/// Path channel set of a voice played through a 2D pan plug-in with a send: the voice and its submix, Pan2D1 and send plug-ins,
/// the levels (main, centre, LFE and send gain, 127 by default), the pan angle, distance (0x4000), size and twist. Reset puts
/// the levels and the pan back to their defaults, Release (and the destructor) releases the voice and forgets the plug-ins.
class Pan2D1ChannelSet : public ChannelSet
{
public:
    rw::audio::core::Voice *pVoice;
    rw::audio::core::PlugIn *pSubmixPlugin;
    rw::audio::core::PlugIn *pPan2D1Plugin;
    rw::audio::core::PlugIn *pSendPlugin;
    int sendgain;
    int mainlevel;
    int centrelevel;
    int lfelevel;
    int angle;
    int distance;
    int pansize;
    int pantwist;

    Pan2D1ChannelSet();

    virtual ~Pan2D1ChannelSet();

    virtual void Reset();

    virtual void Release();
};

} // namespace Path

/// Levels and pan of a channel set (names reconstructed): full level, and the pan distance of a new set.
enum
{
    kPathFullLevel = 127,
    kPathDefaultPanDistance = 0x4000
};

/// Pitch and stretch multipliers are fixed point with 12 fraction bits: 4096 plays at normal speed.
enum
{
    kPathUnitMult = 4096
};

/// Pan angles and twists count kPathPanUnit for a full turn, distances and sizes for 1000 units.
enum
{
    kPathPanUnit = 0x4000
};

/// Scale factors of levels (0 to 127), pan values and pitch multipliers.
#define PATH_LEVEL_SCALE (1.0f / 127.0f)
#define PATH_PAN_SCALE (1.0f / 16384.0f)
#define PATH_MULT_SCALE (1.0f / 4096.0f)

// The results of the track implementation (kPathErrorFull, kPathErrorNoChannelSets,
// kPathErrorNotAttached, kPathErrorAlreadyAttached, kPathErrorNotReady) and kPathNoFileOp, the
// stream cache's mFileOp while no cache load runs, are in pathi.h: pathbank.cpp and pathtrack.cpp,
// earlier in the bulk build, use them too.
//
//
//
//
//
//
//
//
//
//
//

/**
  \brief Creates the lock, locking the audio core system at once if asked.
  \param lockNow  Lock now (else Lock does it later).
*/
// 0x837562D0
AudioCoreLock::AudioCoreLock(bool lockNow)
: pSystem(NULL)
{
    if (lockNow)
    {
        pSystem = rw::audio::core::System::GetInstance();
        pSystem->Lock();
    }
}

/**
  \brief Locks the audio core system unless this lock already holds it.
*/
// 0x83750050
void AudioCoreLock::Lock()
{
    if (pSystem == NULL)
    {
        pSystem = rw::audio::core::System::GetInstance();
        pSystem->Lock();
    }
}

/**
  \brief Unlocks the audio core system if this lock holds it.
*/
// 0x83750090
AudioCoreLock::~AudioCoreLock()
{
    if (pSystem != NULL)
        pSystem->Unlock();
}

namespace Path {

/**
  \brief Creates an unused channel set with no voice and the default levels and pan.
*/
// 0x83756320
Pan2D1ChannelSet::Pan2D1ChannelSet()
: pVoice(NULL),
  pSubmixPlugin(NULL),
  pPan2D1Plugin(NULL),
  pSendPlugin(NULL)
{
    Reset();
}

/**
  \brief Releases the channel set's voice.
*/
// 0x837563A0
Pan2D1ChannelSet::~Pan2D1ChannelSet()
{
    Release();
}

/**
  \brief Releases the voice and forgets it and its plug-ins.
*/
// 0x837500A8
void Pan2D1ChannelSet::Release()
{
    if (pVoice != NULL)
        pVoice->Release();
    pVoice = NULL;
    pSubmixPlugin = NULL;
    pPan2D1Plugin = NULL;
    pSendPlugin = NULL;
}

/**
  \brief Clears the channel mapping and puts the levels and the pan back to their defaults.
*/
// 0x837500F8
void Pan2D1ChannelSet::Reset()
{
    ChannelSet::Reset();
    lfelevel = kPathFullLevel;
    centrelevel = kPathFullLevel;
    mainlevel = kPathFullLevel;
    sendgain = kPathFullLevel;
    pantwist = 0;
    pansize = 0;
    angle = 0;
    distance = kPathDefaultPanDistance;
}

/**
  \brief The audio core timer: runs Path's service timer at most every 10 ms of audio time.
  \param timeToNextCall  Time until the next call.
*/
// 0x8375DE20
void RWAudioCoreTask::RwAudioCoreTimer(float timeToNextCall)
{
    if (timeOfThisCall > lastTimerCall + 0.01)
    {
        PATHI_servicetimer();
        lastTimerCall = timeOfThisCall;
    }

    timeOfThisCall += timeToNextCall;
}

} // namespace Path

/**
  \brief Makes PathToRWAudioCore Path's sound implementation (IPathToSnd::sndimp), replacing the
         previous one.
*/
// 0x8375B908
void PATH_vectortorwaudiocore()
{
    if (Path::IPathToSnd::sndimp != NULL)
        delete Path::IPathToSnd::sndimp;

    // Waits until no Path call is running (the lock is released at once).
    if (PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        PATHI_unlock();

    Path::IPathToSnd::sndimp = new Path::PathToRWAudioCore();
}

namespace Path {

/**
  \brief Creates a stream track; with a buffer time, also its stream pool (bufferTime seconds at
         byteRate, rounded up to 16 bytes) and its first stream instance.
  \param ppPathTrack  Receives the track.
  \param maxRequests  Requests the track queues.
  \param bufferTime   Seconds of stream to buffer, or 0 for no stream pool yet.
  \param byteRate     Bytes per millisecond of the stream, or 0 (then 48).
  \return             0.
*/
// 0x8375B9A8
int PathToRWAudioCore::CreateStreamTrack(IPathTrack **ppPathTrack, int maxRequests, float bufferTime, int byteRate)
{
    AudioCoreLock lock(true);
    PathTrackRWAudioCoreStream *track = new PathTrackRWAudioCoreStream(maxRequests);

    if (bufferTime != 0.0f)
    {
        if (byteRate == 0)
        {
            if (debugchannels & kPathDebugWarnings)
                PATHI_printf("Could not calculate bytes per second for stream track, using 48.\n");
            byteRate = 48;
        }

        // The binary computes the negated size and rounds it up to 16 bytes this way.
        // (fctidz and the low word: negative wraps; through a 64-bit integer, as C++ leaves a negative
        // float -> unsigned conversion undefined.)
        unsigned int negativeBytes = (unsigned int)(long long)((float)byteRate * bufferTime * -1000.0f);
        track->SetStreamPool(rw::audio::core::StreamPool::CreateInstance(guid, 1, (15 - negativeBytes) & ~15, maxRequests,
                                                                         rw::audio::core::System::GetInstance(), NULL, 0));
        track->AttachStreamInstance(guid++, NULL);
    }

    *ppPathTrack = track;
    return 0;
}

/**
  \brief Creates a bank track.
  \param ppPathTrack  Receives the track.
  \param maxsubbanks  Sub banks the track can hold.
  \return             0.
*/
// 0x8375BAF8
int PathToRWAudioCore::CreateBankTrack(IPathTrack **ppPathTrack, int maxsubbanks)
{
    *ppPathTrack = new PathTrackRWAudioCoreBank(maxsubbanks, 1);
    return 0;
}

/**
  \brief Allocates the implementation from Path's memory.
  \param size  Size of the object.
  \return      The memory.
*/
// 0x83750138
void *PathToRWAudioCore::operator new(unsigned int size)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees the implementation to Path's memory.
  \param ptr  The object's memory.
*/
// 0x83750140
void PathToRWAudioCore::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

/**
  \brief Creates the implementation and adds its timer task to the audio core system.
*/
// 0x83756408
PathToRWAudioCore::PathToRWAudioCore()
: pDrySubmixPlugin(NULL),
  pSubmixPlugins(NULL)
{
    AudioCoreLock lock(true);
    lock.pSystem->AddTimer(&pTaskObject);
}

/**
  \brief Frees the FX submix plug-in list and removes the timer task.
*/
// 0x837564A8
PathToRWAudioCore::~PathToRWAudioCore()
{
    // Each entry is freed once the next one has been reached.
    FXSubmixPlugin *previous = NULL;
    for (FXSubmixPlugin *plugin = pSubmixPlugins; plugin != NULL; plugin = plugin->pNext)
    {
        if (previous != NULL)
            PATHI_memfree(previous);
        previous = plugin;
    }
    if (previous != NULL)
        PATHI_memfree(previous);

    AudioCoreLock lock(true);
    lock.pSystem->RemoveTimer(&pTaskObject);
}

/**
  \brief Sets the submix plug-in of an FX bus, adding an entry for the bus if it has none.
  \param fxbus           The FX bus.
  \param pSubmixPlugin   Its submix plug-in, or NULL.
  \return                0.
*/
// 0x83750148
int PathToRWAudioCore::SetFXSubmixPlugin(int fxbus, rw::audio::core::PlugIn *pSubmixPlugin)
{
#line 235
    PATHI_ASSERT(fxbus >= 0);

    FXSubmixPlugin *entry = NULL;
    for (FXSubmixPlugin *plugin = pSubmixPlugins; plugin != NULL && entry == NULL; plugin = plugin->pNext)
    {
        if (plugin->fxbus == fxbus)
            entry = plugin;
    }

    if (entry == NULL)
    {
        entry = new (PATHI_memalloc(sizeof(FXSubmixPlugin))) FXSubmixPlugin;
        entry->fxbus = fxbus;
        entry->pSubmixPlugin = pSubmixPlugin;
        entry->pNext = pSubmixPlugins;
        pSubmixPlugins = entry;
    }

    entry->pSubmixPlugin = pSubmixPlugin;
    return 0;
}

/**
  \brief Returns the submix plug-in of an FX bus.
  \param fxbus  The FX bus.
  \return       The plug-in, or NULL if the bus has none.
*/
// 0x83750260
rw::audio::core::PlugIn *PathToRWAudioCore::GetFXSubmixPlugin(int fxbus)
{
#line 261
    PATHI_ASSERT(fxbus >= 0);

    for (FXSubmixPlugin *plugin = pSubmixPlugins; plugin != NULL; plugin = plugin->pNext)
    {
        if (plugin->fxbus == fxbus)
            return plugin->pSubmixPlugin;
    }

    return NULL;
}

/**
  \brief Clears the submix plug-in of an FX bus (the entry stays).
  \param fxbus  The FX bus.
  \return       0.
*/
// 0x83750308
int PathToRWAudioCore::UnsetFXSubmixPlugin(int fxbus)
{
    return SetFXSubmixPlugin(fxbus, NULL);
}

/**
  \brief Allocates a track from Path's memory.
  \param size  Size of the object.
  \return      The memory.
*/
// 0x83750320
void *PathTrackRWAudioCore::operator new(unsigned int size)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees a track to Path's memory.
  \param ptr  The object's memory.
*/
// 0x83750328
void PathTrackRWAudioCore::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

/**
  \brief Creates a track with no voices yet and an empty request queue.
  \param maxrequests     Requests the track queues (at least 1).
  \param maxvoices       Voices it plays on.
  \param maxfxsends      FX sends of each voice.
  \param maxchannelsets  Channel sets it can route.
*/
// 0x83750330
PathTrackRWAudioCore::PathTrackRWAudioCore(int maxrequests, int maxvoices, int maxfxsends, int maxchannelsets)
: mMaxChannelSets(maxchannelsets),
  mNumChannelSets(0),
  mRoutePluginIndex(-1),
  pChannelSets(NULL),
  pVoiceData(NULL),
  mPluginsConfig(NULL),
  mMaxVoices(maxvoices),
  mFXBus(0),
  mMaxFXSends(maxfxsends),
  mNumPlugins(0),
  mNumChannels(6),
  mAllowRechannel(true),
  mPluginIndex_Player(-1),
  mPluginIndex_Rechannel(-1),
  mPluginIndex_Resample(-1),
  mPluginIndex_TimeStretch(-1),
  mPluginIndex_Pitch(-1),
  mPluginIndex_Send(-1),
  mPluginIndex_FxSends(-1),
  mPluginIndex_Routes(-1)
{
    mName[0] = 0;
    mPath[0] = 0;
    IPathToSnd::sndimp->GetDefaultPlayOpts(mPlayOpts);
    mHandle = -1;
    mMaxRequests = maxrequests;
    mPitchMult = kPathUnitMult;
    mStretchMult = kPathUnitMult;

    if (maxrequests < 1)
        mMaxRequests = 1;
    mRequests = (PATHQUEUEINFO *)PATHI_memalloc(mMaxRequests * sizeof(PATHQUEUEINFO));
#line 334
    PATHI_ASSERT(mRequests);
    if (mRequests == NULL)
        mMaxRequests = 0;

    for (int request = 0; request < mMaxRequests; ++request)
    {
        // An empty slot: the binary stores the float -1.0f (0xBF800000) as its handle, and
        // CheckStatus reads the handles back as floats.
        *(float *)&mRequests[request].requesthandle = -1.0f;
        mRequests[request].node = -1;
        mRequests[request].timeremaining = 0;
        mRequests[request].duration = 0;
    }
}

/**
  \brief Frees the request queue, releases the voices and frees the voice data and plug-in setup.
*/
// 0x837565D0
PathTrackRWAudioCore::~PathTrackRWAudioCore()
{
    AudioCoreLock lock(true);
    PATHI_memfree(mRequests);

    if (pVoiceData != NULL)
    {
        for (int voice = 0; voice < mMaxVoices; ++voice)
        {
            if (pVoiceData[voice].pVoicePtr != NULL)
            {
                pVoiceData[voice].pVoicePtr->Release();
                pVoiceData[voice].Reset(0);
            }
        }
        PATHI_memfree(pVoiceData);
    }

    PATHI_memfree(mPluginsConfig);
}

/**
  \brief Sets whether new voices get a rechannel plug-in (existing ones keep theirs).
  \param allow  Use a rechannel plug-in.
*/
// 0x83750548
void PathTrackRWAudioCore::AllowRechannel(bool allow)
{
    if (pVoiceData != NULL && pVoiceData->pVoicePtr != NULL && (debugchannels & kPathDebugWarnings))
        PATHI_printf("Changing rechanneling option has no effect on existing voices.");
    mAllowRechannel = allow;
}

/**
  \brief Allocates the voice data in one block: the voices, their FX send slots and the channel
         sets (constructed in place).
*/
// 0x83756718
void PathTrackRWAudioCore::AllocateVoiceData()
{
    if (mMaxVoices < 1)
        mMaxVoices = 1;

    VoiceData *&pVoiceData_ = pVoiceData;
    pVoiceData_ = (VoiceData *)PATHI_memalloc(mMaxVoices * (sizeof(VoiceData) + mMaxFXSends * sizeof(FXSendInfo)) +
                                              mMaxChannelSets * sizeof(Pan2D1ChannelSet));
#line 390
    PATHI_ASSERT(pVoiceData_);

    if (pVoiceData_ == NULL)
    {
        mMaxRequests = 0;
        return;
    }

    // The FX send slots follow the voices, the channel sets follow the slots.
    FXSendInfo *sendInfo = (FXSendInfo *)&pVoiceData[mMaxVoices];
    for (int voice = 0; voice < mMaxVoices; ++voice)
    {
        pVoiceData[voice].pFXSendInfo = sendInfo;
        pVoiceData[voice].Reset(mMaxFXSends);
        sendInfo += mMaxFXSends;
    }

    if (mMaxChannelSets > 0)
    {
        pChannelSets = (Pan2D1ChannelSet *)sendInfo;
        memset(pChannelSets, 0, mMaxChannelSets * sizeof(Pan2D1ChannelSet));
    }

    for (int set = 0; set < mMaxChannelSets; ++set)
        new (&pChannelSets[set]) Pan2D1ChannelSet;
}

/**
  \brief Builds the plug-in setup of the track's voices: player, rechannel (if allowed), resample,
         a route per channel set, and for up to 6 channels the FX sends and the dry send.
*/
// 0x83756940
void PathTrackRWAudioCore::SetupPluginsConfig()
{
    rw::audio::core::PlugInConfig *&pluginsConfig = mPluginsConfig;
#line 425
    PATHI_ASSERT(pluginsConfig == NULL);

    AudioCoreLock lock(true);
    rw::audio::core::PlugInRegistry *registry = lock.pSystem->GetPlugInRegistry();
    mPlayerConstructorParams.maxRequests = (float)mMaxRequests;
    pluginsConfig = (rw::audio::core::PlugInConfig *)PATHI_memalloc(
        (GetMaxChannelSets() + GetMaxFXSends() + 4) * sizeof(rw::audio::core::PlugInConfig));
    mNumPlugins = 0;

    rw::audio::core::PlugInConfig config;

    config.plugInHandle = registry->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID);
    config.outputChannels = mNumChannels;
    config.pConstructorParams = &mPlayerConstructorParams;
    int playerplugin = mNumPlugins++;
    mPluginIndex_Player = playerplugin;
    mPluginsConfig[playerplugin] = config;

    config.plugInHandle = registry->GetPlugInHandle(rw::audio::core::Rechannel::GUID);
    config.outputChannels = mNumChannels;
    config.pConstructorParams = NULL;
    if (mAllowRechannel)
    {
        int rechannelplugin = mNumPlugins++;
        mPluginIndex_Rechannel = rechannelplugin;
        mPluginsConfig[rechannelplugin] = config;
    }

    config.plugInHandle = registry->GetPlugInHandle(rw::audio::core::Resample::GUID);
    config.outputChannels = mNumChannels;
    config.pConstructorParams = NULL;
    int resampleplugin = mNumPlugins++;
    mPluginIndex_Resample = resampleplugin;
    mPluginsConfig[resampleplugin] = config;

    // The sends handle at most 6 channels.
    unsigned char sendChannels = mNumChannels;
    if (sendChannels > 6)
        sendChannels = 6;

    config.plugInHandle = registry->GetPlugInHandle(rw::audio::core::Route::GUID);
    if (config.plugInHandle == NULL)
    {
        registry->RegisterPlugInRunTime(rw::audio::core::Route::GetPlugInDescRunTime());
        config.plugInHandle = registry->GetPlugInHandle(rw::audio::core::Route::GUID);
    }
    config.outputChannels = mNumChannels;
    config.pConstructorParams = NULL;
    mRoutePluginIndex = GetMaxChannelSets() > 0 ? mNumPlugins : -1;
    for (int route = 0; route < GetMaxChannelSets(); ++route)
    {
        if (route == 0)
            mPluginIndex_Routes = mNumPlugins;
        mPluginsConfig[mNumPlugins] = config;
        ++mNumPlugins;
    }

    if (mNumChannels <= 6)
    {
        config.plugInHandle = registry->GetPlugInHandle(rw::audio::core::Send::GUID);
        config.outputChannels = sendChannels;
        config.pConstructorParams = NULL;
        for (int send = 0; send < GetMaxFXSends(); ++send)
        {
            if (send == 0)
                mPluginIndex_FxSends = mNumPlugins;
            mPluginsConfig[mNumPlugins] = config;
            ++mNumPlugins;
        }

        int sendplugin = mNumPlugins++;
        mPluginIndex_Send = sendplugin;
        mPluginsConfig[sendplugin] = config;
    }
}

/**
  \brief Maps a channel set's source channels to target channels and connects its routes on the
         playing voice.
  \param channelset  The channel set.
  \param channel     First source channel, then (in the variable arguments) its target channel and
                     further source/target pairs, ended by a negative channel.
*/
// 0x83756D38
void PathTrackRWAudioCore::RouteChannels(short channelset, int channel, ...)
{
    if (pVoiceData == NULL)
        AllocateVoiceData();
#line 564
    PATHI_ASSERT(pChannelSets);
#line 565
    PATHI_ASSERT(channelset < mMaxChannelSets);

    va_list channels;
    va_start(channels, channel);
    if (channelset >= 0 && pChannelSets[channelset].channelset < 0)
        ++mNumChannelSets;
    pChannelSets[channelset].MapChannels(channel, channels);

    if (pChannelSets[channelset].pVoice == NULL)
        SetupChannelVoice(channelset);

    if (pVoiceData->pVoicePtr != NULL)
    {
        AudioCoreLock lock(true);
        RouteChannels(*pVoiceData, ROUTE_CONNECT);

        if (pChannelSets[channelset].pSendPlugin != NULL)
        {
            rw::audio::core::PlugIn *submix = static_cast<PathToRWAudioCore *>(IPathToSnd::sndimp)->GetDrySubmixPlugin();
            if (submix == NULL)
                submix = lock.pSystem->GetMasteringSubMix();
            pChannelSets[channelset].pSendPlugin->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &submix);
        }
    }
}

/**
  \brief Removes a channel set: disconnects the voice's routes and resets the set.
  \param channelset  The channel set.
*/
// 0x837505B8
void PathTrackRWAudioCore::RemoveChannelSet(short channelset)
{
    if (pVoiceData == NULL)
        return;

#line 608
    PATHI_ASSERT(pChannelSets);
#line 609
    PATHI_ASSERT(channelset < mMaxChannelSets);

    if (channelset >= 0 && pChannelSets[channelset].channelset >= 0)
        --mNumChannelSets;
    if (pVoiceData->pVoicePtr != NULL)
        RouteChannels(*pVoiceData, ROUTE_DISCONNECT);
    pChannelSets[channelset].Reset();
}

/**
  \brief Sets up a channel set's panning: its output channels, speaker angles and normalization.
  \param channelset     The channel set.
  \param numchannels    Its output channels.
  \param frontAngle     Front speaker angle.
  \param rearAngle      Rear speaker angle.
  \param normalization  How the panner normalizes the gains.
*/
// 0x837506D0
void PathTrackRWAudioCore::AddChannelSet(short channelset, short numchannels, float frontAngle, float rearAngle, ChannelNormalization normalization)
{
    if (pVoiceData == NULL)
        AllocateVoiceData();
#line 627
    PATHI_ASSERT(pVoiceData);
#line 628
    PATHI_ASSERT(pChannelSets);
#line 629
    PATHI_ASSERT(channelset < mMaxChannelSets);

    pChannelSets[channelset].numtargetchannels = (unsigned char)numchannels;
    pChannelSets[channelset].frontAngle = frontAngle;
    pChannelSets[channelset].rearAngle = rearAngle;
    pChannelSets[channelset].normalization = normalization;
}

/**
  \brief Creates a channel set's voice: submix, Pan2D1 (with the set's angles and normalization) and
         send plug-ins, the send connected to the dry submix (or the mastering submix).
  \param channelset  The channel set.
*/
// 0x83756F28
void PathTrackRWAudioCore::SetupChannelVoice(short channelset)
{
#line 643
    PATHI_ASSERT(pChannelSets);
#line 644
    PATHI_ASSERT(channelset < mMaxChannelSets);

    AudioCoreLock lock(true);
    Pan2D1ChannelSet *set = &pChannelSets[channelset];
    rw::audio::core::PlugInRegistry *registry = lock.pSystem->GetPlugInRegistry();
    rw::audio::core::PlugInDescRunTime *submixHandle = registry->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = registry->GetPlugInHandle(rw::audio::core::Pan2D1::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = registry->GetPlugInHandle(rw::audio::core::Send::GUID);

    rw::audio::core::Pan2D1::ConstructorParams pan2D1Params;
    pan2D1Params.frontAngle = set->frontAngle;
    pan2D1Params.rearAngle = set->rearAngle;
    pan2D1Params.normalizationMode = (float)set->normalization;

    // The panner and the send work on an even number of channels.
    unsigned char panChannels = set->numtargetchannels;
    if (panChannels > 2 * (panChannels >> 1))
        ++panChannels;

    rw::audio::core::PlugInConfig configs[3];
    configs[0].pConstructorParams = NULL;
    configs[0].plugInHandle = submixHandle;
    configs[0].outputChannels = set->numtargetchannels;
    configs[1].pConstructorParams = &pan2D1Params;
    configs[1].plugInHandle = panHandle;
    configs[1].outputChannels = panChannels;
    configs[2].pConstructorParams = NULL;
    configs[2].plugInHandle = sendHandle;
    configs[2].outputChannels = panChannels;

    rw::audio::core::PlugIn **pPlugInPtrs;
    set->pVoice = rw::audio::core::Voice::CreateInstance(1, 3, configs, &pPlugInPtrs, rw::audio::core::System::GetInstance());
    set->pSubmixPlugin = pPlugInPtrs[0];
    set->pPan2D1Plugin = pPlugInPtrs[1];
    set->pSendPlugin = pPlugInPtrs[2];

    rw::audio::core::PlugIn *submix = static_cast<PathToRWAudioCore *>(IPathToSnd::sndimp)->GetDrySubmixPlugin();
    if (submix == NULL)
        submix = lock.pSystem->GetMasteringSubMix();
    pPlugInPtrs[2]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &submix);
}

/**
  \brief Releases the voices the audio core expelled and closes the gap in the voice list.
*/
// 0x83757138
void PathTrackRWAudioCore::ReleaseExpelledVoices()
{
    if (pVoiceData == NULL)
        return;

    AudioCoreLock lock(true);
    for (int voice = 0; voice < mMaxVoices; ++voice)
    {
        rw::audio::core::Voice *pVoice = pVoiceData[voice].pVoicePtr;
        if (pVoice != NULL && pVoice->IsExpelled())
        {
            pVoice->Release();
            if (voice < mMaxVoices)
            {
                memmove(&pVoiceData[voice], &pVoiceData[voice + 1], (mMaxVoices - voice) * sizeof(VoiceData) - sizeof(VoiceData));
                pVoiceData[mMaxVoices - 1].Reset(mMaxFXSends);
            }
        }
    }
}

/**
  \brief Creates a voice with the track's plug-in setup, connects its send and applies the track's
         volume, pitch, FX send and routes (each level set to another value first, so it is applied).
  \param voiceData  The voice slot.
  \return           true.
*/
// 0x83757218
bool PathTrackRWAudioCore::CreateVoice(PathTrackRWAudioCore::VoiceData &voiceData)
{
    if (mPluginsConfig == NULL)
        SetupPluginsConfig();

    AudioCoreLock lock(true);
    voiceData.Reset(0);
    voiceData.pVoicePtr = rw::audio::core::Voice::CreateInstance(0, mNumPlugins, mPluginsConfig, &voiceData.pPlugInPtrs,
                                                                 rw::audio::core::System::GetInstance());

    if (mPluginIndex_Send >= 0)
    {
        rw::audio::core::PlugIn *submix = static_cast<PathToRWAudioCore *>(IPathToSnd::sndimp)->GetDrySubmixPlugin();
        if (submix == NULL)
            submix = lock.pSystem->GetMasteringSubMix();
        voiceData.pPlugInPtrs[mPluginIndex_Send]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &submix);
    }

    int volume = GetVolume();
    SetVolume(volume > 0 ? 0 : 1);
    SetVolume(volume);

    int pitchmult = GetPitchMult();
    SetPitchMult(pitchmult > 0 ? pitchmult - 1 : 1);
    SetPitchMult(pitchmult);

    SetFXSendLevel(mFXBus, mFXSendLevel);
    RouteChannels(voiceData, ROUTE_CONNECT);
    return true;
}

/**
  \brief Connects (or disconnects) the voice's route plug-ins to the channel sets' submixes: each
         run of consecutive source and target channels is one route.
  \param voiceData    The voice.
  \param routeSwitch  ROUTE_CONNECT or ROUTE_DISCONNECT (connects to no submix).
*/
// 0x837573E0
void PathTrackRWAudioCore::RouteChannels(PathTrackRWAudioCore::VoiceData &voiceData, PathTrackRWAudioCore::RouteSwitch routeSwitch)
{
    AudioCoreLock lock(true);
    int routeIndex = mRoutePluginIndex;

    for (int set = 0; set < mMaxChannelSets; ++set)
    {
        Pan2D1ChannelSet *channelSet = &pChannelSets[set];
        rw::audio::core::Route::ConnectByPointerParams routeConnectParams;
        routeConnectParams.pSubMix = routeSwitch == ROUTE_CONNECT ? channelSet->pSubmixPlugin : NULL;
        routeConnectParams.sourceChannel = -1.0f;
        routeConnectParams.targetChannel = -1.0f;
        routeConnectParams.numChannels = 0.0f;

        for (unsigned int channel = 0; channel < channelSet->numsourcechannels; ++channel)
        {
            bool endOfRun = false;
            unsigned int source = channelSet->sourcechannels[channel];
            unsigned int target = channelSet->targetchannels[channel];
            if (routeConnectParams.numChannels == 0.0f)
            {
                routeConnectParams.numChannels += 1.0f;
                routeConnectParams.sourceChannel = (float)source;
                routeConnectParams.targetChannel = (float)target;
            }
            else if (source - 1 == channelSet->sourcechannels[channel - 1] &&
                     target - 1 == channelSet->targetchannels[channel - 1])
            {
                routeConnectParams.numChannels += 1.0f;
            }
            else
            {
                // Not consecutive: connect the run so far, then start a new one at this channel.
                endOfRun = true;
                --channel;
            }

            if (endOfRun || channel + 1 >= channelSet->numsourcechannels)
            {
                if (debugchannels & kPathDebugChannelVolume)
                    PATHI_logf("Route::ConnectByPointerParams channelset=%d, routeIndex=%d, pSubMix=0x%X, sourceChannel=%.1f, targetChannel=%.1f, numChannels=%.1f\n",
                               set, routeIndex, routeConnectParams.pSubMix, routeConnectParams.sourceChannel, routeConnectParams.targetChannel, routeConnectParams.numChannels);
                voiceData.pPlugInPtrs[routeIndex++]->Event(rw::audio::core::Route::EVENT_CONNECTBYPOINTER, &routeConnectParams);
                routeConnectParams.numChannels = 0.0f;
            }
        }
    }
}

/**
  \brief Connects a free FX send of a voice to the submix plug-in of an FX bus (send level 0).
  \param fxbus  The FX bus.
  \param voice  The voice.
  \return       The FX send index the bus uses, or -1 if no send is free.
*/
// 0x83757600
int PathTrackRWAudioCore::ConnectFXSubmix(int fxbus, PathTrackRWAudioCore::VoiceData *voice)
{
    int sendIndex = GetFXSendIndex(fxbus, voice, false);
    if (sendIndex >= 0)
        return sendIndex;

    int freeIndex = GetFXSendIndex(-1, voice, false);
    if (freeIndex >= 0)
    {
        for (FXSubmixPlugin *plugin = static_cast<PathToRWAudioCore *>(IPathToSnd::sndimp)->GetFXSubmixPlugins();
             plugin != NULL; plugin = plugin->pNext)
        {
            if (plugin->fxbus == fxbus)
            {
                AudioCoreLock rwaudiocorelock(true);
                voice->pFXSendInfo[freeIndex].fxbus = plugin->fxbus;
                if (voice->pFXSendInfo[freeIndex].fxlevel < 0)
                    voice->pFXSendInfo[freeIndex].fxlevel = 0;

                rw::audio::core::PlugIn *fxsendplugin = voice->pPlugInPtrs[mPluginIndex_FxSends + freeIndex];
                rw::audio::core::PlugIn *submix = plugin->pSubmixPlugin;
                fxsendplugin->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &submix);
                if (fxsendplugin != NULL)
                    fxsendplugin->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
                break;
            }
        }
    }

    return freeIndex;
}

/**
  \brief Disconnects the FX send a voice uses for an FX bus and frees it.
  \param fxbus  The FX bus.
  \param voice  The voice.
*/
// 0x83757750
void PathTrackRWAudioCore::DisconnectFXSubmix(int fxbus, PathTrackRWAudioCore::VoiceData *voice)
{
    int sendIndex = GetFXSendIndex(fxbus, voice, false);
    if (sendIndex < 0)
        return;

    AudioCoreLock lock(true);
    rw::audio::core::PlugIn *fxsendplugin = voice->pPlugInPtrs[mPluginIndex_FxSends + sendIndex];
    rw::audio::core::PlugIn *noSubmix = NULL;
    fxsendplugin->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &noSubmix);
    voice->pFXSendInfo[sendIndex].fxbus = -1;
    voice->pFXSendInfo[sendIndex].fxlevel = -1;
}

/**
  \brief Finds the FX send a voice uses for an FX bus, connecting a free one if asked.
  \param fxbus    The FX bus (-1 finds a free send).
  \param voice    The voice.
  \param connect  Connect a free send when the bus has none.
  \return         The FX send index, or -1.
*/
// 0x83750810
int PathTrackRWAudioCore::GetFXSendIndex(int fxbus, PathTrackRWAudioCore::VoiceData *voice, bool connect)
{
    if (mPluginIndex_FxSends < 0)
        return -1;

    for (int sendIndex = 0; sendIndex < GetMaxFXSends(); ++sendIndex)
    {
        if (voice->pFXSendInfo[sendIndex].fxbus == fxbus)
            return sendIndex;
    }

    if (connect)
        return ConnectFXSubmix(fxbus, voice);
    return -1;
}

/**
  \brief Returns the pitch multiplier.
  \return  The multiplier (4096 = normal speed).
*/
// 0x837508D8
int PathTrackRWAudioCore::GetPitchMult()
{
    return mPitchMult;
}

/**
  \brief Returns the stretch multiplier.
  \return  The multiplier (4096 = normal speed).
*/
// 0x837508E0
int PathTrackRWAudioCore::GetStretchMult()
{
    return mStretchMult;
}

/**
  \brief Releases expelled voices and rebuilds the status from the player plug-in: the requests
         before the current one are expired, the current one has the sample's remaining time,
         later ones their full duration; the first empty or finished slot is cleared.
*/
// 0x837577F0
void PathTrackRWAudioCore::CheckStatus()
{
    AudioCoreLock lock(true);
    ReleaseExpelledVoices();

    PATHSTATUS *status = &mStatus;
    memset(status, 0, sizeof(PATHSTATUS));
    status->playingnode = -1;
    mStatus.currentrequest = -1;
    mStatus.currentnode = -1;
    mStatus.readyforrequest = 1;

    if (pVoiceData == NULL || pVoiceData->pVoicePtr == NULL)
        return;

    mUpdateStatus = 1;
    float currentrequest = 0.0f;
    mActiveRequests = 0;
    double sampleposition = 0.0;
    double samplelength = 0.0;
    pVoiceData->pPlugInPtrs[mPluginIndex_Player]->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETCURRENTREQUEST, &currentrequest);
    pVoiceData->pPlugInPtrs[mPluginIndex_Player]->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETSAMPLEPOSITION, &sampleposition);
    pVoiceData->pPlugInPtrs[mPluginIndex_Player]->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETSAMPLELENGTH, &samplelength);
    bool printit = (debugcount++ % 50) == (unsigned __int64)-1;

    for (int slot = 0; slot < mMaxRequests; ++slot)
    {
        PATHQUEUEINFO *request = &mRequests[slot];
        request->timeremaining = 0;
        ++mActiveRequests;

        // The handles are kept as floats (see the constructor).
        float requesthandle = *(float *)&request->requesthandle;
        if (requesthandle == -1.0f)
            break;

        if (requesthandle < currentrequest)
        {
            request->timeremaining = 0;
            if (printit)
                printf("slot = %d requesthandle = %f: expired, replaced\n", slot, requesthandle);
        }
        else if (requesthandle == currentrequest)
        {
            request->timeremaining = (int)((samplelength - sampleposition) * 1000.0);
            if (printit)
                printf("slot = %d, requesthandle = %f: timeremaining = %d ms\n", slot, requesthandle, mRequests[slot].timeremaining);
        }
        else if (requesthandle > currentrequest)
        {
            request->timeremaining = request->duration;
            if (printit)
                printf("slot = %d requesthandle = %f: pending, duration = %d ms\n", slot, requesthandle, mRequests[slot].timeremaining);
        }

        request = &mRequests[slot];
        if (request->timeremaining <= 0)
        {
            *(float *)&mRequests[slot].requesthandle = -1.0f;
            mRequests[slot].node = -1;
            mRequests[slot].timeremaining = 0;
            mRequests[slot].duration = 0;
            break;
        }

        mStatus.timeleftinnode = request->timeremaining;
        mStatus.timebuffered = 0;
        mStatus.timeremaining += request->timeremaining;
        if (request->node >= 0)
        {
            status->playingnode = request->node;
            mStatus.playingbeat = request->beat;
        }
    }

    if (printit)
        printf("currentrequest = %f, timeremaining %d ms, playingnode %d\n", currentrequest, mStatus.timeremaining, status->playingnode);

    mStatus.currentnode = mRequests[0].node;
    mStatus.currentrequest = mRequests[0].requesthandle;
    mStatus.nodeduration = mRequests[0].duration;
    if (mActiveRequests >= mMaxRequests)
        mStatus.readyforrequest = 0;
    mUpdateStatus = 0;
}

/**
  \brief Returns the track's status, updated if needed: bar and beat durations from the playing
         node, the playing beat, the time left in the bar and beat, all times scaled by the pitch and
         stretch multipliers (0x7FFFFFFF when the scale is 0).
  \param psps  Receives the status.
  \return      1.
*/
// 0x83757B68
int PathTrackRWAudioCore::GetPathStatus(PATHSTATUS *psps)
{
    if (mUpdateStatus)
        CheckStatus();

    int beatduration = mStatus.nodeduration;
    int barduration = mStatus.nodeduration;
    if (mStatus.playingnode >= 0)
    {
        PATHFINDNODE *node = PATHI_getnode(mStatus.playingnode);
        if (node != NULL && node->bars != 0)
        {
            mStatus.barduration = mStatus.nodeduration / node->bars;
            barduration /= node->bars;
            if (node->beats != 0)
            {
                mStatus.beatduration = mStatus.nodeduration / (node->beats * node->bars);
                beatduration /= node->beats * node->bars;
            }
        }
    }

    mStatus.playingbeat = mStatus.beatduration != 0 ? (mStatus.nodeduration - mStatus.timeleftinnode) / mStatus.beatduration + 1 : 0;
    mStatus.timeleftinbar = barduration > 0 ? (mStatus.timeleftinnode + 1) % barduration : 0;
    mStatus.timeleftinbeat = beatduration > 0 ? (mStatus.timeleftinnode + 1) % beatduration : 0;

    if (mPitchMult != kPathUnitMult || mStretchMult != kPathUnitMult)
    {
        double pitchscale = mPitchMult != 0 ? 4096.0 / mPitchMult : 0.0;
        double stretchscale = mStretchMult != 0 ? mStretchMult * (1.0 / 4096.0) : 0.0;
        double scale = stretchscale * pitchscale;
        if (scale == 0.0)
        {
            mStatus.beatduration = 0x7FFFFFFF;
            mStatus.barduration = 0x7FFFFFFF;
            mStatus.nodeduration = 0x7FFFFFFF;
            mStatus.timeleftinbeat = 0x7FFFFFFF;
            mStatus.timeleftinbar = 0x7FFFFFFF;
            mStatus.timeleftinnode = 0x7FFFFFFF;
            mStatus.timeremaining = 0x7FFFFFFF;
            mStatus.timebuffered = 0x7FFFFFFF;
        }
        else
        {
            mStatus.nodeduration = (unsigned int)(mStatus.nodeduration * scale);
            mStatus.barduration = (unsigned int)(mStatus.barduration * scale);
            mStatus.beatduration = (unsigned int)(mStatus.beatduration * scale);
            mStatus.timeleftinnode = (unsigned int)(mStatus.timeleftinnode * scale);
            mStatus.timeleftinbar = (unsigned int)(mStatus.timeleftinbar * scale);
            mStatus.timeleftinbeat = (unsigned int)(mStatus.timeleftinbeat * scale);
            mStatus.timebuffered = (unsigned int)(mStatus.timebuffered * scale);
            mStatus.timeremaining = (unsigned int)(mStatus.timeremaining * scale);
        }
    }

    memcpy(psps, &mStatus, sizeof(PATHSTATUS));
    return 1;
}

/**
  \brief Tells whether the track can queue another request (status updated if needed).
  \return  Nonzero if it can.
*/
// 0x837508E8
int PathTrackRWAudioCore::ReadyForNewRequest()
{
    if (mUpdateStatus)
        CheckStatus();
    return mStatus.readyforrequest;
}

/**
  \brief Returns the buffered time of the last status.
  \return  Milliseconds.
*/
// 0x83750930
int PathTrackRWAudioCore::TimeBuffered()
{
    return mStatus.timebuffered;
}

/**
  \brief Sets the track's gain (0 to 1) and updates the send levels.
  \param gain  The gain.
  \return      0, or kPathErrorInvalid for a gain out of range.
*/
// 0x83750938
int PathTrackRWAudioCore::SetGain(float gain)
{
    if (gain < 0.0f || gain > 1.0f)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugVolume))
            PATHI_printf("SetGain invalid gain %f\n", gain);
        return kPathErrorInvalid;
    }

    if (mGain != gain)
    {
        if (debugchannels & (kPathDebugVolume | kPathDebugFades))
            PATHI_logf("PF_gn  ( %s )  GAIN %f -> %f.\n", mName, mGain, gain);
        mGain = gain;
        UpdateSendGain();
    }

    return 0;
}

/**
  \brief Sets the track's volume (0 to 127) and updates the send levels.
  \param volume  The volume.
  \return        0, -1 if the current volume is invalid, or kPathErrorInvalid for a volume out of range.
*/
// 0x83750A28
int PathTrackRWAudioCore::SetVolume(int volume)
{
    if (volume < 0 || volume > kPathFullLevel)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugVolume))
            PATHI_printf("SetVolume invalid volume %d\n", volume);
        return kPathErrorInvalid;
    }

    int oldvolume = GetVolume();
    if (oldvolume != volume)
    {
        if (oldvolume < 0)
            return -1;
        if (debugchannels & (kPathDebugVolume | kPathDebugFades))
            PATHI_logf("PF_vl  ( %s )  VOLUME %d -> %d.\n", mName, oldvolume, volume);
        mVolume = volume;
        UpdateSendGain();
    }

    return 0;
}

/**
  \brief Sets the track's dry level (0 to 127) and updates the send levels.
  \param drylevel  The dry level.
  \return          0, -1 if the current level is invalid, or kPathErrorInvalid for a level out of range.
*/
// 0x83750B08
int PathTrackRWAudioCore::SetDryLevel(int drylevel)
{
    if (drylevel < 0 || drylevel > kPathFullLevel)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugLevels))
            PATHI_printf("SetDryLevel invalid drylevel %d\n", drylevel);
        return kPathErrorInvalid;
    }

    int olddrylevel = GetDryLevel();
    if (olddrylevel != drylevel)
    {
        if (olddrylevel < 0)
            return -1;
        if (debugchannels & kPathDebugLevels)
            PATHI_logf("PF_dr  ( %s )  DRYLEVEL -> %d.\n", mName, drylevel);
        mDryLevel = drylevel;
        UpdateSendGain();
    }

    return 0;
}

/**
  \brief Applies gain, dry level and volume to the voice's dry send and reapplies every channel
         set's levels.
*/
// 0x83757E90
void PathTrackRWAudioCore::UpdateSendGain()
{
    if (pVoiceData == NULL || pVoiceData->pVoicePtr == NULL || mPluginIndex_Send < 0)
        return;

    AudioCoreLock rwaudiocorelock(true);
    int drylevel = GetDryLevel();
    float drygain = GetGain() * (float)drylevel * PATH_LEVEL_SCALE;
    int volume = GetVolume();
    pVoiceData->pPlugInPtrs[mPluginIndex_Send]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN,
                                                             (float)volume * drygain * PATH_LEVEL_SCALE);

    for (short set = 0; set < mMaxChannelSets; ++set)
    {
        int sendvolume;
        int mainlevel;
        int centrelevel;
        int lfelevel;
        GetChannelsVolume(set, sendvolume, mainlevel, centrelevel, lfelevel);
        SetChannelsVolume(set, sendvolume, mainlevel, centrelevel, lfelevel);
    }
}

/**
  \brief Returns a channel set's levels.
  \param channelset   The channel set.
  \param sendvolume   Receives the send level (-1 without channel sets).
  \param mainlevel    Receives the main level.
  \param centrelevel  Receives the centre level.
  \param lfelevel     Receives the LFE level.
*/
// 0x83750BE0
void PathTrackRWAudioCore::GetChannelsVolume(short channelset, int &sendvolume, int &mainlevel, int &centrelevel, int &lfelevel)
{
    lfelevel = -1;
    centrelevel = -1;
    mainlevel = -1;
    sendvolume = -1;

    if (pChannelSets != NULL)
    {
        Pan2D1ChannelSet *set = &pChannelSets[channelset];
        sendvolume = set->sendgain;
        mainlevel = set->mainlevel;
        centrelevel = set->centrelevel;
        lfelevel = set->lfelevel;
    }
}

/**
  \brief Returns a channel set's pan (unchanged without channel sets).
  \param channelset  The channel set.
  \param angle       Receives the pan angle.
  \param distance    Receives the pan distance.
  \param pansize     Receives the pan size.
  \param pantwist    Receives the pan twist.
*/
// 0x83750C30
void PathTrackRWAudioCore::GetChannelsPosition(short channelset, int &angle, int &distance, int &pansize, int &pantwist)
{
    if (pChannelSets != NULL)
    {
        Pan2D1ChannelSet *set = &pChannelSets[channelset];
        angle = set->angle;
        distance = set->distance;
        pansize = set->pansize;
        pantwist = set->pantwist;
    }
}

/**
  \brief Sets a channel set's levels (scaled by the track gain) on its send and panner; a negative
         level is left unchanged. The send volume also sets the main level: the mainlevel argument
         is not used.
  \param channelset   The channel set.
  \param sendvolume   Send and main level (0 to 127).
  \param mainlevel    Unused.
  \param centrelevel  Centre level.
  \param lfelevel     LFE level.
  \return             0, or kPathErrorNoChannelSets.
*/
// 0x83758018
int PathTrackRWAudioCore::SetChannelsVolume(short channelset, int sendvolume, int mainlevel, int centrelevel, int lfelevel)
{
    if (pChannelSets == NULL)
        return kPathErrorNoChannelSets;

    Pan2D1ChannelSet *set = &pChannelSets[channelset];
    rw::audio::core::PlugIn *panplugin = set->pPan2D1Plugin;
    rw::audio::core::PlugIn *sendplugin = set->pSendPlugin;
    if (set->pVoice == NULL || panplugin == NULL)
        return 0;

    AudioCoreLock rwaudiocorelock(true);
    if (debugchannels & kPathDebugVolume)
        PATHI_printf("( %.8s )  CHANNELSVOLUME [%d]: sendvol %d, mainlevel %d, centrelevel %d, lfelevel %d\n",
                     mName, channelset, sendvolume, mainlevel, centrelevel, lfelevel);

    float gain = GetGain();
    if (sendvolume >= 0)
    {
        float level = (float)sendvolume * gain;
        sendplugin->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, level * PATH_LEVEL_SCALE);
        set->sendgain = sendvolume;
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETMAINLEVEL, level * PATH_LEVEL_SCALE);
        set->mainlevel = sendvolume;
    }

    if (centrelevel >= 0)
    {
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETCENTERLEVEL, (float)centrelevel * gain * PATH_LEVEL_SCALE);
        set->centrelevel = centrelevel;
    }

    if (lfelevel >= 0)
    {
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETLFELEVEL, (float)lfelevel * gain * PATH_LEVEL_SCALE);
        set->lfelevel = lfelevel;
    }

    return 0;
}

/**
  \brief Sets a channel set's pan on its panner; a negative value is left unchanged. Values count
         0x4000 for a full turn (angle, twist) or a distance or size of 1000.
  \param channelset  The channel set.
  \param angle       Pan angle.
  \param distance    Pan distance.
  \param pansize     Pan size.
  \param pantwist    Pan twist.
  \return            0, or kPathErrorNoChannelSets.
*/
// 0x837581D0
int PathTrackRWAudioCore::SetChannelsPosition(short channelset, int angle, int distance, int pansize, int pantwist)
{
    if (pChannelSets == NULL)
        return kPathErrorNoChannelSets;

    Pan2D1ChannelSet *set = &pChannelSets[channelset];
    rw::audio::core::PlugIn *panplugin = set->pPan2D1Plugin;
    if (set->pVoice == NULL || panplugin == NULL)
        return 0;

    AudioCoreLock rwaudiocorelock(true);
    float fangle = (float)(angle % kPathPanUnit) * PATH_PAN_SCALE;
    float fdistance = (float)distance * PATH_PAN_SCALE;
    float fpansize = (float)pansize * PATH_PAN_SCALE;
    float ftwist = (float)(pantwist % kPathPanUnit) * PATH_PAN_SCALE;
    if (debugchannels & kPathDebugPanning)
        PATHI_printf("( %.8s )  CHANNELSPOSITION [%d] : fangle %.2f, fdistance %.2f, fpansize %.2f, ftwist %.2f\n",
                     mName, channelset, fangle, fdistance, fpansize, ftwist);

    if (angle >= 0)
    {
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, fangle * 360.0f);
        set->angle = angle;
    }

    if (distance >= 0)
    {
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANDISTANCE, fdistance * 1000.0f);
        set->distance = distance;
    }

    if (pansize >= 0)
    {
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANSIZE, fpansize * 1000.0f);
        set->pansize = pansize;
    }

    if (pantwist >= 0)
    {
        panplugin->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANTWIST, ftwist * 360.0f);
        set->pantwist = pantwist;
    }

    return 0;
}

/**
  \brief Sets the level of an FX bus on every voice (scaled by the track gain), connecting a send
         for a positive level and disconnecting it for 0 or less.
  \param fxbus  The FX bus.
  \param level  The send level.
  \return       0, or kPathErrorInvalid if a voice has no free send.
*/
// 0x837583D0
int PathTrackRWAudioCore::SetFXSendLevel(int fxbus, int level)
{
#line 1432
    PATHI_ASSERT(fxbus >= 0);

    AudioCoreLock lock(false);
    mFXSendLevel = level;
    mFXBus = fxbus;

    for (int voice = 0; voice < mMaxVoices; ++voice)
    {
        if (pVoiceData == NULL || pVoiceData[voice].pVoicePtr == NULL)
            continue;

        VoiceData *voiceData = &pVoiceData[voice];
        int sendIndex = GetFXSendIndex(fxbus, voiceData, level > 0);
        if (sendIndex >= 0)
        {
            if (debugchannels & kPathDebugLevels)
                PATHI_logf("PF_fx  ( %s )  FXSENDLEVEL voice %d bus %d -> %d.\n", mName, voice, fxbus, level);
            voiceData->pFXSendInfo[sendIndex].fxlevel = level;

            float sendgain = GetGain() * (float)level * PATH_LEVEL_SCALE;
            rw::audio::core::PlugIn *fxsendplugin = voiceData->pPlugInPtrs[mPluginIndex_FxSends + sendIndex];
#line 1465
            PATHI_ASSERT(fxsendplugin);
            lock.Lock();
            if (fxsendplugin != NULL)
                fxsendplugin->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, sendgain);
            if (level <= 0)
                DisconnectFXSubmix(fxbus, voiceData);
        }
        else if (level > 0)
        {
            if (debugchannels & (kPathDebugWarnings | kPathDebugLevels))
                PATHI_printf("SetFXSendLevel: could not connect voice %d to fxbus %d\n", voice, fxbus);
            return kPathErrorInvalid;
        }
    }

    return 0;
}

/**
  \brief Sets the pitch multiplier (0 to 0x4000) on the resample plug-in.
  \param pitchmult  The multiplier (4096 = normal speed).
  \return           0, -1 if unchanged or the current one is invalid, or kPathErrorInvalid.
*/
// 0x83758640
int PathTrackRWAudioCore::SetPitchMult(int pitchmult)
{
    if (pitchmult < 0 || pitchmult > 4 * kPathUnitMult)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugLevels))
            PATHI_printf("SetPitchMult invalid pitchmult %d\n", pitchmult);
        return kPathErrorInvalid;
    }

    int oldpitchmult = GetPitchMult();
    if (oldpitchmult == pitchmult || oldpitchmult < 0)
        return -1;

    if (debugchannels & kPathDebugLevels)
        PATHI_logf("PF_pm  ( %s )  PITCHMULT %d -> %d.\n", mName, oldpitchmult, pitchmult);
    mPitchMult = pitchmult;

    if (pVoiceData != NULL && pVoiceData->pVoicePtr != NULL)
    {
        AudioCoreLock rwaudiocorelock(true);
        rw::audio::core::PlugIn *resampleplugin = pVoiceData->pPlugInPtrs[mPluginIndex_Resample];
        if (resampleplugin != NULL)
        {
            resampleplugin->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, (float)pitchmult * PATH_MULT_SCALE);
        }
        else
        {
#line 1526
            PATHI_ASSERT(resampleplugin);
        }
    }

    return 0;
}

/**
  \brief Time stretching is not built in (RWAUDIOCORE_ALLOW_TIMESTRETCH).
  \param stretchmult  Unused.
  \return             kPathErrorInvalid.
*/
// 0x83750C70
int PathTrackRWAudioCore::SetStretchMult(int stretchmult)
{
    if (debugchannels & (kPathDebugWarnings | kPathDebugLevels))
        PATHI_printf("SetStretchMult: rebuild PATH with RWAUDIOCORE_ALLOW_TIMESTRETCH defined to use timestretch\n");
    return kPathErrorInvalid;
}

/**
  \brief Sets the track's name (copies 16 characters).
  \param inName  The name.
*/
// 0x83750CB0
void PathTrackRWAudioCore::SetName(const char *inName)
{
    memcpy(mName, inName, sizeof(mName));
}

/**
  \brief Pauses the track (pitch 0) or resumes it (the pitch saved when it was paused).
  \param pause  Nonzero to pause.
  \return       0.
*/
// 0x83750CC0
int PathTrackRWAudioCore::Pause(int pause)
{
    if (debugchannels & kPathDebugLevels)
        PATHI_logf("PF_ps  ( %s )  PAUSE %d.\n", mName, pause);
    int pitchmult = 0;
    if (mPitchMult > 0)
        mSavedPitchMult = mPitchMult;
    if (!pause)
        pitchmult = mSavedPitchMult;
    SetPitchMult(pitchmult);
    return 0;
}

/**
  \brief Allocates a bank track from Path's memory.
  \param size  Size of the object.
  \return      The memory.
*/
// 0x83750D58
void *PathTrackRWAudioCoreBank::operator new(unsigned int size)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees a bank track to Path's memory.
  \param ptr  The object's memory.
*/
// 0x83750D60
void PathTrackRWAudioCoreBank::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

/**
  \brief Creates a bank track with an empty sub bank table.
  \param maxsubbanks  Sub banks the track can hold.
  \param maxrequests  Requests (and voices) of the track.
*/
// 0x837587B0
PathTrackRWAudioCoreBank::PathTrackRWAudioCoreBank(int maxsubbanks, int maxrequests)
: PathTrackRWAudioCore(maxrequests, maxrequests, 1, 10),
  mPatchNum(-1)
{
#line 1652
    PATHI_ASSERT(maxsubbanks);
    mSubBanks = (PATHSUBBANKSTATUS *)PATHI_memalloc(maxsubbanks * sizeof(PATHSUBBANKSTATUS));
#line 1655
    PATHI_ASSERT(mSubBanks);
    memset(mSubBanks, 0, maxsubbanks * sizeof(PATHSUBBANKSTATUS));
    for (int subbank = 0; subbank < maxsubbanks; ++subbank)
        mSubBanks[subbank].subbanknum = -1;
    mMaxSubBanks = maxsubbanks;
}

/**
  \brief Removes the loaded sub banks and frees the sub bank table.
*/
// 0x837588C0
PathTrackRWAudioCoreBank::~PathTrackRWAudioCoreBank()
{
    for (int subbank = 0; subbank < GetNumSubBanks(); ++subbank)
        RemoveSubBank(subbank);

    if (mSubBanks != NULL)
        PATHI_memfree(mSubBanks);
}

/**
  \brief Returns the track's first voice, creating one in the first free slot if asked (the voices
         before that slot move up one place first).
  \param createVoice  Create a voice if a slot is free.
  \return             The first voice slot, or NULL if it has no voice.
*/
// 0x837589D8
PathTrackRWAudioCore::VoiceData *PathTrackRWAudioCoreBank::GetVoice(bool createVoice)
{
    if (pVoiceData == NULL)
        AllocateVoiceData();

    AudioCoreLock lock(true);
    ReleaseExpelledVoices();
    for (int voice = 0; voice < mMaxVoices; ++voice)
    {
        if (pVoiceData[voice].pVoicePtr == NULL && createVoice)
        {
            memmove(&pVoiceData[1], &pVoiceData[0], voice * sizeof(VoiceData));
            CreateVoice(pVoiceData[voice]);
            break;
        }
    }

    VoiceData *voiceData = pVoiceData;
    if (voiceData->pVoicePtr == NULL)
        voiceData = NULL;
    return voiceData;
}

/**
  \brief Finds a patch's sample in a sub bank's header (the .mus header is followed by one
         PATHNODEOFFSETS per patch and beat; the entry must exist).
  \param subbanknum  The sub bank.
  \param patch       The patch.
  \param beat        The beat (0-based).
  \param outStruct   Receives the PATHNODEOFFSETS entry.
  \return            true.
*/
// 0x83750D68
bool PathTrackRWAudioCoreBank::FindSampleOffsets(int subbanknum, int patch, int beat, void *outStruct)
{
    PATHSUBBANKSTATUS *status = GetSubBankPtr(subbanknum);
    PATHNODEOFFSETS *entries = (PATHNODEOFFSETS *)(status->filedata + sizeof(PATHMUSHEADER));
    int entry = 0;
    while (patch != entries[entry].index || beat != entries[entry].subindex)
        ++entry;
    *(PATHNODEOFFSETS *)outStruct = entries[entry];
    return true;
}

/**
  \brief Attaches a sub bank the game loaded (external, priority 100).
  \param subbanknum  The sub bank.
  \param bankhandle  Its bank handle.
  \return            0, kPathErrorAlreadyAttached if the sub bank is loaded, or kPathErrorFull.
*/
// 0x83750DF8
int PathTrackRWAudioCoreBank::AttachSubBank(int subbanknum, int bankhandle)
{
    PATHSUBBANKSTATUS *status = GetSubBankPtr(subbanknum);
    if (status != NULL)
    {
        if (debugchannels & kPathDebugWarnings)
            PATHI_printf("AttachSubBank: subbank %d already loaded: %x\n", subbanknum, status->bankhandle);
        return kPathErrorAlreadyAttached;
    }

    status = GetAvailSubBankPtr();
    if (status == NULL)
    {
        if (debugchannels & kPathDebugWarnings)
            PATHI_printf("AttachSubBank: max subbanks of %d already reached.\n", GetMaxSubBanks());
        return kPathErrorFull;
    }

    status->subbanknum = subbanknum;
    status->bankhandle = bankhandle;
    status->ready = 1;
    status->external = 1;
    status->info.priority = 100;
    return 0;
}

/**
  \brief Detaches a sub bank.
  \param subbanknum  The sub bank.
  \return            Its bank handle, or kPathErrorInvalid if it is not loaded.
*/
// 0x83750EF8
int PathTrackRWAudioCoreBank::DetachSubBank(int subbanknum)
{
    PATHSUBBANKSTATUS *status = GetSubBankPtr(subbanknum);
    if (status == NULL)
    {
        if (debugchannels & kPathDebugWarnings)
            PATHI_printf("DetachSubBank: subbank %d not loaded\n", subbanknum);
        return kPathErrorInvalid;
    }

    int bankhandle = status->bankhandle;
    RemoveSubBank(subbanknum);
    return bankhandle;
}

/**
  \brief Returns the remaining time of the playing request.
  \param request  Must be 0.
  \return         Milliseconds, or -1 for another request.
*/
// 0x83750F90
int PathTrackRWAudioCoreBank::TimeRemaining(int request)
{
    if (request == 0)
        return mStatus.timeremaining;
    return -1;
}

/**
  \brief Plays a patch of a sub bank: finds its sample, starts it on a voice and queues the
         request at the front of the request table.
  \param node      The node.
  \param offset    Sub bank in the high 16 bits, patch in the low 16 bits.
  \param beat      The beat (1-based).
  \param holdtime  Unused.
  \param duration  The node's duration in milliseconds.
  \return          The player's request handle (the bits of its float value), -1 if the sub bank
                   or the patch is missing, or kPathErrorFull without a voice.
*/
// 0x83758AC8
int PathTrackRWAudioCoreBank::Play(int node, unsigned int offset, int beat, int holdtime, unsigned int duration)
{
    AudioCoreLock lock(true);
    // The binary takes the high half of offset as a signed value, then its low 16 bits.
    int subbanknum = (unsigned short)((int)offset >> 16);
    int patch = offset & 0xFFFF;
    PATHSUBBANKSTATUS *status = GetSubBankPtr(subbanknum);
    if (status == NULL || status->bankhandle < 0)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("( %.8s )  subbank %d not loaded\n", mName, subbanknum);
        return -1;
    }

    PATHNODEOFFSETS pno;
    mPatchNum = patch + beat - 1;
    if (!FindSampleOffsets(subbanknum, patch, beat - 1, &pno))
    {
        // The binary passes the node before the name.
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("( %.8s )  invalid node %d for subbank %d\n", node, mName, subbanknum);
        return -1;
    }

    VoiceData *voiceData = GetVoice(true);
    if (voiceData == NULL)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("( %.8s )  cannot exceed %d voices \n", mName, mMaxVoices);
        return kPathErrorFull;
    }

    if (debugchannels & kPathDebugBank)
        PATHI_printf("( %.8s )  play bank handle %d node %d beat %d gain %2f vol %d patch %d\n                        offset 0x%X (snr 0x%X)\n",
                     mName, status->bankhandle, node, beat, mGain, mVolume, mPatchNum, offset, pno.snroffset);

    rw::audio::core::SndPlayer1::PlayParams playParams;
    playParams.startTime = 0.001;
    playParams.streamFileOffset = pno.snsoffset;
    playParams.pStreamFilePath = NULL;
    playParams.pRamData = status->filedata + (pno.snroffset << 4);
    playParams.streamPoolGuid = 0;
    playParams.expelMode = 1.0f;
    voiceData->pPlugInPtrs[mPluginIndex_Player]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);
    float requesthandle = playParams.requestHandle;

    if (requesthandle < 0.0f)
    {
        // As in the binary, the arguments do not follow the format.
        if (debugchannels & (kPathDebugWarnings | kPathDebugBank))
            PATHI_printf("( %.8s )  Play bank err %d\n : node %d handle %.1f\n                        offset 0x%X (snr 0x%X)\n",
                         mName, node, requesthandle, mHandle, offset << 4, pno.snroffset);
    }
    else
    {
        if (debugchannels & kPathDebugBank)
            PATHI_printf("( %.8s )  Play bank node %d requesthandle %.1f\n                        offset 0x%X (snr 0x%X)\n",
                         mName, node, requesthandle, offset << 4, pno.snroffset);

        // Move the queue down one slot; the new request goes first.
        mActiveRequests = mMaxRequests;
        for (int slot = mMaxRequests - 1; slot > 0; --slot)
        {
            mRequests[slot] = mRequests[slot - 1];
            if (*(float *)&mRequests[slot].requesthandle < 0.0f)
                mActiveRequests = slot - 1;
        }

        *(float *)&mRequests[0].requesthandle = requesthandle;
        mRequests[0].duration = duration;
        mRequests[0].node = node;
        mRequests[0].beat = -1;
        mStatus.readyforrequest = 0;
    }

    mUpdateStatus = 1;
    return *(int *)&requesthandle;
}

/**
  \brief Stops the player and clears the first request.
  \return  0.
*/
// 0x83758E80
int PathTrackRWAudioCoreBank::Stop()
{
    if (pVoiceData != NULL && pVoiceData->pVoicePtr != NULL)
    {
        AudioCoreLock lock(true);
        pVoiceData->pPlugInPtrs[mPluginIndex_Player]->Event(rw::audio::core::SndPlayer1::EVENT_STOP, NULL);
        mStatus.readyforrequest = 1;
        mHandle = -1;
        *(float *)&mRequests[0].requesthandle = -1.0f;
        mRequests[0].node = -1;
        mRequests[0].timeremaining = 0;
        mRequests[0].duration = 0;
        UpdateStatus();
    }

    return 0;
}

/**
  \brief Checks that a sub bank's slot exists (the data is attached by AddSubBankDone).
  \param subbanknum  The sub bank.
  \param pbank       Unused.
  \return            0, or kPathErrorInvalid if the sub bank has no slot.
*/
// 0x83750FA8
int PathTrackRWAudioCoreBank::AddSubBank(int subbanknum, void *pbank)
{
    int status = kPathErrorInvalid;
    if (GetSubBankPtr(subbanknum) != NULL)
        status = 0;
    return status;
}

/**
  \brief Marks a sub bank as added: its bank handle becomes the sub bank number.
  \param subbanknum  The sub bank.
  \return            1, or 0 if the sub bank has no slot.
*/
// 0x83750FF0
int PathTrackRWAudioCoreBank::AddSubBankDone(int subbanknum)
{
    int result = 0;
    PATHSUBBANKSTATUS *status = GetSubBankPtr(subbanknum);
    if (status != NULL)
    {
        status->bankhandle = subbanknum;
        result = 1;
    }
    return result;
}

/**
  \brief Returns a sub bank's slot.
  \param subbanknum  The sub bank.
  \return            The slot, or NULL.
*/
// 0x83751050
PATHSUBBANKSTATUS *PathTrackRWAudioCoreBank::GetSubBankPtr(int subbanknum)
{
    for (int subbank = 0; subbank < GetMaxSubBanks(); ++subbank)
    {
        if (mSubBanks[subbank].subbanknum == subbanknum)
            return &mSubBanks[subbank];
    }

    return NULL;
}

/**
  \brief Returns the first free sub bank slot.
  \return  The slot, or NULL if all are used.
*/
// 0x837510E8
PATHSUBBANKSTATUS *PathTrackRWAudioCoreBank::GetAvailSubBankPtr()
{
    for (int subbank = 0; subbank < GetMaxSubBanks(); ++subbank)
    {
        if (mSubBanks[subbank].subbanknum < 0)
            return &mSubBanks[subbank];
    }

    return NULL;
}

/**
  \brief Removes a loaded sub bank: frees its data unless the game attached it and clears the slot.
  \param subbanknum  The sub bank.
  \return            0.
*/
// 0x83751178
int PathTrackRWAudioCoreBank::RemoveSubBank(int subbanknum)
{
    PATHSUBBANKSTATUS *status = GetSubBankPtr(subbanknum);
    if (status != NULL && status->bankhandle != -1)
    {
        if (!status->external)
            PATHI_memfree(status->filedata);
        memset(status, 0, sizeof(PATHSUBBANKSTATUS));
        status->bankhandle = -1;
        status->subbanknum = -1;
    }

    return 0;
}

/**
  \brief Bank headers are not detached separately.
  \param subbanknum  The sub bank (looked up, unused).
  \param status      Unused.
  \return            kPathErrorInvalid.
*/
// 0x83751208
int PathTrackRWAudioCoreBank::DetachSubBankHeader(int subbanknum, int status)
{
    GetSubBankPtr(subbanknum);
    return kPathErrorInvalid;
}

/**
  \brief Allocates a stream track from Path's memory.
  \param size  Size of the object.
  \return      The memory.
*/
// 0x83751238
void *PathTrackRWAudioCoreStream::operator new(unsigned int size)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees a stream track to Path's memory.
  \param ptr  The object's memory.
*/
// 0x83751240
void PathTrackRWAudioCoreStream::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

/**
  \brief Creates a stream track (one voice) with no stream pool or cache.
  \param maxrequests  Requests the track queues.
*/
// 0x83758F60
PathTrackRWAudioCoreStream::PathTrackRWAudioCoreStream(int maxrequests)
: PathTrackRWAudioCore(maxrequests, 1, 1, 10),
  mStreamPool(NULL),
  mCacheMem(NULL),
  mCacheSize(0),
  mFileOp(kPathNoFileOp),
  mOwnCacheMem(false)
{
}

/**
  \brief Frees the stream cache if the track owns it and releases the stream pool.
*/
// 0x83758FD0
PathTrackRWAudioCoreStream::~PathTrackRWAudioCoreStream()
{
    AudioCoreLock lock(true);
    if (mCacheMem != NULL && mOwnCacheMem)
        PATHI_memfree(mCacheMem);
    if (mStreamPool != NULL)
        mStreamPool->Release();
}

/**
  \brief Returns the track's voice, creating it if asked.
  \param createVoice  Create the voice if there is none.
  \return             The voice slot, or NULL if it has no voice.
*/
// 0x83759060
PathTrackRWAudioCore::VoiceData *PathTrackRWAudioCoreStream::GetVoice(bool createVoice)
{
    if (pVoiceData == NULL)
        AllocateVoiceData();

    AudioCoreLock lock(true);
    ReleaseExpelledVoices();
    if (pVoiceData->pVoicePtr == NULL && createVoice)
        CreateVoice(*pVoiceData);

    if (pVoiceData->pVoicePtr == NULL)
    {
        if (createVoice && (debugchannels & (kPathDebugWarnings | kPathDebugStream)))
            PATHI_printf("( %.8s )  cannot create stream voice \n", mName);
        return NULL;
    }

    return pVoiceData;
}

/**
  \brief Attaches the stream instance (stream pool) the track plays from.
  \param streamhandle  The stream pool's GUID.
  \param buffer        Must be NULL.
  \return              0, or kPathErrorAlreadyAttached.
*/
// 0x83759150
int PathTrackRWAudioCoreStream::AttachStreamInstance(int streamhandle, char *buffer)
{
    AudioCoreLock lock(true);
    if (mHandle != -1)
    {
        if (debugchannels & kPathDebugWarnings)
            PATHI_printf("AttachStreamInstance: stream instance already assigned: %x\n", mHandle);
        return kPathErrorAlreadyAttached;
    }

    if (buffer != NULL && (debugchannels & kPathDebugWarnings))
    {
        IPathToReal::assertfilename = __FILE__;
#line 2045
        IPathToReal::assertfileline = __LINE__;
        PATHI_printf("PathTrackRWAudioCoreStream::AttachStreamInstance - Buffer arg must be NULL.");
    }

    mHandle = streamhandle;
    mUpdateStatus = 1;
    mStreamPool = rw::audio::core::StreamPool::GetInstance(streamhandle);
    return 0;
}

/**
  \brief Detaches the stream instance.
  \param buffer  Set to NULL.
  \return        The stream handle, or kPathErrorNotAttached.
*/
// 0x83751248
int PathTrackRWAudioCoreStream::DetachStreamInstance(char *&buffer)
{
    int handle = mHandle;
    if (handle == -1)
    {
        if (debugchannels & kPathDebugWarnings)
            PATHI_printf("DetachStreamInstance: no stream instance assigned.\n");
        return kPathErrorNotAttached;
    }

    mStreamPool = NULL;
    mHandle = -1;
    buffer = NULL;
    return handle;
}

/**
  \brief Sets the stream cache (the stream file's header); without memory, starts loading cachesize
         bytes of the track's file into memory the track then owns.
  \param pcache     The cache, or NULL to load it.
  \param cachesize  Its size (negative: 0).
*/
// 0x837512C0
void PathTrackRWAudioCoreStream::StreamCache(char *pcache, int cachesize)
{
    if (cachesize < 0)
    {
        cachesize = 0;
    }
    else if (pcache == NULL && mFileOp == kPathNoFileOp && IPathToReal::realimp != NULL)
    {
        pcache = IPathToReal::realimp->LoadFile(mPath, mFileOp, cachesize);
        if (pcache != NULL)
            mOwnCacheMem = true;
    }

    mCacheMem = pcache;
    mCacheSize = cachesize;
}

/**
  \brief Returns the stream cache, giving up its ownership if asked.
  \param pcache      Receives the cache.
  \param cachesize   Receives its size.
  \param relinquish  Nonzero: the caller takes over the memory.
*/
// 0x83751370
void PathTrackRWAudioCoreStream::GetStreamCache(char *&pcache, int &cachesize, int &relinquish)
{
    pcache = mCacheMem;
    cachesize = mCacheSize;
    if (relinquish)
        mOwnCacheMem = false;
}

/**
  \brief Finishes a pending cache load, then updates the status.
*/
// 0x83759238
void PathTrackRWAudioCoreStream::CheckStatus()
{
    if (mFileOp != kPathNoFileOp && IPathToReal::realimp->LoadFileDone(mFileOp, mCacheMem))
        mFileOp = kPathNoFileOp;

    PathTrackRWAudioCore::CheckStatus();
}

/**
  \brief Returns the remaining time of a request.
  \param request  The request slot, or negative for the whole queue.
  \return         Milliseconds, or kPathErrorInvalid for an empty or invalid slot.
*/
// 0x83751398
int PathTrackRWAudioCoreStream::TimeRemaining(int request)
{
    if (request < 0)
        return mStatus.timeremaining;
    if (request < mMaxRequests && *(float *)&mRequests[request].requesthandle >= 0.0f)
        return mRequests[request].timeremaining;
    return kPathErrorInvalid;
}

/**
  \brief Finds the sample that holds a stream offset in the stream cache (the .mus header is
         followed by one PATHNODEOFFSETS per sample; an entry without .sns data is bounded by its
         .snr offset).
  \param offset     The stream offset.
  \param outStruct  Receives the PATHNODEOFFSETS entry.
  \return           true.
*/
// 0x837513F0
bool PathTrackRWAudioCoreStream::FindSampleOffsets(int offset, void *outStruct)
{
    PATHNODEOFFSETS *entry = (PATHNODEOFFSETS *)(mCacheMem + sizeof(PATHMUSHEADER));
    for (;; ++entry)
    {
        if (entry->snsoffset == 0 || offset <= (int)entry->snsoffset)
        {
            if (entry->snsoffset != 0 || offset <= (int)entry->snroffset)
                break;
        }
    }

    *(PATHNODEOFFSETS *)outStruct = *entry;
    return true;
}

/**
  \brief Plays the sample at a stream offset from the stream pool and queues the request at the
         front of the request table. Without a stream cache, starts loading it and fails.
  \param node      The node.
  \param offset    The stream offset (in 128-byte blocks).
  \param nodebeat  Unused.
  \param holdtime  Unused.
  \param duration  The node's duration in milliseconds.
  \return          The player's request handle (the bits of its float value), -1 if the offset is
                   invalid, kPathErrorFull without a voice, or kPathErrorNotReady while the cache
                   loads.
*/
// 0x837592B0
int PathTrackRWAudioCoreStream::Play(int node, unsigned int offset, int nodebeat, int holdtime, unsigned int duration)
{
    AudioCoreLock lock(true);
    if (mFileOp != kPathNoFileOp)
        return kPathErrorNotReady;
    if (mCacheMem == NULL)
    {
        StreamCache(NULL, mTrackInfo->maxaram);
        return kPathErrorNotReady;
    }

    PATHNODEOFFSETS pno;
    if (!FindSampleOffsets(offset, &pno))
    {
        // The binary passes the node before the name.
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("( %.8s )  invalid node %d offset 0x%X\n", node, offset, mName);
        return -1;
    }

    VoiceData *voiceData = GetVoice(true);
    if (voiceData == NULL)
        return kPathErrorFull;

    rw::audio::core::SndPlayer1::PlayParams playParams;
    playParams.startTime = 0.001;
    playParams.streamFileOffset = pno.snsoffset << kPathSampleOffsetShift;
    playParams.pStreamFilePath = mPath;
    playParams.pRamData = mCacheMem + (pno.snroffset << 4);
    playParams.streamPoolGuid = mHandle;
    playParams.expelMode = 0.0f;
    voiceData->pPlugInPtrs[mPluginIndex_Player]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);
    float requesthandle = playParams.requestHandle;

    if (requesthandle < 0.0f)
    {
        // As in the binary, the arguments do not follow the format.
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("( %.8s )  Play stream err %d\n : node %d handle %.1f\n                         offset 0x%X (snr 0x%X sns 0x%X)\n",
                         mName, node, requesthandle, mHandle, offset << kPathSampleOffsetShift, pno.snroffset, pno.snsoffset);
    }
    else
    {
        if (debugchannels & kPathDebugStream)
            PATHI_printf("( %.8s )  Play stream node %d requesthandle %.1f\n                         offset 0x%X (snr 0x%X sns 0x%X)\n",
                         mName, node, requesthandle, offset << kPathSampleOffsetShift, pno.snroffset, pno.snsoffset);

        // Move the queue down one slot; the new request goes first.
        mActiveRequests = mMaxRequests;
        for (int slot = mMaxRequests - 1; slot > 0; --slot)
        {
            mRequests[slot] = mRequests[slot - 1];
            if (*(float *)&mRequests[slot].requesthandle < 0.0f)
                mActiveRequests = slot - 1;
        }

        *(float *)&mRequests[0].requesthandle = requesthandle;
        mRequests[0].duration = duration;
        mRequests[0].node = node;
        mRequests[0].beat = -1;
        mStatus.readyforrequest = 0;
    }

    mUpdateStatus = 1;
    UpdateSendGain();
    return *(int *)&requesthandle;
}

/**
  \brief Stops the player and clears the first request.
  \return  0.
*/
// 0x83759600
int PathTrackRWAudioCoreStream::Stop()
{
    VoiceData *voiceData = GetVoice(false);
    if (voiceData != NULL)
    {
        AudioCoreLock lock(true);
        voiceData->pPlugInPtrs[mPluginIndex_Player]->Event(rw::audio::core::SndPlayer1::EVENT_STOP, NULL);
        mStatus.readyforrequest = 1;
        *(float *)&mRequests[0].requesthandle = -1.0f;
        mRequests[0].node = -1;
        mRequests[0].timeremaining = 0;
        mRequests[0].duration = 0;
        UpdateStatus();
    }

    return 0;
}

/**
  \brief Sets the stream file's path (copies 128 characters).
  \param path  The path.
*/
// 0x83751450
void PathTrackRWAudioCoreStream::SetFilePath(char *path)
{
    memcpy(mPath, path, sizeof(mPath));
}

} // namespace Path
