// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Skater::SkaterMotionGraph, the skater's motion graph: the MotionGraph plus the skater state the
/// motion graph conditions and behaviours read and write (ISkaterMotionGraph).

#ifndef ENTITY_SKATERMOTIONGRAPH_H
#define ENTITY_SKATERMOTIONGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Entity.h"
#include "motiongraph.h"
#include "entity/iskatermotiongraph.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "physics/physdata.h"
#include "util/random.h"
#include "ai/skater/behaviors/followpathbehavior.h"
namespace Sk8 {

class Entity;
class SyncLog;

} // namespace Sk8

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace Sk8 {
namespace Skater {

/// The skater's motion graph (5792 bytes): filtered intents, motion graph attributes, landing velocity,
/// grab/push/slide states, kickturn and teleport timers, flags, the trick data handed to the physics and
/// a random number generator synchronised between the machines.
class SkaterMotionGraph : public Sk8::MotionGraph, public ISkaterMotionGraph
{
    Sk8::Intents mFilteredMotionGraphIntents;
    MgAttributes mMgAttributes;
    float mLastGoodLandingVelocity;
    GrabState mGrabState;
    PushState mPushState;
    SlidingState mSlidingState;
    float mTimeSinceKickturn;
    float mTimeSinceTeleport;
    unsigned int mApplyingBodyTilt : 1;
    unsigned int mIsAnticipating : 1;
    unsigned int mIsLanding : 1;
    unsigned int mIsManualing : 1;
    unsigned int mIsDoingTrick : 1;
    unsigned int mIsPowerSliding : 1;
    unsigned int mAllowTrick : 1;
    Sk8::Physics::AnimOutTrickData mTrickData;
    Sk8::Random mRand;

public:
    /**
      \brief Creates the motion graph of a skater entity: the base motion graph, empty filtered intents
             and attributes, cleared grab, push and slide states, tricks allowed, then resets it.
      \param pEntity       The skater.
      \param dbgLevel      Debug level of the state graph controller.
      \param dbgFlushWhen  When the controller flushes its debug buffer.
    */
    // 0x82A5B8A8
    SkaterMotionGraph(Sk8::Entity *pEntity, StateGraph::eDebugLevel dbgLevel, StateGraph::eDebugFlushWhen dbgFlushWhen)
        : Sk8::MotionGraph(pEntity, dbgLevel, dbgFlushWhen)
        , ISkaterMotionGraph(pEntity)
        , mLastGoodLandingVelocity(0.0f)
        , mTimeSinceKickturn(0.0f)
        , mTimeSinceTeleport(0.0f)
    {
        mApplyingBodyTilt = 0;
        mIsAnticipating = 0;
        mIsLanding = 0;
        mIsManualing = 0;
        mIsDoingTrick = 0;
        mIsPowerSliding = 0;
        mAllowTrick = 1;
        SkaterMotionGraphReset();
    }

    // 0x82A5C3C0 (PDB line 23)
    virtual ~SkaterMotionGraph()
    {
    }

    virtual void SkaterMotionGraphReset();

    // 0x82A5BA48
    virtual Sk8::Intents &GetFilteredMotionGraphIntents()
    {
        return mFilteredMotionGraphIntents;
    }

    // 0x82A5BA58
    virtual const Sk8::Intents &GetFilteredMotionGraphIntents() const
    {
        return mFilteredMotionGraphIntents;
    }

    // 0x82A5C870
    virtual void AddMgAttribute(const Util::FastString<30> &name, float val)
    {
        SK8_MOD_offboard(if (!::Mods::OffBoard::MgAttributeFits(mMgAttributes, name)) return;)  // MOD(offboard) H51: a full list drops the row (no overflow)
        mMgAttributes.push_back(MgAttribute(name, val));
    }

    // 0x82A5BA68
    virtual const MgAttributes &GetMgAttributes() const
    {
        return mMgAttributes;
    }

    // 0x82A5BE30
    virtual void ClearMgAttributes()
    {
        mMgAttributes.clear();
    }

    virtual bool HasTiltToLargeForPreland(const StateGraph::Context &context) const;

    virtual bool IsTimeToPrepareLand(const StateGraph::Context &context) const;

    // 0x82A5BA78
    virtual const float GetLastGoodLandingVelocity() const
    {
        return mLastGoodLandingVelocity;
    }

    // 0x82A5BA88
    virtual void SetLastGoodLandingVelocity(float v)
    {
        mLastGoodLandingVelocity = v;
    }

    // 0x82A5BA98
    virtual const GrabState &GetGrabStateReadOnly() const
    {
        return mGrabState;
    }

    // 0x82A5BAA8
    virtual GrabState &GetGrabStateWrite()
    {
        return mGrabState;
    }

    // 0x82A5BAB8
    virtual const PushState &GetPushStateReadOnly() const
    {
        return mPushState;
    }

    // 0x82A5BAC8
    virtual PushState &GetPushStateWrite()
    {
        return mPushState;
    }

    // 0x82A5BAD8
    virtual const SlidingState &GetSlidingStateReadOnly() const
    {
        return mSlidingState;
    }

    // 0x82A5BAE8
    virtual SlidingState &GetSlidingStateWrite()
    {
        return mSlidingState;
    }

    // 0x82A5BAF8
    virtual bool GetApplyingBodyTilt() const
    {
        return mApplyingBodyTilt != 0;
    }

    // 0x82A5BB08
    virtual void ApplyingBodyTilt(bool b)
    {
        mApplyingBodyTilt = b;
    }

    // 0x82A5BB20
    virtual bool AllowTrick() const
    {
        return mAllowTrick != 0;
    }

    // 0x82A5BB30
    virtual void SetAllowTrick(bool b)
    {
        mAllowTrick = b;
    }

    // 0x82A5BB50
    virtual bool IsAnticipating() const
    {
        return mIsAnticipating != 0;
    }

    // 0x82A5BB60
    virtual void SetIsAnticipating(bool b)
    {
        mIsAnticipating = b;
    }

    // 0x82A5BB80
    virtual bool IsLanding() const
    {
        return mIsLanding != 0;
    }

    // 0x82A5BB90
    virtual void SetIsLanding(bool b)
    {
        mIsLanding = b;
    }

    // 0x82A5BBB0
    virtual bool IsManualing() const
    {
        return mIsManualing != 0;
    }

    // 0x82A5BBC0
    virtual void SetIsManualing(bool b)
    {
        mIsManualing = b;
    }

    // 0x82A5BBE0
    virtual bool IsDoingTrick() const
    {
        return mIsDoingTrick != 0;
    }

    // 0x82A5BBF0
    virtual void SetIsDoingTrick(bool b)
    {
        mIsDoingTrick = b;
    }

    // 0x82A5BC10
    virtual bool IsPowerSliding() const
    {
        return mIsPowerSliding != 0;
    }

    // 0x82A5BC20
    virtual void SetIsPowerSliding(bool b)
    {
        mIsPowerSliding = b;
    }

    // 0x82A5BC40
    virtual float TimeSinceKickturn() const
    {
        return mTimeSinceKickturn;
    }

    // 0x82A5BC50
    virtual void ResetTimeSinceKickturn()
    {
        mTimeSinceKickturn = 0.0f;
    }

    // 0x82A5BC68
    virtual void UpdateTimeSinceKickturn(float dt)
    {
        mTimeSinceKickturn += dt;
    }

    // 0x82A5BC80
    virtual float TimeSinceTeleport() const
    {
        return mTimeSinceTeleport;
    }

    // 0x82A5BC90
    virtual void ResetTimeSinceTeleport()
    {
        mTimeSinceTeleport = 0.0f;
    }

    // 0x82A5BCA8
    virtual void UpdateTimeSinceTeleport(float dt)
    {
        mTimeSinceTeleport += dt;
    }

    virtual rw::math::vpu::Vector2 GetFootPos(const StateGraph::Context &context, bool rightFoot) const;

    virtual float GetGroundHeadingCosine(const StateGraph::Context &context) const;

    virtual void GetPhysUpdateData(Sk8::Physics::AnimOutPhysIn &data, const float timeDelta);

    virtual void SetTrickDataAug(kTrickAug augmentation);

    /**
      \brief Records a grab for the physics: the grab's name (as both trick names) and its tweak.
    */
    // 0x82A5C190
    virtual void SetTrickDataGrab(const Util::FastString<36> &name, float tweatX, float tweatY)
    {
        mTrickData.mAnimTrickBits.mIsGrabbing = 1;
        mTrickData.mName = name;
        mTrickData.mName2 = name;
        mTrickData.mTweakX = tweatX;
        mTrickData.mTweakY = tweatY;
    }

    /**
      \brief Records a trick for the physics: its name (as both trick names) and its gesture.
    */
    // 0x82A5C278
    virtual void SetTrickDataTrick(const Util::FastString<36> &name, const Util::FastString<36> &gesture)
    {
        mTrickData.mAnimTrickBits.mIsTrick = 1;
        mTrickData.mName = name;
        mTrickData.mName2 = name;
        mTrickData.mTrickGesture = gesture;
    }

    // 0x82A5BCC0
    virtual int GetRandomInt() const
    {
        // Drawing a number advances the generator: a const accessor that changes state.
        return const_cast<Sk8::Random &>(mRand).RandValue();
    }

    void DebugDraw(int x, int y) const;

    void GetSyncLog(Sk8::SyncLog &log) const;
};

} // namespace Skater
} // namespace Sk8

#endif // ENTITY_SKATERMOTIONGRAPH_H
