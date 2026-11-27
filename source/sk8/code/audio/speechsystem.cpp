// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::SpeechSystem and SpeechInstance: the speech voices that play the SPCH library's
/// sample requests (event databases and sample banks loaded per project and channel).
#include "speechsystem.h"

#include "audiocore.h"
#include "audiosystem.h"
#include "sk8speechsystem.h"
#include "juice/juicehookmanager.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/streampool.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/core/bigfile/handler.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/fixfilepath.h"
#include "sim/sim.h"
#include "spch/spch.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <valarray>

/// Most sample banks SPCH holds at once (all instances and channels).
#define MaxSpeechBanks 1473
/// Longest bank file name (SpeechBank::filename).
#define MAX_SPEECH_FILENAME_LENGTH 50
/// Guid of the speech stream pool ('Spch').
#define SPEECH_STREAM_POOL_GUID 0x53706368u
/// Speech sample data: 22050 Hz, 16 bits.
#define SPEECH_SAMPLE_RATE 22050
#define SPEECH_SAMPLE_BITS 16
/// Queued speech starts this far in the future, until StartQueuedSpeech moves it.
#define SPEECH_QUEUE_DELAY 1000.0
/// Q15 volumes (0 to 32767) to 0..1.
#define SPEECH_VOLUME_SCALE (1.0f / 32767.0f)
/// 4.12 fixed-point pitch to a pitch multiplier.
#define SPEECH_PITCH_SCALE (1.0f / 4096.0f)
/// Pan angles are -32767 to 32767 for -180 to 180 degrees.
#define SPEECH_AZIMUTH_TO_DEGREES (180.0f / 32767.0f)
/// A VoiceInfo pitch of 256 leaves the resampler at pitch 0.
#define SPEECH_PITCH_ZERO 256
/// Low-pass frequency of a voice without voice info (open).
#define SPEECH_LOWPASS_OPEN 25000.0f
/// Pan size of a surround speech voice.
#define SPEECH_SURROUND_PAN_SIZE 1000.0f

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

/// The plug-ins of a speech voice, in chain order.
enum
{
    kSpeechPlayer = 0,          ///< SndPlayer1: plays the sample (resident or streamed).
    kSpeechRechannel = 1,       ///< Rechannel.
    kSpeechResample = 2,        ///< Resample: pitch.
    kSpeechGain = 3,            ///< Gain: volume.
    kSpeechHighPass = 4,        ///< HighPassIir2.
    kSpeechLowPass = 5,         ///< LowPassIir2.
    kSpeechReverbSend = 6,      ///< Send to the audio core's reverb sub mix (wet volume).
    kSpeechSpecialSend = 7,     ///< Send to the channel's special voice, if any.
    kSpeechPanner = 8,          ///< Pan2D1: azimuth.
    kSpeechMasterSend = 9,      ///< Send to the mastering sub mix.
    kSpeechNumPlugIns = 10
};

#line 21
SpeechSystem *SpeechSystem::mpSpeechSystem;
static cVarBoolRef kEnableSpeechOutput("Audio_Speech", "kEnableSpeechOutput", "Enable Speech Event Output", false, NULL);
/// Whether SPCH keeps its event log (written to data\Evlog.log).
static cVarBoolRef kEnableEvlog("Audio_Speech", "kEnableEvlog", "Enable Evlog (saves to data folder)", false, NULL);

/**
  \brief Makes an idle speech instance with no projects loaded and its voice.
  \param instance  The instance number (picks the voice style).
*/
// 0x828F11D8
#line 63
SpeechInstance::SpeechInstance(int instance)
: mIsPlaying(false),
      mIsQueueing(false),
      pVoice(NULL),
      pVoiceInfo(NULL),
      mQueueSpeech(false),
      mIsBuffering(false),
      mHoldOnFinish(false),
      mIsHeld(false),
      mCurChannel(-1),
      mDisableVolume(false),
      mbHasSubtitle(false),
      mCurSubtitle(0)
{
    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
        mSpeechProject[i].Reset();

    mNumSpeechBanks = 0;
    mLastHandle = -1;
    CreateVoice(Sk8SpeechSystemSingleton::Get().GetVoiceStyle(instance));

    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
        mSpeechBanks[i].Init();

    mCurrentEventId = 0;
}

// 0x828F1328
SpeechInstance::~SpeechInstance()
{
    ReleaseVoice();
}

