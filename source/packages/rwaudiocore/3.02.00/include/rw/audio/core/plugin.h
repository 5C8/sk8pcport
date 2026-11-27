// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugIn (base class of the audio core plug-ins) and Command (audio core message).

#ifndef RW_AUDIO_CORE_PLUGIN_H
#define RW_AUDIO_CORE_PLUGIN_H

#if defined _MSC_VER
    #pragma once
#endif

#include <new>
#include <stddef.h>

namespace rw {
namespace audio {
namespace core {

class System;
class Voice;
struct PlugInConfig;
struct PlugInDescRunTime;

/// A message for the audio core: the handler that runs it and the object it acts on. The commands
/// of the plug-ins and of the system derive from it.
struct Command
{
    int (*handler)(Command *);
    void *pObject;
};

} // namespace core
} // namespace audio
} // namespace rw

namespace rw {
namespace audio {
namespace core {

/// Base class of the audio core processing plug-ins (delay, packet player, DAC, ...): owns the
/// plug-in attributes, channel counts and decay/latency bookkeeping of one voice.
class PlugIn
{
public:
    /// The value of one plug-in attribute, read as float or double.
    union Attribute_t
    {
        double f64;
        float f32;
    };

    /// Command that sets one attribute of a plug-in.
    struct SetAttributeCommand : public Command
    {
        int attribute;
        float value;
    };

private:
    System *mpSystemUseGetSystemAccessor;
    Voice *mpVoice;
    PlugIn::Attribute_t *mpAttribute;
    PlugInDescRunTime *mpPlugInDescRunTime;
    float mLatencyInSamples;
    float mDecaySamples;
    unsigned int mCpuCycles;
    unsigned char mInputChannels;
    unsigned char mOutputChannels;

public:
    void SetAttribute(int, float);

    void GetAttribute(int, double *);

    void GetAttribute(int, float *);

    void Event(int, void *);

    float GetCpu();

protected:
    void ExpelAfterDecay();

    // 0x83127D38
    void SetLatency(float latency)
    {
        mLatencyInSamples = latency;
    }

    void SetDecay(float);

    // 0x83127D40
    Voice *GetVoice()
    {
        return mpVoice;
    }

    // 0x83127D48
    System *GetSystem()
    {
        return mpSystemUseGetSystemAccessor;
    }

    // 0x83127D50
    int GetInputChannels()
    {
        return mInputChannels;
    }

    // 0x83127D58
    int GetOutputChannels()
    {
        return mOutputChannels;
    }

    // 0x83127D60
    void SetInputChannels(unsigned char inputChannels)
    {
        mInputChannels = inputChannels;
    }

    // 0x83127D68
    void SetOutputChannels(unsigned char outputChannels)
    {
        mOutputChannels = outputChannels;
    }

    /// Called when the plug-in is released; plug-ins that own resources override it.
    // 0x83127D80
    virtual void ReleaseEvent()
    {
    }

    /**
      \brief Called for an event sent to the plug-in (Event); plug-ins with events override it.
      \param event             The plug-in's event id.
      \param pParameterBuffer  The event's parameters.
    */
    // 0x83127D88
    virtual void EventEvent(int event, void *pParameterBuffer)
    {
        (void)event;
        (void)pParameterBuffer;
    }

    // 0x83127D70
    PlugIn()
    {
    }

    // 0x83127D90 (deleting destructor 0x83127DA0)
    virtual ~PlugIn()
    {
    }

    /**
      \brief Constructs a plug-in in the memory CreateInstance allocated and points it at its attributes.
      \param pThis            The plug-in's memory.
      \param attributeOffset  Offset of the attribute values from the plug-in; 0 when it has none.
    */
    // 0x831768A0: Initialize<AiffWriter>          0x83176948: Initialize<BandPassFir64>
    // 0x83176970: Initialize<ComplexRingMod>      0x83176998: Initialize<Compressor1>
    // 0x83176A00: Initialize<Dac>                 0x83176AA8: Initialize<Gain>
    // 0x83176AD0: Initialize<GainFader>           0x83176AF8: Initialize<HighPassFir64>
    // 0x83176B20: Initialize<Limiter1>            0x83176B88: Initialize<LowPassFir64>
    // 0x83176BB0: Initialize<MatrixPanner>        0x83176BD8: Initialize<PacketPlayer>
    // 0x83176C20: Initialize<Pan2D>               0x83176C48: Initialize<Pan2D1>
    // 0x83176C70: Initialize<Pause>               0x83176C98: Initialize<RawPuller2>
    // 0x83176CC0: Initialize<Rechannel>           0x83176CE8: Initialize<Resample>
    // 0x83176D10: Initialize<Route>               0x83176D48: Initialize<SampleCapture>
    // 0x83176D88: Initialize<Send>                0x83176DC0: Initialize<SinePlayer>
    // 0x83176DE8: Initialize<Snd9Service>         0x83176E28: Initialize<SndPlayer1>
    // 0x83176E68: Initialize<SubMix>              0x83176E98: Initialize<TimeStretch>
    // 0x83176EC0: Initialize<UserMusicArbiter>    0x83176EE8: Initialize<VuMeter>
    // 0x83183DD8: Initialize<BandPassIir2>        0x83183E68: Initialize<HighPassIir2>
    // 0x83183EF8: Initialize<HighShelfIir2>       0x83183F88: Initialize<Hilbert>
    // 0x83183FF8: Initialize<LowPassIir2>         0x83184088: Initialize<LowShelfIir2>
    // 0x83184118: Initialize<PeakingIir2>         0x8318DF08: Initialize<Delay>
    // 0x8318DFA8: Initialize<ReverbIR1>           0x8318E000: Initialize<ReverbModel1>
    template <class TClass>
    static void Initialize(TClass *pThis, unsigned int attributeOffset)
    {
        // Default-initialization: the vtable only, the members (the system, voice and channel counts PlugIn::
        // CreateInstance set before) are kept. The binary's "new (pThis) TClass()" did the same under VC8, which
        // did not zero non-POD classes for "()"; a conforming compiler zero-initializes them first.
        new (pThis) TClass;

        if (attributeOffset)
        {
            pThis->mpAttribute = reinterpret_cast<Attribute_t *>(reinterpret_cast<uintptr_t>(pThis) + attributeOffset);
        }
    }

private:
    friend class Voice;
    friend class PlugInRegistry;
    friend class Mixer;
    friend class System;

    static PlugIn *CreateInstance(void *, Voice *, PlugInDescRunTime *, PlugInConfig *, int);

    static int SetAttributeHandler(Command *);
};

} // namespace core
} // namespace audio
} // namespace rw

// The rest of the plug-in family (Delay, PacketPlayer, PlugInConfig, ...) comes with every user of
// this header; it needs PlugIn above, so it is included last. voice.h holds the inline PlugIn members
// that need the complete Voice (ExpelAfterDecay, SetDecay).
#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/voice.h"

#endif // RW_AUDIO_CORE_PLUGIN_H
