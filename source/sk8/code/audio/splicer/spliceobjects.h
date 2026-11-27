// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Splice playback objects: a splice being played and the sample voices it is made of.

#ifndef AUDIO_SPLICER_SPLICEOBJECTS_H
#define AUDIO_SPLICER_SPLICEOBJECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "splicestructs.h"

namespace rw {
namespace audio {
namespace core {

class PlugIn;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

class SpliceManager;
class SpliceSample;

/// A splice being played (64 bytes): one SpliceSample per sample reference of its SPLICE_Data
/// (at most 15), started, updated and mixed together.
class Splice
{
    SpliceSample *mSampleRefs[15];
    SPLICE_Data *pData;

public:
    Splice(SPLICE_Data *pData, rw::audio::core::PlugIn *pSubMix);

    Splice(SPLICE_TYPE type, int index, rw::audio::core::PlugIn *pSubMix, rw::audio::core::PlugIn *pWetMix, float wetVol);

    ~Splice();

    void Play(int Vol, int Pitch, int Az, float Spread);

    void Update(int Vol, int Pitch, int Az, float tDelta, float Spread);

    bool IsPlaying();

private:
    // 0x828C1450
    SPLICE_Data *GetData()
    {
        return pData;
    }
};

/// One sample of a playing splice (44 bytes): the voice that plays a SPLICE_SampleRef after its
/// trigger delay, with its pitch, volume envelope and the dry and wet sub-mix it feeds.
class SpliceSample
{
    rw::audio::core::PlugIn **mpPlugIn;
    rw::audio::core::Voice *mpVoice;
    rw::audio::core::PlugIn *mpSubMix;
    rw::audio::core::PlugIn *mpWetMix;
    int LocPitch;
    float LocVol;
    float tTimeToTrigger;
    float tTimeIntoPlayback;
    SPLICE_SampleRef *pData;
    unsigned short mLastPitch;
    float mWetVol;

public:
    SpliceSample(SPLICE_SampleRef *pdata, rw::audio::core::PlugIn *pSubMix, rw::audio::core::PlugIn *pWetMix, float wetVol);

    ~SpliceSample();

    void Play(int Vol, int Pitch, int Az, float Spread);

    void Update(int Vol, int Pitch, int Az, float tDelta, float Spread);

    bool IsPlaying();

private:
    void StartVoice();

    void GetEnvelopeVolume(int &volumeenvelope);

    // 0x828C1440
    const SPLICE_SampleRef *GetData()
    {
        return pData;
    }
};

extern unsigned short CosCurve[128];
extern SpliceManager *g_pSpliceManager;

#endif // AUDIO_SPLICER_SPLICEOBJECTS_H
