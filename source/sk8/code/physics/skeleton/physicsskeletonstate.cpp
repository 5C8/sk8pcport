// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::SkeletonState: the recorded animation and simulation state of the physics skeleton.
#include "physicsskeletonstate.h"
#include "physics/phystypes.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "scaffold/core/confman/consolevar.h"
#include "util/synclog.h"
namespace Sk8 {
namespace Physics {
static cVarBoolRef kUseXYZCentreOfMass("Physics_Animation", "kUseXYZCentreOfMass", "Use XYZ Centre Of Mass", true, NULL);

/// The "default" attribute collection key.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/// Logs a member: its bytes into the checksum and a value token named after it.
#define SKELETONSTATE_SYNC_VALUE(value) \
    DoCRC(log, value); \
    log.AddToken(MakeValueToken(log, #value, value))

/// Logs one element of a member array: its bytes into the checksum and an array token named after the array.
#define SKELETONSTATE_SYNC_ARRAY(array, index) \
    DoCRC(log, array[index]); \
    log.AddToken(MakeValueArrayToken(log, #array, array[index], index))

/**
  \brief Creates the state with the default physics attributes, identity part transforms and
         every mass, error and centre of mass cleared.
*/
// 0x82D93410
#line 21
SkeletonState::SkeletonState()
    : mAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mCentreOfMassAnim(0.0f, 0.0f, 0.0f)
    , mComToDeckWorldAnimDelta(0.0f, 0.0f, 0.0f)
    , mComToDeckWorldAnim(0.0f, 0.0f, 0.0f)
    , mTotalMass(0.0f)
    , mTimeDelta(0.0f)
    , mResetScalar(0.0f)
{
    rw::core::stdc::MemClear(mPartMass, sizeof(mPartMass));
    rw::core::stdc::MemClear(mFractionalPartMass, sizeof(mFractionalPartMass));
    rw::core::stdc::MemClear(mLinearError, sizeof(mLinearError));
}

/**
  \brief Sets the mass of a part (InitializeMasses then derives the fractional masses).
  \param index  The part.
  \param mass   Its mass.
*/
// 0x82D8CBC0
#line 44
void SkeletonState::SetMass(unsigned int index, float mass)
{
    XCORE_ASSERT(index < MAX_NUM_BONES);
    mPartMass[index] = mass;
}

/**
  \brief Sums the part masses into the total mass and sets each part's fraction of it.
*/
// 0x82D8CC48
#line 56
void SkeletonState::InitializeMasses()
{
    mTotalMass = 0.0f;
    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        mTotalMass += mPartMass[partIdx];
    }

    XCORE_ASSERT(mTotalMass > 0.0f);

    const float invTotalMass = 1.0f / mTotalMass;

    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        mFractionalPartMass[partIdx] = mPartMass[partIdx] * invTotalMass;
    }
}

/**
  \brief Logs the state for network synchronization checks: the animation and physics records and
         the total mass.
  \param log  The sync log.
*/
// 0x82DA8990
#line 77
void SkeletonState::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "SkeletonState", TableSyncToken::PUSH));

    mAnimationRecord.GetSyncLog(log);
    mPhysRecord.GetSyncLog(log, "mPhysRecord");

    SKELETONSTATE_SYNC_VALUE(mTotalMass);

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

/**
  \brief Logs the part transforms for network synchronization checks.
  \param log   The sync log.
  \param name  The name of the record's table.
*/
// 0x82DA60A0
#line 97
void SkeletonState::PhysRecord::GetSyncLog(Sk8::SyncLog &log, const char *name) const
{
    log.AddToken(MakeTableToken(log, name, TableSyncToken::PUSH));

    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        SKELETONSTATE_SYNC_ARRAY(mTransform, partIdx);
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

/**
  \brief Logs the animation pose for network synchronization checks.
  \param log  The sync log.
*/
// 0x82DA62A8
#line 111
void SkeletonState::AnimRecord::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "AnimRecord", TableSyncToken::PUSH));

    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        SKELETONSTATE_SYNC_ARRAY(mPoseBuffer, partIdx);
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

/**
  \brief Restarts the physics record from the assembly's part transforms (positions at the parts,
         velocities zero) and clears the animation's centre of mass and deck offset.
  \param assembly  The skeleton's physics assembly.
*/
// 0x82D93548
#line 127
void SkeletonState::Reset(rw::physics::Assembly *assembly)
{
    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        const rw::math::vpu::Matrix44Affine mtx = assembly->Part(partIdx).GetTransform();
        mPhysRecord.SetTransform(partIdx, mtx);
        mPhysRecord.SetPosition(partIdx, mtx.wAxis);
        mPhysRecord.SetVelocity(partIdx, rw::math::vpu::GetVector3_Zero());
    }

