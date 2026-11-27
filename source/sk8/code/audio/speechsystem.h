// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SpeechSystem: plays the game's speech events through the SPCH speech library, on three speech instances.

#ifndef AUDIO_SPEECHSYSTEM_H
#define AUDIO_SPEECHSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eaxsoundenums.hpp"  // eMAINMAPSTATES
#include "spch/spch.h"  // SPCHType_SampleRequestData
#include "audio/music/musictasks.h"
#include "xcore/impl/assert.h"

namespace rw {
namespace audio {
namespace core {

class StreamPool;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

// The SPCH speech library (packages\spch\3.21.00, linked as spch.lib) has no header in the tree:
// the functions this header calls, with the C++ linkage of the binary's symbols.
void SPCH_FreeBank(int handle);
void SPCH_ClearEventQueue();

namespace Sk8 {
namespace Audio {

struct VoiceInfo;

/// Speech instances SpeechSystem runs (one per eSpeechInstances value) and speech projects each
/// SpeechInstance holds; the asserts spell them by these names.
const int MaxSpeechInstances = 3;
const int MaxSpeechProjectsPerInstance = 2;

/// A speech bank file loaded on a channel: its header and stream header data, the file name and the
/// SPCH bank handle (-1: none).
struct SpeechBank
{
    char *pHdr;
    char *pSth;
    char filename[50];
    int handle;

    // 0x828B8190
    void Reset()
    {
        pHdr = NULL;
        pSth = NULL;
        handle = -1;
    }
};

/// A speech project loaded on a channel: its event database, header and stream header data, and the
/// sample request waiting to be played.
struct tSpeechProject
{
    bool bLoaded;
    int mChannel;
    char *pEvents;
    char *pHdrData;
    char *pSthData;
    bool mbSampleRequested;
    SPCHType_SampleRequestData mSampleRequest;

    // 0x828B81B0
    void Reset()
    {
        bLoaded = false;
        mChannel = -1;
        pEvents = NULL;
        pHdrData = NULL;
        pSthData = NULL;
        mbSampleRequested = false;
    }
};

/// One speech player of SpeechSystem: the projects and banks loaded per channel, the voice it plays
/// through, and the state of the event it plays (queued, held on finish, subtitle).
class SpeechInstance
{
public:
    /// The speech banks loaded for one channel (an array of numBanks, -1: none).
    struct tSpeechBank
    {
        int channel;
        SpeechBank *speechBanks;
        int numBanks;

        // 0x828B8328
        void Init()
        {
            channel = -1;
            speechBanks = NULL;
            numBanks = -1;
        }

        /**
          \brief Frees every bank of the channel that SPCH holds, then the bank array, and marks the
                 entry unused.
        */
        // 0x828B8348
        void Delete()
        {
            if (speechBanks != NULL)
            {
                for (int bankIndex = 0; bankIndex < numBanks; ++bankIndex)
                {
                    if (speechBanks[bankIndex].handle != -1)
                        SPCH_FreeBank(speechBanks[bankIndex].handle);
                }

                delete[] speechBanks;
                speechBanks = NULL;
            }

            channel = -1;
            numBanks = -1;
        }
    };

private:
    tSpeechProject mSpeechProject[2];
    SpeechInstance::tSpeechBank mSpeechBanks[2];
    int mNumSpeechBanks;
    int mLastHandle;
    unsigned short mCurrentEventId;
    bool mJustFinished;
    bool mIsPlaying;
    bool mIsQueueing;
    rw::audio::core::PlugIn **pVoicePlugInPtrs;
    rw::audio::core::Voice *pVoice;
    float mPlayRequestHandle;
    VoiceInfo *pVoiceInfo;
    bool mQueueSpeech;
    bool mIsBuffering;
    bool mHoldOnFinish;
    bool mIsHeld;
    int mCurChannel;
    bool mDisableVolume;
    int mExtraInfo;
    bool mbHasSubtitle;
    unsigned int mCurSubtitle;

public:
    SpeechInstance(int instance);

    ~SpeechInstance();

    void Load(int Channel, const char *path);

