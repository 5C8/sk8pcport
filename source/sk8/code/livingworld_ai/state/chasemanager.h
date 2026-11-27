// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::ChaseManager: pedestrians warning and chasing the skater (security guards, jocks, grannies).

#ifndef LIVINGWORLD_AI_STATE_CHASEMANAGER_H
#define LIVINGWORLD_AI_STATE_CHASEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "rw/math/vpu/matrix44affine.h"

namespace Sk8 {

class Actor;
class ILivingEntity;
class Pedestrian;

namespace LivingWorld {

/// Tracks the pedestrians that warn (mWarnerList) and chase (mChaserList) the skater, e.g. security
/// guards in no-skate zones, jocks and grannies: sets the chase type, the chase camera and the
/// direction indicator overlay, and jacks the skater (JackSkater: respawn at mClosestJackedSpawnPoint)
/// when the skater bails within kJackedDistance of a dangerous chaser.
class ChaseManager
{
public:
    /// Kind of pedestrian chasing the skater (eChaseType_NONE: no chase).
    enum eChaseType
    {
        eChaseType_Security = 0,
        eChaseType_Jock = 1,
        eChaseType_Granny = 2,
        eChaseType_NONE = 3,
    };

    /// State of a pedestrian's chase arrow overlay: off, warning, chasing.
    enum ePedChaseArrowState
    {
        ePedChaseArrowState_Disable = 0,
        ePedChaseArrowState_Warning = 1,
        ePedChaseArrowState_Chasing = 2,
    };

    typedef eastl::fixed_vector<unsigned int,8,0,eastl::allocator> chaserlist_t;
private:
    const float kJackedDistance;
    rw::math::vpu::Vector3 mLastKnownSkaterNoSkateZonePos;
    eastl::fixed_vector<unsigned int,8,0,eastl::allocator> mChaserList;
    eastl::fixed_vector<unsigned int,8,0,eastl::allocator> mWarnerList;
    ChaseManager::eChaseType mChaseType;
    unsigned int mNumChasers;
    unsigned int mNumWarners;
    float mJackedTimer;
    bool mIsJackedTimerActive;
    bool mDisplayOverlay;
    bool mIsChasePaused;
    rw::math::vpu::Matrix44Affine mClosestJackedSpawnPoint;
    bool mIsSpawnPointValid;

public:
    ChaseManager();

    virtual ~ChaseManager();

    void Update(float dT);

    void Reset();

    bool ChaseIsOn();

    // 0x838E6220
    bool ChaseIsPaused()
    {
        return mIsChasePaused;
    }

    // 0x82B7A080
    void PauseChase()
    {
        mIsChasePaused = true;
    }

    // 0x82B7A090
    void UnPauseChase()
    {
        mIsChasePaused = false;
    }

    bool UseChaseCamera();

    void RegisterWarner(Sk8::ILivingEntity &entity);

    void UnRegisterWarner(Sk8::ILivingEntity &entity);

    void RegisterChaser(Sk8::ILivingEntity &entity);

    void UnRegisterChaser(Sk8::ILivingEntity &entity);

    void UnRegister(Sk8::ILivingEntity &entity);

    // Inline: the final map has no out-of-line copy and its caller
    // (SkaterIsBeingChasedGeneral::ActivationFunc, 0x30 bytes) reads the count directly.
    unsigned int GetNumChasers() const
    {
        return mNumChasers;
    }

    void ForceBreakOffChase();

    bool IsChaseGlueActive();

    void DebugDraw();

    ChaseManager::eChaseType GetChaseType();

    // 0x82B870D8
    void SetLastKnowNoSkateZonePosition(rw::math::vpu::Vector3 pos)
    {
        mLastKnownSkaterNoSkateZonePos = pos;
    }

    // 0x82B870F0
    rw::math::vpu::Vector3 GetLastKnownNoSkateZonePosition() const
    {
        return mLastKnownSkaterNoSkateZonePos;
    }

private:
    void JackSkater(Sk8::Actor *skater, Sk8::Pedestrian *pChaser);

    void SetJackedRespawnPosition(Sk8::Actor *skater, Sk8::Pedestrian *pedestrian);
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_STATE_CHASEMANAGER_H
