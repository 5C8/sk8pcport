// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cActivityOctTree: debug drawing of the activities in the challenge oct tree.

#include "activityocttree.h"

#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"

namespace Sk8 {
namespace Challenge {

/**
  \brief Labels an activity of the oct tree in the debug overlay with its debug name, at the top
         corner (min x, max y, min z) of its bounding box. The colour parameter is not used: the
         label is always orange.
  \param debugOverlay  Overlay to draw in.
  \param bbox          Bounding box of the entry.
  \param entry         The activity.
  \param colour        Colour the tree passes (unused).
  \return              Always true.
*/
// 0x829B9790
bool cActivityOctTree::CustomDebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const ChallengeRuntime::cActivity *&entry, xcore::tRGBA &colour) const
{
    rw::math::vpu::Vector3 position(bbox.Min().X(), bbox.Max().Y(), bbox.Min().Z());

    const char *debugName = entry->DebugName();
    if (debugName != NULL)
        debugOverlay.DrawText3D(position, 200.0f, xcore::tRGBA::kOrange, debugName);

    return true;
}

} // namespace Challenge
} // namespace Sk8
