// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SecurityGuard: the living world pedestrian that guards an area and chases skaters out of it.

#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_SECURITYGUARD_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_SECURITYGUARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Pedestrian.h"
#include "interfaces/isecurityguard.h"
#include "livingworld_ai/Navigation/chaseglue.h"

namespace Sk8 {

class Entity;
class ILivingEntity;
namespace LivingWorld {

class INavModifier;

} // namespace LivingWorld

struct tPedestrianAnimConstructInfo;

} // namespace Sk8

namespace UCOM {

class Object;

} // namespace UCOM

namespace Sk8 {

/// A security guard: a pedestrian that watches a guard area (named by its region), chases its guardee (the skater) with
/// the ChaseGlue nav modifier, breaks off when told to or when the guardee leaves the guard buffer, then returns to the
/// area's start.
class SecurityGuard : public Pedestrian, public ISecurityGuard
{
public:
    /// The area a guard watches.
    struct tGuardArea
    {
        rw::math::vpu::Vector3 mGuardAreaCenter;
    };

    enum
    {
        eMaxRegionNameSize = 64,
    };

private:
    rw::math::vpu::Vector3 mLastKnownGuardeePosition;
    rw::math::vpu::VecFloat mGuardeeClosingVelocity;
    Entity *mpGuardee;
    LivingWorld::ChaseGlue mNavModifier_ChaseGlue;
    SecurityGuard::tGuardArea mGuardArea;
    unsigned int mbReturningToStart : 1;
    unsigned int mbHasCollidedWithSkater : 1;
    unsigned int mbForceBreakOffChase : 1;
    unsigned int mbIsHighAlert : 1;
    char mszRegionName[64];

public:
    SecurityGuard(unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo &info)
    : Pedestrian(entityKey, modelKey, info),
      ISecurityGuard(this),
      mNavModifier_ChaseGlue()
    {
        SetIsNavigating(true);  // mbIsNavigating is private to Pedestrian
        mbReturningToStart = 0;
        mbHasCollidedWithSkater = 0;
        mbForceBreakOffChase = 0;
        mbIsHighAlert = 0;
    }

    virtual ~SecurityGuard();

    static ILivingEntity *Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info);

    virtual void AddModelsToWorld(bool bAllowCollisionsWithWorld);

    virtual void CreateLivingWorldCollision();

    virtual void FillSkaterCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms);

    virtual void PreNavigationUpdate();

    virtual void PreStateGraphUpdate(const float dT);

    virtual void EvaluateNavModifiers();

    virtual unsigned int GetNumNavModifiers() const
    {
        return 1;
    }

    // The guard has one nav modifier, so id is not looked at.
    virtual LivingWorld::INavModifier &GetNavModifier(unsigned int id)
    {
        return mNavModifier_ChaseGlue;
    }

    virtual const LivingWorld::INavModifier &GetNavModifier(unsigned int id) const
    {
        return mNavModifier_ChaseGlue;
    }

    LivingWorld::ChaseGlue &GetChaseGlue()
    {
        return mNavModifier_ChaseGlue;
    }

    virtual bool ChallengeSystemCanCull() const;

    const SecurityGuard::tGuardArea &GetGuardAreaParams() const;

    rw::math::vpu::Vector3 GetGuardAreaStart() const
    {
        return mGuardArea.mGuardAreaCenter;
    }

    void ResetGuard()
    {
        mbReturningToStart = 0;
        mbForceBreakOffChase = 0;
    }

    bool IsReturningToStart() const
    {
        return mbReturningToStart;
    }

    void SetGuardee(Entity *pEntity)
    {
        mpGuardee = pEntity;
    }

    virtual void OnInitialize();

    virtual void PostUpdateTransform();

    virtual unsigned int GetMaxAStarDepth();

    void SetGuardAreaStart(rw::math::vpu::Vector3 guardAreaStart)
    {
        mGuardArea.mGuardAreaCenter = guardAreaStart;
        mbReturningToStart = 1;
    }

    void SetGuardeePosition(const rw::math::vpu::Vector3 &);

    rw::math::vpu::Vector3 GetLastKnownGuardeePosition() const;

    rw::math::vpu::VecFloat GetGuardeeClosingVelocity() const
    {
        return mGuardeeClosingVelocity;
    }

    const char *GetGuardRegionName() const
    {
        return mszRegionName;
    }

    void SetHasCollidedWithSkater()
    {
        mbHasCollidedWithSkater = 1;
    }

    bool GetHasCollidedWithSkater() const
    {
        return mbHasCollidedWithSkater != 0;
    }

    void ResetHasCollidedWithSkater()
    {
        mbHasCollidedWithSkater = 0;
    }

    virtual void ForceBreakOffChase()
    {
        mbForceBreakOffChase = 1;
    }

    virtual bool IsBreakOffChaseForced() const
    {
        return mbForceBreakOffChase != 0;
    }

    virtual void OnOverThresholdTurnRequired()
    {
    }

    virtual bool IsChaseGlueActive() const;

    bool PositionIsInGuardArea(const rw::math::vpu::Vector3 &pos) const;

    bool PositionIsInGuardBuffer(const rw::math::vpu::Vector3 &pos) const;

    bool IsHighAlert() const
    {
        return mbIsHighAlert != 0;
    }

    virtual void OnPathingFailure(const rw::math::vpu::Vector3 &currentHeading);

    void TargetClosestWaypoint(const rw::math::vpu::Vector3 &currentPosition)
    {
        GetWaypointIterator().TargetClosestWaypoint(currentPosition);
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_SECURITYGUARD_H
