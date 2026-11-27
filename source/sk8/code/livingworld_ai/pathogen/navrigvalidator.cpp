// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen::NavRigValidator: batched line-against-line tests of the navigation rigs' rays.
#include "navrigvalidator.h"
#include "navrig.h"
#include "debug/debugoverlay.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
static cVarBoolRef kDebugBatchNavRigLineTests("AI_Pathogen_NavRig", "kDebugBatchNavRigLineTests", "Debug Batch Line Tests", false, NULL);
// The #line directives below put the asserts on the lines the binary passes.

namespace Pathogen {

/**
  \brief Allocates a batch of maxBatchSize tests and empties it.
  \param maxBatchSize  The most tests the batch holds.
*/
// 0x82B91218
void NavRigValidator::InitializeBatch(unsigned int maxBatchSize)
{
    mMaxBatchSize = maxBatchSize;
    mNumBatches = 0;
    pBatch = new tNavRigTest[maxBatchSize];
}

// 0x82B7D9E0
void NavRigValidator::ResetNumBatches()
{
    mNumBatches = 0;
}

/**
  \brief Adds a test of a rig's ray (line 0) against an obstacle line (line 1) to the batch.
  \param RayStart0     Start of the ray.
  \param RayHeading0   Unit direction of the ray.
  \param RayMag0       Length of the ray.
  \param lineStart1    Start of the other line.
  \param lineHeading1  Unit direction of the other line.
  \param lineMag1      Length of the other line.
  \param pNavRig       The rig the ray belongs to.
  \param rayId         The ray.
*/
// 0x82B7D9F0
void NavRigValidator::AddNavRigTest(const rw::math::vpu::Vector3 &RayStart0, const rw::math::vpu::Vector3 &RayHeading0, const rw::math::vpu::VecFloat &RayMag0, const rw::math::vpu::Vector3 &lineStart1, const rw::math::vpu::Vector3 &lineHeading1, const rw::math::vpu::VecFloat &lineMag1, NavRig *pNavRig, unsigned int rayId)
{
#line 35
    XCORE_ASSERT(mNumBatches < mMaxBatchSize);
    pBatch[mNumBatches].lineStart0 = RayStart0;
    pBatch[mNumBatches].lineHeading0 = RayHeading0;
    pBatch[mNumBatches].lineMag0 = RayMag0;
    pBatch[mNumBatches].lineStart1 = lineStart1;
    pBatch[mNumBatches].lineHeading1 = lineHeading1;
    pBatch[mNumBatches].lineMag1 = lineMag1;
    pBatch[mNumBatches].pNavRig = pNavRig;
    pBatch[mNumBatches].rayId = rayId;
    ++mNumBatches;
}

/**
  \brief Runs every test of the batch: the closest points of the two (infinite) lines, as the
         distance along each line (fDistanceResult0/1), and the squared sine-weighted length of the
         lines' cross product minus a small epsilon (fIsNotParallel, negative for parallel lines).
         With kDebugBatchNavRigLineTests, draws the tests whose closest points lie on both segments.
*/
// 0x82BB5AF0
void NavRigValidator::ProcessBatch()
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector3;

    const VecFloat kParallelEpsilon(rw::math::vpu::Vector4(1e-9f, 1e-9f, 1e-9f, 1e-9f).mV);

    for (unsigned int testId = 0; testId < mNumBatches; ++testId)
    {
        const tNavRigTest &test = pBatch[testId];
        const Vector3 startOffset = test.lineStart1 - test.lineStart0;
        const Vector3 normal = Cross(test.lineHeading0, test.lineHeading1);
        const VecFloat normalX = normal[0];
        const VecFloat normalY = normal[1];
        const VecFloat normalZ = normal[2];
        const VecFloat normalSquared = normalX * normalX + normalY * normalY + normalZ * normalZ;
        const VecFloat invNormalSquared = Reciprocal(normalSquared);

        // Distances along each line to its point closest to the other line.
        const VecFloat distance0 = Dot(Cross(startOffset, test.lineHeading1), normal) * invNormalSquared;
        const VecFloat distance1 = Dot(Cross(startOffset, test.lineHeading0), normal) * invNormalSquared;
        const VecFloat notParallel = normalSquared - kParallelEpsilon;

        pBatch[testId].fDistanceResult0 = distance0;
        pBatch[testId].fDistanceResult1 = distance1;
        pBatch[testId].fIsNotParallel = notParallel;
    }

    if (kDebugBatchNavRigLineTests)
    {
        for (unsigned int testId = 0; testId < mNumBatches; ++testId)
        {
            const tNavRigTest &test = pBatch[testId];
            const float numInside = Math::Fsel(test.fDistanceResult1, 1.0f, 0.0f)
                + Math::Fsel(test.fDistanceResult0, 1.0f, 0.0f)
                + Math::Fsel(test.lineMag1 - test.fDistanceResult1, 1.0f, 0.0f)
                + Math::Fsel(test.lineMag0 - test.fDistanceResult0, 1.0f, 0.0f);

            if (4.0f - numInside == 0.0f)
            {
                Sk8::Debug::DebugOverlay &overlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
                overlay.DrawLine3D(pBatch[testId].lineStart0, pBatch[testId].lineStart0 + pBatch[testId].lineHeading0 * pBatch[testId].lineMag0, 1, xcore::tRGBA::kOrange, 15);
                overlay.DrawLine3D(pBatch[testId].lineStart1, pBatch[testId].lineStart1 + pBatch[testId].lineHeading1 * pBatch[testId].lineMag1, 1, xcore::tRGBA::kBlue, 15);
                const Vector3 hitPoint = pBatch[testId].lineStart0 + pBatch[testId].lineHeading0 * pBatch[testId].fDistanceResult0;
                overlay.DrawLine3D(hitPoint, hitPoint + Vector3(0.0f, 2.0f, 0.0f), 1, xcore::tRGBA::kYellow, 15);
                overlay.DrawLine3D(hitPoint + Vector3(0.0f, 2.0f, 0.0f), pBatch[testId].lineStart0, 1, xcore::tRGBA::kGray, 5);
            }
        }
    }
}

/**
  \brief A test of the batch.
  \param testId  The test (in the order added).
*/
// 0x82B7DB78
const tNavRigTest &NavRigValidator::GetNavRigTestEntry(unsigned int testId) const
{
#line 189
    XCORE_ASSERT(testId < mNumBatches);
    return pBatch[testId];
}

/**
  \brief Frees the batch.
*/
// 0x82B7DBF8
void NavRigValidator::DeInitializeBatch()
{
    if (pBatch != NULL)
    {
        delete[] pBatch;
    }
    pBatch = NULL;
    mNumBatches = 0;
    mMaxBatchSize = 0;
}

} // namespace Pathogen
