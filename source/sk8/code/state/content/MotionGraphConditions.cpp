// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skater motion graph conditions: intents and tweaks, animation attributes and times, pushing,
/// slides, landing, bumps, the selected pro skater and the skater motion graph's own tests.

#include "anim/animtree/animation.h"
#include "anim/animtree/animproperty.h"
#include "anim/animtree/attribute.h"
#include "behaviourhelpers.h"
#include "entity/imotiongraph.h"
#include "entity/intents.h"
#include "entity/iskatermotiongraph.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "interfaces/ianimatable.h"
#include "interfaces/iskateranim.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevar.h"
#include "state/statecomparisoncondition.h"
#include "state/statecontext.h"
#include "state/stateexpressionoperator.h"
#include "state/statefactory.h"
#include "util/globalattributecollection.h"
namespace Sk8 {
namespace Conditions {
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
/// Compare condition on the motion graph intent "intent": true while the intent is set and, with an
/// operator, its value passes the comparison.
class HasIntent : public StateGraph::CompareCondition
{
    Util::FastString<36> mIntentName;

public:
    // 0x8307E568
    HasIntent(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
        mIntentName = attr.GetString("intent");
    }
    // 0x8307F1E8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
        {
            const Intents &intents = motionGraph->GetMotionGraphIntents();
            float val;
            if (intents.HasIntent(mIntentName, val))
            {
                if (mOp != NOP)
                    return EvalCompare(val);
                return true;
            }
        }
        return false;
    }
};

/// Condition: the push may be broken out of: the base animation has played past the push's out factor
/// of its length and the push is not to be continued.
class BreakOutOfPush : public StateGraph::Condition
{
public:
    // 0x83068038
    BreakOutOfPush(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x83068088
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
        {
            const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
            if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            {
                const Sk8::Skater::PushState &pushState = skaterMotionGraph->GetPushStateReadOnly();
                const Anim::AnimTree::Animation *baseAnim = animatable->GetBaseAnim();
                const float outTime = pushState.mOutFactor * baseAnim->GetLength();
                return baseAnim->GetTime() >= outTime && !pushState.mContinuePush;
            }
        }
        return false;
    }
};

/// Foot position (along the skater's x axis) below which a mongo push foot is too far away.
static cVarFloatRef kMongoPushToAnticThresh("Animation_Skater", "kMongoPushToAnticThresh", "MongoPush to Antic thresh", -0.5f, -1.0f, 1.0f, NULL);

/// Condition: the mongo push foot is too far away: the base animation's "push_contact" contact is on the
/// pushing foot (RightToeBase, or LeftToeBase when mirrored) and that foot is past kMongoPushToAnticThresh.
class MongoPushFootToFar : public StateGraph::Condition
{
    const Util::FastString<30> kContactName;
    const Util::FastString<30> kRightBoneName;
    const Util::FastString<30> kLeftBoneName;

public:
    // 0x83068240
    MongoPushFootToFar(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), kContactName("push_contact"), kRightBoneName("RightToeBase"), kLeftBoneName("LeftToeBase")
    {
    }
    // 0x830690D0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
        {
            const Sk8::Skater::ISkaterAnim *skaterAnim;
            if (context.GetEntity()->QueryInterface(&skaterAnim))
            {
                const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
                if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
                {
                    using Anim::AnimTree::ATT_CONTACT;
                    Anim::AnimTree::Attribute attribute;
                    if (animatable->GetTreeAttr(kContactName, attribute))
                    {
#line 120
                        XCORE_ASSERT(attribute.GetType() == ATT_CONTACT);

                        // The contact must be on the pushing foot: the right toe, or the left one when mirrored.
                        const Util::FastString<30> &contactBone = attribute.AsContact().mBoneInContact;
                        const bool pushFootInContact = (!skaterAnim->GetIsMirrored() && contactBone == kRightBoneName)
                                                       || (skaterAnim->GetIsMirrored() && contactBone == kLeftBoneName);
                        if (pushFootInContact)
                        {
                            const rw::math::vpu::Vector2 pos = skaterMotionGraph->GetFootPos(context, contactBone == kRightBoneName);
                            return pos.GetX() < rw::math::vpu::VecFloat(kMongoPushToAnticThresh);
                        }
                    }
                }
            }
        }
        return false;
    }
};

