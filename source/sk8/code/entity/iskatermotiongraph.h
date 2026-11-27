// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ISkaterMotionGraph, the UCOM interface of the skater's motion graph, and the state blocks it shares.

#ifndef ENTITY_ISKATERMOTIONGRAPH_H
#define ENTITY_ISKATERMOTIONGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "scaffold/util/UCOM.h"

#include <math.h>
#include <xobjbase.h>
#include "xcore/containers/xfixed_vector.h"

namespace rw {
namespace math {
namespace vpu {

class Vector2;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {

class Intents;

} // namespace Sk8

namespace StateGraph {

class Context;

} // namespace StateGraph

namespace Sk8 {
namespace Skater {

class MgAttributes;  // defined below, after MgAttribute

/// Which foot the skater has forward on the board.
enum FootForward
{
    FOOTFORWARD_RIGHT = 0,
    FOOTFORWARD_LEFT = 1,
};

/// The skater's natural stance.
enum NaturalStance
{
    REGULAR = 0,
    GOOFY = 1,
};

/// Stance the skater rides in relative to the natural one.
enum RelativeStance
{
    NATURAL = 0,
    SWITCH = 1,
};

/// Style of the skater's gesture animations.
enum eGestureSet
{
    ROCK = 0,
    COOL = 1,
    PUNK = 2,
};

/// What the motion graph adds to the current trick's data (ISkaterMotionGraph::SetTrickDataAug):
/// powerslides, reverts, manuals, wipeout, landing, riding idle, switching stance.
enum kTrickAug
{
    kTrickAug_FSPowerslide = 0,
    kTrickAug_BSPowerslide = 1,
    kTrickAug_FSRevert = 2,
    kTrickAug_BSRevert = 3,
    kTrickAug_NoseManual = 4,
    kTrickAug_TailManual = 5,
    kTrickAug_Wipeout = 6,
    kTrickAug_Landing = 7,
    kTrickAug_RideIdle = 8,
    kTrickAug_Switching = 9,
};

/// A named float attribute the motion graph sets on the skater (ISkaterMotionGraph::AddMgAttribute).
struct MgAttribute
{
    Util::FastString<30> mName;
    float mVal;

    // 0x82A5C0C0
    MgAttribute(const Util::FastString<30> &name, float val)
        : mName(name),
          mVal(val)
    {
    }
};

/// Slide state of the skater's left and right sides, and whether the slide began riding fakie.
struct SlidingState
{
    /// One side's slide: how long it has slid and whether a slide may start, should end or is a grab slide.
    struct SlideState
    {
        float mTimeSliding;
        unsigned int mCanStartSlide : 1;
        unsigned int mShouldLeaveSlide : 1;
        unsigned int mGrabSlide : 1;

        // 0x82A3F3E0
        SlideState()
        {
            Reset();
        }

        // 0x82A3A6D0
        void Reset()
        {
            mTimeSliding = 0.0f;
            mCanStartSlide = 0;
            mShouldLeaveSlide = 0;
            mGrabSlide = 0;
        }
    };

    SlidingState::SlideState mLeftSlideState;
    SlidingState::SlideState mRightSlideState;
    unsigned int mFromFakie : 1;
    unsigned int mInCandidateSlidingState : 1;

    // 0x82A3F408
    SlidingState()
    {
        Reset();
    }

    // 0x82A3A6F8
    void Reset()
    {
        mLeftSlideState.Reset();
        mRightSlideState.Reset();
        mFromFakie = 0;
        mInCandidateSlidingState = 0;
    }

    // 0x8304B018
    void NewSlideReset(bool ridingFakie)
    {
        mLeftSlideState.mTimeSliding = 0.0f;
        mRightSlideState.mTimeSliding = 0.0f;
        mFromFakie = ridingFakie;
    }

    /**
      \brief Mirrors a slide amount for a slide begun riding fakie: negates it, then folds a magnitude
             above 0.5 back to 1 - magnitude, keeping the negated sign. Unchanged otherwise.
      \param slide  The slide amount, adjusted in place.
    */
    // 0x8304B040
    void AdjustSlideForFakie(float &slide) const
    {
        if (mFromFakie)
        {
            slide = -slide;

            float magnitude = fabsf(slide);
            if (magnitude > 0.5f)
            {
                magnitude = 1.0f - magnitude;
            }

            slide = (slide >= 0.0f) ? magnitude : -magnitude;
        }
    }
};

/// Which of the skater's hands (backside, frontside) are busy grabbing the board.
struct GrabState
{
    int mBsHandBusy;
    int mFsHandBusy;

    // 0x82A3F480
    GrabState()
    : mBsHandBusy(0),
          mFsHandBusy(0)
    {
    }

    // 0x82A3A748
    void Reset()
    {
        mBsHandBusy = 0;
        mFsHandBusy = 0;
    }
};

/// Pushing state: the push's out factor and speed change, the current and target speed coefficients of
/// high- and low-strength pushes, and whether to keep pushing.
struct PushState
{
    float mOutFactor;
    float mCurrPushDv;
    float mCurrHStrPushSpeedCoef;
    float mCurrLStrPushSpeedCoef;
    float mCurrPushSpeedCoef;
    float mTargetHStrPushSpeedCoef;
    float mTargetLStrPushSpeedCoef;
    float mTargetPushSpeedCoef;
    unsigned int mContinuePush : 1;

    // 0x82A3F498
    PushState()
    {
        Reset();
    }