/**
  \brief Returns the bank entry of a channel (-1: unused entries), or -1.
*/
// 0x828C7DA8
int SpeechInstance::FindIndexByChannel(int channel)
{
    int index = -1;
    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
    {
        if (mSpeechBanks[i].channel == channel)
        {
            index = i;
            break;
        }
    }
    return index;
}

/**
  \brief Finds a sample bank of a channel by its SPCH handle (the banks are sorted by handle).
  \return The bank, or NULL.
*/
// 0x828C7DF0
#line 105
SpeechBank *SpeechInstance::FindBank(int handle, int channel)
{
    // Binary search of the channel's banks.
    int pos = FindIndexByChannel(channel);
    XCORE_ASSERT(pos != -1);

    SpeechBank *speechBanks = mSpeechBanks[pos].speechBanks;
    int low = 0;
    int high = mSpeechBanks[pos].numBanks - 1;
    while (low <= high)
    {
        int middle = (high + low) / 2;
        if (handle > speechBanks[middle].handle)
            low = middle + 1;
        else if (handle < speechBanks[middle].handle)
            high = middle - 1;
        else
            return &speechBanks[middle];
    }
    return NULL;
}

/**
  \brief Loads a speech project into the first free project slot: its event database (registered
         with SPCH for the channel) and its sample banks (headers registered with SPCH, sample data
         kept for playback).
  \param Channel  The SPCH channel.
  \param path     Path prefix of the project's Events.evt, hdr.big and sth.big.
*/
// 0x828E2040
#line 127
void SpeechInstance::Load(int Channel, const char *path)
{
    // The first free project slot.
    int index;
    for (index = 0; index < MaxSpeechProjectsPerInstance; ++index)
    {
        if (!mSpeechProject[index].bLoaded)
            break;
    }
    XCORE_ASSERT(index != MaxSpeechProjectsPerInstance);
    tSpeechProject *pSpeechProject = &mSpeechProject[index];
    pSpeechProject->mChannel = Channel;

    char filename[256];
    sprintf(filename, "%s%s", path, "Events.evt");
    pSpeechProject->pEvents = (char *)FileLoaderSingleton::Get().SyncLoad(filename, NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
    SPCH_AddEventDB(pSpeechProject->pEvents, pSpeechProject->mChannel);

    sprintf(filename, "%s%s", path, "hdr.big");
    pSpeechProject->pHdrData = (char *)FileLoaderSingleton::Get().SyncLoad(filename, NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());



    XCORE_ASSERT(pSpeechProject->pHdrData != 0);
    rw::core::Big hdrBig(pSpeechProject->pHdrData, NULL);

    sprintf(filename, "%s%s", path, "sth.big");
    pSpeechProject->pSthData = (char *)FileLoaderSingleton::Get().SyncLoad(filename, NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
    XCORE_ASSERT(pSpeechProject->pSthData != 0);
    rw::core::Big sthBig(pSpeechProject->pSthData, NULL);
    // One sample bank per member of hdr.big, its samples the same member of sth.big.
    int numFiles = hdrBig.GetCount();
    XCORE_ASSERT(numFiles == sthBig.GetCount());

    unsigned __int64 entryOffset = 0;
    unsigned __int64 entrySize = 0;
    void *hdrPtr = NULL;
    int hdrIndex = 0;
    void *sthPtr = NULL;
    int sthIndex = 0;
    char temp[64];

    // The project's banks take the first unused bank entry.
    tSpeechBank *speechBanks = mSpeechBanks;
    int pos = FindIndexByChannel(-1);
    XCORE_ASSERT(pos != -1);
    XCORE_ASSERT(speechBanks[pos].speechBanks == 0);
    speechBanks[pos].speechBanks = new (kMemCategory_Audio, "Speech Banks", EA::Allocator::MEM_PERM) SpeechBank[numFiles];
    speechBanks[pos].channel = Channel;
    mSpeechBanks[pos].numBanks = numFiles;
    SpeechSystem::AddRemoveToBankTotal(numFiles);

    for (int i = 0; i < numFiles; ++i)
    {
        speechBanks[pos].speechBanks[i].Reset();

        XCORE_ASSERT(speechBanks[pos].speechBanks[i].handle == -1);
        SpeechBank *pBank = &speechBanks[pos].speechBanks[i];

        // SPCH hands out rising bank handles (FindBank searches them in order).
        hdrBig.LocateEntry(NULL, i, &entryOffset, &entrySize, &hdrPtr, &hdrIndex);
        pBank->pHdr = pSpeechProject->pHdrData + entryOffset;
        pBank->handle = SPCH_AddBank(pBank->pHdr);



        XCORE_ASSERT(pBank->handle > mLastHandle);
        mLastHandle = pBank->handle;

        sthBig.LocateEntry(NULL, i, &entryOffset, &entrySize, &sthPtr, &sthIndex);
        pBank->pSth = pSpeechProject->pSthData + entryOffset;

        // The bank's name is its hdr.big member name with the extension changed to "dat".
        hdrBig.GetName(i, temp);
        strcpy(&temp[strlen(temp) - 3], "dat");



        XCORE_ASSERT(strlen(temp) < MAX_SPEECH_FILENAME_LENGTH);
        strcpy(pBank->filename, temp);
    }

    pSpeechProject->bLoaded = true;
}

/**
  \brief Returns whether any project is loaded.
*/
// 0x828C7F20
bool SpeechInstance::IsLoaded()
{
    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
    {
        if (mSpeechProject[i].bLoaded)
            return true;
    }
    return false;
}

/**
  \brief Unloads every project: frees its sample banks and event database and resets the playback
         flags.
*/
// 0x828D1CD0
void SpeechInstance::UnLoad()
{
    mLastHandle = -1;

    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
    {
        SpeechSystem::AddRemoveToBankTotal(-mSpeechBanks[i].numBanks);
        mSpeechBanks[i].Delete();

        if (mSpeechProject[i].bLoaded == true)
        {
            SPCH_RemoveEventDB(mSpeechProject[i].pEvents, mSpeechProject[i].mChannel);
            delete[] mSpeechProject[i].pEvents;
            delete[] mSpeechProject[i].pHdrData;
            delete[] mSpeechProject[i].pSthData;
            mSpeechProject[i].Reset();
        }
    }

    mQueueSpeech = false;
    mIsBuffering = false;
    mHoldOnFinish = false;
    mIsHeld = false;
}

/**
  \brief Makes the instance's voice: player, rechannel, resampler, gain, high and low pass, the
         reverb and special-voice sends, panner and the send to the mastering sub mix; stereo or
         surround (panned) output.
  \param style  The voice style.
*/
// 0x828E26C8
#line 252
void SpeechInstance::CreateVoice(eVoiceStyle style)
{
    XCORE_ASSERT(pVoice == 0);

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    rw::audio::core::PlugInDescRunTime *sndPlayerHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID);
    rw::audio::core::PlugInDescRunTime *rechannelHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Rechannel::GUID);
    rw::audio::core::PlugInDescRunTime *resampleHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Resample::GUID);
    rw::audio::core::PlugInDescRunTime *gainHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Gain::GUID);
    rw::audio::core::PlugInDescRunTime *highPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::HighPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *lowPassHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::LowPassIir2::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Pan2D1::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    if (style == eVoiceStyle_Stereo)
    {
        // Stereo up to the panner, which spreads to the 6 output channels.
        rw::audio::core::PlugInConfig voiceConfig[kSpeechNumPlugIns] =
        {
            { NULL, sndPlayerHandle, 2 },
            { NULL, rechannelHandle, 2 },
            { NULL, resampleHandle, 2 },
            { NULL, gainHandle, 2 },
            { NULL, highPassHandle, 2 },
            { NULL, lowPassHandle, 2 },
            { NULL, sendHandle, 2 },
            { NULL, sendHandle, 2 },
            { NULL, panHandle, 6 },
            { NULL, sendHandle, 6 }
        };
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pVoice = rw::audio::core::Voice::CreateInstance(0, kSpeechNumPlugIns, voiceConfig, &pVoicePlugInPtrs, rw::audio::core::System::GetInstance());
    }
    else
    {
        rw::audio::core::PlugInConfig voiceConfig[kSpeechNumPlugIns] =
        {
            { NULL, sndPlayerHandle, 6 },
            { NULL, rechannelHandle, 6 },
            { NULL, resampleHandle, 6 },
            { NULL, gainHandle, 6 },
            { NULL, highPassHandle, 6 },
            { NULL, lowPassHandle, 6 },
            { NULL, sendHandle, 6 },
            { NULL, sendHandle, 6 },
            { NULL, panHandle, 6 },
            { NULL, sendHandle, 6 }
        };
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pVoice = rw::audio::core::Voice::CreateInstance(0, kSpeechNumPlugIns, voiceConfig, &pVoicePlugInPtrs, rw::audio::core::System::GetInstance());
        pVoicePlugInPtrs[kSpeechPanner]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANDISTANCE, 0.0f);
        pVoicePlugInPtrs[kSpeechPanner]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANSIZE, SPEECH_SURROUND_PAN_SIZE);
    }
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    pVoicePlugInPtrs[kSpeechMasterSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetReverbSubMix();
    pVoicePlugInPtrs[kSpeechReverbSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    // The special-voice send is connected per play (PlayData).
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    connectByPointerParams.pSubMix = NULL;
    pVoicePlugInPtrs[kSpeechSpecialSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Releases the instance's voice.
*/
// 0x828E2E08
#line 332
void SpeechInstance::ReleaseVoice()
{
    XCORE_ASSERT(pVoice);
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    pVoice->Release();
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Per frame: updates a playing voice (unless it is still buffering a queued request), or
         lets SPCH play the loaded channels and plays the most important sample they request.
*/
// 0x828F6F80
void SpeechInstance::Update()
{
    if (mIsPlaying)
    {
        if (!mIsBuffering)
        {
            UpdateParams();
            UpdatePlaying();
        }
    }
    else
    {
        int samplesChosen = 0;
        for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
        {
            if (mSpeechProject[i].bLoaded)
            {
                mSpeechProject[i].mbSampleRequested = false;
                samplesChosen += SPCH_Play(mSpeechProject[i].mChannel);
            }
        }

        if (samplesChosen > 0)
        {
            SPCHType_SampleRequestData *data = ChooseSampleRequestData();
            if (data != NULL)
                PlayRequestedSample(data);
        }
    }
}

/**
  \brief Picks the sample request of the loaded projects with the highest event priority and
         updates the game's tuning data for it.
  \return The request, or NULL when no project has one.
*/
// 0x828E2EE8
#line 377
SPCHType_SampleRequestData *SpeechInstance::ChooseSampleRequestData()
{
    int bestPriority = -1;
    int bestIndex = -1;

    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
    {
        if (mSpeechProject[i].bLoaded && mSpeechProject[i].mbSampleRequested)
        {
            int channel = mSpeechProject[i].mSampleRequest.channel;
            unsigned short eventID = mSpeechProject[i].mSampleRequest.eventSpec.eventID;

            XCORE_ASSERT(SpeechSystem::GetSpeechSystem());
            int priority = SpeechSystem::GetSpeechSystem()->GetEventPriority(this, channel, eventID);
            if (priority > bestPriority)
            {
                bestPriority = priority;
                bestIndex = i;
            }
        }
    }

    if (bestIndex == -1)
        return NULL;

    tSpeechProject *pSpeechProject = &mSpeechProject[bestIndex];
    Sk8SpeechSystemSingleton::Get().UpdateTuningData(pSpeechProject->mSampleRequest.channel, pSpeechProject->mSampleRequest.eventSpec.eventID);
    return &pSpeechProject->mSampleRequest;
}

/**
  \brief Sets the voice's volume, pan, pitch, filters and wet send from its voice info (neutral
         values without one), then notices when the player starts the requested sample (showing its
         subtitle).
*/
// 0x828E3050
void SpeechInstance::UpdateParams()
{
    if (pVoiceInfo != NULL)
    {
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        float volume = pVoiceInfo->vol * SPEECH_VOLUME_SCALE;
        if (mDisableVolume)
            volume = 0.0f;
        pVoicePlugInPtrs[kSpeechGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, volume);
        pVoicePlugInPtrs[kSpeechPanner]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, pVoiceInfo->azimuth * SPEECH_AZIMUTH_TO_DEGREES);
        float pitch = pVoiceInfo->pitch * SPEECH_PITCH_SCALE;
        if (pVoiceInfo->pitch == SPEECH_PITCH_ZERO)
            pitch = 0.0f;
        pVoicePlugInPtrs[kSpeechResample]->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, pitch);
        pVoicePlugInPtrs[kSpeechHighPass]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, (float)pVoiceInfo->highPass);
        pVoicePlugInPtrs[kSpeechLowPass]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, (float)pVoiceInfo->lowPass);
        pVoicePlugInPtrs[kSpeechReverbSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, pVoiceInfo->wetVol * SPEECH_VOLUME_SCALE);
    }
    else
    {
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        pVoicePlugInPtrs[kSpeechGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, 1.0f);
        pVoicePlugInPtrs[kSpeechPanner]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, 0.0f);
        pVoicePlugInPtrs[kSpeechResample]->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, 1.0f);
        pVoicePlugInPtrs[kSpeechHighPass]->SetAttribute(rw::audio::core::HighPassIir2::ATTRIBUTE_SETFREQUENCY, 0.0f);
        pVoicePlugInPtrs[kSpeechLowPass]->SetAttribute(rw::audio::core::LowPassIir2::ATTRIBUTE_SETFREQUENCY, SPEECH_LOWPASS_OPEN);
        pVoicePlugInPtrs[kSpeechReverbSend]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    }
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    // A queued request plays once the player has made it its current one.
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    float currentRequest = 0.0f;
    pVoicePlugInPtrs[kSpeechPlayer]->GetAttribute(rw::audio::core::SndPlayer1::ATTRIBUTE_GETCURRENTREQUEST, &currentRequest);
    if (currentRequest == mPlayRequestHandle)
    {
        if (mbHasSubtitle)
        {
            SpeechSystem::GetSpeechSystem()->ShowSubtitle(mCurSubtitle);
            mbHasSubtitle = false;
            mCurSubtitle = 0;
        }
        mIsQueueing = false;
    }
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Returns whether the player has finished the play request (the instance's channel is then
         free again); true when nothing plays.