/// Condition: the current animation expires (or loops) within "InTime" seconds (or the number tag
/// "InTimeTag"); with "waitForTransitions" (default) never while the animation is transitioning.
class WillExpire : public StateGraph::Condition
{
    const float mTime;
    char mTimeTag[37];
    const bool mWaitForTransitions;

public:
    // 0x83069570
    WillExpire(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mTime(attr.GetFloat("InTime", 0.0f)), mWaitForTransitions(attr.GetBool("waitForTransitions", true))
    {
        mTimeTag[0] = 0;
        if (attr.HasAttribute("InTimeTag"))
            strcpy(mTimeTag, attr.GetString("InTimeTag"));
    }
    // 0x83069698
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const float time = Sk8::Behaviours::BehaviourHelpers::ResolveAnimNumberTagOverride(context, mTime, mTimeTag);
        const Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
        {
            const bool transitioning = animatable->Transitioning();
            if (mWaitForTransitions && transitioning)
                return false;
            const Anim::AnimTree::AnimProperty *animProp = animatable->GetAnimProp();
            if (animProp->mHasExpiredOrLooped)
                return true;
            return animProp->mTimeToExpireOrLoop <= time;
        }
        return false;
    }
};

/// Condition: the base animation's time is in the window that starts at "StartTime" and lasts
/// "WindowFrameLength" (never while transitioning).
class InTimeWindow : public StateGraph::Condition
{
    float mStartTime;
    float mWindowFrameLength;

public:
    // 0x83069840
    InTimeWindow(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mStartTime(0.0f), mWindowFrameLength(0.0f)
    {
        mStartTime = attr.GetFloat("StartTime", 0.0f);
        mWindowFrameLength = attr.GetFloat("WindowFrameLength", 0.0f);
    }
    // 0x83069918
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable) && !animatable->Transitioning())
        {
            const float time = animatable->GetBaseAnim()->GetTime();
            return time >= mStartTime && time <= mWindowFrameLength + mStartTime;
        }
        return false;
    }
};

/// Condition: physics does not disallow tricks because of stairs.
class OkToDoTrickOnStairs : public StateGraph::Condition
{
public:
    // 0x83069A98
    OkToDoTrickOnStairs(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x83069AF8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        const Sk8::Entity *entity = context.GetEntity();
        if (entity != NULL && entity->QueryInterface(&physical))
            return !GetPhysOutVar(physical->GetPhysOut(), Animation, ShouldDisallowTricksDueToStairs);
        return false;
    }
};

/// Condition: the skater motion graph says it is time to prepare the landing.
class IsTimeToPrepareLand : public StateGraph::Condition
{
public:
    // 0x83069C20
    IsTimeToPrepareLand(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x83069C70
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return skaterMotionGraph->IsTimeToPrepareLand(context);
        return false;
    }
};

/// Condition: the skater motion graph says the tilt is too large for a preland.
class HasTiltToLargeForPreland : public StateGraph::Condition
{
public:
    // 0x83069D90
    HasTiltToLargeForPreland(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x83069DE0
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return skaterMotionGraph->HasTiltToLargeForPreland(context);
        return false;
    }
};

/// Compare condition on the animation tree attribute "attribute": true while the attribute exists and,
/// with an operator, its value passes the comparison.
class HasAnimAttribute : public StateGraph::CompareCondition
{
    Util::FastString<30> mAttributeName;

public:
    // 0x8307F2D0
    HasAnimAttribute(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
        mAttributeName = attr.GetString("attribute");
    }
    // 0x8307FC90
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
        {
            Anim::AnimTree::Attribute attribute;
            if (animatable->GetTreeAttr(mAttributeName, attribute))
            {
                if (mOp == NOP)
                    return true;
                switch (attribute.GetType())
                {
                    // The binary compares type 2 as a float too.
                    case Anim::AnimTree::ATT_REAL:
                    case Anim::AnimTree::ATT_UNSUPPORTED:
                        return EvalCompare(attribute.AsReal());
                    default:
#line 321
                        XCORE_ASSERT(0);
                        return true;
                }
            }
        }
        return false;
    }
};

/// Condition: the selected pro skater is "skater".
class IsProSkater : public StateGraph::Condition
{
    Util::FastString<30> mSkaterName;

public:
    // 0x83069F00
    IsProSkater(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
        mSkaterName = attr.GetString("skater");
    }
    // 0x8306A888
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            return skaterAnim->GetSelectedProSkater() == mSkaterName;
        return false;
    }
};

