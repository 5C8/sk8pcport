// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameInputBroadcaster, the broadcaster of the game input messages.

#ifndef INPUT_GAMEINPUTBROADCASTER_H
#define INPUT_GAMEINPUTBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"

namespace Sk8 {
namespace Input {

/// The broadcaster of the game input messages (recognized stick patterns, debug input events): port
/// "GameInputBroadcaster" on the game input event queue.
class GameInputBroadcaster : public Sk8::Events::Queues::cSinglePortBroadcaster
{
public:
    // 0x82A7B628
    GameInputBroadcaster() : Sk8::Events::Queues::cSinglePortBroadcaster("GameInputBroadcaster", Sk8::Events::Queues::eEQGameInput) {}
};

} // namespace Input
} // namespace Sk8

#endif // INPUT_GAMEINPUTBROADCASTER_H
