// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrainPlayer 1.00.00: AudBoard, the granular sample player. Grains (slices of the sample window
/// the intensity selects) are played on two alternating voices with a params-in, sustain, params-out
/// envelope; recently played slices are kept in a sorted used list so that new grains go to the
/// holes between them.
/// GrainPlayer.lib shipped without debug info, so this file was rebuilt from the binary
/// (AudBoard.obj): the definition order follows Skate It's GrainPlayer 2.00.00 (AudBoard.cpp line
/// order), the names of locals are reconstructions.

#include "grainplayer/audboard.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/math/random.h"

#include <string.h>
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#include "sk8pc/log.h"
#endif

using namespace rw::audio::core;

enum
{
    kNumSamples = 2,            ///< grain voices (AudBoard::mSamples)
    kNumGrainUsages = 16,       ///< remembered grains (AudBoard::mGrainUsagePattern)
    kMaxFreeSlices = 64,        ///< holes GetNextGrainOffset collects
    kEndOfList = -1             ///< GrainDescription::Next of the last entry
};

/// Which tick the next board processes on: boards alternate, so their work goes to every other
/// timer tick.
static bool sUpdateOnTick = true;

/**
  \brief Constructs an uninitialized board (Initialze sets it up).
*/
// 0x831BF938
AudBoard::AudBoard()
  : bInitialized(false)
{
}

/**
  \brief Destroys the board, releasing its voices if it was initialized.
*/
// 0x831BFA50
AudBoard::~AudBoard()
{
    if (bInitialized)
        Destroy();
}

/**
  \brief Releases both voices and stops the timer.
*/
// 0x831BF1F0
void AudBoard::Destroy()
{
    for (int n = 0; n < kNumSamples; n++)
        mSamples[n].Reset();

    System::GetInstance()->Lock();
    System::GetInstance()->RemoveTimer(this);
    System::GetInstance()->Unlock();

    bInitialized = false;
}

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
/**
  \brief PC: grain banks are little-endian on disk (the converter swaps the header words and part offsets:
         port/converter/src/fmt_aud_misc.cpp). Word 3 is 28 in every shipped bank and not read: a bank where it
         does not read 28 is big-endian as shipped (stale data) and is logged.
*/
void AudBoard::CheckConverted(const void *data)
{
    unsigned int marker;
    memcpy(&marker, static_cast<const char *>(data) + 12, sizeof(marker));
    if (marker != 28)
        sk8pc::Logf("AudBoard: grain bank is not little-endian (word 3 = 0x%08X): re-convert the data\n", marker);
}
#endif

/**
  \brief Sets the board up on a grain bank and starts its timer.
  \param subMix  The sub mix the voices send to.
  \param data    The grain bank: grain size and sample length in seconds, part count, then the
                 parts' offsets into the sound data, then the SndPlayer1 sound data.
*/
// 0x831BF298
void AudBoard::Initialze(PlugIn *subMix, void *data)
{
    mLastCreated = 0;

    // Empty usage list: one sentinel grain before the sample start, all others free.
    mLastUsed = 0;
    mStartUsedList = 0;
    mStartOfUnusedList = 1;
    for (short i = 0; i < kNumGrainUsages; i++)
    {
        mGrainUsagePattern[i].Clear();
        mGrainUsagePattern[i].Next = i + 1;
    }
    mGrainUsagePattern[0].End = -1.0f;
    IsDebugPLayback = false;
    mGrainUsagePattern[0].Start = -2.0f;
    mGrainUsagePattern[kNumGrainUsages - 1].Next = kEndOfList;
    mGrainUsagePattern[0].Next = kEndOfList;

    System::GetInstance()->Lock();
    System::GetInstance()->AddTimer(this);
    System::GetInstance()->Unlock();

    mData = data;
    mSubMix = subMix;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    CheckConverted(data);
#endif
    float *pBank = (float *)data;
    mGrainSize = *pBank++;
    FileLength = *pBank++;
    mNumParts = *(int *)pBank;
    pBank += 2;                         // the part count and a pad word
    mMappingData = (int *)pBank;
    mSndData = mMappingData + mNumParts;

    System::GetInstance()->Lock();
    PlugInRegistry *pRegistry = System::GetInstance()->GetPlugInRegistry();
    sndplayerHandle = pRegistry->GetPlugInHandle(SndPlayer1::GUID);
    resampleHandle = pRegistry->GetPlugInHandle(Resample::GUID);
    gainFaderHandle = pRegistry->GetPlugInHandle(GainFader::GUID);
    sendHandle = pRegistry->GetPlugInHandle(Send::GUID);
    gainHandle = pRegistry->GetPlugInHandle(Gain::GUID);
    System::GetInstance()->Unlock();

    SndPlayer1::FileInfo fileInfo;
    SndPlayer1::GetFileInfo(mSndData, &fileInfo);

    bInitialized = true;
    currentTick = false;
    updateOnTick = sUpdateOnTick;
    sUpdateOnTick = !sUpdateOnTick;
}

