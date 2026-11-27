// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::NavRigValidator, which batches and processes the line tests of navigation rigs.

#ifndef LIVINGWORLD_AI_PATHOGEN_NAVRIGVALIDATOR_H
#define LIVINGWORLD_AI_PATHOGEN_NAVRIGVALIDATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "xcore/impl/memory.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace rw {
namespace math {
namespace vpu {

class VecFloat;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Pathogen {

/// One entry of a NavRigValidator test batch: two line segments (start, heading, length) of ray
/// rayId of pNavRig and the results of testing them against each other.
struct tNavRigTest
{
    rw::math::vpu::Vector3 lineStart0;
    rw::math::vpu::Vector3 lineHeading0;
    rw::math::vpu::VecFloat lineMag0;
    rw::math::vpu::Vector3 lineStart1;
    rw::math::vpu::Vector3 lineHeading1;
    rw::math::vpu::VecFloat lineMag1;
    float fDistanceResult0;
    float fDistanceResult1;
    float fIsNotParallel;
    NavRig *pNavRig;
    unsigned int rayId;
};

/// Collects line-against-line tests (tNavRigTest) of navigation rigs in a batch, processes the
/// batch in one go and hands back each test's results.
class NavRigValidator
{
    unsigned int mMaxBatchSize;
    unsigned int mNumBatches;
    tNavRigTest *pBatch;

public:
    // 0x82ACA0B0
    NavRigValidator()
    : mMaxBatchSize(0),
          mNumBatches(0),
          pBatch(NULL)
    {
    }

    // 0x82ACA0D8
    virtual ~NavRigValidator()
    {
        if (pBatch != NULL)
        {
            delete[] pBatch;
            pBatch = NULL;
        }
    }

    void InitializeBatch(unsigned int maxBatchSize);

    void AddNavRigTest(const rw::math::vpu::Vector3 &RayStart0, const rw::math::vpu::Vector3 &RayHeading0, const rw::math::vpu::VecFloat &RayMag0, const rw::math::vpu::Vector3 &lineStart1, const rw::math::vpu::Vector3 &lineHeading1, const rw::math::vpu::VecFloat &lineMag1, NavRig *pNavRig, unsigned int rayId);

    void ProcessBatch();

    void DeInitializeBatch();

    void ResetNumBatches();

    // 0x82B7D1A8
    unsigned int GetNumBatches() const
    {
        return mNumBatches;
    }

    const tNavRigTest &GetNavRigTestEntry(unsigned int testId) const;
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_NAVRIGVALIDATOR_H
