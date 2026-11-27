// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The audio system's event broadcaster: the thread-safe single-port broadcaster on the "Audio" port.

#ifndef AUDIO_AUD_EVENTBROADCASTER_H
#define AUDIO_AUD_EVENTBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"
#include "audio/sk8speechsystem.h"
#include "audio/materialtypes.h"
namespace Sk8 {
namespace Audio {

/// Broadcaster the audio system posts and receives its messages through ("Audio" port, audio queue).
class cAudioEventBroadcaster : public Sk8::Events::Queues::ThreadSafeSinglePortBroadcaster
{
public:
    // 0x828CD248
    cAudioEventBroadcaster()
        : Sk8::Events::Queues::ThreadSafeSinglePortBroadcaster("Audio", Sk8::Events::Queues::eEQAudio)
    {
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_AUD_EVENTBROADCASTER_H