    bool IsLoaded();

    void UnLoad();

    // The assert reports line 89 of the original header (#line).
    // 0x828B81E0
#line 87
    tSpeechProject *GetSpeechProject(int index)
    {
        XCORE_ASSERT(index < MaxSpeechProjectsPerInstance);
        return &mSpeechProject[index];
    }

    void Update();

    void PlayRequest(SPCHType_SampleRequestData *data);

    // 0x828B8258
    bool SpeechPlaying()
    {
        return mIsPlaying;
    }

    void StopSpeech();

    /// Playing and no longer queued (a queued event waits for StartQueuedSpeech).
    // 0x828B8268
    bool SpeechActuallyPlaying()
    {
        return mIsPlaying && !mIsQueueing;
    }

    void QueueSpeech(bool queue);

    bool SpeechQueued();

    void StartQueuedSpeech();

    void HoldOnFinish(bool hold);

    bool SpeechFinished();

    void ReleaseSpeech();

    void PlayData(char *pResidentData, int offset, char *pFilename, unsigned short eventId, int channel);

    // 0x828B82A0
    int GetCurrentSpeechEvent()
    {
        return mCurrentEventId;
    }

    /// 1 once after an event has finished (the flag is cleared by the read), else 0.
    // 0x828B82B0
    int GetJustFinished()
    {
        if (mJustFinished)
        {
            mJustFinished = false;
            return 1;
        }
        return 0;
    }

    // 0x828B82E8
    int GetPlayingChannel()
    {
        return mCurChannel;
    }

    // 0x828B82F8
    void DisableVolume(bool value)
    {
        mDisableVolume = value;
    }

    // 0x828B8308
    int GetExtraInfo()
    {
        return mExtraInfo;
    }

    // 0x828B8318
    VoiceInfo *GetVoiceInfo()
    {
        return pVoiceInfo;
    }

private:
    int FindIndexByChannel(int channel);

    SpeechBank *FindBank(int handle, int channel);

    void CreateVoice(eVoiceStyle style);

    void ReleaseVoice();

    void UpdateParams();

    void UpdatePlaying();

    bool IsRequestDone();

    void PlayRequestedSample(SPCHType_SampleRequestData *data);

    SPCHType_SampleRequestData *ChooseSampleRequestData();
};

/// The speech system: owns the three speech instances (characters, voices, post) and the stream pool
/// they play from, loads speech per instance and channel, feeds the SPCH sample requests to the
/// instances and forwards play, queue and hold requests to them. Sk8SpeechSystem derives from it and
/// supplies event priorities, tuning, subtitles and voices.
class SpeechSystem
{
protected:
    unsigned short mEventToWatch;
private:
    rw::audio::core::StreamPool *mpStreamPool;
    SpeechInstance *mpSpeechInstances[3];
    char *mpSpeechBankBuffer;
    static SpeechSystem *mpSpeechSystem;
    static const int kEvlogBufferSize = 4096;
    char evlogBuffer[4096];
    bool isEvlogAlreadyEnabled;

public:
    SpeechSystem();

    virtual ~SpeechSystem();

    void Initialize();

    void Shutdown();

    virtual void Update(float dt);

    static void AddRemoveToBankTotal(int numBanks);

    void LoadSpeech(int instance, int channel, const char *path);

    void UnLoadSpeech(int instance);

    void UnLoadAllSpeech();

    // 0x828B83E8
    void ClearEventQueue()
    {
        SPCH_ClearEventQueue();
    }

    bool SpeechPlaying(int instance);

    void StopSpeech(int instance);

    bool SpeechActuallyPlaying(int instance);

    int GetCurrentSpeechEventPlaying(int instance);

    // The forwards below were one line each in the original header: each assert reports that line
    // (#line). The SpeechInstance members they call are inlined in the binary's copies where their
    // bodies were visible (audio_lib.obj builds speechsystem.cpp in the same unit).
    // 0x828CC748
#line 222
    void QueueSpeech(int instance, bool queue)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        mpSpeechInstances[instance]->QueueSpeech(queue);
    }

