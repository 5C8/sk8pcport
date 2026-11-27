// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::AiffWriter, the plug-in that records its input to an AIFF file.

#ifndef RW_AUDIO_CORE_PLUGINS_AIFFWRITER_H
#define RW_AUDIO_CORE_PLUGINS_AIFFWRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

#include <stdio.h>

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Plug-in that records its input to an AIFF file: EVENT_START (StartParams) opens the file and writes a placeholder
/// header; Process converts each mixer frame to clamped, interleaved 16-bit samples in mpBuf, and the timer client
/// RwacTimerClient appends one 256-sample frame per call (silence when no new frame arrived); EVENT_STOP writes the
/// FORM, COMM, INST and SSND chunks with the final length and the sample rate (as an 80-bit extended float,
/// IntToExtended) and closes the file.
class AiffWriter : public PlugIn
{
public:
    enum EventId
    {
        EVENT_START = 0,
        EVENT_STOP = 1,
    };

    struct StartParams
    {
        const char *pFileName;
    };

    static const unsigned int GUID = ((static_cast<int>('A') << 24) | (static_cast<int>('i') << 16) | (static_cast<int>('W') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static EventDescRunTime sEventDescRunTime[];
    static EventDescToolSide sEventDescToolSide[];
    TimerClient mTimerClient;
    FILE *mFp;
    short *mpBuf;
    int mSamplesWritten;
    int mSampleRate;
    unsigned char mBufAvailable;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128330
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(AiffWriter);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    virtual void EventEvent(int event, void *pParameterBuffer);

    static void RwacTimerClient(void *pContext, float timeToNextCall);

    static int StartHandler(Command *pCommand);

    static int StopHandler(Command *pCommand);

    static void IntToExtended(unsigned char *x, unsigned int num);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_AIFFWRITER_H