*/
// 0x828E3498
bool SpeechInstance::IsRequestDone()
{
    if (!mIsPlaying)
        return true;

    rw::audio::core::SndPlayer1::IsRequestDoneParams isRequestDoneParams;
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    isRequestDoneParams.requestHandle = mPlayRequestHandle;
    pVoicePlugInPtrs[kSpeechPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_ISREQUESTDONE, &isRequestDoneParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    if (isRequestDoneParams.isRequestDone != rw::audio::core::SndPlayer1::BOOLEAN_TRUE)
        return false;

    mCurChannel = -1;
    return true;
}

/**
  \brief Ends the playing state once the request is done, unless the speech is held.
*/
// 0x828E35B8
void SpeechInstance::UpdatePlaying()
{
    if (!mIsHeld && IsRequestDone())
    {
        mIsPlaying = false;
        mJustFinished = true;
        mIsQueueing = false;
    }
}

/**
  \brief Takes SPCH's sample request for the loaded project of its channel (played by the next
         Update).
*/
// 0x828C7F68
void SpeechInstance::PlayRequest(SPCHType_SampleRequestData *data)
{
    for (int i = 0; i < MaxSpeechProjectsPerInstance; ++i)
    {
        if (mSpeechProject[i].bLoaded && mSpeechProject[i].mChannel == data->channel)
        {
            mSpeechProject[i].mSampleRequest = *data;
            mSpeechProject[i].mbSampleRequested = true;
            return;
        }
    }
}

/**
  \brief Plays a requested sample from its bank (unless something plays) and looks up its subtitle.
*/
// 0x828F1330
void SpeechInstance::PlayRequestedSample(SPCHType_SampleRequestData *data)
{
    if (mIsPlaying)
        return;

    SpeechBank *pBank = FindBank(data->bankNum, data->channel);
    if (pBank != NULL)
    {
        // The sample offset is in units of 256; the sample data starts with its size.
        int sthOffset = data->sampleOffset / 256;
        // The .sth entry's stream offset is a word in the data's native order (little-endian on PC: the converter).
        PlayData(&pBank->pSth[sthOffset + 4], *(int *)&pBank->pSth[sthOffset], pBank->filename, data->eventSpec.eventID, data->channel);
        mbHasSubtitle = SpeechSystem::GetSpeechSystem()->CheckForSubtitles(data->channel, pBank->filename, sthOffset / 12, mCurSubtitle);
    }
}

/**
  \brief Starts a sample on the voice: from memory or streamed from the bank file, at once (or at
         the game's start time for the channel) or queued for StartQueuedSpeech.
  \param pResidentData  The sample data in memory.
  \param offset         Offset of the sample in the stream file.
  \param pFilename      The bank file.
  \param eventId        The speech event.
  \param channel        The SPCH channel.
*/
// 0x828E3628
#line 551
void SpeechInstance::PlayData(char *pResidentData, int offset, char *pFilename, unsigned short eventId, int channel)
{
    mCurrentEventId = eventId;
    pVoiceInfo = AudioSystemSingleton::Get().GetVoiceInfo(channel, eventId, pFilename, mExtraInfo);
    if (pVoiceInfo == NULL)
    {
        // The audio system has no voice for the event: nothing plays.

        XCORE_PRINT("AudioSpeech", "[AUDIOSPEECH] VoiceInfo of NULL received for %s ========---\n", pFilename);
        return;
    }

    mCurChannel = channel;

    char string[128];
    rw::core::stdc::Snprintf(string, sizeof(string), "%s", pFilename);
    JuiceHookManagerSingleton::Get().JuiceDynamicAsset(Juice::HookManager::JuiceChannels::kAUDIO, Juice::HookManager::JuiceLevels::kENABLED, "Speech_Event", string, Juice::HookManager::JuiceGroups::kASSET_COVERAGE);

    // Debug output of the events played.
    if (kEnableSpeechOutput)
    {
        XCORE_PRINT("AudioSpeech", "[AUDIOSPEECH]: SED Event Played: %s ========---\n", pFilename);
    }

    rw::audio::core::SndPlayer1::PlayParams playParams;
    if (mQueueSpeech)
    {
        // Far in the future: StartQueuedSpeech moves the start to now.
        playParams.startTime = AudioCoreSingleton::Get().GetSystemPointer()->GetTime() + SPEECH_QUEUE_DELAY;
        mIsBuffering = true;
    }
    else
    {
        playParams.startTime = Sk8SpeechSystemSingleton::Get().GetEventStartTime(channel) + AudioCoreSingleton::Get().GetSystemPointer()->GetTime();
        mIsBuffering = false;
    }
    playParams.streamFileOffset = offset;
    playParams.pStreamFilePath = pFilename;
    playParams.pRamData = pResidentData;
    playParams.streamPoolGuid = SPEECH_STREAM_POOL_GUID;
    playParams.expelMode = rw::audio::core::SndPlayer1::EXPELMODE_LIVE;

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    pVoicePlugInPtrs[kSpeechPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    mPlayRequestHandle = playParams.requestHandle;
    mIsPlaying = true;
    mIsQueueing = true;
    mIsHeld = mHoldOnFinish;

    // Route the voice to the channel's special voice (if the game has one for it).
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = Sk8SpeechSystemSingleton::Get().GetSpecialVoice(mCurChannel);
    pVoicePlugInPtrs[kSpeechSpecialSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Stops the playing sample.
*/
// 0x828E3AB8
void SpeechInstance::StopSpeech()
{
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    pVoicePlugInPtrs[kSpeechPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_STOP, NULL);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
    mIsPlaying = false;
    mIsQueueing = false;
    mIsHeld = false;
}

/**
  \brief Sets whether the next sample is queued (started by StartQueuedSpeech) instead of played.
*/
// 0x828C7FF8
void SpeechInstance::QueueSpeech(bool queue)
{
    mQueueSpeech = queue;
}

/**
  \brief Returns whether a queued sample has been buffered completely.
*/
// 0x828E3B90
bool SpeechInstance::SpeechQueued()
{
    if (!mIsBuffering)
        return false;

    rw::audio::core::SndPlayer1::GetRequestBufferedParams requestBufferedParams;
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    requestBufferedParams.requestHandle = mPlayRequestHandle;
    pVoicePlugInPtrs[kSpeechPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_GETREQUESTBUFFERED, &requestBufferedParams);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    if (requestBufferedParams.isFullyBuffered == 0.0f)
        return false;
    return true;
}

/**
  \brief Starts a queued sample now.
*/
// 0x828E3C90
void SpeechInstance::StartQueuedSpeech()
{
    if (mIsBuffering)
    {
        rw::audio::core::SndPlayer1::ModifyStartTimeParams modifyStartTimeParams;
        AudioCoreSingleton::Get().GetSystemPointer()->Lock();
        modifyStartTimeParams.requestHandle = mPlayRequestHandle;
        modifyStartTimeParams.newStartTime = 0.0;
        pVoicePlugInPtrs[kSpeechPlayer]->Event(rw::audio::core::SndPlayer1::EVENT_MODIFYSTARTTIME, &modifyStartTimeParams);
        AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
        mIsBuffering = false;
    }
}

/**
  \brief Sets whether the next sample stays in the playing state when it ends (until ReleaseSpeech).
*/
// 0x828C8008
void SpeechInstance::HoldOnFinish(bool hold)
{
    mHoldOnFinish = hold;
}

/**
  \brief Returns whether a held sample has finished (always true when samples are not held).
*/
// 0x828E3D80
bool SpeechInstance::SpeechFinished()
{
    if (!mHoldOnFinish)
        return true;
    return IsRequestDone();
}

/**
  \brief Lets a held sample leave the playing state.
*/
// 0x828C8018
void SpeechInstance::ReleaseSpeech()
{
    mIsHeld = false;
}

// 0x828C8028
SpeechSystem::SpeechSystem()
: mpStreamPool(NULL),
      mpSpeechBankBuffer(NULL)
{
    SpeechSystem::mpSpeechSystem = this;
    mEventToWatch = 0;
    mpSpeechInstances[0] = NULL;
    mpSpeechInstances[1] = NULL;
    mpSpeechInstances[2] = NULL;
    isEvlogAlreadyEnabled = false;
}

// 0x828C80D8
SpeechSystem::~SpeechSystem()
{
    SpeechSystem::mpSpeechSystem = NULL;
}

/**
  \brief SPCH's tick source: the simulation tick (0 before the simulation exists).
*/
// 0x828E3DA0
int SpeechSystem::GetTick()
{
    int tick = 0;
    if (TheSimulation::IsValid())
        tick = TheSimulation::Get().GetGameTick();
    return tick;
}

/**
  \brief SPCH's allocator.
*/
// 0x828C8100
void *MemAlloc(unsigned int numBytes)
{
    return new (kMemCategory_Audio, "SpeechAlloc", EA::Allocator::MEM_PERM) char[numBytes];
}

/**
  \brief SPCH's deallocator.
*/
// 0x828C8120
void MemFree(void *memPtr)
{
    delete[] (char *)memPtr;
}

/**
  \brief Counts the sample banks loaded (or, with a negative count, unloaded) in all instances.
*/
// 0x828C8128
#line 739
void SpeechSystem::AddRemoveToBankTotal(int numBanks)
{
    static int sum;

    sum += numBanks;
    XCORE_ASSERT(sum < MaxSpeechBanks);
}

/**
  \brief Makes the speech instances, the speech stream pool and starts SPCH (memory, sample rate,
         seed, bank memory, tick source).
*/
// 0x828F1410
#line 747
void SpeechSystem::Initialize()
{
    for (int i = 0; i < MaxSpeechInstances; ++i)
        mpSpeechInstances[i] = new (kMemCategory_Audio, "SpeechInstance", EA::Allocator::MEM_PERM) SpeechInstance(i);

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    mpStreamPool = rw::audio::core::StreamPool::CreateInstance(SPEECH_STREAM_POOL_GUID, MaxSpeechInstances, 0x40000, 1, rw::audio::core::System::GetInstance(), NULL, 0);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    SPCH_SetMemCallbacks(MemAlloc, MemFree);
    int sampleDataRate = SPCH_GetSampleDataRate(SPEECH_SAMPLE_RATE, SPEECH_SAMPLE_BITS, kSPCH_Compression_None);
    SPCH_Init(SpeechSystem::SpeechSampleRequestCallback, (int)time(NULL), sampleDataRate);

    // The bank table is the library's; the game owns its memory.
    int bankPtrMemSize = SPCH_GetBankPtrMemSize(MaxSpeechBanks);








    XCORE_ASSERT(mpSpeechBankBuffer == 0);
    mpSpeechBankBuffer = new (kMemCategory_Audio, "SpeechBank", EA::Allocator::MEM_PERM) char[bankPtrMemSize];
    SPCH_InitBankMem(MaxSpeechBanks, mpSpeechBankBuffer);
    SPCH_GetExtVecs()->spchGetTick = SpeechSystem::GetTick;
}

/**
  \brief Unloads everything, stops SPCH and frees the stream pool, the bank memory and the
         instances.
*/
// 0x828F7050
void SpeechSystem::Shutdown()
{
    for (int i = 0; i < MaxSpeechInstances; ++i)
        mpSpeechInstances[i]->UnLoad();

    SPCH_Deinit();

    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    mpStreamPool->Release();
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();

    delete[] mpSpeechBankBuffer;
    mpSpeechBankBuffer = NULL;

    for (int i = 0; i < MaxSpeechInstances; ++i)
    {
        if (mpSpeechInstances[i] != NULL)
        {
            // The destructor releases the voice.
            delete mpSpeechInstances[i];
            mpSpeechInstances[i] = NULL;
        }
    }
}

/**
  \brief Per frame: switches SPCH's event log with kEnableEvlog, updates the instances and reports
         the events that finished.
*/
// 0x828F7188
void SpeechSystem::Update(float dt)
{
    if (kEnableEvlog && !isEvlogAlreadyEnabled)
    {
        SPCH_InitEvlog(evlogBuffer, kEvlogBufferSize, SpeechSystem::SaveEvlogCallback);
        isEvlogAlreadyEnabled = true;
    }
    else if (!kEnableEvlog && isEvlogAlreadyEnabled)
    {
        SPCH_DeinitEvlog();
        isEvlogAlreadyEnabled = false;
    }

    for (int i = 0; i < MaxSpeechInstances; ++i)
    {
        mpSpeechInstances[i]->Update();
        if (mpSpeechInstances[i]->GetJustFinished())
            EventFinished(mpSpeechInstances[i]->GetCurrentSpeechEvent(), i);
    }
}

// 0x828E3DC8
#line 835
void SpeechSystem::LoadSpeech(int instance, int channel, const char *path)
{
    XCORE_ASSERT(instance < MaxSpeechInstances);
    mpSpeechInstances[instance]->Load(channel, path);
}

// 0x828D1E58
#line 842
void SpeechSystem::UnLoadSpeech(int instance)
{
    XCORE_ASSERT(instance < MaxSpeechInstances);
    mpSpeechInstances[instance]->UnLoad();
}

// 0x828D1ED8
void SpeechSystem::UnLoadAllSpeech()
{
    for (int i = 0; i < MaxSpeechInstances; ++i)
        mpSpeechInstances[i]->UnLoad();
}

// 0x828C8188
#line 857
bool SpeechSystem::SpeechPlaying(int instance)
{
    XCORE_ASSERT(instance < MaxSpeechInstances);
    return mpSpeechInstances[instance]->SpeechPlaying();
}

// 0x828C8208
#line 864
int SpeechSystem::GetCurrentSpeechEventPlaying(int instance)
{
    XCORE_ASSERT(instance < MaxSpeechInstances);
    return mpSpeechInstances[instance]->GetCurrentSpeechEvent();
}

/**
  \brief Stops an instance's speech; reports the event as stopped when it was actually playing.
*/
// 0x828E3E40
#line 870
void SpeechSystem::StopSpeech(int instance)
{
    XCORE_ASSERT(instance < MaxSpeechInstances);
    bool wasPlaying = SpeechActuallyPlaying(instance);
    mpSpeechInstances[instance]->StopSpeech();
    if (wasPlaying)
        EventStopped(mpSpeechInstances[instance]->GetCurrentSpeechEvent(), instance);
}

// 0x828C8288
#line 881
bool SpeechSystem::SpeechActuallyPlaying(int instance)
{
    XCORE_ASSERT(instance < MaxSpeechInstances);
    return mpSpeechInstances[instance]->SpeechActuallyPlaying();
}

/**
  \brief SPCH's sample request callback: hands the request to the speech system.
*/
// 0x828D1F38
#line 889
int SpeechSystem::SpeechSampleRequestCallback(SPCHType_SampleRequestData *data)
{
    XCORE_ASSERT(mpSpeechSystem);
    mpSpeechSystem->SampleRequest(data);
    return 1;
}

/**
  \brief Passes a sample request to the instance that has the request's channel loaded.
*/
// 0x828C8330
void SpeechSystem::SampleRequest(SPCHType_SampleRequestData *data)
{
    int instanceIndex = -1;
    for (int i = 0; i < MaxSpeechInstances; ++i)
    {
        for (int j = 0; j < MaxSpeechProjectsPerInstance; ++j)
        {
            tSpeechProject *pSpeechProject = mpSpeechInstances[i]->GetSpeechProject(j);
            if (pSpeechProject->bLoaded && pSpeechProject->mChannel == data->channel)
            {
                instanceIndex = i;
                break;
            }
        }
        if (instanceIndex != -1)
            break;
    }

    if (instanceIndex != -1)
        mpSpeechInstances[instanceIndex]->PlayRequest(data);
}

/**
  \brief An event's priority on an instance: higher for the instance's earlier projects.
*/
// 0x828C8420
int SpeechSystem::GetEventPriority(SpeechInstance *pInstance, int channel, unsigned short eventID)
{
    int i;
    for (i = 0; i < MaxSpeechProjectsPerInstance; ++i)
    {
        tSpeechProject *pSpeechProject = pInstance->GetSpeechProject(i);
        if (pSpeechProject->bLoaded && pSpeechProject->mChannel == channel)
            break;
    }
    return MaxSpeechProjectsPerInstance - i;
}

/**
  \brief SPCH's event log callback: writes the log to data\Evlog.log (a new file the first time).
*/
// 0x828C84B8
void SpeechSystem::SaveEvlogCallback(char *data, int dataBytes)
{
    static bool isEvlogFirstTimeWrite = true;

    char file_name[80];
    FixFopenPath("data\\Evlog.log", file_name);

    FILE *file;
    if (isEvlogFirstTimeWrite)
    {
        file = fopen(file_name, "wb");
        isEvlogFirstTimeWrite = false;
    }
    else
    {
        file = fopen(file_name, "ab");
    }
    fwrite(data, 1, dataBytes, file);
    fclose(file);
}

} // namespace Audio
} // namespace Sk8
