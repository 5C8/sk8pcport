// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera's breadcrumb manager: a ring buffer of the camera target's recent positions.

#include "breadcrumbmanager.h"

#include "rw/math/vpu.h"
#include "xcore/impl/assert.h"
#include "coreallocator/icoreallocator_interface.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Camera {

/**
  \brief A ring of numBreadcrumbs breadcrumbs at the origin; a new one needs a distance of 1.
  \param numBreadcrumbs  The size of the ring.
*/
// 0x82967050
BreadcrumbManager::BreadcrumbManager(const unsigned int numBreadcrumbs)
: mNumBreadcrumbs(numBreadcrumbs)
, mLastBreadcrumb(0)
, mMinDistSqr(1.0f)
{
    mBreadcrumbs = new (kMemCategory_Camera, "Vector3", EA::Allocator::MEM_PERM) rw::math::vpu::Vector3[numBreadcrumbs];

    for (unsigned int i = 0; i < mNumBreadcrumbs; ++i)
    {
        mBreadcrumbs[i] = rw::math::vpu::GetVector3_Zero();
    }
}

/**
  \brief Frees the ring.
*/
// 0x82967128
BreadcrumbManager::~BreadcrumbManager()
{
    // Binary bug, kept: the array from new[] is freed with scalar delete (operator delete).
    delete mBreadcrumbs;
}

/**
  \brief Sets how far the target must move from the newest breadcrumb before SetPosition adds one.
  \param dist  The distance.
*/
// 0x82967138
void BreadcrumbManager::SetMinimumDistance(const float dist)
{
    mMinDistSqr = dist * dist;
}

/**
  \brief Adds pos as the newest breadcrumb when it is further than the minimum distance from the newest one.
  \param pos  The target position.
*/
// 0x829761C0
void BreadcrumbManager::SetPosition(const rw::math::vpu::Vector3 &pos)
{
    if (rw::math::vpu::MagnitudeSquared(pos - mBreadcrumbs[mLastBreadcrumb]) > mMinDistSqr)
        PushBreadcrumb(pos);
}

/**
  \brief Sets every breadcrumb to pos.
  \param pos  The position.
*/
// 0x82967148
void BreadcrumbManager::SetPositionAll(const rw::math::vpu::Vector3 &pos)
{
    for (unsigned int i = 0; i < mNumBreadcrumbs; ++i)
    {
        mBreadcrumbs[i] = pos;
    }
}

/**
  \brief A breadcrumb counted back from the newest.
  \param offset  0 for the newest, up to the ring size less 1.
  \return        The breadcrumb.
*/
// 0x82967190
#line 49
rw::math::vpu::Vector3 BreadcrumbManager::GetPosition(const unsigned int offset) const
{
    XCORE_ASSERT(offset < mNumBreadcrumbs);

    return mBreadcrumbs[(mLastBreadcrumb - offset + mNumBreadcrumbs) % mNumBreadcrumbs];
}

/**
  \brief Adds pos as the newest breadcrumb, over the oldest.
  \param pos  The position.
*/
// 0x82967228
void BreadcrumbManager::PushBreadcrumb(const rw::math::vpu::Vector3 &pos)
{
    if (++mLastBreadcrumb >= mNumBreadcrumbs)
        mLastBreadcrumb = 0;

    mBreadcrumbs[mLastBreadcrumb] = pos;
}

} // namespace Camera
} // namespace Sk8
