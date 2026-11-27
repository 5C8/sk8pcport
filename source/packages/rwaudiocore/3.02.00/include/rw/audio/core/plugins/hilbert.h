// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Hilbert, the Hilbert transform (90 degree phase shift) plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_HILBERT_H
#define RW_AUDIO_CORE_PLUGINS_HILBERT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/private/iir2.h"

/// Global copy of rw::audio::core::Iir2 (same layout and members) that the library's Hilbert filters through: its
/// coefficient statics and filters are MyIir2 in the binary's symbols, Process calls MyIir2::Filter (defined in
/// hilbertprocess.cpp, as in Skate It), and the constructor and ClearBuffer are inline here (Skate It hilbert.h:46).
class MyIir2
{
public:
    /// Coefficients of the difference equation: feedback a1, a2 and feed-forward b0, b1, b2.
    struct FilterCoefficients
    {
        float a1;
        float a2;
        float b0;
        float b1;
        float b2;
    };

    /// The last two values of a signal.
    struct History
    {
        float delay1;
        float delay2;
    };

private:
    MyIir2::History mInHistory;
    MyIir2::History mOutHistory;
    static const unsigned char HISTORY_LENGTH = 2;

public:
    // 0x83164DD8
    MyIir2()
    {
        ClearBuffer();
    }

    // Processes one mixer frame (256 samples). All three pointers are __restrict (PIA in the mangled name).
    void Filter(float *__restrict pDst, float *__restrict pSrc, MyIir2::FilterCoefficients *__restrict pFilterCoefficients);

    // 0x83128928
    void ClearBuffer()
    {
        mInHistory.delay1 = 0.0f;
        mInHistory.delay2 = 0.0f;
        mOutHistory.delay1 = 0.0f;
        mOutHistory.delay2 = 0.0f;
    }

    // not in the binary (as Iir2::NormalizedFrequency)
    static float NormalizedFrequency(float frequency, float sampleRate)
    {
        return frequency / sampleRate * (2.0f * PI);
    }
};

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Hilbert transform plug-in: two cascades of two all-pass IIR sections (fixed coefficients) give the left and right
/// outputs a 90 degree phase difference. The library compiled the four static coefficient sets and the filters as the
/// global class MyIir2 (symbols ?s...@Hilbert@core@audio@rw@@0UFilterCoefficients@MyIir2@@A, Process calls
/// MyIir2::Filter); the PDB type names Iir2 (same layout). CreateInstance sets a decay of 450 samples.
class Hilbert : public PlugIn
{
#if defined RWAUDIOCORE_LIBRARY
    // The library build filters through ::MyIir2 (its symbols say so); the game's view (PDB) names Iir2. The switch
    // is a reconstruction (UNPROVEN, like PacketPlayer's pName): same layout either way.
    typedef ::MyIir2 Iir2;
#endif

public:
    static const unsigned int GUID = ((static_cast<int>('H') << 24) | (static_cast<int>('i') << 16) | (static_cast<int>('l') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static Iir2::FilterCoefficients sLeftPhaseShiftCoefficients0;
    static Iir2::FilterCoefficients sLeftPhaseShiftCoefficients1;
    static Iir2::FilterCoefficients sRightPhaseShiftCoefficients0;
    static Iir2::FilterCoefficients sRightPhaseShiftCoefficients1;
    Iir2 mIir2PhaseShiftL0;
    Iir2 mIir2PhaseShiftL1;
    Iir2 mIir2PhaseShiftR0;
    Iir2 mIir2PhaseShiftR1;
    float theta;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128948
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(Hilbert);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_HILBERT_H
