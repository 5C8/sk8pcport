// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Splice and SpliceSample: a splice being played, one rw audio voice per sample reference, with
/// random volume and pitch, trigger delays, panning and fade envelopes.
#include "spliceobjects.h"

#include "splicemanager.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "scaffold/core/memory/memcategories.h"

#include <stdlib.h>

/// Splice volumes are 0 to 32767 (Q15); the plug-ins take 0 to 1.
#define SPLICE_VOLUME_SCALE (1.0f / 32767.0f)
/// Splice pitches are 4.12 fixed point (4096 is the original pitch).
#define SPLICE_PITCH_SCALE (1.0f / 4096.0f)
/// Pan angles are -32767 to 32767 for -180 to 180 degrees.
#define SPLICE_AZIMUTH_TO_DEGREES (180.0f / 32767.0f)
/// A sample reference's azimuth (-99 to 99) times the spread gives the pan angle.
#define SPLICE_AZIMUTH_SCALE (32767.0f / 99.0f)
/// Times in the sample references (trigger offset, duration, fades) are milliseconds.
#define SPLICE_MS_PER_SECOND 1000.0f
/// rand() results (0 to RAND_MAX) to 0..1.
#define SPLICE_RAND_SCALE (1.0f / RAND_MAX)
/// Largest index into CosCurve.
#define SPLICE_COSCURVE_LAST 127

/// Quarter cosine from 1 to 0 in Q15 (128 steps): the splice samples' fade envelope.
unsigned short CosCurve[128] = {
    0x7fffu,
    0x7ffcu,
    0x7ff5u,
    0x7fe8u,
    0x7fd7u,
    0x7fc0u,
    0x7fa5u,
    0x7f84u,
    0x7f5fu,
    0x7f34u,
    0x7f05u,
    0x7ed0u,
    0x7e97u,
    0x7e58u,
    0x7e15u,
    0x7dcdu,
    0x7d7fu,
    0x7d2du,
    0x7cd6u,
    0x7c7au,
    0x7c1au,
    0x7bb4u,
    0x7b49u,
    0x7adau,
    0x7a66u,
    0x79edu,
    0x796fu,
    0x78edu,
    0x7866u,
    0x77dau,
    0x7749u,
    0x76b4u,
    0x761au,
    0x757bu,
    0x74d8u,
    0x7430u,
    0x7384u,
    0x72d3u,
    0x721eu,
    0x7164u,
    0x70a6u,
    0x6fe3u,
    0x6f1cu,
    0x6e51u,
    0x6d81u,
    0x6cadu,
    0x6bd5u,
    0x6af9u,
    0x6a18u,
    0x6933u,
    0x684au,
    0x675du,
    0x666cu,
    0x6577u,
    0x647eu,
    0x6381u,
    0x6280u,
    0x617cu,
    0x6073u,
    0x5f67u,
    0x5e57u,
    0x5d43u,
    0x5c2cu,
    0x5b11u,
    0x59f2u,
    0x58d0u,
    0x57aau,
    0x5681u,
    0x5555u,
    0x5425u,
    0x52f2u,
    0x51bcu,
    0x5082u,
    0x4f46u,
    0x4e06u,
    0x4cc3u,
    0x4b7du,
    0x4a35u,
    0x48e9u,
    0x479bu,
    0x4649u,
    0x44f5u,
    0x439eu,
    0x4245u,
    0x40e9u,
    0x3f8au,
    0x3e29u,
    0x3cc6u,
    0x3b60u,
    0x39f8u,
    0x388du,
    0x3721u,
    0x35b2u,
    0x3441u,
    0x32ceu,
    0x3159u,
    0x2fe2u,
    0x2e69u,
    0x2cefu,
    0x2b72u,
    0x29f4u,
    0x2875u,
    0x26f3u,
    0x2570u,
    0x23ecu,
    0x2267u,
    0x20dfu,
    0x1f57u,
    0x1dceu,
    0x1c43u,
    0x1ab7u,
    0x192au,
    0x179cu,
    0x160eu,
    0x147eu,
    0x12eeu,
    0x115cu,
    0xfcau,
    0xe38u,
    0xca5u,
    0xb11u,
    0x97du,
    0x7e9u,
    0x654u,
    0x4c0u,
    0x32bu,
    0x195u
};
SpliceManager *g_pSpliceManager;

