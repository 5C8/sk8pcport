// glue/ob_deckwobble.h - Attrib::Gen::physics_deck_wobble for the decomp's SkateboardWobble (physics/skeleton/skeletonik.h).
// PORT-FIX: Skate 1's vault has no physics_deck_wobble class (Skate 1 has no deck wobble: its board has the speed wobble
// only) and offboard.vlt does not add it. The stub answers flat (all-zero) take-off / landing graphs, so
// SkateboardWobble::Start keeps the decomp's state changes (active, landing, strength, mirror) with no tilt / squish.
// Nothing in Skate 1 reads the wobble.
#pragma once

#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

class physics_deck_wobble
{
public:
    const Sk8::PointNegGraphData8 &TiltVsTimeLanding() const { return Flat(); }
    const Sk8::PointNegGraphData8 &SquishVsTimeLanding() const { return Flat(); }
    const Sk8::PointNegGraphData8 &TiltVsTimeTakeOff() const { return Flat(); }
    const Sk8::PointNegGraphData8 &SquishVsTimeTakeOff() const { return Flat(); }

private:
    static const Sk8::PointNegGraphData8 &Flat()
    {
        static const Sk8::PointNegGraphData8 sFlat = Sk8::PointNegGraphData8();
        return sFlat;
    }
    unsigned char mPad[0x10];   // sk83 Attrib::Instance size (SkateboardWobble keeps its layout)
};

} // namespace Gen
} // namespace Attrib