/**
  \brief Plays the first grain.
*/
// 0x831BFEB8
void AudBoard::Start()
{
    CreateNewSlice(mSamples[0], GetNextGrainOffset());
}

/**
  \brief Starts the envelope's params-in.
  \param fadeTime  Fade time in seconds.
*/
// 0x831BF448
void AudBoard::SampleDef::FadeIn(float fadeTime)
{
    GainFader::StartFadeParams params;
    params.startTime = 0.0;
    params.fadeTime = fadeTime;
    params.endGain = 1.0f;
    params.fadeType = (float)GainFader::FADETYPE_LINEARPOWER;
    if (pPlugIn)
        pPlugIn[FADE_PLUGIN_INDEX]->Event(GainFader::EVENT_STARTFADE, &params);

    mTimeLeftOfState = fadeTime;
    eEnvelopeState = EnvelopeState_FadeIn;
}

/**
  \brief Starts the envelope's params-out.
  \param fadeTime  Fade time in seconds.
*/
// 0x831BF4C8
void AudBoard::SampleDef::FadeOut(float fadeTime)
{
    mTimeLeftOfState = fadeTime;
    eEnvelopeState = EnvelopeState_FadeOut;

    GainFader::StartFadeParams params;
    params.startTime = 0.0;
    params.fadeTime = fadeTime;
    params.endGain = 0.0f;
    params.fadeType = (float)GainFader::FADETYPE_LINEARPOWER;
    if (pPlugIn)
        pPlugIn[FADE_PLUGIN_INDEX]->Event(GainFader::EVENT_STARTFADE, &params);
}

/**
  \brief Plays a grain on a voice: creates the voice's plug-in chain, queues the sample parts the
         grain covers, fades it in and sends it to the sub mix.
  \param sample     The voice.
  \param startTime  Where in the sample the grain starts, in seconds.
*/
// 0x831BF538
void AudBoard::CreateNewSlice(SampleDef &sample, float startTime)
{
    System::GetInstance()->Lock();

    float grainLength = mGrainParams.FadeOutTime + mGrainParams.SustainTime + mGrainParams.FadeInTime;
    int numParts = (int)(grainLength / mGrainSize) + 1;

    SndPlayer1::ConstructorParams constructorParams;
    PlugInConfig plugInConfigs[MAX_INDEX];
    plugInConfigs[SNDPLAYER_INDEX].pConstructorParams = &constructorParams;
    plugInConfigs[SNDPLAYER_INDEX].plugInHandle = sndplayerHandle;
    plugInConfigs[SNDPLAYER_INDEX].outputChannels = 1;
    plugInConfigs[RESAMPLE_INDEX].pConstructorParams = NULL;
    plugInConfigs[RESAMPLE_INDEX].plugInHandle = resampleHandle;
    plugInConfigs[RESAMPLE_INDEX].outputChannels = 1;
    plugInConfigs[FADE_PLUGIN_INDEX].pConstructorParams = NULL;
    plugInConfigs[FADE_PLUGIN_INDEX].plugInHandle = gainFaderHandle;
    plugInConfigs[FADE_PLUGIN_INDEX].outputChannels = 1;
    plugInConfigs[SEND_INDEX].pConstructorParams = NULL;
    plugInConfigs[SEND_INDEX].plugInHandle = sendHandle;
    plugInConfigs[SEND_INDEX].outputChannels = 1;
    constructorParams.maxRequests = (float)numParts;

    sample.pVoice = Voice::CreateInstance(0, MAX_INDEX, plugInConfigs, &sample.pPlugIn, System::GetInstance());

    // Queue the parts of the sample the grain covers.
    int firstPart = (int)(startTime / mGrainSize);
    for (int i = 0; i < numParts; i++)
    {
        SndPlayer1::PlayParams play;
        memset(&play, 0, sizeof(play));
        play.startTime = 0.0;
        play.expelMode = (float)SndPlayer1::EXPELMODE_LIVE;
        play.pRamData = (char *)mSndData + mMappingData[firstPart + i];
        sample.pPlugIn[SNDPLAYER_INDEX]->Event(SndPlayer1::EVENT_PLAY, &play);
    }

    // Start silent, then params in.
    GainFader::StartFadeParams params;
    params.startTime = 0.0;
    params.fadeTime = 0.0f;
    params.endGain = 0.0f;
    params.fadeType = 0.0f;
    sample.pPlugIn[FADE_PLUGIN_INDEX]->Event(GainFader::EVENT_STARTFADE, &params);
    sample.FadeIn(mGrainParams.FadeInTime);

    Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = mSubMix;
    sample.pPlugIn[SEND_INDEX]->Event(Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);
    sample.pPlugIn[SEND_INDEX]->SetAttribute(Send::ATTRIBUTE_SETGAIN, mParams.Volume);

    sample.mStartTime = startTime;
    sample.mIntensity = mParams.Intensity;

    System::GetInstance()->Unlock();
}