/**
  \brief Makes a splice of a bank with one (not yet started) sample per sample reference.
  \param type     The splice bank.
  \param index    The splice in the bank (clamped by SpliceManager::FindSplice).
  \param pSubMix  The dry sub mix the samples feed.
  \param pWetMix  The wet (effects) sub mix, or NULL.
  \param wetVol   The wet send's level relative to the dry one.
*/
// 0x828CF6C0
Splice::Splice(SPLICE_TYPE type, int index, rw::audio::core::PlugIn *pSubMix, rw::audio::core::PlugIn *pWetMix, float wetVol)
{
    for (int i = 0; i < 15; ++i)
        mSampleRefs[i] = NULL;

    pData = SpliceManager::Get()->FindSplice(type, index);

    for (int i = 0; i < pData->Num_SampleRefs; ++i)
        mSampleRefs[i] = new (kMemCategory_Audio, "SpliceSample", EA::Allocator::MEM_TEMP) SpliceSample(&pData->pSampleRefList[i], pSubMix, pWetMix, wetVol);
}

/**
  \brief Makes a splice from its data with one (not yet started) dry-only sample per sample reference.
  \param pData    The splice.
  \param pSubMix  The sub mix the samples feed.
*/
// 0x828CF870
Splice::Splice(SPLICE_Data *pData, rw::audio::core::PlugIn *pSubMix)
{
    for (int i = 0; i < 15; ++i)
        mSampleRefs[i] = NULL;

    this->pData = pData;

    for (int i = 0; i < pData->Num_SampleRefs; ++i)
        mSampleRefs[i] = new (kMemCategory_Audio, "SpliceSample", EA::Allocator::MEM_TEMP) SpliceSample(&pData->pSampleRefList[i], pSubMix, NULL, 1.0f);
}

/**
  \brief Releases the samples (and their voices).
*/
// 0x828D9AD0
Splice::~Splice()
{
    for (int i = 0; i < pData->Num_SampleRefs; ++i)
        delete mSampleRefs[i];
}

/**
  \brief Starts every sample of the splice, with the splice's volume and a randomized splice pitch.
  \param Vol     Volume (0 to 32767), scaled by the splice's volume.
  \param Pitch   Pitch (4.12 fixed point) the splice's pitch is multiplied by.
  \param Az      Pan angle.
  \param Spread  How far the samples' own azimuths spread around Az.
*/
// 0x828D9B88
void Splice::Play(int Vol, int Pitch, int Az, float Spread)
{
    int volume = (pData->Volume * Vol) >> 15;
    int splicePitch = (int)(pData->RND_Pitch * (rand() * SPLICE_RAND_SCALE)) + pData->Pitch;
    unsigned short pitch = (unsigned short)(splicePitch * (Pitch * SPLICE_PITCH_SCALE));

    for (int i = 0; i < pData->Num_SampleRefs; ++i)
        mSampleRefs[i]->Play(volume, pitch, Az, Spread);
}

/**
  \brief Updates the samples still playing and releases the finished ones.
  \param Vol     Volume (0 to 32767), scaled by the splice's volume.
  \param Pitch   Pitch (4.12 fixed point) the splice's pitch is multiplied by.
  \param Az      Pan angle.
  \param tDelta  Frame time in seconds.
  \param Spread  How far the samples' own azimuths spread around Az.
*/
// 0x828D9CF0
void Splice::Update(int Vol, int Pitch, int Az, float tDelta, float Spread)
{
    int volume = (pData->Volume * Vol) >> 15;
    int pitch = (int)(Pitch * SPLICE_PITCH_SCALE * pData->Pitch);

    for (int i = 0; i < pData->Num_SampleRefs; ++i)
    {
        if (mSampleRefs[i] != NULL)
        {
            mSampleRefs[i]->Update(volume, pitch, Az, tDelta, Spread);
            if (!mSampleRefs[i]->IsPlaying())
            {
                delete mSampleRefs[i];
                mSampleRefs[i] = NULL;
            }
        }
    }
}