/// Compare condition on the filtered motion graph intent "intent": true while the intent is set and,
/// with an operator, its value passes the comparison.
class HasFilteredMotionGraphIntent : public StateGraph::CompareCondition
{
    Util::FastString<36> mIntentName;

public:
    // 0x8307FE90
    HasFilteredMotionGraphIntent(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
        mIntentName = attr.GetString("intent");
    }
    // 0x83080AB8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            float val;
            if (skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mIntentName, val))
            {
                if (mOp != NOP)
                    return EvalCompare(val);
                return true;
            }
        }
        return false;
    }
};

/// Compare condition on the tweak: true while either filtered motion graph intent TweakX or TweakY is set
/// and, with an operator, the length of the (x, y) tweak passes the comparison.
class HasTweak : public StateGraph::CompareCondition
{
    const Util::FastString<36> mTweakX;
    const Util::FastString<36> mTweakY;

public:
    // 0x83080B78
    HasTweak(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr), mTweakX("TweakX"), mTweakY("TweakY")
    {
    }
    // 0x83081050
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            float tweakX = 0.0f;
            const bool hasTweakX = skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mTweakX, tweakX);
            float tweakY = 0.0f;
            const bool hasTweakY = skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mTweakY, tweakY);
            const bool hasTweak = hasTweakY || hasTweakX;
            if (hasTweak)
            {
                if (mOp != NOP)
                {
                    const float lengthSquared = tweakY * tweakY + tweakX * tweakX;
                    return EvalCompare(rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(lengthSquared)));
                }
                return true;
            }
        }
        return false;
    }
};

/// Condition: the skater faces forwards: the board's velocity turns towards its nose direction about the
/// up axis (y of their cross product above 0), the other way when mirrored.
class FacingForwards : public StateGraph::Condition
{
public:
    // 0x8306AA28
    FacingForwards(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8306AA78
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const Sk8::Skater::ISkaterAnim *skaterAnim;
            if (context.GetEntity()->QueryInterface(&skaterAnim))
            {
                const rw::math::vpu::Vector3 deckVelocity = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, DeckVelocity);
                const rw::math::vpu::Vector3 turn = rw::math::vpu::Cross(deckVelocity, GetPhysOutVar(physical->GetPhysOut(), SkateboardReckoning, DeckNoseDir));
                bool facingForwards = skaterAnim->GetIsMirrored();
                if (static_cast<float>(turn.GetY()) <= 0.0f)
                    facingForwards = !facingForwards;
                return facingForwards;
            }
        }
        return false;
    }
};

/// Compare condition on the slide angle: the cosine between the board's velocity and its nose direction.
class SlideAngle : public StateGraph::CompareCondition
{
public:
    // 0x83081220
    SlideAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x830812B8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        const Sk8::Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            const rw::math::vpu::Vector3 velocityDir = rw::math::vpu::Normalize(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, DeckVelocity));
            const rw::math::vpu::Vector3 noseDir = rw::math::vpu::Normalize(GetPhysOutVar(physical->GetPhysOut(), SkateboardReckoning, DeckNoseDir));
            return EvalCompare(rw::math::vpu::Dot(velocityDir, noseDir));
        }
        return false;
    }
};

/// Condition: a slide may start on the side "right" gives (swapped when riding fakie).
class CanEnterSlide : public StateGraph::Condition
{
    const bool mRight;

public:
    // 0x8306AC80
    CanEnterSlide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mRight(attr.GetBool("right", true))
    {
    }
    // 0x8306AD10
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        const Sk8::Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            const Sk8::Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateReadOnly();
            bool right = mRight;
            if (skaterAnim->GetIsRidingFakie())
                right = !right;
            if (right)
                return slidingState.mRightSlideState.mCanStartSlide;
            return slidingState.mLeftSlideState.mCanStartSlide;
        }
        return false;
    }
};

/// Condition: the slide on the side "right" gives (swapped when the slide began riding fakie) should end.
class ShouldLeaveSlide : public StateGraph::Condition
{
    const bool mRight;

public:
    // 0x8306AEA8
    ShouldLeaveSlide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mRight(attr.GetBool("right", true))
    {
    }
    // 0x8306AF38
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const Sk8::Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateReadOnly();
            bool right = mRight;
            if (slidingState.mFromFakie)
                right = !right;
            if (right)
                return slidingState.mRightSlideState.mShouldLeaveSlide;
            return slidingState.mLeftSlideState.mShouldLeaveSlide;
        }
        return false;
    }
};

