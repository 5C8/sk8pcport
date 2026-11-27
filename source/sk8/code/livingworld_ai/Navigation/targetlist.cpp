// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::NavTargetList: a grid of up to 16 navigation targets around a root position that
/// pedestrians request and free again.

#include "targetlist.h"

#include "livingworld/livingworldmanager.h"
#include "livingworld/meshman.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "sim/sim.h"

#include <xboxmath.h>

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Matrix44Affine;
using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

// 0x82B8EDB8
NavTargetList::NavTargetList()
{
    mNumTargets = 0;
    mbHasGeneratedTargets = false;

    for (unsigned int targetIndex = 0; targetIndex < emaxTargets; ++targetIndex)
    {
        mTargets[targetIndex].mbOccupied = true;
        mTargets[targetIndex].mId = targetIndex;
    }
}

// 0x82B7C0F8
NavTargetList::~NavTargetList()
{
    mNumTargets = 0;
}

/**
  \brief Lays out a grid of targets (6 columns 1.4 apart along z, rows 1.4 apart along x, offset from the
         root), rotated by xzRotAngle degrees about axis after a quarter turn about the down axis, and keeps
         those over a nav mesh cell of zero cost.
  \param rootPosition  Centre of the rotation.
  \param axis          Axis of the rotation.
  \param xzRotAngle    Rotation angle in degrees.
*/
// 0x82BE53C8
void NavTargetList::GenerateTargets(const rw::math::vpu::Vector3 &rootPosition, const rw::math::vpu::Vector3 &axis, rw::math::vpu::VecFloat xzRotAngle)
{
    static const Vector3 downaxis(0.0f, -1.0f, 0.0f);
    static const Matrix44Affine rot90 = rw::math::vpu::Matrix44AffineFromAxisRotationAngle(downaxis, VecFloat(rw::math::fpu::HALF_PI));

    unsigned int column = 0;
    unsigned int row = 0;
    for (unsigned int targetIndex = 0; targetIndex < emaxTargets; ++targetIndex)
    {
        const Vector3 gridPosition(rootPosition.GetX() + (float)row * 1.4f + 2.6f,
                                   rootPosition.GetY(),
                                   rootPosition.GetZ() + (float)column * 1.4f - 5.04f);
        const Vector3 offset = gridPosition - rootPosition;

        const XMMATRIX xmRotation = XMMatrixRotationAxis(axis.mV, (xzRotAngle * rw::math::fpu::DEGREES_TO_RADIANS).GetFloat());
        const Matrix44Affine rotation(xmRotation.r[0], xmRotation.r[1], xmRotation.r[2], xmRotation.r[3]);
        const Vector3 rotatedOffset = TransformVector(offset, rotation * rot90);

        const Vector3 position = rotatedOffset + rootPosition;
        const Pathogen::tMeshCell meshCell = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(position);
        if (meshCell.IsValid()
            && Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetCellScore(meshCell, 0.0f) == 0.0f)
        {
            mTargets[mNumTargets].mPosition = rotatedOffset + rootPosition;
            mTargets[mNumTargets].mbOccupied = false;
            ++mNumTargets;
        }

        if (++column >= 6)
        {
            column = 0;
            ++row;
        }
    }

    mbHasGeneratedTargets = true;
}

/**
  \brief Lays out a 4 x 4 grid of targets 1.4 apart along fromVector and toVector, starting halfway along
         both from the root, and keeps those over a nav mesh cell of zero cost.
  \param rootPosition  Origin of the grid.
  \param fromVector    First grid direction.
  \param toVector      Second grid direction.
*/
// 0x82BE59A8
void NavTargetList::GenerateTargets(const rw::math::vpu::Vector3 &rootPosition, const rw::math::vpu::Vector3 &fromVector, const rw::math::vpu::Vector3 &toVector)
{
    const Vector3 fromStep = fromVector * 1.4f;
    const Vector3 toStep = toVector * 1.4f;
    const Vector3 start = rootPosition + (fromVector + toVector) * 0.5f;

    unsigned int column = 0;
    unsigned int row = 0;
    for (unsigned int targetIndex = 0; targetIndex < emaxTargets; ++targetIndex)
    {
        const Vector3 targetPos = start + fromStep * (float)row + toStep * (float)column;
        const Pathogen::tMeshCell meshCell = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(targetPos);
        if (meshCell.IsValid()
            && Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetCellScore(meshCell, 0.0f) == 0.0f)
        {
            mTargets[mNumTargets].mPosition = targetPos;
            mTargets[mNumTargets].mbOccupied = false;
            ++mNumTargets;
        }

        if (++column >= 4)
        {
            column = 0;
            ++row;
        }
    }

    mbHasGeneratedTargets = true;
}

/**
  \brief Takes the first free target.
  \return  The target, now occupied, or NULL when all are taken.
*/
// 0x82B7C118
tNavTarget *NavTargetList::RequestTarget()
{
    for (unsigned int targetIndex = 0; targetIndex < mNumTargets; ++targetIndex)
    {
        if (!mTargets[targetIndex].mbOccupied)
        {
            mTargets[targetIndex].mbOccupied = true;
            return &mTargets[targetIndex];
        }
    }
    return NULL;
}

// 0x82B7C180
void NavTargetList::FreeTarget(tNavTarget &target)
{
    target.mbOccupied = false;
}

} // namespace LivingWorld
} // namespace Sk8