/**
  \brief Returns whether any sample of the splice is waiting for its trigger or playing.
*/
// 0x828CFA48
bool Splice::IsPlaying()
{
    for (int i = 0; i < pData->Num_SampleRefs; ++i)
    {
        if (mSampleRefs[i] != NULL && mSampleRefs[i]->IsPlaying())
            return true;
    }
    return false;
}

/**
  \brief Makes a sample of a splice; its voice is made when the sample is triggered.
  \param pdata     The sample reference.
  \param pSubMix   The dry sub mix it feeds.
  \param pWetMix   The wet sub mix, or NULL.
  \param wetVol    The wet send's level relative to the dry one.
*/
// 0x828C3248
SpliceSample::SpliceSample(SPLICE_SampleRef *pdata, rw::audio::core::PlugIn *pSubMix, rw::audio::core::PlugIn *pWetMix, float wetVol)
: mWetVol(wetVol),
      pData(pdata),
      mpSubMix(pSubMix),
      mpWetMix(pWetMix),
      tTimeToTrigger(-1.0),
      mpPlugIn(NULL),
      mpVoice(NULL),
      tTimeIntoPlayback(0.0)
{
}

/**
  \brief Releases the sample's voice.
*/
// 0x828C3290
SpliceSample::~SpliceSample()
{
    if (mpVoice != NULL)
    {
        rw::audio::core::System::GetInstance()->Lock();
        mpPlugIn = NULL;
        mpVoice->Release();
        mpVoice = NULL;
        mpSubMix = NULL;
        rw::audio::core::System::GetInstance()->Unlock();
    }
}

/**
  \brief Picks the sample's random volume and pitch and starts it, or arms its trigger delay.
  \param Vol     Not used (Update applies the volume).
  \param Pitch   Splice pitch (4.12 fixed point).
  \param Az      Not used.
  \param Spread  Not used.
*/
// 0x828CFAE0
void SpliceSample::Play(int Vol, int Pitch, int Az, float Spread)
{
    // A random factor from -1 to 1 moves the volume between the sample's quietest level
    // (RND_Vol below full) and the inverse boost.
    float randomVolume = rand() * (2.0f / RAND_MAX) - 1.0f;
    LocVol = 1.0f;
    float volumeRange = (32767.0f - pData->RND_Vol) * SPLICE_VOLUME_SCALE;
    if (randomVolume > 0.0f)
    {
        if (pData->RND_Vol == 0)
            LocVol = 4.0f;
        else
            LocVol = (1.0f / (1.0f - volumeRange) - 1.0f) * randomVolume + 1.0f;
    }
    else
    {
        LocVol = 1.0f - randomVolume * -1.0f * volumeRange;
    }

    LocPitch = (int)(pData->RND_Pitch * (rand() * SPLICE_RAND_SCALE)) + pData->Pitch;
    mLastPitch = (unsigned short)(Pitch * SPLICE_PITCH_SCALE * LocPitch);

    if (pData->Offset == 0)
    {
        StartVoice();
        tTimeToTrigger = -1.0f;
    }
    else
    {
        tTimeToTrigger = pData->Offset * (1.0f / SPLICE_MS_PER_SECOND);
    }
}

