// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonJointData: the joint index increment.

#include "physicsskeletonbonedata.h"

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Steps a joint index to the next joint (up to NUM_SKELETON_JOINTS, the end of a loop over the joints).
  \param val  The joint index to step.
  \return     The stepped joint index.
*/
// 0x82D8CFF0
#line 15
SkeletonJointData::JointIndex &operator++(SkeletonJointData::JointIndex &val)
{
    int valInt = val;
    ++valInt;
    XCORE_ASSERT(valInt <= SkeletonJointData::NUM_SKELETON_JOINTS);
    val = static_cast<SkeletonJointData::JointIndex>(valInt);
    return val;
}

} // namespace Physics
} // namespace Sk8