    mCentreOfMassAnim = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mComToDeckWorldAnimDelta = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    mComToDeckWorldAnim = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief Records the simulated parts after a physics step: transforms, positions, velocities from
         the position change over one update, velocity changes, and the centre of mass.
  \param assembly  The skeleton's physics assembly.
  \param upVector  The up direction for the centre of mass (see CalculateCentreOfMass).
*/
// 0x82D9D768
#line 143
void SkeletonState::UpdatePhysicsRecord(rw::physics::Assembly *assembly, const rw::math::vpu::Vector3 &upVector)
{
    mTimeDelta = kUpdateTime;

    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        const rw::math::vpu::Matrix44Affine mtx = assembly->Part(partIdx).GetTransform();
        mPhysRecord.SetTransform(partIdx, mtx);

        // Binary quirk, kept: the velocity is the old position minus the new one, so it points
        // against the motion.
        const rw::math::vpu::Vector3 velocity = (mPhysRecord.GetPosition(partIdx) - mtx.wAxis) * (1.0f / mTimeDelta);
        const rw::math::vpu::Vector3 velocityDelta = velocity - mPhysRecord.GetVelocity(partIdx);

        mPhysRecord.SetVelocityDelta(partIdx, velocityDelta);
        mPhysRecord.SetVelocity(partIdx, velocity);
        mPhysRecord.SetPosition(partIdx, mtx.wAxis);
    }

    mPhysRecord.SetCentreOfMass(CalculateCentreOfMass(upVector));
}

/**
  \brief Sets each part's translation error: its simulated position minus its animated position
         in world space.
  \param animToWorld            The animation-to-world transform.
  \param animVolumesPoseBuffer  The animated volume transforms of the parts, in animation space.
*/
// 0x82D93750
#line 173
void SkeletonState::CalculateErrors(const rw::math::vpu::Matrix44Affine &animToWorld, rw::math::vpu::Matrix44Affine *animVolumesPoseBuffer)
{
    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        const rw::math::vpu::Vector3 animPosition = rw::math::vpu::TransformPoint(animVolumesPoseBuffer[partIdx].wAxis, animToWorld);
        mLinearError[partIdx] = mPhysRecord.GetTransform(partIdx).wAxis - animPosition;
    }
}

/**
  \brief Records the animation pose and updates the animation's centre of mass and its offset from
         the deck (and the change of that offset, scaled by the reset scalar: zero right after a reset).
  \param pose            The animated volume transforms of the parts.
  \param animToBoardPos  The animation-to-board transform.
*/
// 0x82D9DA38
#line 190
void SkeletonState::UpdateAnimRecord(rw::math::vpu::Matrix44Affine *pose, const rw::math::vpu::Matrix44Affine &animToBoardPos)
{
    mAnimationRecord.Update(pose);
    CalculateCentreOfMassAnim();

    const rw::math::vpu::Vector3 comWorld = rw::math::vpu::TransformPoint(mCentreOfMassAnim, animToBoardPos);
    const rw::math::vpu::Vector3 deckWorld = rw::math::vpu::TransformPoint(mAnimationRecord.mPoseBuffer[0].wAxis, animToBoardPos);
    const rw::math::vpu::Vector3 comToDeckWorld = comWorld - deckWorld;
    mComToDeckWorldAnimDelta = comToDeckWorld - mComToDeckWorldAnim;
    mComToDeckWorldAnim = comToDeckWorld;
    mComToDeckWorldAnimDelta *= mResetScalar;
    mResetScalar = 1.0f;
}

/**
  \brief The last recorded animation transform of a part's volume.
  \param partIdx  The part.
  \return         Its transform.
*/
// 0x82D8CDF8
#line 212
rw::math::vpu::Matrix44Affine SkeletonState::GetLastAnimVolumeTransform(SkeletonData::PartIndex partIdx)
{
    XCORE_ASSERT(partIdx != SkeletonData::INVALID_PART_INDEX);

    return mAnimationRecord.mPoseBuffer[partIdx];
}