/// Condition: the physics skeleton says the wipe out is over.
class IsDoneWipingOut : public StateGraph::Condition
{
public:
    // 0x8306B0B8
    IsDoneWipingOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8306B108
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return GetPhysOutVar(physical->GetPhysOut(), Skeleton, IsWipeoutOver);
        return false;
    }
};

/// Condition: physics says the body is flipping.
class IsBodyFlipping : public StateGraph::Condition
{
public:
    // 0x8306B218
    IsBodyFlipping(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8306B268
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return GetPhysOutVar(physical->GetPhysOut(), Air, IsFlipping);
        return false;
    }
};

/// Compare condition on the time left until the air trajectory hits something (false without a valid
/// trajectory).
class TimeToLand : public StateGraph::CompareCondition
{
public:
    // 0x83081510
    TimeToLand(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x830815A8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical) && GetPhysOutVar(physical->GetPhysOut(), Air, IsTrajValid))
            return EvalCompare(GetPhysOutVar(physical->GetPhysOut(), Air, TrajCollisionTime));
        return false;
    }
};

/// Whether IsBumped can be true.
static cVarBoolRef kUseBump("Animation_Skater", "kUseBump", "Use Bump", true, NULL);

/// Condition: the skater is bumped: the board's ground acceleration (x scaled by the bumps attribute
/// scale_x_acc) is larger than min_bump_mag.
class IsBumped : public StateGraph::Condition
{
public:
    // 0x8306B378
    IsBumped(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8306B3C8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        if (!kUseBump)
            return false;
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const rw::math::vpu::Vector3 deckGroundAcceleration = GetPhysOutVar(physical->GetPhysOut(), Animation, DeckGroundAcceleration);
            const GlobalAttributeCollection &attributes = TheGlobalAttributeCollection::Get();
            rw::math::vpu::Vector3 acceleration = deckGroundAcceleration;
            acceleration.SetX(acceleration.GetX() * rw::math::vpu::VecFloat(attributes.anim_motion_bumps->scale_x_acc()));
            return rw::math::vpu::Magnitude(acceleration) > rw::math::vpu::VecFloat(attributes.anim_motion_bumps->min_bump_mag());
        }
        return false;
    }
};

/// Condition: the physics sketchyness result of the landing is "landingType" (straight, spin, sketchy).
class HasLandingType : public StateGraph::Condition
{
    Sk8::Physics::eSketchyAnimResult mLandingType;

public:
    // 0x8306B630
    HasLandingType(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
        const char *landingType = attr.GetString("landingType", "straight");
        if (rw::core::stdc::StringCompare(landingType, "spin") == 0)
            mLandingType = Physics::SKETCHY_ANIM_SPIN;
        else if (rw::core::stdc::StringCompare(landingType, "sketchy") == 0)
            mLandingType = Physics::SKETCHY_ANIM_SKETCHY;
        else
            mLandingType = Physics::SKETCHY_ANIM_STRAIGHT;
    }
    // 0x8306B710
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            return GetPhysOutVar(physical->GetPhysOut(), Animation, SketchynessAnimResult) == mLandingType;
        return false;
    }
};

/// Whether the motion graph's animation trick wipe outs are enabled (EnableAnimTrickWipeOuts).
static cVarBoolRef kEnableAnimTrickWipeOuts("Animation_Skater", "kEnableAnimTrickWipeOuts", "Enable Anim Trick WipeOuts", false, NULL);

/// Condition: the console variable kEnableAnimTrickWipeOuts.
class EnableAnimTrickWipeOuts : public StateGraph::Condition
{
public:
    // 0x8306B848
    EnableAnimTrickWipeOuts(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8306B898
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return kEnableAnimTrickWipeOuts;
    }
};

/// Condition: the skater motion graph allows a trick.
class AllowedToTrick : public StateGraph::Condition
{
public:
    // 0x8306B948
    AllowedToTrick(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }
    // 0x8306B998
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return skaterMotionGraph->AllowTrick();
        return false;
    }
};

