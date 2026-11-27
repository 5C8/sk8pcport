// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen navigation rig: a fan of rays around an AI agent (living world pedestrians and
/// vehicles), with the free distance along each ray from navigation mesh and physics tests.

#ifndef LIVINGWORLD_AI_PATHOGEN_NAVRIG_H
#define LIVINGWORLD_AI_PATHOGEN_NAVRIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "types.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug
} // namespace Sk8

namespace Pathogen {

/// Navigation rig of a Pathogen agent: eNumTransforms rays at fixed angles around its heading, the
/// free distance along each from navigation mesh tests and from batched physics ray tests (whose
/// results can be reused while the cache is fresh), and the navigation mesh cells it is in and was in.
class NavRig
{
public:
    enum
    {
        eNumTransforms = 7,
    };

    /// The rig's navigation mesh cell and the previous one (with where it was in it), and their scores.
    struct tMeshInfo
    {
        tMeshCell mPathogenCell;
        tMeshCell mPreviousPathogenCell;
        rw::math::vpu::Vector3 mPreviousPathogenCellPosition;
        float mCellScore;
        float mPreviousCellScore;
    };

private:
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mUnitDirections[7];
    float mDistances[7];
    float mPhysicsDistances[7];
    NavRig::tMeshInfo mMeshInfo;
    static rw::math::vpu::Matrix44Affine mBaseRotationTransforms[7];
    static rw::math::vpu::VecFloat mTransformAngles[7];
    unsigned int uiStartingTestId;
    unsigned int uiEndingTestId;
    int miCacheStaleCounter;
    bool bReUseCachedPhysicsValues;

public:
    NavRig();

    virtual ~NavRig();

    void DebugDraw(Sk8::Debug::DebugOverlay &overlay, const rw::math::vpu::Vector3 &position);

    void TransformRig(const rw::math::vpu::Vector3 &position, const rw::math::vpu::Vector3 &unitHeading);

    void NotifyResultsBatchBegin();

    void NotifyResultsBatchEnd();

    void UpdateNavRigWithBatchResults();

    rw::math::vpu::Vector3 GetRay(unsigned int rayNum) const;

    // 0x82AC8338 (the #line puts the assert on its original line, 98)
    float GetDistance(unsigned int rayNum) const
#line 97
    {
        XCORE_ASSERT(rayNum < eNumTransforms);
        return mDistances[rayNum];
    }

    // 0x82AC83B8 (the #line puts the assert on its original line, 104)
    float GetPhysicsDistance(unsigned int rayNum) const
#line 103
    {
        XCORE_ASSERT(rayNum < eNumTransforms);
        return mPhysicsDistances[rayNum];
    }

    void SetDistance(unsigned int rayNum, float distance);

    void SetPhysicsDistance(unsigned int rayNum, float distance);

    // 0x82AD63A0
    rw::math::vpu::Vector3 GetPosition() const
    {
        return mPosition;
    }

    float GetMaxRange() const;

    float GetStartingPhysicsDistance() const;

    static rw::math::vpu::VecFloat GetTransformAngle(unsigned int rayNum);

    static rw::math::vpu::Matrix44Affine GetTransform(unsigned int rayNum);

    static void InitializeRig();

    void AdjustNavRigVerticalAngleToNavMesh(const rw::math::vpu::Vector3 &position, MeshStore &meshStore, float maxAngle, float maxDistance);

    rw::math::vpu::VecFloat GetNavRigDistance(const rw::math::vpu::Vector3 &direction) const;

    bool GetBestNavRay(unsigned int &bestRay, const rw::math::vpu::Vector3 &desiredDirection, float minDistance, float maxTurn, bool &bMaxTurnExceeded) const;

    // 0x82B20C58
    bool ShouldReusePhysicsCache() const
    {
        return bReUseCachedPhysicsValues;
    }

    // 0x82B20C68
    void SetPathogenCell(tMeshCell cell)
    {
        mMeshInfo.mPathogenCell = cell;
    }

    // 0x82B20C90
    void SetPreviousPathogenCell(tMeshCell cell)
    {
        mMeshInfo.mPreviousPathogenCell = cell;
    }

    void SetPreviousPathogenCellPosition(rw::math::vpu::Vector3);

    const tMeshCell &GetPathogenCell() const;

    // 0x82B20CB8
    tMeshCell &GetPathogenCell()
    {
        return mMeshInfo.mPathogenCell;
    }

    // 0x82B20CC8
    tMeshCell &GetPreviousPathogenCell()
    {
        return mMeshInfo.mPreviousPathogenCell;
    }

    rw::math::vpu::Vector3 GetPreviousPathogenCellPosition();

    const NavRig::tMeshInfo &GetMeshInfo() const;

    // 0x82AC8328
    NavRig::tMeshInfo &GetMeshInfo()
    {
        return mMeshInfo;
    }
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_NAVRIG_H