/**
  \brief Sets the animation's centre of mass: the mass-weighted sum of the animated part positions,
         or, with kUseXYZCentreOfMass off, the root part's position at that sum's height.
*/
// 0x82D937E8
#line 221
void SkeletonState::CalculateCentreOfMassAnim()
{
    XCORE_ASSERT(mTotalMass > 0.0f);

    rw::math::vpu::Vector3 centre(0.0f, 0.0f, 0.0f);

    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        centre += mAnimationRecord.mPoseBuffer[partIdx].wAxis * mFractionalPartMass[partIdx];
    }

    if (kUseXYZCentreOfMass)
    {
        mCentreOfMassAnim = centre;
    }
    else
    {
        rw::math::vpu::Vector3 rootCentreOfMass = mAnimationRecord.mPoseBuffer[0].wAxis;
        rootCentreOfMass.SetY(centre.GetY());
        mCentreOfMassAnim = rootCentreOfMass;
    }
}

/**
  \brief The simulated centre of mass: the mass-weighted sum of the part positions, or, with
         kUseXYZCentreOfMass off, its projection on the up line through the root part.
  \param upVector  The up direction.
  \return          The centre of mass.
*/
// 0x82D93938
#line 252
rw::math::vpu::Vector3 SkeletonState::CalculateCentreOfMass(const rw::math::vpu::Vector3 &upVector)
{
    XCORE_ASSERT(mTotalMass > 0.0f);

    rw::math::vpu::Vector3 weightedSum(0.0f, 0.0f, 0.0f);

    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        weightedSum += mPhysRecord.GetTransforms()[partIdx].wAxis * mFractionalPartMass[partIdx];
    }

    rw::math::vpu::Vector3 centreOfMass(0.0f, 0.0f, 0.0f);
    const rw::math::vpu::Vector3 &rootPosition = mPhysRecord.GetTransforms()[0].wAxis;

    if (!kUseXYZCentreOfMass)
        weightedSum = rootPosition + upVector * rw::math::vpu::Dot(weightedSum - rootPosition, upVector);
    centreOfMass = weightedSum;

    return centreOfMass;
}

/**
  \brief Creates the record with identity part transforms and every position, velocity and the
         centre of mass zero.
*/
// 0x82D8CE98
#line 288
SkeletonState::PhysRecord::PhysRecord()
{
    for (unsigned int partIdx = 0; partIdx < MAX_NUM_BONES; ++partIdx)
    {
        mTransform[partIdx] = rw::math::vpu::GetMatrix44Affine_Identity();
        mPosition[partIdx] = rw::math::vpu::GetVector3_Zero();
        mVelocity[partIdx] = rw::math::vpu::GetVector3_Zero();
        mVelocityDelta[partIdx] = rw::math::vpu::GetVector3_Zero();
        mCentreOfMass = rw::math::vpu::GetVector3_Zero();
    }
}

/**
  \brief Copies the animation pose (the volume transforms of all parts).
  \param pose  The pose to record.
*/
// 0x82D8CF48
#line 304
void SkeletonState::AnimRecord::Update(rw::math::vpu::Matrix44Affine *pose)
{
    rw::core::stdc::MemCopy(mPoseBuffer, pose, sizeof(mPoseBuffer));
}

/**
  \brief Moves the simulated skeleton (every part but the skateboard root) by an offset.
  \param offset  The offset to add.
*/
// 0x82D93AA0
#line 309
void SkeletonState::AddOffsetToPhysSkeleton(const rw::math::vpu::Vector3 &offset)
{
    mPhysRecord.AddOffsetToPhysSkeleton(offset);
}

/**
  \brief Moves every part but the skateboard root by an offset.
  \param offset  The offset to add.
*/
// 0x82D8CF58
#line 314
void SkeletonState::PhysRecord::AddOffsetToPhysSkeleton(const rw::math::vpu::Vector3 &offset)
{
    for (SkeletonData::PartIndex partIdx = SkeletonData::PART_LOOPSTART; partIdx < SkeletonData::NUM_PART_INDEX; ++partIdx)
    {
        mTransform[partIdx].wAxis += offset;
    }
}

#undef SKELETONSTATE_SYNC_ARRAY
#undef SKELETONSTATE_SYNC_VALUE

} // namespace Physics
} // namespace Sk8
