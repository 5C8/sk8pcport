// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WorldPainter::WorldPainterBroadcaster: the world painter's event broadcaster.

#ifndef UTIL_WORLDPAINTER_WORLDPAINTERBROADCASTER_H
#define UTIL_WORLDPAINTER_WORLDPAINTERBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "event/eventbroadcaster.h"

namespace WorldPainter {

/// Broadcaster of the world painter messages ("WorldPainterBroadcaster" port, eEQWorldPainter queue).
class WorldPainterBroadcaster : public Sk8::Events::Queues::cSinglePortBroadcaster
{
public:
    // 0x830A2CE8
    WorldPainterBroadcaster()
    : cSinglePortBroadcaster("WorldPainterBroadcaster", Sk8::Events::Queues::eEQWorldPainter)
    {
    }
};

} // namespace WorldPainter

#endif // UTIL_WORLDPAINTER_WORLDPAINTERBROADCASTER_H