/**
  \brief Makes the sample's voice (player, resampler, wet send, panner, dry send) and starts the
         sample from its bank's sample data, silent until the next Update.
*/
// 0x828C3310
void SpliceSample::StartVoice()
{
    tTimeIntoPlayback = 0.0f;

    rw::audio::core::System::GetInstance()->Lock();

    rw::audio::core::SndPlayer1::ConstructorParams constructorParams;
    constructorParams.maxRequests = 1.0f;

    SpliceManager *spliceManager = SpliceManager::Get();
    rw::audio::core::PlugInConfig plugInConfigs[SpliceManager::MAX_INDEX];
    plugInConfigs[SpliceManager::SNDPLAYER_INDEX].plugInHandle = spliceManager->GetPluginHandle(SpliceManager::SNDPLAYER_INDEX);
    plugInConfigs[SpliceManager::SNDPLAYER_INDEX].pConstructorParams = &constructorParams;
    plugInConfigs[SpliceManager::SNDPLAYER_INDEX].outputChannels = 1;
    plugInConfigs[SpliceManager::RESAMPLE_INDEX].pConstructorParams = NULL;
    plugInConfigs[SpliceManager::RESAMPLE_INDEX].plugInHandle = spliceManager->GetPluginHandle(SpliceManager::RESAMPLE_INDEX);
    plugInConfigs[SpliceManager::RESAMPLE_INDEX].outputChannels = 1;
    plugInConfigs[SpliceManager::SEND_WET_INDEX].pConstructorParams = NULL;
    plugInConfigs[SpliceManager::SEND_WET_INDEX].plugInHandle = spliceManager->GetPluginHandle(SpliceManager::SEND_WET_INDEX);
    plugInConfigs[SpliceManager::SEND_WET_INDEX].outputChannels = 1;
    plugInConfigs[SpliceManager::PANNER_INDEX].pConstructorParams = NULL;
    plugInConfigs[SpliceManager::PANNER_INDEX].plugInHandle = spliceManager->GetPluginHandle(SpliceManager::PANNER_INDEX);
    plugInConfigs[SpliceManager::PANNER_INDEX].outputChannels = 6;
    plugInConfigs[SpliceManager::SEND_INDEX].pConstructorParams = NULL;
    plugInConfigs[SpliceManager::SEND_INDEX].plugInHandle = spliceManager->GetPluginHandle(SpliceManager::SEND_INDEX);
    plugInConfigs[SpliceManager::SEND_INDEX].outputChannels = 6;

    mpVoice = rw::audio::core::Voice::CreateInstance(0, SpliceManager::MAX_INDEX, plugInConfigs, &mpPlugIn, rw::audio::core::System::GetInstance());

    // The sample plays from memory: its bank's sample data at the sample's table-of-contents offset.
    rw::audio::core::SndPlayer1::PlayParams playParams = { 0 };
    playParams.expelMode = 1.0f;
    SpliceManager::SpliceContainer *container = SpliceManager::Get()->GetSpliceContainer((SPLICE_TYPE)pData->eSpliceType);
    playParams.pRamData = container->mpSampleData + container->mpTableOfContents[pData->SampleIndex];
    mpPlugIn[SpliceManager::SNDPLAYER_INDEX]->Event(rw::audio::core::SndPlayer1::EVENT_PLAY, &playParams);

    mpPlugIn[SpliceManager::RESAMPLE_INDEX]->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, 0.0f);
    mpPlugIn[SpliceManager::PANNER_INDEX]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, 0.0f);

    rw::audio::core::PlugIn *subMix = mpSubMix;
    mpPlugIn[SpliceManager::SEND_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &subMix);
    mpPlugIn[SpliceManager::SEND_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);

    if (mpWetMix != NULL)
    {
        subMix = mpWetMix;
        mpPlugIn[SpliceManager::SEND_WET_INDEX]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &subMix);
        mpPlugIn[SpliceManager::SEND_WET_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, 0.0f);
    }

    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief Counts down the trigger delay (starting the voice when it runs out), or advances the
         playing voice: envelope volume, pitch and pan; the voice is released past the sample's
         duration or once expelled.
  \param Vol     Volume (0 to 32767), scaled by the sample's volume and random level.
  \param Pitch   Pitch (4.12 fixed point), scaled by the sample's random pitch.
  \param Az      Pan angle the sample's azimuth is spread around.
  \param tDelta  Frame time in seconds.
  \param Spread  How far the sample's azimuth moves it from Az.