/// Compare condition on the time since the last kickturn.
class TimeSinceKickturn : public StateGraph::CompareCondition
{
public:
    // 0x83081700
    TimeSinceKickturn(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr)
    {
    }
    // 0x83081798
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return EvalCompare(skaterMotionGraph->TimeSinceKickturn());
        return false;
    }
};

/// The factory the conditions register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// Registration with the condition factory: 0x841EFD58 ... 0x841F0488, dynamic initializers in this order.
static bool RegisteredHasIntent = tConditionFactorySingleton::Instance().RegisterNewClass<HasIntent>("HasIntent");

static bool RegisteredHasAnimAttribute = tConditionFactorySingleton::Instance().RegisterNewClass<HasAnimAttribute>("HasAnimAttribute");
static bool RegisteredHasFilteredMotionGraphIntent = tConditionFactorySingleton::Instance().RegisterNewClass<HasFilteredMotionGraphIntent>("HasFilteredMotionGraphIntent");
static bool RegisteredWillExpire = tConditionFactorySingleton::Instance().RegisterNewClass<WillExpire>("WillExpire");
static bool RegisteredInTimeWindow = tConditionFactorySingleton::Instance().RegisterNewClass<InTimeWindow>("InTimeWindow");

static bool RegisteredBreakOutOfPush = tConditionFactorySingleton::Instance().RegisterNewClass<BreakOutOfPush>("BreakOutOfPush");
static bool RegisteredSlideAngle = tConditionFactorySingleton::Instance().RegisterNewClass<SlideAngle>("SlideAngle");
static bool RegisteredIsDoneWipingOut = tConditionFactorySingleton::Instance().RegisterNewClass<IsDoneWipingOut>("IsDoneWipingOut");
static bool RegisteredHasTweak = tConditionFactorySingleton::Instance().RegisterNewClass<HasTweak>("HasTweak");

static bool RegisteredEnableAnimTrickWipeOuts = tConditionFactorySingleton::Instance().RegisterNewClass<EnableAnimTrickWipeOuts>("EnableAnimTrickWipeOuts");

static bool RegisteredIsTimeToPrepareLand = tConditionFactorySingleton::Instance().RegisterNewClass<IsTimeToPrepareLand>("IsTimeToPrepareLand");
static bool RegisteredHasLandingType = tConditionFactorySingleton::Instance().RegisterNewClass<HasLandingType>("HasLandingType");
static bool RegisteredHasTiltToLargeForPreland = tConditionFactorySingleton::Instance().RegisterNewClass<HasTiltToLargeForPreland>("HasTiltToLargeForPreland");
static bool RegisteredIsBumped = tConditionFactorySingleton::Instance().RegisterNewClass<IsBumped>("IsBumped");
static bool RegisteredCanEnterSlide = tConditionFactorySingleton::Instance().RegisterNewClass<CanEnterSlide>("CanEnterSlide");
static bool RegisteredShouldLeaveSlide = tConditionFactorySingleton::Instance().RegisterNewClass<ShouldLeaveSlide>("ShouldLeaveSlide");
static bool RegisteredTimeToLand = tConditionFactorySingleton::Instance().RegisterNewClass<TimeToLand>("TimeToLand");
static bool RegisteredIsBodyFlipping = tConditionFactorySingleton::Instance().RegisterNewClass<IsBodyFlipping>("IsBodyFlipping");

static bool RegisteredIsProSkater = tConditionFactorySingleton::Instance().RegisterNewClass<IsProSkater>("IsProSkater");


static bool RegisteredFacingForwards = tConditionFactorySingleton::Instance().RegisterNewClass<FacingForwards>("FacingForwards");

static bool RegisteredAllowedToTrick = tConditionFactorySingleton::Instance().RegisterNewClass<AllowedToTrick>("AllowedToTrick");
static bool RegisteredOkToDoTrickOnStairs = tConditionFactorySingleton::Instance().RegisterNewClass<OkToDoTrickOnStairs>("OkToDoTrickOnStairs");

static bool RegisteredTimeSinceKickturn = tConditionFactorySingleton::Instance().RegisterNewClass<TimeSinceKickturn>("TimeSinceKickturn");

static bool RegisteredMongoPushFootToFar = tConditionFactorySingleton::Instance().RegisterNewClass<MongoPushFootToFar>("MongoPushFootToFar");

} // namespace Conditions
} // namespace Sk8
