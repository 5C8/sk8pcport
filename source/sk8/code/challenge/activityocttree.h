// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The oct tree of the challenge activities.

#ifndef CHALLENGE_ACTIVITYOCTTREE_H
#define CHALLENGE_ACTIVITYOCTTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trigger/managedocttree.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug
} // namespace Sk8

namespace xcore {

struct tRGBA;

} // namespace xcore

namespace Sk8 {
namespace Challenge {

/// Oct tree of the challenge activities (up to 256), for finding the activities near a position; draws
/// each activity's bounds in the debug overlay.
class cActivityOctTree : public Sk8::cManagedOctTree<ChallengeRuntime::cActivity *,256>
{
public:
    // 0x829CA8B0
    cActivityOctTree()
    : Sk8::cManagedOctTree<ChallengeRuntime::cActivity *,256>(NULL)
    {
    }

    // 0x829CA910
    virtual ~cActivityOctTree()
    {
    }

    // The entry parameter is a reference to a pointer to const (the binary's symbol), not the base's
    // reference to a const pointer, so this does not override cManagedOctTree::CustomDebugDraw.
    virtual bool CustomDebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const ChallengeRuntime::cActivity *&entry, xcore::tRGBA &colour) const;
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_ACTIVITYOCTTREE_H