*/
// 0x828CFD20
void SpliceSample::Update(int Vol, int Pitch, int Az, float tDelta, float Spread)
{
    if (mpVoice == NULL && tTimeToTrigger < 0.0f)
        return;

    Vol = (int)(((pData->Volume * Vol) >> 15) * LocVol);
    if (Vol > 0x7FFF)
        Vol = 0x7FFF;

    // Playback advances at the pitch of the previous frame.
    int lastPitch = mLastPitch;
    mLastPitch = Pitch;
    Pitch = (int)(Pitch * SPLICE_PITCH_SCALE * LocPitch);

    int spread = (int)(pData->Az * Spread * SPLICE_AZIMUTH_SCALE);
    if (spread > 0x7FFF)
        spread = 0x7FFF;
    else if (spread < -0x7FFF)
        spread = -0x7FFF;
    int azimuth = (spread + Az) % 0x10000;

    if (tTimeToTrigger > 0.0f)
    {
        tTimeToTrigger -= tDelta;
        if (tTimeToTrigger <= 0.0f)
            StartVoice();
        return;
    }

    tTimeIntoPlayback += lastPitch * SPLICE_PITCH_SCALE * tDelta;
    GetEnvelopeVolume(Vol);
    short playbackMs = (unsigned short)(tTimeIntoPlayback * SPLICE_MS_PER_SECOND);

    rw::audio::core::System::GetInstance()->Lock();
    if (pData->Duration < playbackMs || mpVoice->IsExpelled())
    {
        mpPlugIn = NULL;
        if (mpVoice != NULL)
            mpVoice->Release();
        mpVoice = NULL;
        mpSubMix = NULL;
    }
    else
    {
        float volume = Vol * SPLICE_VOLUME_SCALE;
        mpPlugIn[SpliceManager::SEND_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, volume);
        mpPlugIn[SpliceManager::RESAMPLE_INDEX]->SetAttribute(rw::audio::core::Resample::ATTRIBUTE_SETPITCH, Pitch * SPLICE_PITCH_SCALE);
        mpPlugIn[SpliceManager::PANNER_INDEX]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, azimuth * SPLICE_AZIMUTH_TO_DEGREES);
        if (mpWetMix != NULL)
            mpPlugIn[SpliceManager::SEND_WET_INDEX]->SetAttribute(rw::audio::core::Send::ATTRIBUTE_SETGAIN, mWetVol * volume);
    }
    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief Applies the sample's fade-in or fade-out (cosine curve) to a volume and clamps it to 0..32767.
  \param volumeenvelope  The volume, changed in place.
*/
// 0x828C3568
void SpliceSample::GetEnvelopeVolume(int &volumeenvelope)
{
    short playbackMs = (unsigned short)(tTimeIntoPlayback * SPLICE_MS_PER_SECOND);

    if (pData->FadeIn != 0 && playbackMs < pData->FadeIn)
    {
        // Rising half of the cosine over the fade-in.
        unsigned short fadeIndex = (unsigned short)(tTimeIntoPlayback * (SPLICE_MS_PER_SECOND * SPLICE_COSCURVE_LAST) / pData->FadeIn);
        volumeenvelope = (CosCurve[SPLICE_COSCURVE_LAST - fadeIndex] * volumeenvelope) >> 15;
    }
    else if (pData->FadeOut != 0 && playbackMs > pData->FadeOut)
    {
        // Falling cosine from the fade-out time to the end; the binary keeps only the low byte of the
        // curve value here.
        unsigned char fadeIndex = (unsigned char)((playbackMs - pData->FadeOut) * (float)SPLICE_COSCURVE_LAST / (pData->Duration - pData->FadeOut));
        volumeenvelope = ((unsigned char)CosCurve[fadeIndex] * volumeenvelope) >> 15;
    }

    if (volumeenvelope < 0)
        volumeenvelope = 0;
    else if (volumeenvelope > 0x7FFF)
        volumeenvelope = 0x7FFF;
}

/**
  \brief Returns whether the sample is waiting for its trigger or its voice is still playing.
*/
// 0x828C3708
bool SpliceSample::IsPlaying()
{
    // Not started and no trigger pending: finished.
    if (mpVoice == NULL && tTimeToTrigger < 0.0f)
        return false;
    // Waiting for the trigger.
    if (mpVoice == NULL && tTimeToTrigger > 0.0f)
        return true;
    if (mpVoice != NULL && tTimeToTrigger > 0.0f)
        return true;

    bool isPlaying = false;
    rw::audio::core::System::GetInstance()->Lock();
    if (mpVoice != NULL)
        isPlaying = !mpVoice->IsExpelled();
    rw::audio::core::System::GetInstance()->Unlock();
    return isPlaying;
}
