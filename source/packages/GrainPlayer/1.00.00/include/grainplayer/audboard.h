// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrainPlayer 1.00.00: AudBoard, a granular sample player on rwaudiocore (the skateboard wheel
/// sounds of SFXObj_Wheels).

#ifndef GRAINPLAYER_AUDBOARD_H
#define GRAINPLAYER_AUDBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"   // EA_SYSTEM_LITTLE_ENDIAN
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"

/// Granular sample player: plays a grain bank (Initialze's data: grain size, file length, part
/// count, the parts' offsets, then the SndPlayer1 sound data) as short overlapping grains on two
/// voices, each a SndPlayer1, Resample, GainFader and Send plug-in chain, driven by the rwaudiocore
/// timer (an ITask). The grains it played recently are kept in mGrainUsagePattern.
class AudBoard : private rw::audio::core::ITask
{
public:
    /// Playback parameters set by each Update: volume, pitch, azimuth and intensity.
    struct UpdateParams
    {
        float Volume;
        float Pitch;
        int Azimuth;
        float Intensity;

        UpdateParams()
        : Volume(1.0),
              Azimuth(0),
              Pitch(1.0),
              Intensity(0.0)
        {
        }

        void Reset()
        {
            Volume = 1.0;
            Azimuth = 0;
            Pitch = 1.0;
            Intensity = 0.0;
        }
    };

    /// Grain settings (an aud_skateboard attribute): the envelope's fade-in, sustain and fade-out
    /// times in seconds, the size of the window of the sample that grains are picked from (the
    /// intensity moves it through the sample), and how far the intensity may drift from the
    /// playing grain's before a new grain starts.
    struct GrainParams
    {
        float FadeInTime;
        float SustainTime;
        float FadeOutTime;
        float WindowSize;
        float PercentageDrift;

        // 0x831BF8A0
        GrainParams()
        {
            Reset();
        }

        void Reset()
        {
            FadeInTime = 0.01f;
            SustainTime = 0.5;
            FadeOutTime = 0.01f;
            WindowSize = 4.0;
            PercentageDrift = 0.05f;
        }
    };

    /// Slot of each plug-in in a grain voice's plug-in chain.
    enum PlugInIndex
    {
        SNDPLAYER_INDEX = 0,
        RESAMPLE_INDEX = 1,
        FADE_PLUGIN_INDEX = 2,
        SEND_INDEX = 3,
        MAX_INDEX = 4,
    };

    /// Stage of a grain voice's volume envelope (SampleDef::eEnvelopeState).
    enum EnvelopeState
    {
        EnvelopeState_Start = 0,
        EnvelopeState_FadeIn = 1,
        EnvelopeState_Sustain = 2,
        EnvelopeState_FadeOut = 3,
        EnvelopeState_WAIT = 4,
        EnvelopeState_OFF = 5,
    };

    /// One grain voice: its plug-ins and rwaudiocore voice, its envelope state and the time left
    /// in that state.
    struct SampleDef
    {
        rw::audio::core::PlugIn **pPlugIn;
        rw::audio::core::Voice *pVoice;
        float mTimeLeftOfState;
        float mStartTime;
        float mIntensity;
        int eEnvelopeState;
        bool bFirstUpdate;
        short GrainUsageIndex;

        // 0x831BF8D8
        SampleDef()
        {
            pPlugIn = NULL;
            pVoice = NULL;
            Reset();
        }

        /// Releases the voice and returns to the start of the envelope (under the audio core lock).
        // 0x831BF138
        void Reset()
        {
            rw::audio::core::System::GetInstance()->Lock();
            pPlugIn = NULL;
            if (pVoice)
                pVoice->Release();
            pVoice = NULL;
            mTimeLeftOfState = 0.0f;
            mStartTime = 0.0f;
            mIntensity = 0.0f;
            eEnvelopeState = EnvelopeState_FadeIn;
            bFirstUpdate = true;
            rw::audio::core::System::GetInstance()->Unlock();
        }

        void FadeIn(float fadeTime);

        void FadeOut(float fadeTime);

        /// Whether the voice is playing a grain.
        // 0x831BF1B8
        bool Active()
        {
            return pVoice != NULL;
        }
    };

    /// A span of the sample (Start to End, in seconds) that a grain played; mGrainUsagePattern
    /// links these into a used list and a free list through Next.
    struct GrainDescription
    {
        float Start;
        float End;
        short Next;

        // 0x831BF918
        GrainDescription()
        {
            Clear();
        }

        /// Marks the span unused.
        // 0x831BF1D0
        void Clear()
        {
            Start = -1.0f;
            End = -1.0f;
            Next = 0;
        }
    };

    AudBoard::UpdateParams mParams;
    AudBoard::GrainParams mGrainParams;
    float FileLength;
private:
    bool IsDebugPLayback;
    rw::audio::core::PlugIn *mSubMix;
    bool bInitialized;
    bool updateOnTick;
    bool currentTick;
    void *mData;
    int *mMappingData;
    void *mSndData;
    int mNumParts;
    float mGrainSize;
    rw::audio::core::PlugInDescRunTime *sndplayerHandle;
    rw::audio::core::PlugInDescRunTime *resampleHandle;
    rw::audio::core::PlugInDescRunTime *gainFaderHandle;
    rw::audio::core::PlugInDescRunTime *sendHandle;
    rw::audio::core::PlugInDescRunTime *gainHandle;
    AudBoard::SampleDef mSamples[2];
    int mLastCreated;
    AudBoard::GrainDescription mGrainUsagePattern[16];
    short mStartUsedList;
    short mLastUsed;
    short mStartOfUnusedList;

public:
    AudBoard();

    virtual ~AudBoard();

    void Initialze(rw::audio::core::PlugIn *subMix, void *data);
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    /// PC: logs a grain bank the converter has not made little-endian (stale data; Initialze).
    static void CheckConverted(const void *data);
#endif

    void Start();

    void Destroy();

    // The float is not used.
    void Update(AudBoard::UpdateParams &params, float);

    virtual void RwAudioCoreTimer(float timeToNextCall);

private:
    float GetRandom();

    void CreateNewSlice(AudBoard::SampleDef &sample, float startTime);

    float GetNextGrainOffset();

    void Process(float timeToNextCall);

    void CountHoles(AudBoard::GrainDescription &hole, AudBoard::GrainDescription freeSlices[], int &freeSliceCount,
                    float sliceLength, float windowStart, float windowEnd);

    void ToBigEndian(char *data);
};

#endif // GRAINPLAYER_AUDBOARD_H