    // 0x828E8878
#line 223
    bool SpeechQueued(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        return mpSpeechInstances[instance]->SpeechQueued();
    }

    // 0x828E8900
#line 224
    void StartQueuedSpeech(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        mpSpeechInstances[instance]->StartQueuedSpeech();
    }

    // 0x828CC7B8
#line 225
    void HoldOnFinish(int instance, bool hold)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        mpSpeechInstances[instance]->HoldOnFinish(hold);
    }

    // 0x828E8988
#line 226
    bool SpeechFinished(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        return mpSpeechInstances[instance]->SpeechFinished();
    }

    // 0x828CC828
#line 227
    void ReleaseSpeech(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        mpSpeechInstances[instance]->ReleaseSpeech();
    }

    // 0x828B83F0
#line 229
    int GetPlayingChannel(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        return mpSpeechInstances[instance]->GetPlayingChannel();
    }

    // 0x828E8A28
#line 231
    void PlayData(int instance, char *pResidentData, int offset, char *pFilename, int channel, int id)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        mpSpeechInstances[instance]->PlayData(pResidentData, offset, pFilename, id, channel);
    }

    // 0x828B8478
    static SpeechSystem *GetSpeechSystem()
    {
        return SpeechSystem::mpSpeechSystem;
    }

    virtual int GetEventPriority(SpeechInstance *pInstance, int channel, unsigned short eventID);

    // 0x828C8070
    virtual float GetEventStartTime(int channel) const
    {
        return 0.0f;
    }

    // 0x828C8080
    virtual void UpdateTuningData(int channel, unsigned short eventid)
    {
    }

    virtual bool CheckForSubtitles(int channel, char *pFilename, int sampleIndex, unsigned int &subtitleID) = 0;

    virtual void ShowSubtitle(unsigned int subtitleID) = 0;

    // 0x828C8088
    virtual eVoiceStyle GetVoiceStyle(int instance)
    {
        return eVoiceStyle_Stereo;
    }

    // 0x828C8098
    virtual rw::audio::core::PlugIn *GetSpecialVoice(int channel)
    {
        return NULL;
    }

    // 0x828B8488
#line 247
    void DisableVolume(int instance, bool value)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        mpSpeechInstances[instance]->DisableVolume(value);
    }

    // 0x828B84F8
#line 249
    int GetExtraInfo(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        return mpSpeechInstances[instance]->GetExtraInfo();
    }

    // 0x828B8580
#line 251
    VoiceInfo *GetVoiceInfo(int instance)
    {
        XCORE_ASSERT(instance < MaxSpeechInstances);
        return mpSpeechInstances[instance]->GetVoiceInfo();
    }

protected:
    // 0x828C80A8
    virtual void SetMonitoredEvent(unsigned short eventid)
    {
        mEventToWatch = eventid;
    }

    // 0x828C80B8
    virtual unsigned short GetMonitoredEvent()
    {
        return mEventToWatch;
    }

    // 0x828C80C8
    virtual void EventFinished(unsigned short eventid, int instance)
    {
    }

    // 0x828C80D0
    virtual void EventStopped(unsigned short eventid, int instance)
    {
    }

private:
    static int GetTick();

    static int SpeechSampleRequestCallback(SPCHType_SampleRequestData *data);

    void SampleRequest(SPCHType_SampleRequestData *data);

    static void SaveEvlogCallback(char *data, int dataBytes);
};

/// Voice parameters of a speech instance (id -999: no voice): volume, azimuth, pitch, high and low
/// pass filters and reverb send. AudioSystem keeps one each for the announcer, cameraman and
/// pedestrians.
struct VoiceInfo
{
    int id;
    int vol;
    int azimuth;
    int pitch;
    int highPass;
    int lowPass;
    int wetVol;

    // 0x828B8168
    void Init()
    {
        pitch = 0;
        id = -999;
        azimuth = 0;
        vol = 0;
        wetVol = 0;
    }
};

void *MemAlloc(unsigned int numBytes);

void MemFree(void *ptr);

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SPEECHSYSTEM_H
