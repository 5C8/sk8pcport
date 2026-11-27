// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::Navigation, the base navigation of the living world entities.

#ifndef LIVINGWORLD_AI_NAVIGATION_NAVIGATION_H
#define LIVINGWORLD_AI_NAVIGATION_NAVIGATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/inavigation.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {

class ILivingEntity;
namespace LivingWorld {

class ITargetIterator;

/// The base navigation of a living world entity: its position and heading, the seek state (destination,
/// direction, heading, turn, speed with optional ramping), the path target and the target mode (automatic
/// through a target iterator, or explicit).
class Navigation : public INavigation
{
protected:
    Sk8::ILivingEntity *mpEntity;
    float mHeading;
    float mSeekArrivalRadius;
    float mSeekHeading;
    float mSeekTurn;
private:
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mSeekDirection;
    rw::math::vpu::Vector3 mSeekDestination;
    rw::math::vpu::Vector3 mPathTarget;
    float mSeekSpeed;
    float mRampedSeekSpeed;
    float mMaxSpeedIncrement;
    float mfVelocityOverride;
    bool mbHasVelocityOverride;
    bool mSeekFlag;
    bool mRotateToTarget;
    bool mbDoSpeedRamping;
    eNavTargetMode mNavTargetMode;
    ITargetIterator *mTargetIterator;

public:
    Navigation(Sk8::ILivingEntity *pEntity);

    virtual ~Navigation();

    virtual void Update(float dT);

    virtual void ResetNavigation();

    virtual bool Seek(bool bForceRetarget);

    // 0x82B20A20
    virtual bool HasValidPath()
    {
        return true;
    }

    virtual void ValidateNavRig(Pathogen::NavRig &navRig);

    virtual void AddNavRigPathBoundaryTestsToBatch(Pathogen::NavRig &navRig);

    // 0x82B20870
    virtual Sk8::ILivingEntity *GetEntity() const
    {
        return mpEntity;
    }

    // 0x82B26C28
    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return mPosition;
    }

    // 0x82B20880
    virtual float GetHeading() const
    {
        return mHeading;
    }

    virtual bool HasArrivedXZ(const rw::math::vpu::Vector3 &target) const;

    // 0x82B20890
    virtual bool GetSeekFlag() const
    {
        return mSeekFlag;
    }

    // 0x82B26C40
    virtual rw::math::vpu::Vector3 GetSeekDestination() const
    {
        return mSeekDestination;
    }

    virtual void TargetExplicit(const rw::math::vpu::Vector3 &position, eNavTargetMode targetMode);

    // 0x82B26C58
    virtual rw::math::vpu::Vector3 GetSeekDirection() const
    {
        return mSeekDirection;
    }

    // 0x82B208A0
    virtual void SetArrivalRadius(float SeekArrivalRadius)
    {
        mSeekArrivalRadius = SeekArrivalRadius;
    }

    // 0x82B208B0
    virtual float GetArrivalRadius() const
    {
        return mSeekArrivalRadius;
    }

    // 0x82B208C0
    virtual float GetSeekHeading() const
    {
        return mSeekHeading;
    }

    // 0x82B208D0
    virtual float GetSeekTurn() const
    {
        return mSeekTurn;
    }

    virtual float GetSeekSpeed() const;

    // 0x82B208E0
    virtual void SetSeekSpeed(float fSeekSpeed)
    {
        mSeekSpeed = fSeekSpeed;
    }

    // 0x82B208F0
    virtual void SetRampedSpeed(float fHardCode)
    {
        mRampedSeekSpeed = fHardCode;
    }

    // 0x82B20900
    virtual void SetSpeedRamping(bool bDoSpeedRamping)
    {
        mbDoSpeedRamping = bDoSpeedRamping;
    }

    // 0x82B20910
    virtual void SetMaxRampSpeedIncrement(float maxSpeedRamp_mss)
    {
        mMaxSpeedIncrement = maxSpeedRamp_mss;
    }

    virtual bool HasDebugTuningVelocityOverride() const;

    virtual void SetDebugTuningVelocityOverride(float fVelocity);

    virtual void ClearDebugTuningVelocityOverride();

    virtual float GetDebugTuningVelocityOverride() const;

    // 0x82B73400
    void SetTargetMode(eNavTargetMode targetMode)
    {
        mNavTargetMode = targetMode;
    }

    // 0x82B20920
    virtual eNavTargetMode GetTargetMode() const
    {
        return mNavTargetMode;
    }

    // 0x82B26C70
    virtual rw::math::vpu::Vector3 GetInterimPathTarget() const
    {
        return mPathTarget;
    }

    // 0x82B20930
    virtual void SetCurrentTargetIterator(ITargetIterator &iterator)
    {
        mTargetIterator = &iterator;
    }

    // 0x82B20940
    virtual ITargetIterator *GetCurrentTargetIterator()
    {
        return mTargetIterator;
    }

    // 0x82B20950
    virtual const ITargetIterator *GetCurrentTargetIterator() const
    {
        return mTargetIterator;
    }

protected:
    virtual void SetPathTarget(const rw::math::vpu::Vector3 &target);

    void SetSeekDestination(rw::math::vpu::Vector3 destination);

    // 0x82B866C0
    void SetPosition(const rw::math::vpu::Vector3 &position)
    {
        mPosition = position;
    }

    void UpdateSeekDirection();

    // 0x82B73410
    bool IsAutoTargetMode()
    {
        return mNavTargetMode == eNavTargetMode_Auto;
    }

    // 0x82B73428
    bool IsExplicitNoSeekMode()
    {
        return mNavTargetMode == eNavTargetMode_ExplicitNoSeekNoAstar;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_NAVIGATION_NAVIGATION_H