/**
  \brief Sets the playback parameters (taken on the next timer tick).
*/
// 0x831BF760
void AudBoard::Update(UpdateParams &params, float)
{
    mParams = params;
}

/**
  \brief Drives the grains (every other timer tick): starts a new grain when the intensity has
         drifted from the playing one, follows each voice's envelope and passes volume and pitch.
  \param dt  Seconds to the next timer tick.
*/
// 0x831BFEF0
void AudBoard::Process(float dt)
{
    currentTick = !currentTick;
    if (currentTick != updateOnTick)
        return;

    // Called every other tick: two ticks have passed.
    float elapsed = dt * 2.0f;

    System::GetInstance()->Lock();

    float drift = mSamples[mLastCreated].mIntensity - mParams.Intensity;
    if ((drift > mGrainParams.PercentageDrift || drift < -mGrainParams.PercentageDrift) && !IsDebugPLayback &&
        mSamples[mLastCreated].Active())
    {
        SampleDef &otherSample = mSamples[(mLastCreated + 1) % kNumSamples];
        if (otherSample.Active())
        {
            if (otherSample.eEnvelopeState != EnvelopeState_FadeOut)
                otherSample.FadeOut(mGrainParams.FadeOutTime);
        }
        else
        {
            if (mSamples[mLastCreated].eEnvelopeState != EnvelopeState_FadeOut)
                mSamples[mLastCreated].FadeOut(mGrainParams.FadeOutTime);
            CreateNewSlice(otherSample, GetNextGrainOffset());
            mLastCreated = (mLastCreated + 1) % kNumSamples;
        }
    }

    for (int i = 0; i < kNumSamples; i++)
    {
        SampleDef &sample = mSamples[i];
        if (!sample.Active())
            continue;

        sample.pPlugIn[SEND_INDEX]->SetAttribute(Send::ATTRIBUTE_SETGAIN, mParams.Volume);
        sample.pPlugIn[RESAMPLE_INDEX]->SetAttribute(Resample::ATTRIBUTE_SETPITCH, mParams.Pitch);

        // The sustain runs at the pitch's speed through the sample.
        int state = sample.eEnvelopeState;
        if (state == EnvelopeState_Sustain)
            sample.mTimeLeftOfState = sample.mTimeLeftOfState - mParams.Pitch * elapsed;
        else
            sample.mTimeLeftOfState = sample.mTimeLeftOfState - elapsed;

        if (sample.mTimeLeftOfState < 0.0f)
        {
            if (state == EnvelopeState_FadeIn)
            {
                sample.eEnvelopeState = EnvelopeState_Sustain;
                sample.mTimeLeftOfState = mGrainParams.SustainTime;
            }
            else if (state == EnvelopeState_Sustain)
            {
                // Fade out and start the next grain on the other voice.
                sample.FadeOut(mGrainParams.FadeOutTime);
                if (!IsDebugPLayback)
                {
                    SampleDef &nextSample = mSamples[(i + 1) % kNumSamples];
                    if (nextSample.Active())
                        nextSample.Reset();
                    CreateNewSlice(nextSample, GetNextGrainOffset());
                    mLastCreated = (i + 1) % kNumSamples;
                }
            }
            else if (state == EnvelopeState_FadeOut && sample.Active())
            {
                sample.Reset();
            }
        }
    }

    System::GetInstance()->Unlock();
}

/**
  \brief Cuts a hole between used grains, clipped to the window, into free slices of a grain's
         length.
  \param hole            The hole; its start moves past the slices taken.
  \param freeSlices      Gets the slices.
  \param freeSliceCount  Slices in freeSlices (at most kMaxFreeSlices).
  \param sliceLength     Length of a grain.
  \param windowStart     Start of the window grains are picked from.
  \param windowEnd       End of the window.
*/
// 0x831BF788
void AudBoard::CountHoles(GrainDescription &hole, GrainDescription freeSlices[], int &freeSliceCount,
                          float sliceLength, float windowStart, float windowEnd)
{
    if (freeSliceCount >= kMaxFreeSlices)
        return;
    if (hole.End < windowStart || hole.Start > windowEnd)
        return;

    if (hole.Start < windowStart)
        hole.Start = windowStart;
    if (hole.End > windowEnd)
        hole.End = windowEnd;

    if (hole.End - hole.Start >= sliceLength)
    {
        do
        {
            freeSlices[freeSliceCount].Start = hole.Start;
            freeSlices[freeSliceCount++].End = hole.Start + sliceLength;
            hole.Start += sliceLength;
        } while (hole.End - hole.Start >= sliceLength && hole.Start + sliceLength <= windowEnd &&
                 freeSliceCount < kMaxFreeSlices);
    }
}