    // 0x82A3A760
    void Reset()
    {
        mOutFactor = 0.0f;
        mCurrPushDv = 0.0f;
        mCurrHStrPushSpeedCoef = 0.0f;
        mCurrLStrPushSpeedCoef = 0.0f;
        mCurrPushSpeedCoef = 0.0f;
        mTargetHStrPushSpeedCoef = 0.0f;
        mTargetLStrPushSpeedCoef = 0.0f;
        mTargetPushSpeedCoef = 0.0f;
        mContinuePush = 0;
    }

    // 0x8302F770
    void SetCurrPushCoefs(float hStrCoef, float lStrCoef, float speedCoef)
    {
        mCurrHStrPushSpeedCoef = hStrCoef;
        mCurrLStrPushSpeedCoef = lStrCoef;
        mCurrPushSpeedCoef = speedCoef;
    }

    // 0x8302F788
    void GetCurrPushCoefs(float &hStrCoef, float &lStrCoef, float &speedCoef) const
    {
        hStrCoef = mCurrHStrPushSpeedCoef;
        lStrCoef = mCurrLStrPushSpeedCoef;
        speedCoef = mCurrPushSpeedCoef;
    }

    // 0x8302FF00
    void SetTargetPushCoefs(float hStrCoef, float lStrCoef, float speedCoef)
    {
        mTargetHStrPushSpeedCoef = hStrCoef;
        mTargetLStrPushSpeedCoef = lStrCoef;
        mTargetPushSpeedCoef = speedCoef;
    }

    // 0x8302F7B0
    void GetTargetPushCoefs(float &hStrCoef, float &lStrCoef, float &speedCoef) const
    {
        hStrCoef = mTargetHStrPushSpeedCoef;
        lStrCoef = mTargetLStrPushSpeedCoef;
        speedCoef = mTargetPushSpeedCoef;
    }
};

/// UCOM interface of the skater's motion graph (SkaterMotionGraph): its filtered intents and attributes,
/// the grab, push and slide state blocks, activity flags, kickturn/teleport timers and trick data.
struct ISkaterMotionGraph : public UCOM::IUnknown
{
    // 0x82A3A7A8
    static const char *_IName()
    {
        return "ISkaterMotionGraph";
    }

    // 0x82A3A7B8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82A3F4E0
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~ISkaterMotionGraph()
    {
    }

protected:
    // 0x82A3F500
    // Registers the interface with owner under _IName.
    ISkaterMotionGraph(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    // Not copyable (declared only).
    ISkaterMotionGraph(const ISkaterMotionGraph &);
    const ISkaterMotionGraph &operator=(const ISkaterMotionGraph &);

public:
    virtual void SkaterMotionGraphReset() = 0;

    virtual const Sk8::Intents &GetFilteredMotionGraphIntents() const = 0;

    virtual Sk8::Intents &GetFilteredMotionGraphIntents() = 0;

    virtual void AddMgAttribute(const Util::FastString<30> &, float) = 0;

    virtual const MgAttributes &GetMgAttributes() const = 0;

    virtual void ClearMgAttributes() = 0;

    virtual bool HasTiltToLargeForPreland(const StateGraph::Context &) const = 0;

    virtual bool IsTimeToPrepareLand(const StateGraph::Context &) const = 0;

    virtual const float GetLastGoodLandingVelocity() const = 0;

    virtual void SetLastGoodLandingVelocity(float) = 0;

    virtual const GrabState &GetGrabStateReadOnly() const = 0;

    virtual GrabState &GetGrabStateWrite() = 0;

    virtual const PushState &GetPushStateReadOnly() const = 0;

    virtual PushState &GetPushStateWrite() = 0;

    virtual const SlidingState &GetSlidingStateReadOnly() const = 0;

    virtual SlidingState &GetSlidingStateWrite() = 0;

    virtual bool GetApplyingBodyTilt() const = 0;

    virtual void ApplyingBodyTilt(bool) = 0;

    virtual bool IsAnticipating() const = 0;

    virtual void SetIsAnticipating(bool) = 0;

    virtual bool IsLanding() const = 0;

    virtual void SetIsLanding(bool) = 0;

    virtual bool IsManualing() const = 0;

    virtual void SetIsManualing(bool) = 0;

    virtual bool IsDoingTrick() const = 0;

    virtual void SetIsDoingTrick(bool) = 0;

    virtual bool IsPowerSliding() const = 0;

    virtual void SetIsPowerSliding(bool) = 0;

    virtual bool AllowTrick() const = 0;

    virtual void SetAllowTrick(bool) = 0;

    virtual float TimeSinceKickturn() const = 0;

    virtual void ResetTimeSinceKickturn() = 0;

    virtual void UpdateTimeSinceKickturn(float) = 0;

    virtual float TimeSinceTeleport() const = 0;

    virtual void ResetTimeSinceTeleport() = 0;

    virtual void UpdateTimeSinceTeleport(float) = 0;

    virtual rw::math::vpu::Vector2 GetFootPos(const StateGraph::Context &, bool) const = 0;

    virtual float GetGroundHeadingCosine(const StateGraph::Context &) const = 0;

    virtual void SetTrickDataAug(kTrickAug) = 0;

    virtual void SetTrickDataGrab(const Util::FastString<36> &, float, float) = 0;

    virtual void SetTrickDataTrick(const Util::FastString<36> &, const Util::FastString<36> &) = 0;

    virtual int GetRandomInt() const = 0;
};

} // namespace Skater
} // namespace Sk8

namespace Sk8 {
namespace Skater {

/// The motion graph attributes (name/value pairs, at most 10) the skater motion graph collects for
/// the physics (AnimOutPhysInAtts::AddAttrs copies them).
class MgAttributes : public xcore::xfixed_vector<MgAttribute,10,2,1,0>
{
};

} // namespace Skater
} // namespace Sk8

#endif // ENTITY_ISKATERMOTIONGRAPH_H
