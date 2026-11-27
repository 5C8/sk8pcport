// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::ReverbIR1, the impulse response (convolution) reverb plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_REVERBIR1_H
#define RW_AUDIO_CORE_PLUGINS_REVERBIR1_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/private/fastfirengine.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Convolution reverb: EVENT_APPLYREVERB hands it an impulse response file (a FilterInfo header, then 16-bit filter
/// samples), which ApplyReverbHandler copies into mFilter and Configure loads into the FastFirEngine; EVENT_STOPREVERB
/// turns the filter off. Both are queued as commands for the mixer thread.
class ReverbIR1 : public PlugIn
{
public:
    enum EventId
    {
        EVENT_APPLYREVERB = 0,
        EVENT_STOPREVERB = 1,
    };

    struct ReverbParams
    {
        void *pReverbIRFile;
    };

    struct ApplyReverbCommand : public Command
    {
        void *pReverbIRFile;
    };

    struct Request
    {
        void *pReverbIRFile;
    };

    struct FilterInfo
    {
        int id;
        int version;
        int numChannels;
        int numSamplesPerChannel;
        int sampleRate;
        int samplesPerBlock;
        int samplesPerBlockRetained;
        int samplesPerFFTRetained;
        int bigEndian;
        short *pFilter;
    };

    enum FilterState
    {
        FILTERSTATE_OFF = 0,
        FILTERSTATE_ON = 1,
        NUM_STATES = 2,
    };

    static const unsigned int GUID = ((static_cast<int>('R') << 24) | (static_cast<int>('I') << 16) | (static_cast<int>('R') << 8) | static_cast<int>('1'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    static const unsigned char MAX_NUMBER_OF_FASTFIRS = 1;
    ReverbIR1::Request mRequest;
    ReverbIR1::FilterInfo mFilter[1];
    FastFirEngine mFastFirEngine[1];
    int *mpFilterBigEndianField;
    ReverbIR1::FilterState mFilterState;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x831287C8
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(ReverbIR1);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void EventEvent(int event, void *pParameterBuffer);

    void Configure(int firFilterNumber);

    static int ApplyReverbHandler(Command *pCommand);

    static int StopReverbHandler(Command *pCommand);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_REVERBIR1_H