/**
  \brief Picks where the next grain starts: a random free slice of the window the intensity
         selects, which then joins the used list (sorted by start). When the window has no free
         slice or the usage list is full, the list restarts from the last grain.
  \return  The grain's start in seconds.
*/
// 0x831BFAA0
float AudBoard::GetNextGrainOffset()
{
    for (;;)
    {
        float sliceLength = mGrainParams.SustainTime + mGrainParams.FadeOutTime + mGrainParams.FadeInTime;
        float windowStart = (FileLength - mGrainParams.WindowSize) * mParams.Intensity;
        float windowEnd = mGrainParams.WindowSize + windowStart;
        int slicesPerWindow = (int)(mGrainParams.WindowSize / sliceLength);

        GrainDescription freeSlices[kMaxFreeSlices];
        GrainDescription hole;
        int freeSliceCount = 0;

        // The hole before the first used grain, then the one after each.
        if (windowStart < mGrainUsagePattern[mStartUsedList].Start)
        {
            hole.Start = windowStart;
            hole.End = mGrainUsagePattern[mStartUsedList].Start;
            CountHoles(hole, freeSlices, freeSliceCount, sliceLength, windowStart, windowEnd);
        }
        for (short i = mStartUsedList; i != kEndOfList; i = mGrainUsagePattern[i].Next)
        {
            short next = mGrainUsagePattern[i].Next;
            hole.Start = mGrainUsagePattern[i].End;
            hole.End = (next == kEndOfList) ? FileLength : mGrainUsagePattern[next].Start;
            CountHoles(hole, freeSlices, freeSliceCount, sliceLength, windowStart, windowEnd);
        }

        if (freeSliceCount != 0 && mLastUsed != kNumGrainUsages - 1)
        {
            // Take a random free slice into the first unused entry.
            int pick = (int)(GetRandom() * freeSliceCount);
            short slot = mStartOfUnusedList;
            GrainDescription &grain = mGrainUsagePattern[slot];
            mStartOfUnusedList = grain.Next;
            grain = freeSlices[pick];
            mLastUsed = slot;

            // Insert it into the used list, before the first grain that starts after it.
            short prev = kEndOfList;
            short cur = mStartUsedList;
            while (mGrainUsagePattern[cur].Start < grain.Start)
            {
                prev = cur;
                cur = mGrainUsagePattern[cur].Next;
                if (cur == kEndOfList)
                    break;
            }

            if (cur == kEndOfList)
            {
                mGrainUsagePattern[prev].Next = slot;
                grain.Next = kEndOfList;
            }
            else if (prev == kEndOfList)
            {
                mStartUsedList = slot;
                grain.Next = cur;
            }
            else
            {
                grain.Next = cur;
                mGrainUsagePattern[prev].Next = slot;
            }
            return grain.Start;
        }

        // No free slice, or the list is full: keep only the last grain and try again.
        mGrainUsagePattern[0] = mGrainUsagePattern[mLastUsed];
        mStartUsedList = 0;
        mLastUsed = 0;
        mStartOfUnusedList = 1;
        mGrainUsagePattern[0].Next = kEndOfList;
        for (short i = 1; i < kNumGrainUsages; i++)
        {
            mGrainUsagePattern[i].Clear();
            mGrainUsagePattern[i].Next = i + 1;
        }
        mGrainUsagePattern[kNumGrainUsages - 1].Next = kEndOfList;

        // A window that holds a single grain: start at the window.
        if (slicesPerWindow <= 1)
            return windowStart;
    }
}

/**
  \brief The audio core timer: runs Process.
*/
// 0x831C0160
void AudBoard::RwAudioCoreTimer(float timeToNextCall)
{
    Process(timeToNextCall);
}

/**
  \brief A random number from 0 to 0.5.
*/
// 0x831BF850
float AudBoard::GetRandom()
{
    float random = (float)rw::math::Random() * 4.656613e-10f;     // 0 to 2 (4.656613e-10 = 1 / 2^31)
    return random * 0.5f;
}
