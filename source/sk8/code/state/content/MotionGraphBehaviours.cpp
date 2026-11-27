// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skater motion graph behaviours: body tilt and spin, gestures, pumping, pushing, kickturns, landings,
/// wipeouts, grinds, power slides, intent filters, animation playback and debug output, registered with the
/// state graph behaviour factory.

#include "anim/animtree/animation.h"
#include "anim/animtree/attribute.h"
#include "anim/curve.h"
#include "anim/shared/names.h"
#include "anim/skateranimshared.h"
#include "camera/controllers/game/gamecameracontroller.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/vector.h"
#include "entity/iskatermotiongraph.h"
#include "generated/attribsys/classes/slowmotion_controller.h"
#include "interfaces/ianimatable.h"
#include "physics/skeleton/physicsskeleton.h"
#include "scaffold/util/FastString.h"
#include "state/statebehaviour.h"
#include "util/debuggraphsignal.h"
#include "signalfilter.h"
#include "skateranimnames.h"
#include "skaterattributenames.h"
#include "skaterintentnames.h"
#include "skaterphysattnames.h"
#include "debug/debugoverlay.h"
#include "entity/iactiongraph.h"
#include "entity/imotiongraph.h"
#include "entity/intents.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/anim_carving.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "generated/eventsys/messages/cmsgrumble.h"
#include "generated/eventsys/messages/cmsgsetsimrate.h"
#include "interfaces/ichannelanimatable.h"
#include "interfaces/iskateranim.h"
#include "juice/juiceskatesimmanager.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physdata.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"
#include "state/statefactory.h"
#include "state/stateinstance.h"
#include "state/StateState.h"
#include "util/globalattributecollection.h"
#include "util/pointgraph.h"
#include "util/synclog.h"

#include <xboxmath.h>

namespace Sk8 {
namespace Behaviours {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;

// The classes live only in this file; their members are defined in the class bodies (the linker map flags
// them inline). Each behaviour reads its parameters from the IAttributeMap in the constructor; Begin, Update
// and End run on the state graph context of one skater, whose Data instance (CreateInstance) holds the
// per-skater state. The skater is reached through the interfaces of the context's entity.

/**
  \brief The blend coefficient between two motions that gives a target velocity.
  \param vt  Target velocity, clamped to [v1, v2].
  \param l1  Length (weight) of the first motion.
  \param l2  Length (weight) of the second motion.
  \param v1  Velocity of the first motion.
  \param v2  Velocity of the second motion.
  \return    The coefficient in [0, 1] (ComputeVelFromBlendCoef inverted).
*/
// 0x82FE57C8
float ComputeBlendCoefFromVel(float vt, float l1, float l2, float v1, float v2)
{
    vt = rw::math::fpu::Clamp(vt, v1, v2);
    const float blendCoef = (vt * l1 - l1 * v1) / (l2 * v2 + vt * l1 - l1 * v1 - vt * l2);
    return rw::math::fpu::Clamp(blendCoef, 0.0f, 1.0f);
}

/**
  \brief The velocity of two motions blended by a coefficient, each weighted by its length.
  \param blendCoef  Blend coefficient, clamped to [0, 1].
  \param l1, l2     Lengths of the two motions.
  \param v1, v2     Velocities of the two motions.
  \return           The blended velocity.
*/
// 0x82FE5830
float ComputeVelFromBlendCoef(float blendCoef, float l1, float l2, float v1, float v2)
{
    blendCoef = rw::math::fpu::Clamp(blendCoef, 0.0f, 1.0f);
    const float w1 = (1.0f - blendCoef) * l1;
    const float w2 = blendCoef * l2;
    return (w1 * v1 + w2 * v2) / (w2 + w1);
}

/**
  \brief Moves a value towards a target at a limited rate.
  \param currVal                The current value.
  \param targetVal              The target value.
  \param rateOfChangePerSecond  The largest change per second.
  \param dt                     The time step.
  \return                       The new value (the target once within 0.001 of it).
*/
// 0x82FE5880
float BlendValue(float currVal, float targetVal, float rateOfChangePerSecond, float dt)
{
    const float diff = targetVal - currVal;
    if (fabsf(diff) > 0.001f)
    {
        if (diff > 0.0f)
            return rw::math::fpu::Min(currVal + rateOfChangePerSecond * dt, targetVal);
        return rw::math::fpu::Max(currVal - rateOfChangePerSecond * dt, targetVal);
    }
    return targetVal;
}

// Body tilt: on (kUseTilt), or hard coded to kTiltX (kSetTilt).
static cVarBoolRef kUseTilt("Animation_Skater_BodyTilt", "kUseTilt", "Use Body Tilt", true, NULL);
static cVarBoolRef kSetTilt("Animation_Skater_BodyTilt", "kSetTilt", "Hard Code Tilt", false, NULL);
static cVarFloatRef kTiltX("Animation_Skater_BodyTilt", "kTiltX", "TiltX", 0.0, -1.0, 1.0, NULL);

static cVarBoolRef kbSlideDebugDisplay("Animation", "kbSlideDebugDisplay", "Slide Debug Display", false, NULL);

/// Tells the skater motion graph that the body tilt is applied while the state runs.
class ApplyingBodyTilt : public StateGraph::Behaviour
{
public:
    // 0x8300B768
    ApplyingBodyTilt(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8300B7B8
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->ApplyingBodyTilt(true);
    }

    // 0x8300B818
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->ApplyingBodyTilt(false);
    }

    // 0x8300B878
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// While the body tilt is applied, sets the animation attribute "tilt_x" to the physics' animation tilt (mirrored
/// for a mirrored skater) scaled by the body spin speed, moving at a clamped velocity and acceleration (air or
/// ground limits of anim_motion_body_tilt).
class SettingBodyTilt : public StateGraph::Behaviour
{
public:
    /// Per-context state: the last tilt, its last change and whether the tilt was applied.
    class Data : public StateGraph::Instance
    {
    public:
        float mLastTilt;
        float mLastTiltDelta;
        bool mApplyingBodyTilt;

        // 0x8300C2E8
        Data() : mApplyingBodyTilt(false), mLastTilt(0.0f), mLastTiltDelta(0.0f)
        {
        }
    };

private:
    const Util::FastString<30> mTiltXName;

public:
    // 0x8300B918
    SettingBodyTilt(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mTiltXName(attr.GetString("tilt_x", "tilt_x"))
    {
    }

    // 0x8300C368
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterAnim) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const bool applyingBodyTilt = skaterMotionGraph->GetApplyingBodyTilt();
            if (!data->mApplyingBodyTilt && applyingBodyTilt)
            {
                data->mLastTilt = 0.0f;
                data->mLastTiltDelta = 0.0f;
            }
            data->mApplyingBodyTilt = applyingBodyTilt;
            if (!applyingBodyTilt)
                return;

            const rw::math::vpu::Vector3 &animTilt = GetPhysOutVar(physical->GetPhysOut(), Animation, AnimTilt);
            const float tiltX = skaterAnim->GetIsMirrored() ? animTilt.GetX() : -animTilt.GetX();
            const float bodySpinSpeed = GetPhysOutVar(physical->GetPhysOut(), Air, BodySpinSpeed);
            const float targetTilt = TheGlobalAttributeCollection::Get().anim_motion_body_tilt->body_tilt_bodyspin_factor()
                .Evaluate(fabsf(bodySpinSpeed)) * tiltX;

            float maxAcc;
            float maxVel;
            if (GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_AIR)
            {
                maxAcc = TheGlobalAttributeCollection::Get().anim_motion_body_tilt->body_tilt_air_clamp_acc();
                maxVel = TheGlobalAttributeCollection::Get().anim_motion_body_tilt->body_tilt_air_clamp_vel();
            }
            else
            {
                maxAcc = TheGlobalAttributeCollection::Get().anim_motion_body_tilt->body_tilt_ground_clamp_acc();
                maxVel = TheGlobalAttributeCollection::Get().anim_motion_body_tilt->body_tilt_ground_clamp_vel();
            }

            // The tilt follows its target with a clamped velocity and acceleration.
            const float tiltDelta = rw::math::fpu::Clamp(targetTilt - data->mLastTilt, -maxVel, maxVel);
            data->mLastTiltDelta = rw::math::fpu::Clamp(tiltDelta - data->mLastTiltDelta, -maxAcc, maxAcc) + data->mLastTiltDelta;
            float tilt = data->mLastTilt + data->mLastTiltDelta;
            data->mLastTilt = tilt;

            if (kUseTilt)
            {
                if (kSetTilt)
                    tilt = kTiltX;
            }
            else
            {
                tilt = 0.0f;
            }
            animatable->AddSettableAtt(mTiltXName, tilt, false);
        }
    }

    // 0x8300C718
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Sets the animation attribute "manual_angle" to the balance of the manual intent (anim_motion_manual's
/// manual_balance graph, signed as the intent), moving at a clamped velocity and acceleration.
class SetManualAngle : public StateGraph::Behaviour
{
public:
    /// Per-context state: the last balance and its last change.
    class Data : public StateGraph::Instance
    {
    public:
        float mLastBalance;
        float mLastBalanceDelta;

        // 0x8300CCF0
        Data() : mLastBalance(0.0f), mLastBalanceDelta(0.0f)
        {
        }
    };

private:
    const Util::FastString<30> mAnimAttributeName;

public:
    // 0x8300C920
    SetManualAngle(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAnimAttributeName("manual_angle")
    {
    }

    // 0x8300CD50
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mLastBalance = 0.0f;
        data->mLastBalanceDelta = 0.0f;
    }

    // 0x8300CF90
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Anim::IAnimatable *animatable;
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&motionGraph))
        {
            float manual = 0.0f;
            motionGraph->GetMotionGraphIntents().HasIntent(Skater::ManualIntent, manual);
            const float balance = TheGlobalAttributeCollection::Get().anim_motion_manual->manual_balance().Evaluate(fabsf(manual));
            const float targetBalance = manual >= 0.0f ? balance : -balance;

            const Attrib::Gen::anim_motion *manualAttributes = TheGlobalAttributeCollection::Get().anim_motion_manual;
            const float maxVel = manualAttributes->manual_clamp_vel();
            const float maxAcc = manualAttributes->manual_clamp_acc();
            // The balance follows its target with a clamped velocity and acceleration.
            const float balanceDelta = rw::math::fpu::Clamp(targetBalance - data->mLastBalance, -maxVel, maxVel);
            data->mLastBalanceDelta = rw::math::fpu::Clamp(balanceDelta - data->mLastBalanceDelta, -maxAcc, maxAcc) + data->mLastBalanceDelta;
            data->mLastBalance += data->mLastBalanceDelta;
            animatable->AddSettableAtt(mAnimAttributeName, data->mLastBalance, false);
        }
    }

    // 0x8300CD88
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// The gesture animations of CharacterGesture: X(member, animation), per gesture set (Rock, Cool, Punk), per
/// stick direction (L, U, R, D) the animation for both hands, the left hand and the right hand. The "both"
/// animations of Rock R, Punk L and Punk R are one hand's (Update picks a hand at random there).
#define CHARACTER_GESTURE_ANIMS(X) \
    X(kRockL_Both, "B_GSTR_SKY_BOTH") \
    X(kRockL_Left, "B_GSTR_SKY_LEFT") \
    X(kRockL_Right, "B_GSTR_SKY_RIGHT") \
    X(kRockU_Both, "B_GSTR_WHAT_BOTH") \
    X(kRockU_Left, "B_GSTR_WHAT_LEFT") \
    X(kRockU_Right, "B_GSTR_WHAT_RIGHT") \
    X(kRockR_Both, "B_GSTR_SNAP_LEFT") \
    X(kRockR_Left, "B_GSTR_SNAP_LEFT") \
    X(kRockR_Right, "B_GSTR_SNAP_RIGHT") \
    X(kRockD_Both, "B_GSTR_THMB_DWN_BOTH") \
    X(kRockD_Left, "B_GSTR_THMB_DWN_LEFT") \
    X(kRockD_Right, "B_GSTR_THMB_DWN_RIGHT") \
    X(kCoolL_Both, "B_GSTR_PUMP_HI_BOTH") \
    X(kCoolL_Left, "B_GSTR_PUMP_HI_LEFT") \
    X(kCoolL_Right, "B_GSTR_PUMP_HI_RIGHT") \
    X(kCoolU_Both, "B_GSTR_FONZ_BOTH") \
    X(kCoolU_Left, "B_GSTR_FONZ_LEFT") \
    X(kCoolU_Right, "B_GSTR_FONZ_RIGHT") \
    X(kCoolR_Both, "B_GSTR_BRUCE_BOTH") \
    X(kCoolR_Left, "B_GSTR_BRUCE_LEFT") \
    X(kCoolR_Right, "B_GSTR_BRUCE_RIGHT") \
    X(kCoolD_Both, "B_GSTR_SHRUG_BOTH") \
    X(kCoolD_Left, "B_GSTR_SHRUG_LEFT") \
    X(kCoolD_Right, "B_GSTR_SHRUG_RIGHT") \
    X(kPunkL_Both, "B_GSTR_PUMP_LO_LEFT") \
    X(kPunkL_Left, "B_GSTR_PUMP_LO_LEFT") \
    X(kPunkL_Right, "B_GSTR_PUMP_LO_RIGHT") \
    X(kPunkU_Both, "B_GSTR_DEVIL_BOTH") \
    X(kPunkU_Left, "B_GSTR_DEVIL_LEFT") \
    X(kPunkU_Right, "B_GSTR_DEVIL_RIGHT") \
    X(kPunkR_Both, "B_GSTR_FU_LEFT") \
    X(kPunkR_Left, "B_GSTR_FU_LEFT") \
    X(kPunkR_Right, "B_GSTR_FU_RIGHT") \
    X(kPunkD_Both, "B_GSTR_THROWARMS_BOTH") \
    X(kPunkD_Left, "B_GSTR_THROWARMS_LEFT") \
    X(kPunkD_Right, "B_GSTR_THROWARMS_RIGHT")

/// Plays the skater's gesture animation (of his gesture set) for the gesture direction of the motion graph
/// intents on the gesture channel of the hands that are free (not grabbing, no gesture playing), and keeps
/// the animation attribute of the distance from the centre of mass to the deck up to date while one plays.
class CharacterGesture : public StateGraph::Behaviour
{
#define CHARACTER_GESTURE_DECLARE(name, anim) const Util::FastString<36> name;
    CHARACTER_GESTURE_ANIMS(CHARACTER_GESTURE_DECLARE)
#undef CHARACTER_GESTURE_DECLARE

public:
#define CHARACTER_GESTURE_INIT(name, anim) , name(anim)
    // 0x8300D198
    CharacterGesture(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr) CHARACTER_GESTURE_ANIMS(CHARACTER_GESTURE_INIT)
    {
    }
#undef CHARACTER_GESTURE_INIT

    // 0x83021488
    virtual void Update(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        Anim::IChannelAnimatable *channelAnimatable;
        Skater::ISkaterAnim *skaterAnim;
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Physics::IPhysical *physical;
        Entity *entity = context.GetEntity();
        if (!entity->QueryInterface(&animatable) || !entity->QueryInterface(&channelAnimatable)
            || !entity->QueryInterface(&skaterAnim) || !entity->QueryInterface(&motionGraph)
            || !entity->QueryInterface(&skaterMotionGraph) || !entity->QueryInterface(&physical))
            return;

        // The animations of the skater's gesture set per direction (left, up, right, down) and hand.
        Util::FastString<36> lBoth, lLeft, lRight;
        Util::FastString<36> uBoth, uLeft, uRight;
        Util::FastString<36> rBoth, rLeft, rRight;
        Util::FastString<36> dBoth, dLeft, dRight;
        switch (skaterAnim->GetGestureSet())
        {
        case Skater::ROCK:
            lBoth = kRockL_Both;
            lLeft = kRockL_Left;
            lRight = kRockL_Right;
            rBoth = (skaterMotionGraph->GetRandomInt() % 2) ? kRockR_Left : kRockR_Right;
            rLeft = kRockR_Left;
            rRight = kRockR_Right;
            uBoth = kRockU_Both;
            uLeft = kRockU_Left;
            uRight = kRockU_Right;
            dBoth = kRockD_Both;
            dLeft = kRockD_Left;
            dRight = kRockD_Right;
            break;
        case Skater::COOL:
            lBoth = kCoolL_Both;
            lLeft = kCoolL_Left;
            lRight = kCoolL_Right;
            rBoth = kCoolR_Both;
            rLeft = kCoolR_Left;
            rRight = kCoolR_Right;
            uBoth = kCoolU_Both;
            uLeft = kCoolU_Left;
            uRight = kCoolU_Right;
            dBoth = kCoolD_Both;
            dLeft = kCoolD_Left;
            dRight = kCoolD_Right;
            break;
        case Skater::PUNK:
            lBoth = (skaterMotionGraph->GetRandomInt() % 2) ? kPunkL_Left : kPunkL_Right;
            lLeft = kPunkL_Left;
            lRight = kPunkL_Right;
            rBoth = (skaterMotionGraph->GetRandomInt() % 2) ? kPunkR_Left : kPunkR_Right;
            rLeft = kPunkR_Left;
            rRight = kPunkR_Right;
            uBoth = kPunkU_Both;
            uLeft = kPunkU_Left;
            uRight = kPunkU_Right;
            dBoth = kPunkD_Both;
            dLeft = kPunkD_Left;
            dRight = kPunkD_Right;
            break;
        default:
#line 431
            XCORE_ASSERT(0);
            break;
        }

        // The last gesture direction in the intents (down, left, right, up) picks the animations.
        const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        bool hasGesture = false;
        Util::FastString<36> both;
        Util::FastString<36> left;
        Util::FastString<36> right;
        if (motionGraphIntents.HasIntent(Skater::GestureDownIntent))
        {
            hasGesture = true;
            both = dBoth;
            left = dLeft;
            right = dRight;
        }
        if (motionGraphIntents.HasIntent(Skater::GestureLeftIntent))
        {
            hasGesture = true;
            both = lBoth;
            left = lLeft;
            right = lRight;
        }
        if (motionGraphIntents.HasIntent(Skater::GestureRightIntent))
        {
            hasGesture = true;
            both = rBoth;
            left = rLeft;
            right = rRight;
        }
        if (motionGraphIntents.HasIntent(Skater::GestureUpIntent))
        {
            hasGesture = true;
            both = uBoth;
            left = uLeft;
            right = uRight;
        }

        // A hand is busy while it grabs or plays a gesture.
        bool leftChannel = channelAnimatable->HasChannel(GestureLeftSkaterAnim);
        bool rightChannel = channelAnimatable->HasChannel(GestureRightSkaterAnim);
        if (channelAnimatable->HasChannel(GestureBothSkaterAnim))
        {
            leftChannel = true;
            rightChannel = true;
        }
        const Skater::GrabState &grabState = skaterMotionGraph->GetGrabStateReadOnly();
        SK8_MOD_offboard(const int obBoardHands = ::Mods::OffBoard::GestureBoardHands(entity);)  // MOD(offboard) H55: off board the hand carrying the board is busy
        const bool bothFree = !grabState.mFsHandBusy && !grabState.mBsHandBusy SK8_MOD_offboard(&& !obBoardHands) && !leftChannel && !rightChannel;  // MOD(offboard) H55
        const bool leftFree = !grabState.mFsHandBusy SK8_MOD_offboard(&& !(obBoardHands & 2)) && !leftChannel;  // MOD(offboard) H55
        const bool rightFree = !grabState.mBsHandBusy SK8_MOD_offboard(&& !(obBoardHands & 1)) && !rightChannel;  // MOD(offboard) H55
        if (hasGesture)
        {
            Anim::tChannelParams channelParams;
            channelParams.blendInToFirstFrame = true;
            channelParams.blendOutFromLastFrame = true;
            if (bothFree)
                channelAnimatable->NewChannel(GestureBothSkaterAnim, both, channelParams);
            else if (leftFree)
                channelAnimatable->NewChannel(GestureLeftSkaterAnim, left, channelParams);
            else if (rightFree)
                channelAnimatable->NewChannel(GestureRightSkaterAnim, right, channelParams);
        }

        if (leftChannel || rightChannel || hasGesture)
            animatable->AddSettableAtt(GstrDistToCogName, GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck), false);
    }

    // 0x830213E8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Ends the gesture animation of the hand attribute "hand" names ("bs" or "fs") and the two-handed one.
class EndGesture : public StateGraph::Behaviour
{
public:
    /// The hand whose gesture ends: back side (left channel) or front side (right channel).
    enum eGestureHand
    {
        BS_HAND = 0,
        FS_HAND = 1,
    };

private:
    EndGesture::eGestureHand mGestureHand;

public:
    // 0x83022780
    EndGesture(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mGestureHand(BS_HAND)
    {
        mGestureHand = rw::core::stdc::StringCompare(attr.GetString("hand", "bs"), "bs") == 0 ? BS_HAND : FS_HAND;
    }

    // 0x83022820
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IChannelAnimatable *channelAnimatable;
        if (context.GetEntity()->QueryInterface(&channelAnimatable))
        {
            switch (mGestureHand)
            {
            case BS_HAND:
                channelAnimatable->EndChannelPrematurely(GestureLeftSkaterAnim);
                break;
            case FS_HAND:
                channelAnimatable->EndChannelPrematurely(GestureRightSkaterAnim);
                break;
            default:
#line 597
                XCORE_ASSERT(0);
                return;
            }
            channelAnimatable->EndChannelPrematurely(GestureBothSkaterAnim);
        }
    }

    // 0x83022918
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Marks the hand attribute "hand" names ("bs" or "fs") busy in the skater motion graph's grab state while the
/// state runs (a count, so nested states may hold it).
class HandBusy : public StateGraph::Behaviour
{
public:
    /// The busy hand: back side or front side.
    enum eHandBusy
    {
        BS_HAND = 0,
        FS_HAND = 1,
    };

private:
    HandBusy::eHandBusy mHandBusy;

public:
    // 0x830229B8
    HandBusy(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mHandBusy(BS_HAND)
    {
        mHandBusy = rw::core::stdc::StringCompare(attr.GetString("hand", "bs"), "bs") == 0 ? BS_HAND : FS_HAND;
    }

    // 0x83022A58
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            switch (mHandBusy)
            {
            case BS_HAND:
                ++skaterMotionGraph->GetGrabStateWrite().mBsHandBusy;
                break;
            case FS_HAND:
                ++skaterMotionGraph->GetGrabStateWrite().mFsHandBusy;
                break;
            default:
#line 647
                XCORE_ASSERT(0);
                break;
            }
        }
    }

    // 0x83022B60
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            switch (mHandBusy)
            {
            case BS_HAND:
                --skaterMotionGraph->GetGrabStateWrite().mBsHandBusy;
                break;
            case FS_HAND:
                --skaterMotionGraph->GetGrabStateWrite().mFsHandBusy;
                break;
            default:
#line 673
                XCORE_ASSERT(0);
                break;
            }
        }
    }

    // 0x83022C68
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Plays the body spin animations (front side or back side channel) from the body spin intent, mapped through
/// anim_motion_body_spin's spin_map, and blends their channel influences towards the spin. A spin may start on
/// the ground or in a trick when no hand is busy; in the air no new spin starts, and a grind or a busy hand
/// cancels the spins.
class BodySpin : public StateGraph::Behaviour
{
public:
    /// Per-context state: the spin state, the last spin intent and each channel's influence and its change.
    class Data : public StateGraph::Instance
    {
    public:
        /// The spin state machine (Update).
        enum eSpinState
        {
            DontSpin = 0,
            AllowSpin = 1,
            Spinning = 2,
            NoNewSpins = 3,
            CancelSpins = 4,
        };

        BodySpin::Data::eSpinState mState;
        float mLastRawSpin;
        float mBsInfluence;
        float mBsInfluenceDelta;
        float mFsInfluence;
        float mFsInfluenceDelta;

        // 0x83022DB8
        Data()
            : mState(DontSpin), mLastRawSpin(0.0f), mBsInfluence(0.0f), mBsInfluenceDelta(0.0f), mFsInfluence(0.0f),
              mFsInfluenceDelta(0.0f)
        {
        }
    };

    // 0x83022D08
    BodySpin(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83023060
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Anim::IChannelAnimatable *channelAnimatable;
        Skater::ISkaterAnim *skaterAnim;
        Physics::IPhysical *physical;
        Entity *entity = context.GetEntity();
        if (entity->QueryInterface(&motionGraph) && entity->QueryInterface(&skaterMotionGraph)
            && entity->QueryInterface(&channelAnimatable) && entity->QueryInterface(&skaterAnim)
            && entity->QueryInterface(&physical))
        {
            const bool inAir = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_AIR;
            const bool inGrind = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_GRIND;
            const bool onGround = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_GROUND;
            const bool spinAllowed = inAir || skaterMotionGraph->IsDoingTrick();

            float rawSpin = 0.0f;
            motionGraph->GetMotionGraphIntents().HasIntent(Skater::BodySpinIntent, rawSpin);
            const float spin = skaterAnim->GetIsMirrored() ? -rawSpin : rawSpin;
            const float mappedSpin = TheGlobalAttributeCollection::Get().anim_motion_body_spin->spin_map().Evaluate(fabsf(spin));
            const float signedSpin = spin >= 0.0f ? mappedSpin : -mappedSpin;
            const bool preparingToLand = inAir ? skaterMotionGraph->IsTimeToPrepareLand(context) : false;
            const Skater::GrabState &grabState = skaterMotionGraph->GetGrabStateReadOnly();
            const bool handBusy = grabState.mBsHandBusy || grabState.mFsHandBusy;

            Data::eSpinState state = data->mState;
            switch (state)
            {
            case Data::DontSpin:
                if (inGrind)
                    state = Data::CancelSpins;
                if (spinAllowed)
                    state = handBusy ? Data::CancelSpins : Data::AllowSpin;
                break;
            case Data::AllowSpin:
                if (!spinAllowed)
                    state = Data::DontSpin;
                if (handBusy)
                    state = Data::CancelSpins;
                if (fabsf(spin) > 0.3f)
                    state = Data::Spinning;
                break;
            case Data::Spinning:
                if (!spinAllowed)
                    state = Data::DontSpin;
                if (handBusy)
                    state = Data::CancelSpins;
                if (inAir)
                    state = Data::NoNewSpins;
                break;
            case Data::NoNewSpins:
                if (handBusy)
                    state = Data::CancelSpins;
                if (!inAir)
                    state = Data::DontSpin;
                break;
            case Data::CancelSpins:
                if (!spinAllowed && onGround)
                    state = Data::DontSpin;
                break;
            }

            const float maxInfluenceDelta = TheGlobalAttributeCollection::Get().anim_motion_body_spin->spin_clamp_influence_delta();
            const float maxInfluenceDeltaDelta = TheGlobalAttributeCollection::Get().anim_motion_body_spin->spin_clamp_influence_deltadelta();
            const float blendIn = TheGlobalAttributeCollection::Get().anim_motion_body_spin->spin_influence_blendin();
            const float blendOut = TheGlobalAttributeCollection::Get().anim_motion_body_spin->spin_influence_blendout();
            switch (state)
            {
            case Data::DontSpin:
            case Data::CancelSpins:
                channelAnimatable->EndChannelPrematurely(FsBodySpinSkaterAnim, 0.2f, true);
                channelAnimatable->EndChannelPrematurely(BsBodySpinSkaterAnim, 0.2f, true);
                break;
            case Data::AllowSpin:
                data->mFsInfluence = 0.0f;
                data->mFsInfluenceDelta = 0.0f;
                data->mBsInfluence = 0.0f;
                data->mBsInfluenceDelta = 0.0f;
                break;
            case Data::Spinning:
            {
                // Start the channel of the spin direction (not when about to land) and end the other one.
                Anim::tChannelParams params;
                params.blendOutLength = 0.3f;
                if (spin > 0.3f)
                {
                    if (!channelAnimatable->HasChannel(FsBodySpinSkaterAnim) && !preparingToLand)
                        channelAnimatable->NewChannel(FsBodySpinSkaterAnim, FsBodySpinSkaterAnim, params);
                    channelAnimatable->EndChannelPrematurely(BsBodySpinSkaterAnim, 0.15f, true);
                }
                if (spin < -0.3f)
                {
                    if (!channelAnimatable->HasChannel(BsBodySpinSkaterAnim) && !preparingToLand)
                        channelAnimatable->NewChannel(BsBodySpinSkaterAnim, BsBodySpinSkaterAnim, params);
                    channelAnimatable->EndChannelPrematurely(FsBodySpinSkaterAnim, 0.15f, true);
                }
            }
                // fall through: the influences follow the spin
            case Data::NoNewSpins:
                if (channelAnimatable->HasChannel(FsBodySpinSkaterAnim))
                {
                    const float target = rw::math::fpu::Clamp(signedSpin, 0.0f, 1.0f);
                    const float blend = target < data->mFsInfluence ? blendOut : blendIn;
                    const float influence = data->mFsInfluence;
                    const float delta = (1.0f - blend) * influence + blend * target - influence;
                    data->mFsInfluenceDelta = rw::math::fpu::Clamp(delta, data->mFsInfluenceDelta - maxInfluenceDeltaDelta,
                                                                   data->mFsInfluenceDelta + maxInfluenceDeltaDelta);
                    data->mFsInfluence = rw::math::fpu::Clamp(rw::math::fpu::Clamp(data->mFsInfluenceDelta + influence, influence - maxInfluenceDelta,
                                                                                   influence + maxInfluenceDelta), 0.0f, 1.0f);
                    channelAnimatable->SetChannelInfluence(FsBodySpinSkaterAnim, data->mFsInfluence);
                }
                if (channelAnimatable->HasChannel(BsBodySpinSkaterAnim))
                {
                    // The comparison is the other way round than for the front side spin (binary, kept).
                    const float target = -rw::math::fpu::Clamp(signedSpin, -1.0f, 0.0f);
                    const float blend = target > data->mBsInfluence ? blendOut : blendIn;
                    const float influence = data->mBsInfluence;
                    const float delta = (1.0f - blend) * influence + blend * target - influence;
                    data->mBsInfluenceDelta = rw::math::fpu::Clamp(delta, data->mBsInfluenceDelta - maxInfluenceDeltaDelta,
                                                                   data->mBsInfluenceDelta + maxInfluenceDeltaDelta);
                    data->mBsInfluence = rw::math::fpu::Clamp(rw::math::fpu::Clamp(data->mBsInfluenceDelta + influence, influence - maxInfluenceDelta,
                                                                                   influence + maxInfluenceDelta), 0.0f, 1.0f);
                    channelAnimatable->SetChannelInfluence(BsBodySpinSkaterAnim, data->mBsInfluence);
                }
                break;
            }
            data->mLastRawSpin = spin;
            data->mState = state;
        }
    }

    // 0x83022E48
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Sets the animation attributes "tweak_x" and "tweak_y" from the filtered motion graph intents TweakX and TweakY,
/// their magnitudes projected so that |x| + |y| <= 1.
class TweakProject : public StateGraph::Behaviour
{
    const Util::FastString<36> mIntentX;
    const Util::FastString<36> mIntentY;
    const Util::FastString<30> mAttributeX;
    const Util::FastString<30> mAttributeY;

public:
    // 0x830239A8
    TweakProject(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mIntentX("TweakX"), mIntentY("TweakY"), mAttributeX("tweak_x"),
          mAttributeY("tweak_y")
    {
    }

    // 0x83024E48
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&animatable))
        {
            float x = 0.0f;
            const bool hasX = skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mIntentX, x);
            float y = 0.0f;
            const bool hasY = skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mIntentY, y);
            const bool hasTweak = hasY || hasX;
            if (hasTweak)
            {
                float absX = fabsf(x);
                float absY = fabsf(y);
                Project(absX, absY);
                animatable->AddSettableAtt(mAttributeX, x >= 0.0f ? absX : -absX, false);
                animatable->AddSettableAtt(mAttributeY, y >= 0.0f ? absY : -absY, false);
            }
        }
    }

    // 0x83024DA8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }

private:
    /**
      \brief Scales two magnitudes down so that their sum is at most 1.
      \param x  The first magnitude, scaled in place.
      \param y  The second magnitude, scaled in place.
    */
    // 0x83024D50
    void Project(float &x, float &y) const
    {
        if (y + x - 1.0f > 0.0f)
        {
            const float scale = 1.0f / (y + x);
            x *= scale;
            y *= scale;
        }
    }
};

/// The channels the pump animation plays on (a new pump starts on the first free one).
static const Util::FastString<36> kPumpNames[5] = { "PUMP0", "PUMP1", "PUMP2", "PUMP3", "PUMP4" };
static cVarBoolRef kUsePumping("Animation_Skater_Pumping", "kUsePumping", "Use Pumping", true, NULL);

/// Plays the pump animation (B_PUMP) on a free pump channel each time the physics' pumping acceleration, scaled
/// and smoothed by anim_motion_anim_pump, rises over its new_pump_thresh, and follows the rising pump with that
/// channel's influence.
class Pumping : public StateGraph::Behaviour
{
public:
    /// Per-context state: the last pumping value (amplified and raw) and the pump channel playing with its influence.
    class Data : public StateGraph::Instance
    {
    public:
        float mLastAnimPumping;
        float mLastAnimPumpingRaw;
        int mActivePump;
        float mActivePumpInfluence;

        // 0x830250E8
        Data() : mActivePump(0), mLastAnimPumping(0.0f), mLastAnimPumpingRaw(0.0f), mActivePumpInfluence(0.0f)
        {
        }

        // 0x83025158
        virtual void GetSyncLog(Sk8::SyncLog &log) const
        {
            DoCRC(log, mLastAnimPumping);
            log.AddToken(MakeValueToken(log, "mLastAnimPumping", mLastAnimPumping));
            DoCRC(log, mLastAnimPumpingRaw);
            log.AddToken(MakeValueToken(log, "mLastAnimPumpingRaw", mLastAnimPumpingRaw));
            DoCRC(log, mActivePump);
            log.AddToken(MakeValueToken(log, "mActivePump", mActivePump));
            DoCRC(log, mActivePumpInfluence);
            log.AddToken(MakeValueToken(log, "mActivePumpInfluence", mActivePumpInfluence));
        }
    };

    // 0x83025028
    Pumping(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83025500
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Anim::IChannelAnimatable *channelAnimatable;
        Physics::IPhysical *physical;
        Entity *entity = context.GetEntity();
        if (entity->QueryInterface(&channelAnimatable) && entity->QueryInterface(&physical))
        {
            const float lastAnimPumping = data->mLastAnimPumping;
            const float pumpingAcceleration = GetPhysOutVar(physical->GetPhysOut(), Ground, PumpingAcceleration);
            const Attrib::Gen::anim_motion *pumpAttributes = TheGlobalAttributeCollection::Get().anim_motion_anim_pump;
            const float pumping = rw::math::fpu::Clamp(pumpingAcceleration / pumpAttributes->max_phys_pump(), 0.0f, 1.0f);
            data->mLastAnimPumpingRaw = (1.0f - pumpAttributes->pump_prop_blend()) * data->mLastAnimPumpingRaw
                                      + pumpAttributes->pump_prop_blend() * pumping;
            data->mLastAnimPumping = TheGlobalAttributeCollection::Get().anim_motion_anim_pump->pump_amplify().Evaluate(data->mLastAnimPumpingRaw);

            // A new pump starts when the pumping rises over the threshold.
            const float newPumpThreshold = TheGlobalAttributeCollection::Get().anim_motion_anim_pump->new_pump_thresh();
            const bool newPump = lastAnimPumping <= newPumpThreshold && data->mLastAnimPumping > newPumpThreshold;
            if (newPump)
            {
                for (int pump = 0; pump < 5; ++pump)
                {
                    if (!channelAnimatable->HasChannel(kPumpNames[pump]))
                    {
                        Anim::tChannelParams channelParams;
                        channelParams.blendOutFromLastFrame = true;
                        const Attrib::Gen::anim_motion *blendAttributes = TheGlobalAttributeCollection::Get().anim_motion_anim_pump;
                        channelParams.blendInLength = blendAttributes->pump_blendin();
                        channelParams.blendOutLength = blendAttributes->pump_blendout();
                        if (kUsePumping)
                            channelAnimatable->NewChannel(kPumpNames[pump], PumpingSkaterAnim, channelParams);
                        data->mActivePump = pump;
                        data->mActivePumpInfluence = data->mLastAnimPumping;
                        break;
                    }
                }
            }

            // The playing pump's influence follows the pumping while it rises.
            const bool rising = data->mLastAnimPumping >= lastAnimPumping;
            const bool aboveActivePump = data->mLastAnimPumping >= data->mActivePumpInfluence;
            if (rising && aboveActivePump)
            {
                data->mActivePumpInfluence = data->mLastAnimPumping;
                channelAnimatable->SetChannelInfluence(kPumpNames[data->mActivePump], data->mActivePumpInfluence);
            }
        }
    }

    // 0x83025460
    virtual void End(StateGraph::Context &context) const
    {
        Anim::IChannelAnimatable *channelAnimatable;
        if (context.GetEntity()->QueryInterface(&channelAnimatable))
        {
            for (int pump = 0; pump < 5; ++pump)
                channelAnimatable->EndChannelPrematurely(kPumpNames[pump]);
        }
    }

    // 0x830258E0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Ends every pump animation channel when the state begins.
class EndPumping : public StateGraph::Behaviour
{
public:
    // 0x83025AF0
    EndPumping(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83025B40
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IChannelAnimatable *channelAnimatable;
        if (context.GetEntity()->QueryInterface(&channelAnimatable))
        {
            for (int pump = 0; pump < 5; ++pump)
                channelAnimatable->EndChannelPrematurely(kPumpNames[pump]);
        }
    }

    // 0x83025BC8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// The channels the fakie animation plays on.
static const Util::FastString<36> kFakieNames[5] = { "FAKIE0", "FAKIE1", "FAKIE2", "FAKIE3", "FAKIE4" };

/// While the skater rides fakie on the ground, plays the fakie animation (B_FAKIE_CHANNEL, cycling) on a free
/// fakie channel and moves the animation attribute "torso" towards 1 in a manual, 0 in a power slide and 0.5
/// otherwise (0.01 per update); ends the fakie channels when riding fakie stops.
class FakieHeadChannel : public StateGraph::Behaviour
{
public:
    /// Per-context state: the last torso influence and whether the skater rode fakie.
    class Data : public StateGraph::Instance
    {
    public:
        float mLastTorsoInfluence;
        unsigned int mLastIsRidingFakie : 1;

        // 0x83025CC8
        Data() : mLastTorsoInfluence(0.0f), mLastIsRidingFakie(0)
        {
        }
    };

    // 0x83025C68
    FakieHeadChannel(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83025EE8
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Anim::IChannelAnimatable *channelAnimatable;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Physics::IPhysical *physical;
        if (!context.GetEntity()->QueryInterface(&channelAnimatable) || !context.GetEntity()->QueryInterface(&animatable)
            || !context.GetEntity()->QueryInterface(&skaterAnim) || !context.GetEntity()->QueryInterface(&skaterMotionGraph)
            || !context.GetEntity()->QueryInterface(&physical))
            return;

        float targetTorsoInfluence = 0.5f;
        if (skaterMotionGraph->IsManualing())
            targetTorsoInfluence = 1.0f;
        else if (skaterMotionGraph->IsPowerSliding())
            targetTorsoInfluence = 0.0f;

        const bool onGround = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_GROUND;
        const bool ridingFakie = skaterAnim->GetIsRidingFakie() && onGround;
        if (!data->mLastIsRidingFakie && ridingFakie)
        {
            Anim::tChannelParams params;
            params.cycle = true;
            params.blendInLength = 0.3f;
            params.blendOutLength = 0.3f;
            for (int fakie = 0; fakie < 5; ++fakie)
            {
                if (!channelAnimatable->HasChannel(kFakieNames[fakie]))
                {
                    channelAnimatable->NewChannel(kFakieNames[fakie], FakieSkaterAnim, params);
                    break;
                }
            }
            data->mLastTorsoInfluence = targetTorsoInfluence;
        }
        else if (data->mLastIsRidingFakie && !ridingFakie)
        {
            for (int fakie = 0; fakie < 5; ++fakie)
                channelAnimatable->EndChannelPrematurely(kFakieNames[fakie]);
        }
        data->mLastIsRidingFakie = ridingFakie;

        if (ridingFakie)
        {
            data->mLastTorsoInfluence += rw::math::fpu::Clamp(targetTorsoInfluence - data->mLastTorsoInfluence, -0.01f, 0.01f);
            animatable->AddSettableAtt(Util::FastString<30>("torso"), data->mLastTorsoInfluence, false);
        }
    }

    // 0x83025D50
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Tells the skater motion graph that the skater anticipates (a jump) while the state runs.
class IsAnticipating : public StateGraph::Behaviour
{
public:
    // 0x83026B08
    IsAnticipating(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83026B58
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsAnticipating(true);
    }

    // 0x83026BB8
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsAnticipating(false);
    }

    // 0x83026C18
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Tells the skater motion graph that the skater lands while the state runs.
class IsLanding : public StateGraph::Behaviour
{
public:
    // 0x83026CB8
    IsLanding(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83026D08
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsLanding(true);
    }

    // 0x83026D68
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsLanding(false);
    }

    // 0x83026DC8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Tells the skater motion graph that the skater does a trick while the state runs.
class IsDoingTrick : public StateGraph::Behaviour
{
public:
    // 0x83026E68
    IsDoingTrick(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83026EB8
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsDoingTrick(true);
    }

    // 0x83026F18
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsDoingTrick(false);
    }

    // 0x83026F78
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Tells the skater motion graph that the skater manuals while the state runs.
class IsManualing : public StateGraph::Behaviour
{
public:
    // 0x83027018
    IsManualing(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83027068
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsManualing(true);
    }

    // 0x830270C8
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsManualing(false);
    }

    // 0x83027128
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Tells the skater motion graph that the skater power slides while the state runs.
class IsPowerSliding : public StateGraph::Behaviour
{
public:
    // 0x830271C8
    IsPowerSliding(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83027218
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsPowerSliding(true);
    }

    // 0x83027278
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetIsPowerSliding(false);
    }

    // 0x830272D8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Scores a grab: sets the trick data's grab to "grabName", or, with tweak directions ("up", "left", "down",
/// "right"), to the grab of the direction the tweak intents point at (from "intentX"/"intentY", or
/// "angle"/"magnitude"; "invertY") once their magnitude passes 0.5.
class ScoringGrabs : public StateGraph::Behaviour
{
    Util::FastString<30> mGrabName;
    Util::FastString<30> mUpName;
    Util::FastString<30> mLeftName;
    Util::FastString<30> mDownName;
    Util::FastString<30> mRightName;
    bool mHasUp;
    bool mHasDown;
    bool mHasLeft;
    bool mHasRight;
    bool mHasTweek;
    Util::FastString<36> mIntentX;
    Util::FastString<36> mIntentY;
    Util::FastString<36> mIntentAngle;
    Util::FastString<36> mIntentMagnitude;
    bool mUseXY;
    bool mInvertY;

public:
    // 0x83027378
    ScoringGrabs(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mHasUp(false), mHasDown(false), mHasLeft(false), mHasRight(false),
          mHasTweek(false), mUseXY(true)
    {
        mInvertY = attr.GetBool("invertY", false);
#line 1447
        XCORE_ASSERT(attr.HasAttribute("grabName"));
        mGrabName = attr.GetString("grabName");
        if (attr.HasAttribute("up"))
        {
            mUpName = attr.GetString("up");
            mHasUp = true;
            mHasTweek = true;
        }
        if (attr.HasAttribute("left"))
        {
            mLeftName = attr.GetString("left");
            mHasLeft = true;
            mHasTweek = true;
        }
        if (attr.HasAttribute("down"))
        {
            mDownName = attr.GetString("down");
            mHasDown = true;
            mHasTweek = true;
        }
        if (attr.HasAttribute("right"))
        {
            mRightName = attr.GetString("right");
            mHasRight = true;
            mHasTweek = true;
        }
        if (mHasTweek)
        {
#line 1481
            XCORE_ASSERT((attr.HasAttribute("intentX") && attr.HasAttribute("intentY")) || (attr.HasAttribute("angle") && attr.HasAttribute("magnitude")));
            if (attr.HasAttribute("intentX"))
            {
                mIntentX = attr.GetString("intentX");
                mIntentY = attr.GetString("intentY");
                mUseXY = true;
            }
            else
            {
                mIntentMagnitude = attr.GetString("magnitude");
                mIntentAngle = attr.GetString("angle");
                mUseXY = false;
            }
        }
    }

    // 0x8302D018
    virtual void Update(StateGraph::Context &context) const
    {
        Create(context);
    }

    // 0x8302D030
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }

private:
    /**
      \brief Sets the trick data's grab (and the tweak) from the tweak intents.
      \param context  The skater's state graph context.
    */
    // 0x8302D0D0
    virtual void Create(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            float x = 0.0f;
            float y = 0.0f;
            float intent1 = 0.0f;
            float intent2 = 0.0f;
            Util::FastString<36> grabName = mGrabName;
            if (mHasTweek)
            {
                const Intents &filteredIntents = skaterMotionGraph->GetFilteredMotionGraphIntents();
                if (mUseXY)
                {
                    filteredIntents.HasIntent(mIntentX, intent1);
                    filteredIntents.HasIntent(mIntentY, intent2);
                    x = intent1;
                    y = intent2;
                }
                else
                {
                    intent1 = 0.0f;
                    intent2 = 0.0f;
                    filteredIntents.HasIntent(mIntentAngle, intent1);
                    filteredIntents.HasIntent(mIntentMagnitude, intent2);
                    const float magnitude = intent2;
                    x = rw::math::vpu::Sin(intent1) * rw::math::vpu::VecFloat(magnitude);
                    y = rw::math::vpu::Cos(intent1) * rw::math::vpu::VecFloat(magnitude);
                    if (mInvertY)
                        y *= -1.0f;
                }

                // Each direction's arc reaches over to its neighbours' when they have no grab.
                const float tweakMagnitude = rw::math::vpu::Magnitude(rw::math::vpu::Vector2(x, y));
                if (tweakMagnitude > 0.5f)
                {
                    if (mHasUp && Conditions::InAngle(x, y, mHasRight ? 44.0f : 359.0f, mHasLeft ? 134.0f : 181.0f))
                    {
                        grabName = mUpName;
                    }
                    else if (mHasLeft && Conditions::InAngle(x, y, mHasUp ? 134.0f : 89.0f, mHasDown ? 226.0f : 271.0f))
                    {
                        grabName = mLeftName;
                    }
                    else if (mHasDown && Conditions::InAngle(x, y, mHasLeft ? 224.0f : 179.0f, mHasRight ? 316.0f : 1.0f))
                    {
                        grabName = mDownName;
                    }
                    else if (mHasRight && Conditions::InAngle(x, y, mHasDown ? 314.0f : 269.0f, mHasUp ? 46.0f : 91.0f))
                    {
                        grabName = mRightName;
                    }
                    else
                    {
#line 1579
                        XCORE_ASSERT(0);
                    }
                }
            }
            skaterMotionGraph->SetTrickDataGrab(grabName, x, y);
        }
    }
};

/// Sets the trick data's trick (and its base trick) to the attribute "trick".
class ScoringTrick : public StateGraph::Behaviour
{
    Util::FastString<30> mName;

public:
    // 0x8302D720
    ScoringTrick(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
#line 1618
        XCORE_ASSERT_MSG(attr.HasAttribute("trick"), "Missing trick name argument");
        mName = attr.GetString("trick");
    }

    // 0x8302E1A8
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetTrickDataTrick(mName, mName);
    }

    // 0x8302E108
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Adds the trick augmentation "augment" (FSPowerslide, BSPowerslide, FSRevert, BSRevert, NoseManual, TailManual,
/// Wipeout, Landing, RideIdle, Switching) to the trick data, "mirrorAugment" instead for a mirrored skater.
class SetScoreAugmentation : public StateGraph::Behaviour
{
    Sk8::Skater::kTrickAug mTrickAug;
    Sk8::Skater::kTrickAug mMirrorTrickAug;

public:
    // 0x8302E2B8
    SetScoreAugmentation(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
#line 1650
        XCORE_ASSERT(attr.HasAttribute("augment"));
        const char *augment = attr.GetString("augment");
        if (!rw::core::stdc::StringCompare(augment, "FSPowerslide"))
            mTrickAug = Skater::kTrickAug_FSPowerslide;
        else if (!rw::core::stdc::StringCompare(augment, "BSPowerslide"))
            mTrickAug = Skater::kTrickAug_BSPowerslide;
        else if (!rw::core::stdc::StringCompare(augment, "FSRevert"))
            mTrickAug = Skater::kTrickAug_FSRevert;
        else if (!rw::core::stdc::StringCompare(augment, "BSRevert"))
            mTrickAug = Skater::kTrickAug_BSRevert;
        else if (!rw::core::stdc::StringCompare(augment, "NoseManual"))
            mTrickAug = Skater::kTrickAug_NoseManual;
        else if (!rw::core::stdc::StringCompare(augment, "TailManual"))
            mTrickAug = Skater::kTrickAug_TailManual;
        else if (!rw::core::stdc::StringCompare(augment, "Wipeout"))
            mTrickAug = Skater::kTrickAug_Wipeout;
        else if (!rw::core::stdc::StringCompare(augment, "Landing"))
            mTrickAug = Skater::kTrickAug_Landing;
        else if (!rw::core::stdc::StringCompare(augment, "RideIdle"))
            mTrickAug = Skater::kTrickAug_RideIdle;
        else if (!rw::core::stdc::StringCompare(augment, "Switching"))
            mTrickAug = Skater::kTrickAug_Switching;
        else
        {
#line 1694
            XCORE_ASSERT_MSG(0, "Invalid Trick Augmentation");
        }

        if (attr.HasAttribute("mirrorAugment"))
        {
            const char *mirrorAugment = attr.GetString("mirrorAugment");
            if (!rw::core::stdc::StringCompare(mirrorAugment, "FSPowerslide"))
                mMirrorTrickAug = Skater::kTrickAug_FSPowerslide;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "BSPowerslide"))
                mMirrorTrickAug = Skater::kTrickAug_BSPowerslide;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "FSRevert"))
                mMirrorTrickAug = Skater::kTrickAug_FSRevert;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "BSRevert"))
                mMirrorTrickAug = Skater::kTrickAug_BSRevert;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "NoseManual"))
                mMirrorTrickAug = Skater::kTrickAug_NoseManual;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "TailManual"))
                mMirrorTrickAug = Skater::kTrickAug_TailManual;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "Wipeout"))
                mMirrorTrickAug = Skater::kTrickAug_Wipeout;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "Landing"))
                mMirrorTrickAug = Skater::kTrickAug_Landing;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "RideIdle"))
                mMirrorTrickAug = Skater::kTrickAug_RideIdle;
            else if (!rw::core::stdc::StringCompare(mirrorAugment, "Switching"))
                mTrickAug = Skater::kTrickAug_Switching; // sets mTrickAug, not mMirrorTrickAug (binary, kept)
            else
            {
#line 1742
                XCORE_ASSERT_MSG(0, "Invalid Trick Mirror Augmentation");
            }
        }
        else
        {
            mMirrorTrickAug = mTrickAug;
        }
    }

    // 0x8302E7F8
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterAnim *skaterAnim;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterAnim) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetTrickDataAug(skaterAnim->GetIsMirrored() ? mMirrorTrickAug : mTrickAug);
    }

    // 0x8302E8C0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// The attribute status bits GetAttribute accepts: all of them.
enum
{
    kAllAttributeStatus = 31
};

/// On the first update, jumps the base animation to the begin time of its attribute "attribute".
class JumpInto : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the next update is the first one.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;

        // 0x8302F328
        Data() : mFirstUpdate(true)
        {
        }
    };

private:
    const Util::FastString<30> mAttribute;

public:
    // 0x8302E960
    JumpInto(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAttribute(attr.GetString("attribute"))
    {
#line 1796
        XCORE_ASSERT(attr.HasAttribute("attribute"));
    }

    // 0x8302F500
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Anim::IAnimatable *animatable;
        if (data->mFirstUpdate && context.GetEntity()->QueryInterface(&animatable))
        {
            Anim::AnimTree::Animation *anim = animatable->GetBaseAnim();
            Anim::AnimTree::Attribute attribute;
            animatable->SetAttributes();
            if (anim->GetAttribute(mAttribute, attribute, kAllAttributeStatus))
                anim->SetTime(attribute.GetBeginTime());
            data->mFirstUpdate = false;
        }
        else
        {
            data->mFirstUpdate = false;
        }
    }

    // 0x8302F398
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Ramps the push's current speed coefficients (high strength, low strength, push) towards their targets at the
/// rates of anim_motion_pushing (blend_speed_over_frames, blend_acc_over_frames) and sets them as the animation
/// attributes of the push blend; with "onFirstUpdateOnly" only on the first update.
class SetPushCoefs : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the next update is the first one.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;

        // 0x8302F808
        Data() : mFirstUpdate(true)
        {
        }
    };

private:
    const bool mOnFirstUpdateOnly;

public:
    // 0x8302F6E0
    SetPushCoefs(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mOnFirstUpdateOnly(attr.GetBool("onFirstUpdateOnly", false))
    {
    }

    // 0x8302F860
    virtual void Begin(StateGraph::Context &context) const
    {
        context.GetInstance<Data>()->mFirstUpdate = true;
    }

    // 0x8302FC18
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        if (!mOnFirstUpdateOnly || data->mFirstUpdate)
            Ramp(context);
        data->mFirstUpdate = false;
    }

    // 0x8302FC78
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    /**
      \brief Moves the current push coefficients towards their targets and sets the push blend attributes.
      \param context  The skater's state graph context.
    */
    // 0x8302F890
    void Ramp(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Anim::IAnimatable *animatable;
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&physical))
        {
            Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
            float currPushSpeedCoef = pushState.mCurrPushSpeedCoef;
            float targetHStrPushSpeedCoef = pushState.mTargetHStrPushSpeedCoef;
            float targetLStrPushSpeedCoef = pushState.mTargetLStrPushSpeedCoef;
            float targetPushSpeedCoef = pushState.mTargetPushSpeedCoef;
            float currHStrPushSpeedCoef = pushState.mCurrHStrPushSpeedCoef;
            float currLStrPushSpeedCoef = pushState.mCurrLStrPushSpeedCoef;
            // A negative coefficient (InitPush) starts at the targets.
            if (currPushSpeedCoef < 0.0f)
            {
                currHStrPushSpeedCoef = targetHStrPushSpeedCoef;
                currLStrPushSpeedCoef = targetLStrPushSpeedCoef;
                currPushSpeedCoef = targetPushSpeedCoef;
            }

            const float speed = rw::math::fpu::Max(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed), 0.0f);
            // The blend rates are given in frames (at 60 per second).
            const float speedRate = 1.0f / (TheGlobalAttributeCollection::Get().anim_motion_pushing->blend_speed_over_frames().Evaluate(currPushSpeedCoef) * (1.0f / 60.0f));
            const float accFrames = TheGlobalAttributeCollection::Get().anim_motion_pushing->blend_acc_over_frames().Evaluate(speed);
            const float dt = context.GetController()->GetDeltaTime();
            targetHStrPushSpeedCoef = BlendValue(currHStrPushSpeedCoef, targetHStrPushSpeedCoef, speedRate, dt);
            targetLStrPushSpeedCoef = BlendValue(currLStrPushSpeedCoef, targetLStrPushSpeedCoef, speedRate, dt);
            targetPushSpeedCoef = BlendValue(currPushSpeedCoef, targetPushSpeedCoef, 1.0f / (accFrames * (1.0f / 60.0f)), dt);

            pushState.mCurrHStrPushSpeedCoef = rw::math::fpu::Clamp(targetHStrPushSpeedCoef, 0.0f, 1.0f);
            pushState.mCurrLStrPushSpeedCoef = rw::math::fpu::Clamp(targetLStrPushSpeedCoef, 0.0f, 1.0f);
            pushState.mCurrPushSpeedCoef = rw::math::fpu::Clamp(targetPushSpeedCoef, 0.0f, 1.0f);
            // The coefficients are normalized (isNorm true: li r6,1 at all three calls of the sk82 zd image,
            // 0x83166700..0x83166780): the push phase blends map them onto their children's velocity range.
            // The decomp passed false, so the blends read 0..1 as m/s and every push played the low-speed,
            // low-strength animation (about +1 m/s per push).
            animatable->AddSettableAtt(HStr_Vel_BName, pushState.mCurrHStrPushSpeedCoef, true);
            animatable->AddSettableAtt(LStr_Vel_BName, pushState.mCurrLStrPushSpeedCoef, true);
            animatable->AddSettableAtt(Vel_EName, pushState.mCurrPushSpeedCoef, true);
        }
    }
};

/// Computes the push's target speed coefficients from the skateboard speed and the push strength: per push
/// strength (high, low) the blend between the low and high speed push animations whose begin velocity is the
/// speed, then the blend between the strengths whose end velocity is the speed plus the push's dv. "regularAttributes"
/// (default true) picks the regular push timings when not switch (the mongo ones otherwise), and the other way round.
class ComputeTargetCoefsFromSpeedAndStrength : public StateGraph::Behaviour
{
    bool mRegularAttributes;

public:
    // 0x8302FE70
    ComputeTargetCoefsFromSpeedAndStrength(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRegularAttributes(attr.GetBool("regularAttributes", true))
    {
    }

    // 0x8302FF48
    virtual void Begin(StateGraph::Context &context) const
    {
    }

    // 0x83030330
    virtual void Update(StateGraph::Context &context) const
    {
        SetCoefs(context);
    }

    // 0x8302FF50
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }

private:
    /**
      \brief Sets the push state's target speed coefficients.
      \param context  The skater's state graph context.
    */
    // 0x8302FF60
    void SetCoefs(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Skater::ISkaterAnim *skaterAnim;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterAnim)
            && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
            const float speed = rw::math::fpu::Max(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed), 0.0f);
            const bool regular = (mRegularAttributes && !skaterAnim->GetIsSwitch()) || (!mRegularAttributes && skaterAnim->GetIsSwitch());
            const Skater::PushAttributes &push = TheSimulation::Get().GetSkaterManager().GetSkaterAnimShared().GetPushAttributes(regular);

            // Per strength, the speed blend whose begin velocity is the speed, and its length and end velocity.
            const float beginVel = rw::math::fpu::Clamp(speed, push.mVel_b_min, push.mVel_b_max);
            const float hstCoef = ComputeBlendCoefFromVel(beginVel, push.mLength_lsp_hst, push.mLength_hsp_hst, push.mVel_b_lsp_hst, push.mVel_b_hsp_hst);
            const float lstCoef = ComputeBlendCoefFromVel(beginVel, push.mLength_lsp_lst, push.mLength_hsp_lst, push.mVel_b_lsp_lst, push.mVel_b_hsp_lst);
            const float hstLength = (1.0f - hstCoef) * push.mLength_lsp_hst + push.mLength_hsp_hst * hstCoef;
            const float lstLength = (1.0f - lstCoef) * push.mLength_lsp_lst + push.mLength_hsp_lst * lstCoef;
            const float hstEndVel = ComputeVelFromBlendCoef(hstCoef, push.mLength_lsp_hst, push.mLength_hsp_hst, push.mVel_e_lsp_hst, push.mVel_e_hsp_hst);
            const float lstEndVel = ComputeVelFromBlendCoef(lstCoef, push.mLength_lsp_lst, push.mLength_hsp_lst, push.mVel_e_lsp_lst, push.mVel_e_hsp_lst);
            pushState.mTargetHStrPushSpeedCoef = rw::math::fpu::Clamp(hstCoef, 0.0f, 1.0f);
            pushState.mTargetLStrPushSpeedCoef = rw::math::fpu::Clamp(lstCoef, 0.0f, 1.0f);

            // The strength blend whose end velocity is the speed plus the push's dv.
            const float endVel = rw::math::fpu::Clamp(pushState.mCurrPushDv, push.mDv_min, push.mDv_max) + beginVel;
            const float coef = ComputeBlendCoefFromVel(endVel, lstLength, hstLength, lstEndVel, hstEndVel);
            pushState.mTargetPushSpeedCoef = rw::math::fpu::Clamp(coef, 0.0f, 1.0f);
        }
    }
};

/// Resets the push state when a push starts: no dv, and negative speed coefficients (SetPushCoefs starts at the targets).
class InitPush : public StateGraph::Behaviour
{
public:
    // 0x830303C8
    InitPush(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83030418
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
            pushState.mCurrPushDv = 0.0f;
            pushState.mTargetHStrPushSpeedCoef = -1.0f;
            pushState.mTargetLStrPushSpeedCoef = -1.0f;
            pushState.mTargetPushSpeedCoef = -1.0f;
            pushState.mCurrHStrPushSpeedCoef = -1.0f;
            pushState.mCurrLStrPushSpeedCoef = -1.0f;
            pushState.mCurrPushSpeedCoef = -1.0f;
            pushState.mContinuePush = 0;
        }
    }

    // 0x830304B8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/**
  \brief The speed change of a push from how long its button was held.
  \param pushTime   How long the push button was held.
  \param physSpeed  The skateboard speed (anim_motion_pushing's button_time_max gives the longest useful press).
  \return           The dv (button_time_to_dv of the press time as a fraction of the longest one).
*/
// 0x82FED7B0
float MapButtonPressToChangeVel(float pushTime, float physSpeed)
{
    const float maxPushTime = TheGlobalAttributeCollection::Get().anim_motion_pushing->button_time_max().Evaluate(physSpeed);
    const float pushRatio = rw::math::fpu::Clamp(pushTime / maxPushTime, 0.0f, 1.0f);
    return TheGlobalAttributeCollection::Get().anim_motion_pushing->button_time_to_dv().Evaluate(pushRatio);
}

static cVarBoolRef kCapDvAtTopSpeed("Animation_Skater", "kCapDvAtTopSpeed", "Cap push acc. at top speed", false, NULL);

/// Gives the first push its dv from how long the push intent is held (MapButtonPressToChangeVel), up to the push
/// intent's release; just after a teleport the push is simulated with the time since the state began (the push
/// is held). The push state's dv only grows.
class ComputeFirstPushStrength : public StateGraph::Behaviour
{
public:
    /// Per-context state: the simulated press time and whether this is the first update, the first push and a
    /// push after a teleport.
    class Data : public StateGraph::Instance
    {
    public:
        float mSimulatedPushFromTeleportTime;
        unsigned int mFirstUpdate : 1;
        unsigned int mFirstPush : 1;
        unsigned int mPushFromTeleport : 1;

        // 0x830305D8
        Data() : mSimulatedPushFromTeleportTime(0.0f), mFirstUpdate(1), mFirstPush(1), mPushFromTeleport(0)
        {
        }
    };

    // 0x83030558
    ComputeFirstPushStrength(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83030660
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mSimulatedPushFromTeleportTime = 0.0f;
        data->mFirstUpdate = 1;
        data->mFirstPush = 1;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            data->mPushFromTeleport = skaterMotionGraph->TimeSinceTeleport() < TheGlobalAttributeCollection::Get().anim_motion_pushing->pushing_usemaxpushfromteleporttime();
    }

    // 0x83030968
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph)
            && context.GetEntity()->QueryInterface(&physical))
        {
            const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
            if (!motionGraphIntents.HasIntent(Skater::PushingIntent))
                data->mFirstPush = 0;
            if (data->mFirstPush || data->mPushFromTeleport)
            {
                float pushTime = 0.0f;
                if (data->mPushFromTeleport)
                {
                    pushTime = data->mSimulatedPushFromTeleportTime;
                    data->mSimulatedPushFromTeleportTime += context.GetController()->GetDeltaTime();
                }
                else
                {
                    motionGraphIntents.HasIntent(Skater::PushingIntent, pushTime);
                }
                const float speed = rw::math::fpu::Max(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed), 0.0f);
                const bool atTopSpeed = speed > TheGlobalAttributeCollection::Get().anim_motion_pushing->max_push_speed();
                const float dv = MapButtonPressToChangeVel(kCapDvAtTopSpeed && atTopSpeed ? 0.0f : pushTime, speed);
                Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
                if (dv > pushState.mCurrPushDv)
                    pushState.mCurrPushDv = dv;
            }
        }
        data->mFirstUpdate = 0;
    }

    // 0x83030750
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// When the push ends, sets the push state's out factor (how early the next push may start) from the push's dv
/// and the speed, each as a fraction of its range in the push timings ("regularAttributes" as in
/// ComputeTargetCoefsFromSpeedAndStrength), blended by anim_motion_pushing's dynamic_out_factor_speed_vs_acc.
class ComputeRepushDeadline : public StateGraph::Behaviour
{
    const bool mRegularAttributes;

public:
    // 0x83030BD0
    ComputeRepushDeadline(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRegularAttributes(attr.GetBool("regularAttributes", true))
    {
    }

    // 0x83030C80
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterAnim *skaterAnim;
        Physics::IPhysical *physical;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterAnim) && context.GetEntity()->QueryInterface(&physical)
            && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
            const bool regular = (mRegularAttributes && !skaterAnim->GetIsSwitch()) || (!mRegularAttributes && skaterAnim->GetIsSwitch());
            const Skater::PushAttributes &push = TheSimulation::Get().GetSkaterManager().GetSkaterAnimShared().GetPushAttributes(regular);
            const float minSpeed = push.mVel_b_min + push.mDv_min;
            const float dv = rw::math::fpu::Clamp(pushState.mCurrPushDv, push.mDv_min, push.mDv_max);
            const float speed = rw::math::fpu::Clamp(rw::math::fpu::Max(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed), 0.0f),
                                                     minSpeed, push.mVel_b_max);
            const float dvRatio = rw::math::fpu::Clamp((dv - push.mDv_min) / (push.mDv_max - push.mDv_min), 0.0f, 1.0f);
            const float speedRatio = rw::math::fpu::Clamp((speed - minSpeed) / (push.mVel_b_max - minSpeed), 0.0f, 1.0f);
            const float lastPushOutTime = TheGlobalAttributeCollection::Get().anim_motion_pushing->last_push_out_time();
            const float speedVsAcc = TheGlobalAttributeCollection::Get().anim_motion_pushing->dynamic_out_factor_speed_vs_acc();
            pushState.mOutFactor = rw::math::fpu::Clamp(dvRatio * (1.0f - speedVsAcc) + speedRatio * speedVsAcc, 0.0f, lastPushOutTime);
        }
    }

    // 0x83030F20
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

static cVarBoolRef kAllowHolding("Animation_Skater", "kAllowHolding", "Allow Push Holding", true, NULL);

/// The push cycle: a held push (kAllowHolding) keeps pushing with the dv of its press time (up to
/// anim_motion_pushing's max_holding_acc); otherwise a new push (the new push intent and "newPushName", default
/// LeftPush) takes its dv from the press time until "newPushName" ends. The push state's dv only grows.
class PushCycle : public StateGraph::Behaviour
{
public:
    /// Per-context state: the push cycle state and the dv of the next push.
    class Data : public StateGraph::Instance
    {
    public:
        /// The push cycle.
        enum PushingState
        {
            HOLDING_PUSH = 0,
            WAITING_FOR_FIRST_PUSH = 1,
            FIRST_PUSH = 2,
            FIRST_PUSH_OVER = 3,
        };

        PushCycle::Data::PushingState mPushingState;
        float mNextPushDv;

        // 0x83031B58
        Data() : mNextPushDv(0.0f), mPushingState(WAITING_FOR_FIRST_PUSH)
        {
        }
    };

private:
    Util::FastString<36> mNewPushName;

public:
    // 0x83030FC0
    PushCycle(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
        mNewPushName = attr.GetString("newPushName", "LeftPush");
    }

    // 0x83089A78
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            data->mNextPushDv = TheGlobalAttributeCollection::Get().anim_motion_pushing->button_time_to_dv().Evaluate(0.0f);
            const Intents motionGraphIntents = motionGraph->GetMotionGraphIntents();
            Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
            if (kAllowHolding && motionGraphIntents.HasIntent(Skater::PushingIntent) && motionGraphIntents.HasIntent(mNewPushName))
            {
                data->mPushingState = Data::HOLDING_PUSH;
                pushState.mContinuePush = 1;
            }
            else
            {
                data->mPushingState = Data::WAITING_FOR_FIRST_PUSH;
                pushState.mContinuePush = 0;
            }
        }
    }

    // 0x83089C58
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Skater::ISkaterAnim *skaterAnim;
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph)
            && context.GetEntity()->QueryInterface(&skaterAnim) && context.GetEntity()->QueryInterface(&physical))
        {
            Skater::PushState &pushState = skaterMotionGraph->GetPushStateWrite();
            const float speed = rw::math::fpu::Max(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed), 0.0f);
            const Intents motionGraphIntents = motionGraph->GetMotionGraphIntents();
            if (kAllowHolding && data->mPushingState == Data::HOLDING_PUSH)
            {
                if (motionGraphIntents.HasIntent(Skater::PushingIntent))
                {
                    float pushTime = 0.0f;
                    motionGraphIntents.HasIntent(Skater::PushingIntent, pushTime);
                    data->mNextPushDv = MapButtonPressToChangeVel(pushTime, speed);
                    const float maxHoldingAcc = TheGlobalAttributeCollection::Get().anim_motion_pushing->max_holding_acc();
                    if (data->mNextPushDv > maxHoldingAcc)
                    {
                        data->mNextPushDv = maxHoldingAcc;
                        pushState.mCurrPushDv = maxHoldingAcc;
                    }
                    if (pushState.mCurrPushDv < data->mNextPushDv)
                        pushState.mCurrPushDv = data->mNextPushDv;
                }
                else
                {
                    // The held push was released: wait for a new one.
                    data->mPushingState = Data::WAITING_FOR_FIRST_PUSH;
                    data->mNextPushDv = TheGlobalAttributeCollection::Get().anim_motion_pushing->button_time_to_dv().Evaluate(0.0f);
                    pushState.mContinuePush = 0;
                }
            }
            if (data->mPushingState == Data::WAITING_FOR_FIRST_PUSH && motionGraphIntents.HasIntent(Skater::NewPushIntent)
                && motionGraphIntents.HasIntent(mNewPushName))
            {
                data->mPushingState = Data::FIRST_PUSH;
            }
            if (data->mPushingState == Data::FIRST_PUSH && !motionGraphIntents.HasIntent(mNewPushName))
            {
                data->mPushingState = Data::FIRST_PUSH_OVER;
                pushState.mCurrPushDv = data->mNextPushDv;
            }
            if (data->mPushingState == Data::FIRST_PUSH)
            {
                const bool atTopSpeed = speed > TheGlobalAttributeCollection::Get().anim_motion_pushing->max_push_speed();
                if (!kCapDvAtTopSpeed || !atTopSpeed)
                {
                    float pushTime = 0.0f;
                    motionGraphIntents.HasIntent(Skater::PushingIntent, pushTime);
                    data->mNextPushDv = MapButtonPressToChangeVel(pushTime, speed);
                }
                if (pushState.mCurrPushDv < data->mNextPushDv)
                    pushState.mCurrPushDv = data->mNextPushDv;
                pushState.mContinuePush = 1;
            }
        }
    }

    // 0x83031BD8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Sets the animation attributes "OutDistanceX" and "OutDistanceY" to the position of the pushing foot
/// ("isRightFoot", default true) when the push out begins.
class PushOut : public StateGraph::Behaviour
{
    const bool mIsRightFoot;

public:
    // 0x83031DE0
    PushOut(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mIsRightFoot(attr.GetBool("isRightFoot", true))
    {
    }

    // 0x83031E98
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const rw::math::vpu::Vector2 pos = skaterMotionGraph->GetFootPos(context, mIsRightFoot);
            animatable->AddSettableAtt(Util::FastString<30>("OutDistanceX"), pos.GetX(), false);
            animatable->AddSettableAtt(Util::FastString<30>("OutDistanceY"), pos.GetY(), false);
        }
    }

    // 0x83031E70
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;

/// Debug: draws the state name "inState" and the push state (dv, current and target speed coefficients).
class DebugPush : public StateGraph::Behaviour
{
    const Util::FastString<30> mInState;

public:
    // 0x83032648
    DebugPush(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mInState(attr.GetString("inState"))
    {
#line 2396
        XCORE_ASSERT(attr.HasAttribute("inState"));
    }

    // 0x83033000
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const Skater::PushState &pushState = skaterMotionGraph->GetPushStateReadOnly();
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            char inState[Util::FastString<30>::MAX_SIZE];
            mInState.ToUpperString(inState);
            overlay.DrawText2D(400, 200, xcore::tRGBA::kGreen, true, "%s", inState);
            overlay.DrawText2D(400, 220, xcore::tRGBA::kGreen, true, "mCurrPushDv: %f", pushState.mCurrPushDv);
            overlay.DrawText2D(400, 240, xcore::tRGBA::kGreen, true, "mCurrHStrPushSpeedCoef: %f mCurrLStrPushSpeedCoef: %f mCurrPushSpeedCoef: %f",
                               pushState.mCurrHStrPushSpeedCoef, pushState.mCurrLStrPushSpeedCoef, pushState.mCurrPushSpeedCoef);
            overlay.DrawText2D(400, 260, xcore::tRGBA::kGreen, true, "mTargetHStrPushSpeedCoef: %f mTargetLStrPushSpeedCoef: %f mTargetPushSpeedCoef: %f",
                               pushState.mTargetHStrPushSpeedCoef, pushState.mTargetLStrPushSpeedCoef, pushState.mTargetPushSpeedCoef);
        }
    }

    // 0x83032FF0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

static cVarBoolRef kUseFineKickturn("Debug_Physics", "kUseFineKickturn", "Use Fine Kickturn", false, NULL);
static cVarFloatRef kKickTurnSmoothing("Controller_KickTurn", "kKickTurnSmoothing", "Smoothing", 0.5, 0.0, 1.0, NULL);

/// Drives a kickturn from its animation: over the base animation's length, sets the motion graph attributes of
/// the balance (anim_motion_kickturn's kickturn_balance, up to "maxHeight", smoothed by kKickTurnSmoothing) and
/// the spin (kickturn_spin in the direction of the kickturn intent, scaled by "spinScale").
class KickTurnSteering : public StateGraph::Behaviour
{
public:
    /// Per-context state: the animation length, the time into it, whether this is the first update, and the
    /// last balance amplitude and kickturn direction.
    class Data : public StateGraph::Instance
    {
    public:
        float mAnimLength;
        float mTime;
        bool mFirstUpdate;
        float mLastAmplitude;
        float mLastTurn;

        // 0x83033650
        Data() : mAnimLength(0.0f), mTime(0.0f), mFirstUpdate(true), mLastAmplitude(0.0f), mLastTurn(0.0f)
        {
        }
    };

private:
    const float mMaxHeight;
    const float mSpinScale;

public:
    // 0x83033550
    KickTurnSteering(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mMaxHeight(attr.GetFloat("maxHeight", 0.5f)),
          mSpinScale(attr.GetFloat("spinScale", 0.5f))
    {
    }

    // 0x830336E0
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mAnimLength = 0.0f;
        data->mFirstUpdate = true;
        data->mTime = 0.0f;
        data->mLastAmplitude = TheGlobalAttributeCollection::Get().anim_motion_kickturn->kickturn_balance().Evaluate(0.0f);
        data->mLastTurn = 0.0f;
    }

    // 0x830339D0
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph)
            && context.GetEntity()->QueryInterface(&animatable))
        {
            if (data->mFirstUpdate)
            {
                animatable->SetAttributes();
                data->mAnimLength = animatable->GetBaseAnim()->GetLength();
#line 2487
                XCORE_ASSERT(data->mAnimLength > 0.0f);
            }
            if (!data->mFirstUpdate)
                data->mTime += context.GetController()->GetDeltaTime();

            const float animRatio = rw::math::fpu::Clamp(data->mTime / data->mAnimLength, 0.0f, 1.0f);
            const float balance = TheGlobalAttributeCollection::Get().anim_motion_kickturn->kickturn_balance().Evaluate(animRatio);
            const float spin = TheGlobalAttributeCollection::Get().anim_motion_kickturn->kickturn_spin().Evaluate(animRatio);
            const float amplitude = rw::math::fpu::Clamp(mMaxHeight * balance * kKickTurnSmoothing + (1.0f - kKickTurnSmoothing) * data->mLastAmplitude,
                                                         0.0f, mMaxHeight);
            data->mLastAmplitude = amplitude;

            // Without a kickturn intent the last direction holds.
            float turn = 0.0f;
            motionGraph->GetMotionGraphIntents().HasIntent(Skater::KickTurnIntent, turn);
            if (turn != 0.0f)
                data->mLastTurn = turn;
            else
                turn = data->mLastTurn;
            const float turnScale = kUseFineKickturn ? turn * turn * turn : (turn >= 0.0f ? 1.0f : -1.0f);
            skaterMotionGraph->AddMgAttribute(BalanceAtt, -amplitude);
            skaterMotionGraph->AddMgAttribute(SpinAtt, mSpinScale * turnScale * spin);
        }
        data->mFirstUpdate = false;
    }

    // 0x83033618
    virtual void End(StateGraph::Context &context) const
    {
    }

    // 0x830337B8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Adds the frame time to the skater motion graph's time since the last kickturn.
class UpdateTimeSinceKickturn : public StateGraph::Behaviour
{
public:
    // 0x83033D20
    UpdateTimeSinceKickturn(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83033D70
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->UpdateTimeSinceKickturn(context.GetController()->GetDeltaTime());
    }

    // 0x83033DE8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Resets the skater motion graph's time since the last kickturn when the state begins and ends.
class ResetTimeSinceKickturn : public StateGraph::Behaviour
{
public:
    // 0x83033E88
    ResetTimeSinceKickturn(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83033ED8
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->ResetTimeSinceKickturn();
    }

    // 0x83033F38
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->ResetTimeSinceKickturn();
    }

    // 0x83033F98
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the motion graph attribute "attName" to "begin" on Begin, "update" on each update and "end" on End (each
/// optional), or to "always" in all three; with none of them to 0 on each update.
class CreateAttribute : public StateGraph::Behaviour
{
    Util::FastString<30> mAttName;
    bool mHasBegin;
    bool mHasUpdate;
    bool mHasEnd;
    float mBeginVal;
    float mUpdateVal;
    float mEndVal;

public:
    // 0x83034038
    CreateAttribute(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mHasBegin(false), mHasUpdate(false), mHasEnd(false), mBeginVal(0.0f),
          mUpdateVal(0.0f), mEndVal(0.0f)
    {
#line 2616
        XCORE_ASSERT(attr.HasAttribute("attName"));
        mAttName = attr.GetString("attName");
        if (attr.HasAttribute("always"))
        {
            mHasBegin = true;
            mBeginVal = attr.GetFloat("always", 0.0f);
            mHasUpdate = true;
            mUpdateVal = attr.GetFloat("always", 0.0f);
            mHasEnd = true;
            mUpdateVal = attr.GetFloat("always", 0.0f); // sets mUpdateVal again, not mEndVal (binary, kept)
        }
        else if (attr.HasAttribute("begin") || attr.HasAttribute("update") || attr.HasAttribute("end"))
        {
            if (attr.HasAttribute("begin"))
            {
                mHasBegin = true;
                mBeginVal = attr.GetFloat("begin", 0.0f);
            }
            if (attr.HasAttribute("update"))
            {
                mHasUpdate = true;
                mUpdateVal = attr.GetFloat("update", 0.0f);
            }
            if (attr.HasAttribute("end"))
            {
                mHasEnd = true;
                mEndVal = attr.GetFloat("end", 0.0f);
            }
        }
        else
        {
            mUpdateVal = 0.0f;
            mHasUpdate = true;
        }
    }

    // 0x83034D60
    virtual void Begin(StateGraph::Context &context) const
    {
        if (mHasBegin)
            Create(context, mBeginVal);
    }

    // 0x83034D80
    virtual void Update(StateGraph::Context &context) const
    {
        if (mHasUpdate)
            Create(context, mUpdateVal);
    }

    // 0x83034DA0
    virtual void End(StateGraph::Context &context) const
    {
        if (mHasEnd)
            Create(context, mEndVal);
    }

    // 0x83034DC0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }

private:
    /**
      \brief Sets the motion graph attribute.
      \param context  The skater's state graph context.
      \param val      The attribute's value.
    */
    // 0x83034CD8
    void Create(StateGraph::Context &context, float val) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->AddMgAttribute(mAttName, val);
    }
};

/// Sets the animation attributes "Lean" and "Twist" of the wipeout from the physics skeleton's lean and twist
/// (twist mirrored for a mirrored skater), blended by "blendLean" and "blendTwist"; with "cycle" (default) on
/// every update, else only on the first.
class Wipeout : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the next update is the first one, and the last lean and twist.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;
        float mLastLean;
        float mLastTwist;

        // 0x83035F88
        Data() : mLastLean(0.0f), mLastTwist(0.0f), mFirstUpdate(true)
        {
        }
    };

private:
    const Util::FastString<30> mLeanName;
    const Util::FastString<30> mTwistName;
    const bool mCycle;
    const float mBlendLean;
    const float mBlendTwist;

public:
    // 0x83034E60
    Wipeout(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mLeanName("Lean"), mTwistName("Twist"), mCycle(attr.GetBool("cycle", true)),
          mBlendLean(rw::math::fpu::Clamp(attr.GetFloat("blendLean", 0.1f), 0.0f, 1.0f)),
          mBlendTwist(rw::math::fpu::Clamp(attr.GetFloat("blendTwist", 0.1f), 0.0f, 1.0f))
    {
    }

    // 0x83035FF8
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mFirstUpdate = true;
        Physics::IPhysical *physical;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            const float lean = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonLean);
            float twist = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonTwist);
            if (skaterAnim->GetIsMirrored())
                twist = -twist;
            data->mLastLean = lean;
            data->mLastTwist = twist;
        }
    }

    // 0x83036110
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            const float lean = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonLean);
            float twist = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonTwist);
            if (skaterAnim->GetIsMirrored())
                twist = -twist;
            if (mCycle || data->mFirstUpdate)
            {
                data->mLastLean = (1.0f - mBlendLean) * data->mLastLean + mBlendLean * lean;
                animatable->AddSettableAtt(mLeanName, data->mLastLean, false);
                data->mLastTwist = (1.0f - mBlendTwist) * data->mLastTwist + mBlendTwist * twist;
                animatable->AddSettableAtt(mTwistName, data->mLastTwist, false);
            }
        }
        data->mFirstUpdate = false;
    }

    // 0x83036318
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Plays the wipeout recover animation for the physics skeleton's lean and twist (SkaterAnimShared, twist
/// mirrored for a mirrored skater) with a blend of "transTime" (default 0.1); a missing animation is printed
/// and KeepDefaultAnim plays. Shows the lean, twist and animation on the debug overlay.
class PlayWipeoutRecoverAnim : public StateGraph::Behaviour
{
    const float mTransitionLength;

public:
    // 0x83036528
    PlayWipeoutRecoverAnim(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mTransitionLength(attr.GetFloat("transTime", 0.1f))
    {
    }

    // 0x830366B0
    virtual void Begin(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        IMotionGraph *motionGraph;
        Skater::ISkaterAnim *skaterAnim;
        if (!context.GetEntity()->QueryInterface(&physical) || !context.GetEntity()->QueryInterface(&animatable)
            || !context.GetEntity()->QueryInterface(&motionGraph) || !context.GetEntity()->QueryInterface(&skaterAnim))
            return;

        const float lean = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonLean);
        float twist = GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonTwist);
        if (skaterAnim->GetIsMirrored())
            twist = -twist;
        Util::FastString<36> closestAnim;
        closestAnim = TheSimulation::Get().GetSkaterManager().GetSkaterAnimShared().GetWipeoutRecoverAnim(lean, twist);
        const bool played = animatable->TransitionBlendAnim(closestAnim, mTransitionLength, 1.0f, 0.0f, false, Anim::OVER);
        motionGraph->ClearNextAnimTransOveride();
        if (!played)
        {
            char animName[Util::FastString<36>::MAX_SIZE];
            closestAnim.ToUpperString(animName);
#line 2835
            XCORE_PRINT("Anim", "Couldn't find animation: %s\n", animName);
#line 2837
            XCORE_ASSERT_MSG(animatable->PlayAnim(Util::FastString<36>("KeepDefaultAnim"), 1.0f, 0.0f), "Couldn't find KeepDefaultAnim\n");
        }

        char animName[Util::FastString<36>::MAX_SIZE];
        closestAnim.ToUpperString(animName);
        Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2D(600, 660, xcore::tRGBA::kWhite, true, "Lean : %f Twist: %f", lean, twist);
        overlay.DrawText2D(600, 680, xcore::tRGBA::kWhite, true, "Playing Wipeout: %s", animName);
    }

    // 0x83036610
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the animation attribute "rename" to the trick height when the state begins: "setToValue" when given,
/// else the trick height intent, else (from the animation attribute "from") the gesture speed intent clamped
/// to it or the attribute itself, as anim_motion_jumping's use_gesture_speed and clamp_gesture_to_antic say.
class SetTrickHeight : public StateGraph::Behaviour
{
    const Util::FastString<30> mFromName;
    const Util::FastString<30> mRenameName;
    const bool mSetManually;
    const float mSetToValue;

public:
    // 0x83037A10
    SetTrickHeight(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mFromName(attr.GetString("from", "")), mRenameName(attr.GetString("rename", "")),
          mSetManually(attr.HasAttribute("setToValue")), mSetToValue(attr.GetFloat("setToValue", 0.0f))
    {
#line 2872
        XCORE_ASSERT(attr.HasAttribute("intent") && attr.HasAttribute("rename") && (attr.HasAttribute("setToValue") || attr.HasAttribute("from")));
    }

    // 0x83038E50
    virtual void Begin(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&animatable))
        {
            float height = mSetToValue;
            if (!mSetManually)
            {
                const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
                float intentValue = 0.0f;
                if (motionGraphIntents.HasIntent(Skater::TrickHeightIntent, intentValue))
                {
                    height = intentValue;
                }
                else
                {
                    intentValue = 0.0f;
                    motionGraphIntents.HasIntent(Skater::GestureSpeedIntent, intentValue);
                    Anim::AnimTree::Attribute attr;
                    float anticipation = 0.0f;
                    if (animatable->GetTreeAttr(mFromName, attr))
                        anticipation = attr.AsReal();
                    TheDebugOverlay::Get().DrawText2DPersistent(600, 660, xcore::tRGBA::kGreen, true, 90, "Antic: %f", anticipation);
                    const bool useGestureSpeed = TheGlobalAttributeCollection::Get().anim_motion_jumping->use_gesture_speed();
                    const bool clampGestureToAntic = TheGlobalAttributeCollection::Get().anim_motion_jumping->clamp_gesture_to_antic();
                    if (!useGestureSpeed)
                        height = anticipation;
                    else if (clampGestureToAntic)
                        height = rw::math::fpu::Clamp(intentValue, 0.0f, anticipation);
                    else
                        height = intentValue;
                }
            }
            animatable->AddSettableAtt(mRenameName, height, false);
        }
    }

    // 0x83038DB0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the animation attributes "skateyaw" and "skatepitch" (names from the attributes of the same names) to the
/// physics skeleton's deck yaw and pitch when the state begins.
class SetDeckPitchAndYaw : public StateGraph::Behaviour
{
    const Util::FastString<30> mSkateYawName;
    const Util::FastString<30> mSkatePitchName;

public:
    // 0x830390D0
    SetDeckPitchAndYaw(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mSkateYawName(attr.GetString("skateyaw", "skateyaw")),
          mSkatePitchName(attr.GetString("skatepitch", "skatepitch"))
    {
    }

    // 0x8303A340
    virtual void Begin(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            animatable->AddSettableAtt(mSkateYawName, GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonDeckYaw), false);
            animatable->AddSettableAtt(mSkatePitchName, GetPhysOutVar(physical->GetPhysOut(), Skeleton, SkeletonDeckPitch), false);
        }
    }

    // 0x8303A470
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// While grinding, sets the motion graph attribute of the grind's name and whether the skater faces forwards
/// along the grind (from the deck velocity and nose direction, the board flipped and the skater mirrored).
class CreateGrindAttributes : public StateGraph::Behaviour
{
public:
    // 0x8303A510
    CreateGrindAttributes(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8303A560
    virtual void Update(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Skater::ISkaterAnim *skaterAnim;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (!context.GetEntity()->QueryInterface(&physical) || !context.GetEntity()->QueryInterface(&skaterAnim)
            || !context.GetEntity()->QueryInterface(&skaterMotionGraph) || !GetPhysOutVar(physical->GetPhysOut(), Filtered, IsGrinding))
            return;

        skaterMotionGraph->AddMgAttribute(GetPhysOutVar(physical->GetPhysOut(), Filtered, SkatingGrindName), 1.0f);
        const bool boardFlipped = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardFlipped);
        const bool flipped = skaterAnim->GetIsMirrored() ? !boardFlipped : boardFlipped;
        const rw::math::vpu::Vector3 crossprod = rw::math::vpu::Cross(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, DeckVelocity),
                                                                 GetPhysOutVar(physical->GetPhysOut(), SkateboardReckoning, DeckNoseDir));
        const float sideY = crossprod.GetY();
        const bool facingForwards = (sideY > 0.0f && flipped) || (sideY <= 0.0f && !flipped);
        skaterMotionGraph->AddMgAttribute(facingForwards ? GrindFacingForwardsAtt : GrindFacingBackwardsAtt, 1.0f);
    }

    // 0x8303A810
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

// In-air leg extension: debug text and the phases that may adjust the distance from the centre of mass to the deck.
static cVarBoolRef kShowAirLegAdjust("Animation_Skater_InAir", "kShowAirLegAdjust", "Debug Text", false, NULL);
static cVarBoolRef kLegAdjustUp("Animation_Skater_InAir", "kLegAdjustUp", "Enable Leg Adjust Up", true, NULL);
static cVarBoolRef kLegAdjustDown("Animation_Skater_InAir", "kLegAdjustDown", "Enable Leg Adjust Down", true, NULL);
static cVarBoolRef kLegAdjustPreLand("Animation_Skater_InAir", "kLegAdjustPreLand", "Enable Leg Adjust PreLand", true, NULL);
static cVarFloatRef kLegAdjustCustomPreLandHack("Animation_Skater_InAir", "kLegAdjustCustomPreLandHack", "Custom Preland Earlier", 0.06f, 0.0, 1.0, NULL);
static cVarBoolRef kLegAdjustUseCustomPreLandHack("Animation_Skater_InAir", "kLegAdjustUseCustomPreLandHack", "Use Custom Preland Hack", true, NULL);

/// Drives the in-air leg extension: the animation attribute "driveDistToCom" (default disttocog), the distance
/// from the centre of mass to the deck, shrinks while going up and down (anim_motion_inair_disttocog speeds,
/// down blended with the skater's falling speed by his uprightness) and grows before landing; the attribute
/// "extend" follows lo_air_arm_extend of the time since the apex.
class ControlAirLegExtension : public StateGraph::Behaviour
{
public:
    /// The phase of the air time.
    enum eAirState
    {
        AirState_Unknown = 0,
        AirState_GoingUp = 1,
        AirState_GoingDown = 2,
        AirState_PreLand = 3,
    };

    /// Per-context state: the phase, the driven distance and the time since the apex.
    class Data : public StateGraph::Instance
    {
    public:
        ControlAirLegExtension::eAirState mAirState;
        float mDriveDistToCom;
        float mTimeFromApex;

        // 0x8303B278
        Data() : mAirState(AirState_Unknown), mDriveDistToCom(0.0f), mTimeFromApex(0.0f)
        {
        }
    };

private:
    const Util::FastString<30> mDriveDistToCom;

public:
    // 0x8303A8B0
    ControlAirLegExtension(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mDriveDistToCom(attr.GetString("driveDistToCom", "disttocog"))
    {
    }

    // 0x8303BF60
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Anim::IAnimatable *animatable;
        Physics::IPhysical *physical;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&physical)
            && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const float verticalVelocity = GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, CentreOfMassVelocity).GetY();
            const bool goingUp = verticalVelocity > 0.0f;
            switch (data->mAirState)
            {
            case AirState_Unknown:
            {
                // The first update starts from the animation's distance (or the physics' one).
                data->mAirState = goingUp ? AirState_GoingUp : AirState_GoingDown;
                Anim::AnimTree::Attribute attribute;
                if (animatable->GetTreeAttr(mDriveDistToCom, attribute))
                {
                    if (attribute.GetType() != Anim::AnimTree::ATT_REAL)
                    {
#line 3099
                        XCORE_ASSERT(0);
                    }
                    else
                    {
                        data->mDriveDistToCom = attribute.AsReal();
                    }
                }
                else
                {
                    data->mDriveDistToCom = GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck);
                }
                break;
            }
            case AirState_GoingUp:
                GoingUp(context);
                break;
            case AirState_GoingDown:
                GoingDown(context);
                break;
            case AirState_PreLand:
                PreLand(context);
                break;
            }
            animatable->AddSettableAtt(mDriveDistToCom, data->mDriveDistToCom, false);

            if (goingUp)
                data->mTimeFromApex = 0.0f;
            else
                data->mTimeFromApex += context.GetController()->GetDeltaTime();
            const float extend = TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->lo_air_arm_extend().Evaluate(data->mTimeFromApex);
            animatable->AddSettableAtt(Util::FastString<30>("extend"), extend, false);
        }
    }

    // 0x8303B4E0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    /**
      \brief Going up: shrinks the distance at goingup_disttocog_speed; at the apex goes down.
      \param context  The skater's state graph context.
    */
    // 0x8303BD10
    void GoingUp(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable))
        {
            const rw::math::vpu::Vector3 velocity = GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, CentreOfMassVelocity);
            const float verticalVelocity = velocity.GetY();
            if (verticalVelocity >= 0.0f)
            {
                const float speed = TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->goingup_disttocog_speed();
                const float minDistToCom = TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->min_inair_disttocog();
                if (kLegAdjustUp)
                    data->mDriveDistToCom = rw::math::fpu::Max(data->mDriveDistToCom - context.GetController()->GetDeltaTime() * speed, minDistToCom);
                if (kShowAirLegAdjust)
                {
                    TheDebugOverlay::Get().DrawText2D(600, 300, xcore::tRGBA::kRed, false, "drive disttocom: UP %f", data->mDriveDistToCom);
                    TheDebugOverlay::Get().DrawText2D(600, 320, xcore::tRGBA::kRed, false, "drive speed: %f", speed);
                }
            }
            else
            {
                data->mAirState = AirState_GoingDown;
                GoingDown(context);
            }
        }
    }

    /**
      \brief Going down: shrinks the distance at the falling speed blended with goingdown_disttocog_speed by the
             uprightness; when it is time to prepare the landing goes to the pre-land phase.
      \param context  The skater's state graph context.
    */
    // 0x8303B948
    void GoingDown(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            if (IsTimeToPrepareToLand(context))
            {
                data->mAirState = AirState_PreLand;
                PreLand(context);
            }
            else
            {
                const float givenSpeed = TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->goingdown_disttocog_speed();
                const rw::math::vpu::Vector3 &velocity = GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, CentreOfMassVelocity);
                const rw::math::vpu::Vector3 &up = GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, UpVector);
                const float systemDownSpeed = rw::math::fpu::Max(0.0f, (float)-rw::math::vpu::Dot(velocity, up));
                const float uprightness = rw::math::vpu::Abs(rw::math::vpu::Dot(up, rw::math::vpu::GetVector3_YAxis()));
                const float speed = rw::math::fpu::Min(givenSpeed, (1.0f - uprightness) * givenSpeed + uprightness * systemDownSpeed);
                const float minDistToCom = TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->min_inair_disttocog();
                if (kLegAdjustDown)
                    data->mDriveDistToCom = rw::math::fpu::Max(data->mDriveDistToCom - context.GetController()->GetDeltaTime() * speed, minDistToCom);
                if (kShowAirLegAdjust)
                {
                    TheDebugOverlay::Get().DrawText2D(600, 300, xcore::tRGBA::kRed, false, "drive disttocom: DOWN %f", data->mDriveDistToCom);
                    TheDebugOverlay::Get().DrawText2D(600, 320, xcore::tRGBA::kRed, false, "systemDownSpeed %f, givenSpeed %f, uprightness %f, speed %f",
                                                      systemDownSpeed, givenSpeed, uprightness, speed);
                }
            }
        }
    }

    /**
      \brief Before landing: grows the distance at preland_disttocom_vel.
      \param context  The skater's state graph context.
    */
    // 0x8303B2F8
    void PreLand(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
        {
            const float speed = TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->preland_disttocom_vel();
            if (kLegAdjustPreLand)
                data->mDriveDistToCom += context.GetController()->GetDeltaTime() * speed;
            if (kShowAirLegAdjust)
            {
                TheDebugOverlay::Get().DrawText2D(600, 300, xcore::tRGBA::kRed, false, "drive disttocom: PRELAND %f", data->mDriveDistToCom);
                TheDebugOverlay::Get().DrawText2D(600, 320, xcore::tRGBA::kRed, false, "drive speed: %f", speed);
            }
        }
    }

    /**
      \brief Whether to prepare the landing: when the skater motion graph says so, delayed with the custom pre-land
             hack until the legs can extend to the animation's full extension before the trajectory hits.
      \param context  The skater's state graph context.
      \return         true to prepare the landing.
    */
    // 0x8303B658
    bool IsTimeToPrepareToLand(const StateGraph::Context &context) const
    {
        const Anim::IAnimatable *animatable;
        const Skater::ISkaterMotionGraph *skaterMotionGraph;
        const Physics::IPhysical *physical;
        if (!context.GetEntity()->QueryInterface(&animatable) || !context.GetEntity()->QueryInterface(&skaterMotionGraph)
            || !context.GetEntity()->QueryInterface(&physical) || !skaterMotionGraph->IsTimeToPrepareLand(context))
            return false;

        bool delayed = false;
        Anim::AnimTree::Attribute attribute;
        const bool hasFullExtension = animatable->GetTreeAttr(FullExtensionName, attribute);
        if (!kLegAdjustUseCustomPreLandHack || !hasFullExtension)
            return true;
        const float extension = attribute.AsReal();
        if (extension < TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->preland_final_disttocom() - 0.1f)
            return true;
        const float extendTime = (extension - GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck))
                               / TheGlobalAttributeCollection::Get().anim_motion_inair_disttocog->preland_disttocom_vel();
        if (GetPhysOutVar(physical->GetPhysOut(), Air, TrajCollisionTime) - kLegAdjustCustomPreLandHack < extendTime)
        {
            TheDebugOverlay::Get().DrawText2D(600, 360, xcore::tRGBA::kRed, false, "IsTimeToPrepareLandDelayed");
            return true;
        }
        return delayed;
    }
};

/// Records the landing velocity in the air: from take-off, the fastest downward velocity of the centre of mass
/// (along the skater's up vector) becomes the skater motion graph's last good landing velocity.
class StoreLandingData : public StateGraph::Behaviour
{
public:
    /// Per-context state: the last vertical velocity and whether the skater was in the air.
    class Data : public StateGraph::Instance
    {
    public:
        float mLastVel;
        bool mInAir;

        // 0x8303C4A8
        Data() : mInAir(false), mLastVel(0.0f)
        {
        }
    };

    // 0x8303C448
    StoreLandingData(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8303C508
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const bool inAir = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_AIR;
            if (!data->mInAir && inAir)
                skaterMotionGraph->SetLastGoodLandingVelocity(0.0f);
            data->mInAir = inAir;

            const float verticalVelocity = rw::math::vpu::Dot(GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, CentreOfMassVelocity),
                                                              GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, UpVector));
            if (verticalVelocity < 0.0f && verticalVelocity < data->mLastVel)
                skaterMotionGraph->SetLastGoodLandingVelocity(fabsf(verticalVelocity));
            data->mLastVel = verticalVelocity;
        }
    }

    // 0x8303C6E0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Sets the landing's animation attributes when the state begins: the spin (the sketchiness animation scalar,
/// negated unless mirrored) and the landing velocity (StoreLandingData).
class SetLandingData : public StateGraph::Behaviour
{
public:
    // 0x8303C8E8
    SetLandingData(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8303C948
    virtual void Begin(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Skater::ISkaterAnim *skaterAnim;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterMotionGraph)
            && context.GetEntity()->QueryInterface(&skaterAnim) && context.GetEntity()->QueryInterface(&animatable))
        {
            const float spin = GetPhysOutVar(physical->GetPhysOut(), Animation, SketchynessAnimScalar);
            animatable->AddSettableAtt(SpinName, skaterAnim->GetIsMirrored() ? spin : -spin, false);
            animatable->AddSettableAtt(AvgVelYName, skaterMotionGraph->GetLastGoodLandingVelocity(), false);
        }
    }

    // 0x8303CAD8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Picks one of the sketchy landing animations at random: sets the construction attribute "Random" to its
/// number while the state runs.
class ChooseRandomSketchyLanding : public StateGraph::Behaviour
{
    const Util::FastString<30> mRandom;

public:
    // 0x8303CB78
    ChooseRandomSketchyLanding(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRandom("Random")
    {
    }

    // 0x8303CE20
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const int numSketchyLandings = 5;
            int random = skaterMotionGraph->GetRandomInt();
            if (random < 0)
                random = -random;
            const int choice = random % numSketchyLandings;
#line 3404
            XCORE_ASSERT(0 <= choice && choice <= numSketchyLandings);
            char choiceString[16];
            rw::core::stdc::ConvertIToA(choice, choiceString, 10);
            animatable->SetConstructionAttr(mRandom, Util::FastString<30>(choiceString));
        }
    }

    // 0x8303CD88
    virtual void End(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
            animatable->RemoveConstructionAttr(mRandom);
    }

    // 0x8303CDF8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

static cVarFloatRef kDistComToBoard("Controller_Animation_Skater", "kDistComToBoard", "Set Dist COM to Board", 0.65f, 0.01f, 1.25, NULL);

/// Sets the animation attribute "attribute" to the distance from the centre of mass to the deck when the state
/// begins: the physics' one, or kDistComToBoard with "setManually"; with "adjustForVel" less the distance the
/// landing velocity covers in a frame (at most 0.15).
class SetDistComToBoard : public StateGraph::Behaviour
{
    const Util::FastString<30> mAttributeName;
    const bool mSetManually;
    const bool mAdjustForVel;

public:
    // 0x8303D790
    SetDistComToBoard(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAttributeName(attr.GetString("attribute")),
          mSetManually(attr.GetBool("setManually", false)), mAdjustForVel(attr.GetBool("adjustForVel", false))
    {
#line 3443
        XCORE_ASSERT(attr.HasAttribute("attribute"));
    }

    // 0x8303E198
    virtual void Begin(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterMotionGraph)
            && context.GetEntity()->QueryInterface(&animatable))
        {
            float distComToBoard = kDistComToBoard;
            if (!mSetManually)
                distComToBoard = GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck);
            float adjust = 0.0f;
            if (mAdjustForVel)
                adjust = rw::math::fpu::Min(0.15f, context.GetController()->GetDeltaTime() * skaterMotionGraph->GetLastGoodLandingVelocity());
            animatable->AddSettableAtt(mAttributeName, distComToBoard - adjust, false);
        }
    }

    // 0x8303E300
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the animation attributes "X" and "Y" (names from those attributes) of a bump when the state begins: the
/// direction of the deck's ground acceleration (x scaled by anim_motion_bumps' scale_x_acc), mirrored for a
/// mirrored skater, scaled by the acceleration's magnitude between min_bump_mag and max_bump_mag (at least
/// min_bump_blend_value).
class SetBumpCoefficients : public StateGraph::Behaviour
{
    const Util::FastString<30> mAttributeX;
    const Util::FastString<30> mAttributeY;

public:
    // 0x8303E3A0
    SetBumpCoefficients(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAttributeX(attr.GetString("X")), mAttributeY(attr.GetString("Y"))
    {
#line 3509
        XCORE_ASSERT(attr.HasAttribute("X"));
        XCORE_ASSERT(attr.HasAttribute("Y"));
    }

    // 0x8303F6C0
    virtual void Begin(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            rw::math::vpu::Vector3 acceleration = GetPhysOutVar(physical->GetPhysOut(), Animation, DeckGroundAcceleration);
            acceleration.SetX(acceleration.GetX() * rw::math::vpu::VecFloat(TheGlobalAttributeCollection::Get().anim_motion_bumps->scale_x_acc()));
            const float magnitude = rw::math::vpu::Magnitude(acceleration);
            const float minBumpMag = TheGlobalAttributeCollection::Get().anim_motion_bumps->min_bump_mag();
            const float bumpRatio = rw::math::fpu::Clamp((magnitude - minBumpMag) / (TheGlobalAttributeCollection::Get().anim_motion_bumps->max_bump_mag() - minBumpMag),
                                                         0.0f, 1.0f);
            const float minBlend = TheGlobalAttributeCollection::Get().anim_motion_bumps->min_bump_blend_value();
            rw::math::vpu::Vector3 bump = Math::NormalizeSafe(acceleration) * rw::math::vpu::VecFloat(bumpRatio * (1.0f - minBlend) + minBlend);
            if (skaterAnim->GetIsMirrored())
                bump = bump * rw::math::vpu::VecFloat(-1.0f);
            animatable->AddSettableAtt(mAttributeX, bump.GetX(), false);
            animatable->AddSettableAtt(mAttributeY, bump.GetZ(), false);
        }
    }

    // 0x8303FA38
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the animation attribute "attribute" to the skateboard's surface speed on each update (or "setToValue"),
/// as a magnitude.
class SetSpeed : public StateGraph::Behaviour
{
    const Util::FastString<30> mAttributeName;
    const bool mSetManually;
    const float mSetToValue;

public:
    // 0x8303FAD8
    SetSpeed(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAttributeName(attr.GetString("attribute")),
          mSetManually(attr.HasAttribute("setToValue")), mSetToValue(attr.GetFloat("setToValue", 0.0f))
    {
#line 3571
        XCORE_ASSERT(attr.HasAttribute("attribute"));
    }

    // 0x830404D8
    virtual void Update(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable))
        {
            float speed = mSetToValue;
            if (!mSetManually)
                speed = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardSurfaceSpeed);
            animatable->AddSettableAtt(mAttributeName, fabsf(speed), false);
        }
    }

    // 0x830405B0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Fades the grind twist: the animation attribute "twistAnimAttribute" follows the motion graph intent
/// "twistMGIntent" (anim_motion_grind_twist's sensitivity, smoothing and clamped velocity and acceleration)
/// within the range the animation gives for twist 0 and 1, starting from the physics' shoulder twist; sets
/// "distBoardToCogAnimAttribute" to the distance from the centre of mass to the deck when the state begins.
class GrindControlFade : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether this is the first update, the time in the state, the twist, its target and
    /// change, and the twist range.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;
        float mTime;
        float mTwist;
        float mTwistTarget;
        float mTwistDelta;
        float mTwistMin;
        float mTwistMax;

        // 0x83042448
        Data() : mTime(0.0f), mTwist(0.0f), mFirstUpdate(true), mTwistMin(-rw::math::fpu::PI / 2.0f), mTwistMax(rw::math::fpu::PI / 2.0f)
        {
        }
    };

private:
    const Util::FastString<30> mDistBoardToCogAnimAttribute;
    const Util::FastString<30> mTwistAnimAttribute;
    const Util::FastString<36> mTwistMGIntent;

public:
    // 0x83040650
    GrindControlFade(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mDistBoardToCogAnimAttribute(attr.GetString("distBoardToCogAnimAttribute")),
          mTwistAnimAttribute(attr.GetString("twistAnimAttribute")), mTwistMGIntent(attr.GetString("twistMGIntent"))
    {
#line 3631
        XCORE_ASSERT(attr.HasAttribute("distBoardToCogAnimAttribute") && attr.HasAttribute("twistAnimAttribute") && attr.HasAttribute("twistMGIntent"));
    }

    // 0x83042678
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mTime = 0.0f;
        data->mFirstUpdate = true;
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            const float distBoardToCog = GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck);
            Anim::AnimTree::Animation *anim = animatable->GetBaseAnim();
            animatable->AddSettableAtt(mDistBoardToCogAnimAttribute, distBoardToCog, false);

            // The twist range: the attribute's value with the twist set to 0 and to 1.
            animatable->AddSettableAtt(mTwistAnimAttribute, 0.0f, true);
            animatable->SetAttributes();
            {
                Anim::AnimTree::Attribute attr;
#line 3657
                XCORE_ASSERT(anim->GetAttribute(mTwistAnimAttribute, attr));
                data->mTwistMin = attr.AsReal();
            }
            animatable->AddSettableAtt(mTwistAnimAttribute, 1.0f, true);
            animatable->SetAttributes();
            {
                Anim::AnimTree::Attribute attr;
#line 3665
                XCORE_ASSERT(anim->GetAttribute(mTwistAnimAttribute, attr));
                data->mTwistMax = attr.AsReal();
            }

            // A mirrored skater twists the other way round.
            float twist = GetPhysOutVar(physical->GetPhysOut(), Skeleton, ShoulderTwist);
            if (skaterAnim->GetIsMirrored())
                twist = twist >= 0.0f ? rw::math::fpu::PI - twist : -rw::math::fpu::PI - twist;
            twist = rw::math::fpu::Clamp(twist, data->mTwistMin, data->mTwistMax);
            animatable->AddSettableAtt(mTwistAnimAttribute, twist, false);
            data->mTwist = twist;
            data->mTwistTarget = twist;
            data->mTwistDelta = 0.0f;
        }
    }

    // 0x83042AD8
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        if (!data->mFirstUpdate)
        {
            data->mTime += context.GetController()->GetDeltaTime();
            Anim::IAnimatable *animatable;
            Skater::ISkaterAnim *skaterAnim;
            IMotionGraph *motionGraph;
            Skater::ISkaterMotionGraph *skaterMotionGraph;
            if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&skaterAnim)
                && context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
            {
                float twistIntent = 0.0f;
                motionGraph->GetMotionGraphIntents().HasIntent(mTwistMGIntent, twistIntent);
                data->mTwistTarget = rw::math::fpu::Clamp(TheGlobalAttributeCollection::Get().anim_motion_grind_twist->twist_sensitivity() * twistIntent + data->mTwistTarget,
                                                          data->mTwistMin, data->mTwistMax);
                const Attrib::Gen::anim_motion *smoothingAttributes = TheGlobalAttributeCollection::Get().anim_motion_grind_twist;
                const float smoothedTwist = (1.0f - smoothingAttributes->twist_smoothing()) * data->mTwist + data->mTwistTarget * smoothingAttributes->twist_smoothing();
                const Attrib::Gen::anim_motion *deltaDeltaAttributes = TheGlobalAttributeCollection::Get().anim_motion_grind_twist;
                float twistDelta = rw::math::fpu::Clamp(smoothedTwist - data->mTwist, data->mTwistDelta - deltaDeltaAttributes->twist_max_delta_delta(),
                                                        data->mTwistDelta + deltaDeltaAttributes->twist_max_delta_delta());
                const Attrib::Gen::anim_motion *deltaAttributes = TheGlobalAttributeCollection::Get().anim_motion_grind_twist;
                twistDelta = rw::math::fpu::Clamp(twistDelta, -deltaAttributes->twist_max_delta(), deltaAttributes->twist_max_delta());
                const float twist = rw::math::fpu::Clamp(twistDelta + data->mTwist, data->mTwistMin, data->mTwistMax);
                animatable->AddSettableAtt(mTwistAnimAttribute, twist, false);
                data->mTwist = twist;
                data->mTwistDelta = twistDelta;
            }
        }
        data->mFirstUpdate = false;
    }

    // 0x830424E8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

static cVarBoolRef kShowGrindCrouchText("Animation_Skater", "kShowGrindCrouchText", "Show Grind Crouch Text", false, NULL);
static cVarBoolRef kUsePhysInducedGrindCrouch("Animation_Skater", "kUsePhysInducedGrindCrouch", "Use Phys Induced Grind Crouch", true, NULL);

/// Drives the crouch in a grind: the animation attribute "driveDistToCom" (default disttocog) moves at
/// anim_motion_grind_height's grind_disttocog_speed towards the crouch intent (and, with
/// kUsePhysInducedGrindCrouch, the physics' grind crouch when lower), within min/max_grind_disttocog.
class ControlGrindCrouch : public StateGraph::Behaviour
{
public:
    /// Per-context state: the driven distance.
    class Data : public StateGraph::Instance
    {
    public:
        float mDriveDistToCom;

        // 0x83043748
        Data() : mDriveDistToCom(0.0f)
        {
        }
    };

private:
    const Util::FastString<30> mDriveDistToCom;

public:
    // 0x83042D80
    ControlGrindCrouch(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mDriveDistToCom(attr.GetString("driveDistToCom", "disttocog"))
    {
    }

    // 0x830437A8
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            data->mDriveDistToCom = GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck);
    }

    // 0x83043A38
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&motionGraph))
        {
            const float speed = TheGlobalAttributeCollection::Get().anim_motion_grind_height->grind_disttocog_speed();
            const float maxDistToCom = TheGlobalAttributeCollection::Get().anim_motion_grind_height->max_grind_disttocog();
            const float minDistToCom = TheGlobalAttributeCollection::Get().anim_motion_grind_height->min_grind_disttocog();
            float crouch = 0.0f;
            motionGraph->GetMotionGraphIntents().HasIntent(Skater::CrouchIntent, crouch);
            const float inputCrouch = rw::math::fpu::Clamp(1.0f - crouch, minDistToCom, maxDistToCom);
            const float grindCrouch = rw::math::fpu::Clamp(1.0f - GetPhysOutVar(physical->GetPhysOut(), Filtered, GrindCrouch), minDistToCom, maxDistToCom);
            const float targetDistToCom = kUsePhysInducedGrindCrouch ? rw::math::fpu::Min(inputCrouch, grindCrouch) : inputCrouch;
            const float maxChange = context.GetController()->GetDeltaTime() * speed;
            data->mDriveDistToCom = rw::math::fpu::Clamp(targetDistToCom, data->mDriveDistToCom - maxChange, data->mDriveDistToCom + maxChange);
            animatable->AddSettableAtt(mDriveDistToCom, data->mDriveDistToCom, false);
            if (kShowGrindCrouchText)
            {
                TheDebugOverlay::Get().DrawText2D(800, 300, xcore::tRGBA::kRed, false, "drive disttocom: Grind %f", data->mDriveDistToCom);
                TheDebugOverlay::Get().DrawText2D(800, 320, xcore::tRGBA::kRed, false, "drive speed: %f", speed);
                TheDebugOverlay::Get().DrawText2D(800, 340, xcore::tRGBA::kRed, false, "InputCrouch: %f", inputCrouch);
                TheDebugOverlay::Get().DrawText2D(800, 360, xcore::tRGBA::kRed, false, "GrindCrouch: %f", grindCrouch);
            }
        }
    }

    // 0x83043838
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Filters the motion graph intent "intent" into the filtered motion graph intent "filteredIntent": scaled
/// ("scale"), passed through the filters ("filter"/"filter1", "filter2", "fakieFilter" when riding fakie,
/// "mirrorFilter" when mirrored) and blended towards ("blend", or "blendRising"/"blendFalling", ramped in over
/// "rampTime"); without the intent towards "defaultValue" ("blendOut"); the change clamped by "clampAcc" and
/// "clampVel". Starts at "startingValue"; the filtered intent is removed when the state ends.
class FilterMotionGraphIntent : public StateGraph::Behaviour
{
public:
    /// Per-context state: the time in the state, the last change and the last value.
    class Data : public StateGraph::Instance
    {
    public:
        float mTime;
        float mLastDelta;
        float mLastVal;

        // 0x83048488
        Data() : mTime(0.0f), mLastDelta(0.0f), mLastVal(0.0f)
        {
        }
    };

private:
    const Util::FastString<36> mIntent;
    float mScale;
    eFilter mFilter1;
    eFilter mFilter2;
    eFilter mFakieFilter;
    eFilter mMirrorFilter;
    float mDefaultValue;
    float mStartingValue;
    const Util::FastString<36> mFilteredIntent;
    Anim::Curve mBlendFunction;
    const bool mHasRamp;
    const float mRampTime;
    const float mBlendRising;
    const float mBlendFalling;
    const bool mHasBlendOut;
    const float mBlendOut;
    const bool mHasClampVel;
    const float mClampVel;
    const bool mHasClampAcc;
    const float mClampAcc;

public:
    // 0x83043DF8
    FilterMotionGraphIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mIntent(attr.GetString("intent")), mScale(1.0f), mFilter1(FILTER_NONE),
          mFilter2(FILTER_NONE), mFakieFilter(FILTER_NONE), mMirrorFilter(FILTER_NONE),
          mDefaultValue(attr.GetFloat("defaultValue", 0.0f)), mStartingValue(attr.GetFloat("startingValue", 0.0f)),
          mFilteredIntent(attr.GetString("filteredIntent")), mHasRamp(attr.HasAttribute("rampTime")),
          mRampTime(attr.GetFloat("rampTime", 1.0f)), mBlendRising(attr.GetFloat("blendRising", attr.GetFloat("blend", 1.0f))),
          mBlendFalling(attr.GetFloat("blendFalling", attr.GetFloat("blend", 1.0f))), mHasBlendOut(attr.HasAttribute("blendOut")),
          mBlendOut(attr.GetFloat("blendOut", 1.0f)), mHasClampVel(attr.HasAttribute("clampVel")),
          mClampVel(attr.GetFloat("clampVel", 0.0f)), mHasClampAcc(attr.HasAttribute("clampAcc")),
          mClampAcc(attr.GetFloat("clampAcc", 0.0f))
    {
#line 3907
        XCORE_ASSERT(attr.HasAttribute("intent") && attr.HasAttribute("filteredIntent") && ( (attr.HasAttribute("blend")) || (attr.HasAttribute("blendRising") && attr.HasAttribute("blendFalling")) ));
        // The ramp blends in from 0 to 1 over the ramp time.
        mBlendFunction.Insert(0.0f, 0.0f);
        mBlendFunction.Insert(mRampTime, 1.0f);
        mScale = attr.GetFloat("scale", 1.0f);
        mFilter1 = ParseFilter(attr.GetString("filter", "none"));
        if (attr.HasAttribute("filter1"))
            mFilter1 = ParseFilter(attr.GetString("filter1", "none"));
        mFilter2 = ParseFilter(attr.GetString("filter2", "none"));
        mFakieFilter = ParseFilter(attr.GetString("fakieFilter", "none"));
        mMirrorFilter = ParseFilter(attr.GetString("mirrorFilter", "none"));
    }

    // 0x83085648
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mTime = 0.0f;
        data->mLastVal = mStartingValue;
        data->mLastDelta = 0.0f;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->GetFilteredMotionGraphIntents()[mFilteredIntent] = mStartingValue;
    }

    // 0x83085700
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mTime += context.GetController()->GetDeltaTime();
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&motionGraph))
        {
            float intent = 0.0f;
            float value;
            float blend;
            if (motionGraph->GetMotionGraphIntents().HasIntent(mIntent, intent))
            {
                value = ApplyFilters(context, mScale * intent);
                blend = value < data->mLastVal ? mBlendFalling : mBlendRising;
                if (mHasRamp)
                    blend = mBlendFunction.Get(data->mTime) * blend;
            }
            else
            {
                value = ApplyFilters(context, mDefaultValue * mScale);
                if (mHasBlendOut)
                    blend = mBlendOut;
                else
                    blend = value < data->mLastVal ? mBlendFalling : mBlendRising;
            }

            const float lastVal = data->mLastVal;
            float delta = (1.0f - blend) * lastVal + blend * value - lastVal;
            if (mHasClampAcc)
                delta = rw::math::fpu::Clamp(delta, data->mLastDelta - mClampAcc, data->mLastDelta + mClampAcc);
            if (mHasClampVel)
                delta = rw::math::fpu::Clamp(delta, -mClampVel, mClampVel);
            const float filtered = delta + lastVal;
            data->mLastDelta = delta;
            data->mLastVal = delta + lastVal;
            skaterMotionGraph->GetFilteredMotionGraphIntents()[mFilteredIntent] = filtered;
        }
    }

    // 0x83048B20
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->GetFilteredMotionGraphIntents().erase(mFilteredIntent);
    }

    // 0x830488F8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    /**
      \brief Applies the filters to a value.
      \param context  The skater's state graph context.
      \param value    The value.
      \return         The filtered value (unchanged without the skater animation interface).
    */
    // 0x830484F0
    float ApplyFilters(StateGraph::Context &context, float value) const
    {
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
        {
            value = ApplyFilter(ApplyFilter(value, mFilter1), mFilter2);
            if (skaterAnim->GetIsRidingFakie())
                value = ApplyFilter(value, mFakieFilter);
            if (skaterAnim->GetIsMirrored())
                value = ApplyFilter(value, mMirrorFilter);
        }
        return value;
    }
};

static cVarFloatRef kSlowMotionScale("Animation_Slowdown", "kSlowMotionScale", "Slow Motion On Trick Scale", 1.0, 0.0, 2.0, NULL);

/// The collection key of the default slowmotion_controller attributes ("default").
#define SLOWMOTION_CONTROLLER_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/// Slows the simulation down during a trick (not in a network game): the frame rate follows slowmotion_controller's
/// timescale of the progress through the jump (time in the state over the time to take-off plus the first
/// predicted air time), scaled by kSlowMotionScale between 60 and fps_at_scale_one; back to 60 when it ends.
class SlowMotionController : public StateGraph::Behaviour
{
public:
    /// Per-context state: the time in slow motion, the first predicted air time, the time before take-off and
    /// whether the skater was in the air.
    class Data : public StateGraph::Instance
    {
    public:
        float mTimeInSlowMotion;
        float mFirstLookAtTimeInAir;
        float mTimeBeforeInAir;
        bool mWasInAir;

        // 0x83048C40
        Data() : mWasInAir(false), mTimeInSlowMotion(0.0f), mTimeBeforeInAir(0.0f), mFirstLookAtTimeInAir(1.0f)
        {
        }

        // 0x83048CB8
        virtual void GetSyncLog(Sk8::SyncLog &log) const
        {
            log.AddToken(MakeTableToken(log, "SlowMotionController", TableSyncToken::PUSH));
            DoCRC(log, mTimeInSlowMotion);
            log.AddToken(MakeValueToken(log, "mTimeInSlowMotion", mTimeInSlowMotion));
            DoCRC(log, mFirstLookAtTimeInAir);
            log.AddToken(MakeValueToken(log, "mFirstLookAtTimeInAir", mFirstLookAtTimeInAir));
            DoCRC(log, mTimeBeforeInAir);
            log.AddToken(MakeValueToken(log, "mTimeBeforeInAir", mTimeBeforeInAir));
            DoCRC(log, mWasInAir);
            log.AddToken(MakeValueToken(log, "mWasInAir", mWasInAir));
            log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
        }
    };

private:
    Attrib::Gen::slowmotion_controller mAttribs;

public:
    // 0x83048B98
    SlowMotionController(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAttribs(SLOWMOTION_CONTROLLER_COLLECTION_DEFAULT, 0)
    {
    }

    // 0x830490C8
    virtual void Begin(StateGraph::Context &context) const
    {
        if (!TheSimulation::Get().IsNetworkGame())
        {
            Data *data = context.GetInstance<Data>();
            data->mTimeInSlowMotion = 0.0f;
            data->mWasInAir = false;
            data->mTimeBeforeInAir = 0.0f;
            const float slowMotionScale = kSlowMotionScale;
            const float timeScale = mAttribs.timescale().Evaluate(0.0f);
            cMsgSetSimRate msg(1.0f / ((mAttribs.fps_at_scale_one() - 60.0f) * (timeScale * slowMotionScale) + 60.0f), 1);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }
    }

    // 0x83049268
    virtual void Update(StateGraph::Context &context) const
    {
        if (!TheSimulation::Get().IsNetworkGame())
        {
            // Without an entity (a camera graph) the camera's actor.
            const Entity *entity = context.GetEntity();
            if (entity == NULL)
                entity = context.GetGameCameraController()->GetActor();
            const Physics::IPhysical *physical;
            if (entity->QueryInterface(&physical))
            {
                Data *data = context.GetInstance<Data>();
                const float dt = context.GetController()->GetDeltaTime();
                float jumpProgress = 0.1f;
                data->mTimeInSlowMotion += dt;
                const Physics::PhysOut *physOut = physical->GetPhysOut();
                if (GetPhysOutVar(physOut, Air, TrajCollisionTime) <= 0.0f)
                {
                    if (!data->mWasInAir)
                        data->mTimeBeforeInAir += dt;
                }
                else
                {
                    if (!data->mWasInAir)
                    {
                        data->mFirstLookAtTimeInAir = GetPhysOutVar(physOut, Air, TrajCollisionTime);
                        data->mWasInAir = true;
                    }
                    jumpProgress = data->mTimeInSlowMotion / (data->mTimeBeforeInAir + data->mFirstLookAtTimeInAir);
                }
                const float slowMotionScale = kSlowMotionScale;
                const float timeScale = mAttribs.timescale().Evaluate(jumpProgress);
                cMsgSetSimRate msg(1.0f / ((mAttribs.fps_at_scale_one() - 60.0f) * (timeScale * slowMotionScale) + 60.0f), 1);
                TheSimulation::Get().GetBroadcaster().SendMsg(msg);
            }
        }
    }

    // 0x830494E8
    virtual void End(StateGraph::Context &context) const
    {
        cMsgSetSimRate msg(1.0f / 60.0f, 0);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    // 0x830495D0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Decides whether the skater rides fakie: on the ground (not in a trick) or in a 50-50 or 5-0 grind, once the
/// skateboard rolls backwards faster than "highSpeedThreshold", or slower than "lowSpeedThreshold" for
/// "timeSlowlyRollingBackwardsThreshold"; never within "timeFromTeleportThreshold" of a teleport.
class UpdateRidingFakie : public StateGraph::Behaviour
{
public:
    /// Per-context state: how long the skateboard has rolled slowly backwards and the time since the teleport.
    class Data : public StateGraph::Instance
    {
    public:
        float mTimeSlowlyRollingBackwards;
        float mTimeFromTeleport;

        // 0x83049980
        Data() : mTimeSlowlyRollingBackwards(0.0f), mTimeFromTeleport(0.0f)
        {
        }
    };

private:
    const float mHighSpeedThreshold;
    const float mLowSpeedThreshold;
    const float mTimeSlowlyRollingBackwardsThreshold;
    const float mTimeFromTeleportThreshold;

public:
    // 0x83049838
    UpdateRidingFakie(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mHighSpeedThreshold(attr.GetFloat("highSpeedThreshold", -1.0f)),
          mLowSpeedThreshold(attr.GetFloat("lowSpeedThreshold", -0.5f)),
          mTimeSlowlyRollingBackwardsThreshold(attr.GetFloat("timeSlowlyRollingBackwardsThreshold", 0.2f)),
          mTimeFromTeleportThreshold(attr.GetFloat("timeFromTeleportThreshold", 3.0f))
    {
    }

    // 0x830499E0
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Skater::ISkaterAnim *skaterAnim;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (!context.GetEntity()->QueryInterface(&physical) || !context.GetEntity()->QueryInterface(&skaterAnim)
            || !context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return;

        const Physics::PhysOut *physOut = physical->GetPhysOut();
        bool teleportOver = false;
        const float dt = context.GetController()->GetDeltaTime();
        const Physics::eFilteredPhysicsState physicsState = GetPhysOutVar(physOut, Filtered, FilteredPhysicsState);
        if (physicsState == Physics::FILTERED_PHYSICS_STATE_TELEPORT)
        {
            data->mTimeFromTeleport = 0.0f;
        }
        else
        {
            teleportOver = data->mTimeFromTeleport > mTimeFromTeleportThreshold;
            data->mTimeFromTeleport += dt;
        }
        bool canRideFakie = physicsState == Physics::FILTERED_PHYSICS_STATE_GROUND && !skaterMotionGraph->IsDoingTrick();
        if (!canRideFakie && physicsState == Physics::FILTERED_PHYSICS_STATE_GRIND)
        {
            const Physics::eGrindType grindType = GetPhysOutVar(physical->GetPhysOut(), Filtered, GrindType);
            if (grindType == Physics::GRIND_TYPE_5050 || grindType == Physics::GRIND_TYPE_5_O)
                canRideFakie = true;
        }

        if (!teleportOver)
        {
            skaterAnim->SetIsRidingFakie(false);
            data->mTimeSlowlyRollingBackwards = 0.0f;
            return;
        }
        const float speed = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed);
        if (!canRideFakie)
        {
            data->mTimeSlowlyRollingBackwards = 0.0f;
            return;
        }
        if (speed < mHighSpeedThreshold)
        {
            data->mTimeSlowlyRollingBackwards = 0.0f;
            skaterAnim->SetIsRidingFakie(true);
            return;
        }
        if (speed >= mLowSpeedThreshold)
        {
            data->mTimeSlowlyRollingBackwards = 0.0f;
        }
        else
        {
            data->mTimeSlowlyRollingBackwards += dt;
            if (data->mTimeSlowlyRollingBackwards > mTimeSlowlyRollingBackwardsThreshold)
            {
                skaterAnim->SetIsRidingFakie(true);
                return;
            }
        }
        skaterAnim->SetIsRidingFakie(false);
    }

    // 0x83049CE0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Tells the skater animation that the weight is on the nose while the state runs.
class UpdateIsWeightOnNose : public StateGraph::Behaviour
{
public:
    // 0x83049EE8
    UpdateIsWeightOnNose(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83049F38
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            skaterAnim->SetIsWeightOnNose(true);
    }

    // 0x83049F98
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            skaterAnim->SetIsWeightOnNose(false);
    }

    // 0x83049FF8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Resets the skater to his spawn stance when the state begins.
class ResetToGivenStance : public StateGraph::Behaviour
{
public:
    // 0x8304A098
    ResetToGivenStance(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8304A0E8
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            skaterAnim->ResetToSpawnStance();
    }

    // 0x8304A148
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/**
  \brief The physics skeleton's animation state of its name.
  \param s  FOLLOW_ANIMATION_DATA, FORCE_PHYSICS_SKATEBOARD or FORCE_ANIM_SKATEBOARD.
  \return   The state (asserts on any other name and returns FOLLOW_ANIMATION_DATA).
*/
// 0x82FE58E8
Physics::Skeleton::PhysicsAnimationState ParsePhysAnimationState(const char *s)
{
    if (!rw::core::stdc::StringCompare(s, "FOLLOW_ANIMATION_DATA"))
        return Physics::Skeleton::FOLLOW_ANIMATION_DATA;
    if (!rw::core::stdc::StringCompare(s, "FORCE_PHYSICS_SKATEBOARD"))
        return Physics::Skeleton::FORCE_PHYSICS_SKATEBOARD;
    if (!rw::core::stdc::StringCompare(s, "FORCE_ANIM_SKATEBOARD"))
        return Physics::Skeleton::FORCE_ANIM_SKATEBOARD;
#line 4379
    XCORE_ASSERT(0);
    return Physics::Skeleton::FOLLOW_ANIMATION_DATA;
}

/// Sets the physics skeleton's animation state to "force" (default FOLLOW_ANIMATION_DATA) when the state begins.
class ForcePhysics : public StateGraph::Behaviour
{
    const Sk8::Physics::Skeleton::PhysicsAnimationState mForce;

public:
    // 0x8304A1E8
    ForcePhysics(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mForce(ParsePhysAnimationState(attr.GetString("force", "FOLLOW_ANIMATION_DATA")))
    {
    }

    // 0x8304A290
    virtual void Begin(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            Physics::Skeleton *skeleton = physical->GetSkeleton();
            if (skeleton != NULL)
                skeleton->SetPhysicsAnimState(mForce);
        }
    }

    // 0x8304A310
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Drives the power slide state of the skater motion graph on the ground: a slide may start on a new slide
/// start intent with a rising slide intent above anim_motion_power_slide's slide_speed_threshold, and should end
/// once well into it when its intent is gone, the speed has dropped or the physics stopped sliding for a while
/// (not_sliding_threshold / not_sliding_time_thresh of the ground heading).
class PowerSliding : public StateGraph::Behaviour
{
public:
    /// Per-context state: how long the physics has not slid, the last slide intents and slide start intents, and
    /// whether the skater was on the ground.
    class Data : public StateGraph::Instance
    {
    public:
        float mTimeNotSliding;
        float mLastRightSlide;
        float mLastLeftSlide;
        unsigned int mLastRightSlideStart : 1;
        unsigned int mLastLeftSlideStart : 1;
        unsigned int mIsOnGround : 1;

        // 0x8304A460
        Data()
            : mTimeNotSliding(0.0f), mLastRightSlide(0.0f), mLastLeftSlide(0.0f), mLastRightSlideStart(0),
              mLastLeftSlideStart(0), mIsOnGround(0)
        {
        }
    };

    // 0x8304A3B0
    PowerSliding(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8304A708
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        Physics::IPhysical *physical;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&physical)
            && context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateWrite();
            const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
            float rightSlide = 0.0f;
            const bool hasRightSlide = motionGraphIntents.HasIntent(Skater::RightSlideIntent, rightSlide);
            float leftSlide = 0.0f;
            const bool hasLeftSlide = motionGraphIntents.HasIntent(Skater::LeftSlideIntent, leftSlide);
            const bool onGround = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_GROUND;
            if (onGround && !data->mIsOnGround)
            {
                data->mTimeNotSliding = 0.0f;
                data->mLastRightSlide = rightSlide;
                data->mLastLeftSlide = leftSlide;
                data->mLastRightSlideStart = 0;
                data->mLastLeftSlideStart = 0;
            }
            data->mIsOnGround = onGround;
            if (!onGround)
                return;

            // A slide starts on a new start intent while its slide intent grows (right positive, left negative).
            const float speed = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardSurfaceSpeed);
            const float speedThreshold = TheGlobalAttributeCollection::Get().anim_motion_power_slide->slide_speed_threshold();
            const bool fastEnough = speed > speedThreshold;
            const bool rightSlideStart = motionGraphIntents.HasIntent(Skater::RightSlideStartIntent);
            const bool rightRising = data->mLastRightSlide < rightSlide;
            slidingState.mRightSlideState.mCanStartSlide = fastEnough && rightSlideStart && !data->mLastRightSlideStart && rightRising;
            data->mLastRightSlide = rightSlide;
            data->mLastRightSlideStart = rightSlideStart;
            const bool leftSlideStart = motionGraphIntents.HasIntent(Skater::LeftSlideStartIntent);
            const bool leftRising = data->mLastLeftSlide > leftSlide;
            slidingState.mLeftSlideState.mCanStartSlide = fastEnough && leftSlideStart && !data->mLastLeftSlideStart && leftRising;
            data->mLastLeftSlide = leftSlide;
            data->mLastLeftSlideStart = leftSlideStart;
            if (kbSlideDebugDisplay)
            {
                TheDebugOverlay::Get().DrawText2D(700, 500, xcore::tRGBA::kGreen, true, "Right Slide: %s %s %s %f",
                                                  slidingState.mRightSlideState.mCanStartSlide ? "start" : "",
                                                  slidingState.mRightSlideState.mShouldLeaveSlide ? "leave" : "",
                                                  hasRightSlide ? "found" : "", rightSlide);
                TheDebugOverlay::Get().DrawText2D(700, 520, xcore::tRGBA::kGreen, true, "Left Slide: %s %s %s %f",
                                                  slidingState.mLeftSlideState.mCanStartSlide ? "start" : "",
                                                  slidingState.mLeftSlideState.mShouldLeaveSlide ? "leave" : "",
                                                  hasLeftSlide ? "found" : "", leftSlide);
            }

            // The physics slides while its slide speed (less when heading along the ground) passes the threshold.
            const float groundHeadingCosine = skaterMotionGraph->GetGroundHeadingCosine(context);
            const float physSlide = TheGlobalAttributeCollection::Get().anim_motion_power_slide->slide_speed_factor().Evaluate(speed)
                                  * (1.0f - fabsf(groundHeadingCosine));
            const float notSlidingThreshold = TheGlobalAttributeCollection::Get().anim_motion_power_slide->not_sliding_threshold().Evaluate(groundHeadingCosine);
            const float notSlidingTimeThreshold = TheGlobalAttributeCollection::Get().anim_motion_power_slide->not_sliding_time_thresh().Evaluate(groundHeadingCosine);
            data->mTimeNotSliding = physSlide >= notSlidingThreshold ? 0.0f : context.GetController()->GetDeltaTime() + data->mTimeNotSliding;
            const bool notSliding = data->mTimeNotSliding > notSlidingTimeThreshold;
            const float wellIntoSlideTime = TheGlobalAttributeCollection::Get().anim_motion_power_slide->well_into_slide_time();
            slidingState.mRightSlideState.mTimeSliding += context.GetController()->GetDeltaTime();
            slidingState.mLeftSlideState.mTimeSliding += context.GetController()->GetDeltaTime();
            slidingState.mRightSlideState.mShouldLeaveSlide = slidingState.mRightSlideState.mTimeSliding > wellIntoSlideTime
                                                            && (!hasRightSlide || speed <= speedThreshold || notSliding);
            slidingState.mLeftSlideState.mShouldLeaveSlide = slidingState.mLeftSlideState.mTimeSliding > wellIntoSlideTime
                                                           && (!hasLeftSlide || speed <= speedThreshold || notSliding);
            if (kbSlideDebugDisplay)
            {
                TheDebugOverlay::Get().DrawText2D(700, 540, xcore::tRGBA::kGreen, true, "Speed: %f | %f", speed, speedThreshold);
                TheDebugOverlay::Get().DrawText2D(700, 560, xcore::tRGBA::kGreen, true, "PhysSlide: %f | %f", physSlide, notSlidingThreshold);
                TheDebugOverlay::Get().DrawText2D(700, 580, xcore::tRGBA::kGreen, true, "TimeNotSliding: %f | %f", data->mTimeNotSliding,
                                                  notSlidingTimeThreshold);
            }
        }
    }

    // 0x8304A4F0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// A power slide on the side "right" (default true; the other one when it started riding fakie): sets the
/// motion graph attributes "slide" (the slide intent, at least slide_min_entry until well into the slide; folded
/// back from fakie) and "turn" (slide_turn_value, signed by the side).
class CreateSlide : public StateGraph::Behaviour
{
    const bool mRight;

public:
    // 0x8304AF88
    CreateSlide(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRight(attr.GetBool("right", true))
    {
    }

    // 0x8304B0C0
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateWrite();
            const bool fromFakie = skaterAnim->GetIsRidingFakie();
            slidingState.mLeftSlideState.mTimeSliding = 0.0f;
            slidingState.mRightSlideState.mTimeSliding = 0.0f;
            slidingState.mFromFakie = fromFakie;
        }
    }

    // 0x8304B248
    virtual void Update(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
            Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateWrite();
            const Attrib::Gen::anim_motion *slideAttributes = TheGlobalAttributeCollection::Get().anim_motion_power_slide;
            const bool fromFakie = slidingState.mFromFakie;
            const float minEntry = slideAttributes->slide_min_entry();
            const float wellIntoSlideTime = slideAttributes->well_into_slide_time();
            float turn = slideAttributes->slide_turn_value();
            bool right = mRight;
            if (fromFakie)
                right = !right;
            float slide = 0.0f;
            if (right)
            {
                const bool wellIntoSlide = slidingState.mRightSlideState.mTimeSliding > wellIntoSlideTime;
                motionGraphIntents.HasIntent(Skater::RightSlideIntent, slide);
                if (!wellIntoSlide)
                    slide = rw::math::fpu::Max(minEntry, slide);
            }
            else
            {
                const bool wellIntoSlide = slidingState.mLeftSlideState.mTimeSliding > wellIntoSlideTime;
                motionGraphIntents.HasIntent(Skater::LeftSlideIntent, slide);
                if (!wellIntoSlide)
                    slide = rw::math::fpu::Min(-minEntry, slide);
                turn = -turn;
            }
            if (fromFakie)
            {
                // From fakie the slide runs the other way round and folds back above half.
                turn = -turn;
                slide = -slide;
                float magnitude = fabsf(slide);
                if (magnitude > 0.5f)
                    magnitude = 1.0f - magnitude;
                slide = slide >= 0.0f ? magnitude : -magnitude;
            }
            skaterMotionGraph->AddMgAttribute(Util::FastString<30>("slide"), slide);
            skaterMotionGraph->AddMgAttribute(Util::FastString<30>("turn"), turn);
        }
    }

    // 0x8304B1A8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the animation attribute "decel" of a power slide: anim_motion_power_slide's slide_speed_to_lean of the
/// deck's speed across the ground (in the ground's plane), smoothed by slide_smooth.
class PowerSlideDecel : public StateGraph::Behaviour
{
public:
    /// Per-context state: the deceleration strength and its debug graph.
    class Data : public StateGraph::Instance
    {
    public:
        float mStrength;
        Sk8::util::DebugGraphSignal mDebugSignal1;

        // 0x8304C510
        Data() : mStrength(0.0f), mDebugSignal1(300, 200, 250, 200, 3)
        {
        }
    };

private:
    const bool mRight;

public:
    // 0x8304C450
    PowerSlideDecel(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRight(attr.GetBool("right", true))
    {
    }

    // 0x8304C5C0
    virtual void Begin(StateGraph::Context &context) const
    {
        context.GetInstance<Data>()->mStrength = 0.0f;
    }

    // 0x8304C778
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&animatable)
            && context.GetEntity()->QueryInterface(&skaterAnim) && context.GetEntity()->QueryInterface(&motionGraph)
            && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            const rw::math::vpu::Vector3 deckVelocity = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, DeckVelocity);
            rw::math::vpu::Vector3 groundVelocity = rw::math::vpu::TransformVector(deckVelocity,
                                                                                   rw::math::vpu::InverseOrthonormal(GetPhysOutVar(physical->GetPhysOut(), Ground, GroundTransform)));
            groundVelocity.SetY(0.0f);
            const float speed = rw::math::vpu::Magnitude(groundVelocity);
            const float decel = TheGlobalAttributeCollection::Get().anim_motion_power_slide->slide_speed_to_lean().Evaluate(speed);
            const Attrib::Gen::anim_motion *smoothAttributes = TheGlobalAttributeCollection::Get().anim_motion_power_slide;
            data->mStrength = (1.0f - smoothAttributes->slide_smooth()) * data->mStrength + smoothAttributes->slide_smooth() * decel;
            if (kbSlideDebugDisplay)
            {
                data->mDebugSignal1.Update(data->mStrength);
                data->mDebugSignal1.Draw();
                TheDebugOverlay::Get().DrawText2DOutlined(500, 500, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "%f : %f", decel, data->mStrength);
            }
            animatable->AddSettableAtt(Util::FastString<30>("decel"), data->mStrength, false);
        }
    }

    // 0x8304C638
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Sets the animation attribute "slidespin" of a power slide when it begins: anim_motion_power_slide's
/// slide_phys_to_anim_spin of the ground heading cosine, negated.
class PowerSlideSpin : public StateGraph::Behaviour
{
public:
    // 0x8304D358
    PowerSlideSpin(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8304D3E0
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (!context.GetEntity()->QueryInterface(&animatable) || !context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return;
        const float groundHeadingCosine = skaterMotionGraph->GetGroundHeadingCosine(context);
        const float spin = TheGlobalAttributeCollection::Get().anim_motion_power_slide->slide_phys_to_anim_spin().Evaluate(groundHeadingCosine);
        if (kbSlideDebugDisplay)
            TheDebugOverlay::Get().DrawText2DOutlined(500, 520, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "Spin: %f : %f", groundHeadingCosine, spin);
        animatable->AddSettableAtt(Util::FastString<30>("slidespin"), -spin, false);
    }

    // 0x8304D3B8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// While in a power slide, a negative manual intent sets the motion graph attribute "balance".
class PowerSlideManualAtt : public StateGraph::Behaviour
{
public:
    // 0x8304DDE0
    PowerSlideManualAtt(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8304DED0
    virtual void Update(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (!context.GetEntity()->QueryInterface(&motionGraph) || !context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return;
        float val;
        if (!motionGraph->GetMotionGraphIntents().HasIntent(Skater::ManualIntent, val) || val >= 0.0f)
            return;
        skaterMotionGraph->AddMgAttribute(Util::FastString<30>("balance"), val);
    }

    // 0x8304DE30
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Tells the skater motion graph that the skater is in a state where a power slide may start while it runs.
class InCandidateSlidingState : public StateGraph::Behaviour
{
public:
    // 0x8304E778
    InCandidateSlidingState(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8304E7C8
    virtual void Begin(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->GetSlidingStateWrite().mInCandidateSlidingState = 1;
    }

    // 0x8304E838
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->GetSlidingStateWrite().mInCandidateSlidingState = 0;
    }

    // 0x8304E8A8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

// Turning: a quickness that overrides the physics' one when not negative, and the clean-up of the lean when the
// fakie flag flips (the lean moves to the target for kFakieFramesToUseTarget frames, then blends back).
static cVarFloatRef kQuickness("Animation_Skater", "kQuickness", "Quickness", -0.01f, -0.01f, 1.0, NULL);
static cVarFloatRef kFakieFramesToUseTarget("Animation_Skater_FakieLeanCleanUp", "kFakieFramesToUseTarget", "Frames to move to target", 30.0, 1.0, 60.0, NULL);
static cVarFloatRef kFakieMoveToTargetSpeed("Animation_Skater_FakieLeanCleanUp", "kFakieMoveToTargetSpeed", "Speed to move towards target", 0.015f, 0.01f, 1.0, NULL);
static cVarFloatRef kFakieFramesToBlendToCurrent("Animation_Skater_FakieLeanCleanUp", "kFakieFramesToBlendToCurrent", "Frames we will blend back towards current", 10.0, 1.0, 30.0, NULL);

/// Sets the turning animation attributes ("angleName", "dirName", "quicknessName", "holdingName", "speedName",
/// defaults angle, dir, quickness, holding, speedtuck) from the physics' animation output (mirrored for a mirrored
/// skater): the lean blends in (anim_carving_default) with a clamped change and is cleaned up after the fakie flag
/// flips; in a power slide (the slide state machine) the lean is full to the slide's side and the motion graph
/// attributes "turn" and "slide" are set.
class SetTurning : public StateGraph::Behaviour
{
public:
    /// Per-context state: the time the lean has blended, the last lean, the fakie flag and the frames since it
    /// flipped, the cleaned-up lean and the slide state.
    class Data : public StateGraph::Instance
    {
    public:
        /// The power slide the skater is in.
        enum eSlideState
        {
            SLIDE_LEFT = 0,
            SLIDE_RIGHT = 1,
            SLIDE_NONE = 2,
        };

        float mTimeLean;
        float mLastLean;
        bool mIsFakie;
        float mFramesSinceFakieFlipped;
        float mFakieCleanedLean;
        SetTurning::Data::eSlideState mSlideState;

        // 0x830516D8
        Data()
            : mIsFakie(false), mTimeLean(0.0f), mLastLean(0.0f), mSlideState(SLIDE_NONE), mFakieCleanedLean(0.0f),
              mFramesSinceFakieFlipped(kFakieFramesToBlendToCurrent + kFakieFramesToUseTarget)
        {
        }
    };

private:
    const Util::FastString<30> mAngleAttributeName;
    const Util::FastString<30> mDirectionAttributeName;
    const Util::FastString<30> mQuicknessAttributeName;
    const Util::FastString<30> mHoldingAttributeName;
    const Util::FastString<30> mSpeedAttributeName;

public:
    // 0x8304E948
    SetTurning(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAngleAttributeName(attr.GetString("angleName", "angle")),
          mDirectionAttributeName(attr.GetString("dirName", "dir")), mQuicknessAttributeName(attr.GetString("quicknessName", "quickness")),
          mHoldingAttributeName(attr.GetString("holdingName", "holding")), mSpeedAttributeName(attr.GetString("speedName", "speedtuck"))
    {
    }

    // 0x83051780
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mTimeLean = 0.0f;
        data->mIsFakie = false;
        data->mLastLean = 0.0f;
        data->mSlideState = Data::SLIDE_NONE;
        data->mFakieCleanedLean = 0.0f;
        data->mFramesSinceFakieFlipped = kFakieFramesToBlendToCurrent + kFakieFramesToUseTarget;
        Physics::IPhysical *physical;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            data->mIsFakie = skaterAnim->GetIsRidingFakie();
            data->mFakieCleanedLean = -GetPhysOutVar(physical->GetPhysOut(), Animation, AnimationTurn);
            if (skaterAnim->GetIsMirrored())
                data->mFakieCleanedLean *= -1.0f;
        }
    }

    // 0x83051B48
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (!context.GetEntity()->QueryInterface(&physical) || !context.GetEntity()->QueryInterface(&animatable)
            || !context.GetEntity()->QueryInterface(&skaterAnim) || !context.GetEntity()->QueryInterface(&motionGraph)
            || !context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return;

        const bool ridingFakie = skaterAnim->GetIsRidingFakie();
        const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        float lean = -GetPhysOutVar(physical->GetPhysOut(), Animation, AnimationTurn);
        float targetLean = -GetPhysOutVar(physical->GetPhysOut(), Animation, AnimationTargetLean);
        float quickness = GetPhysOutVar(physical->GetPhysOut(), Animation, AnimationLeanQuickness);
        float direction = -GetPhysOutVar(physical->GetPhysOut(), Animation, AnimationLeanDirection);
        const float holding = GetPhysOutVar(physical->GetPhysOut(), Animation, AnimationHolding);
        if (skaterAnim->GetIsMirrored())
        {
            lean *= -1.0f;
            targetLean *= -1.0f;
            direction *= -1.0f;
        }

        // After the fakie flag flips the lean moves towards the target lean, then blends back to the physics' one.
        if (data->mIsFakie != ridingFakie)
            data->mFramesSinceFakieFlipped = 0.0f;
        else
            data->mFramesSinceFakieFlipped += 1.0f;
        data->mIsFakie = ridingFakie;
        const float framesSinceFakieFlipped = data->mFramesSinceFakieFlipped;
        const bool cleaningUp = framesSinceFakieFlipped < kFakieFramesToUseTarget + kFakieFramesToBlendToCurrent;
        const bool blendingBack = framesSinceFakieFlipped > kFakieFramesToUseTarget;
        float cleanedLean = lean;
        if (cleaningUp)
            cleanedLean = rw::math::fpu::Clamp(targetLean, data->mFakieCleanedLean - kFakieMoveToTargetSpeed,
                                               data->mFakieCleanedLean + kFakieMoveToTargetSpeed);
        if (blendingBack && cleaningUp)
        {
            const float blend = rw::math::fpu::Clamp((data->mFramesSinceFakieFlipped - kFakieFramesToUseTarget) / kFakieFramesToBlendToCurrent,
                                                     0.0f, 1.0f);
            cleanedLean = (1.0f - blend) * cleanedLean + blend * lean;
        }
        if (cleaningUp)
            lean = cleanedLean;
        data->mFakieCleanedLean = cleanedLean;

        // The power slide state machine; a grab slide starts a slide at once (and keeps its timing).
        Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateWrite();
        Data::eSlideState slideState = data->mSlideState;
        const bool rightGrabSlide = slidingState.mRightSlideState.mGrabSlide;
        const bool leftGrabSlide = slidingState.mLeftSlideState.mGrabSlide;
        slidingState.mRightSlideState.mGrabSlide = 0;
        slidingState.mLeftSlideState.mGrabSlide = 0;
        if (data->mSlideState == Data::SLIDE_NONE)
        {
            const bool startRight = slidingState.mInCandidateSlidingState
                                 && (slidingState.mRightSlideState.mCanStartSlide || rightGrabSlide);
            const bool startLeft = slidingState.mInCandidateSlidingState
                                && (slidingState.mLeftSlideState.mCanStartSlide || leftGrabSlide);
            if (startRight || startLeft)
            {
                if (!rightGrabSlide && !leftGrabSlide)
                {
                    slidingState.mLeftSlideState.mTimeSliding = 0.0f;
                    slidingState.mRightSlideState.mTimeSliding = 0.0f;
                    slidingState.mFromFakie = ridingFakie;
                }
                if (startRight)
                {
                    slideState = Data::SLIDE_RIGHT;
                    if (kbSlideDebugDisplay)
                        TheDebugOverlay::Get().DrawText2D(700, 400, xcore::tRGBA::kWhite, false, "None > Right");
                }
                else if (startLeft)
                {
                    slideState = Data::SLIDE_LEFT;
                    if (kbSlideDebugDisplay)
                        TheDebugOverlay::Get().DrawText2D(700, 400, xcore::tRGBA::kWhite, false, "None > Left");
                }
            }
            else if (kbSlideDebugDisplay)
            {
                TheDebugOverlay::Get().DrawText2D(700, 400, xcore::tRGBA::kWhite, false, "None > None");
            }
        }
        else if (data->mSlideState == Data::SLIDE_RIGHT
                 && (!slidingState.mInCandidateSlidingState || slidingState.mRightSlideState.mShouldLeaveSlide))
        {
            slideState = Data::SLIDE_NONE;
            if (kbSlideDebugDisplay)
                TheDebugOverlay::Get().DrawText2D(700, 400, xcore::tRGBA::kWhite, false, "Right > None");
        }
        else if (data->mSlideState == Data::SLIDE_LEFT
                 && (!slidingState.mInCandidateSlidingState || slidingState.mLeftSlideState.mShouldLeaveSlide))
        {
            slideState = Data::SLIDE_NONE;
            if (kbSlideDebugDisplay)
                TheDebugOverlay::Get().DrawText2D(700, 400, xcore::tRGBA::kWhite, false, "Left > None");
        }

        // In a slide the lean is full to its side (the other way round from fakie).
        if (slideState == Data::SLIDE_RIGHT || slideState == Data::SLIDE_LEFT)
        {
            if (slideState == Data::SLIDE_RIGHT)
                lean = skaterAnim->GetIsMirrored() ? -1.0f : 1.0f;
            else
                lean = skaterAnim->GetIsMirrored() ? 1.0f : -1.0f;
            if (slidingState.mFromFakie)
                lean = -lean;
        }
        if (slideState != data->mSlideState)
            data->mTimeLean = 0.0f;
        data->mSlideState = slideState;

        // The lean blends in over the time since the slide state changed, with a clamped change per update.
        const float blendIn = TheGlobalAttributeCollection::Get().anim_carving_default->blend_lean_in().Evaluate(data->mTimeLean);
        const float blendedLean = (1.0f - blendIn) * data->mLastLean + blendIn * lean;
        const float maxLeanChange = TheGlobalAttributeCollection::Get().anim_carving_default->clamp_curr_lean();
        float speedTuck = 0.0f;
        const float lastLean = data->mLastLean;
        data->mTimeLean += context.GetController()->GetDeltaTime();
        data->mLastLean = rw::math::fpu::Clamp(blendedLean, lastLean - maxLeanChange, lastLean + maxLeanChange);
        const float speed = fabsf(GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardZSpeed));
        const float speedTuckStart = TheGlobalAttributeCollection::Get().anim_carving_default->speed_tuck_start();
        if (speed > speedTuckStart)
            speedTuck = TheGlobalAttributeCollection::Get().anim_carving_default->speed_tuck().Evaluate(speed - speedTuckStart);
        animatable->AddSettableAtt(mAngleAttributeName, data->mLastLean, false);
        animatable->AddSettableAtt(mDirectionAttributeName, direction, false);
        if (kQuickness >= 0.0f)
            quickness = kQuickness;
        animatable->AddSettableAtt(mQuicknessAttributeName, quickness, false);
        animatable->AddSettableAtt(mSpeedAttributeName, speedTuck, false);
        animatable->AddSettableAtt(mHoldingAttributeName, holding, false);

        const float turnValue = TheGlobalAttributeCollection::Get().anim_motion_power_slide->slide_turn_value();
        switch (data->mSlideState)
        {
        case Data::SLIDE_LEFT:
        {
            skaterMotionGraph->AddMgAttribute(Util::FastString<30>("turn"), slidingState.mFromFakie ? turnValue : -turnValue);
            float slide = 0.0f;
            motionGraphIntents.HasIntent(Skater::LeftSlideIntent, slide);
            slidingState.AdjustSlideForFakie(slide);
            skaterMotionGraph->AddMgAttribute(Util::FastString<30>("slide"), slide);
            if (kbSlideDebugDisplay)
                TheDebugOverlay::Get().DrawText2D(700, 420, xcore::tRGBA::kWhite, false, "Turn: %f Slide: %f", -turnValue, slide);
            break;
        }
        case Data::SLIDE_RIGHT:
        {
            skaterMotionGraph->AddMgAttribute(Util::FastString<30>("turn"), slidingState.mFromFakie ? -turnValue : turnValue);
            float slide = 0.0f;
            motionGraphIntents.HasIntent(Skater::RightSlideIntent, slide);
            slidingState.AdjustSlideForFakie(slide);
            skaterMotionGraph->AddMgAttribute(Util::FastString<30>("slide"), slide);
            if (kbSlideDebugDisplay)
                TheDebugOverlay::Get().DrawText2D(700, 420, xcore::tRGBA::kWhite, false, "Turn: %f Slide: %f", turnValue, slide);
            break;
        }
        default:
        {
            // Out of a slide the motion graph's fakie turn intent turns.
            float fakieTurn = 0.0f;
            if (motionGraphIntents.HasIntent(Util::FastString<36>("fakieturn"), fakieTurn))
                skaterMotionGraph->AddMgAttribute(Util::FastString<30>("turn"), fakieTurn);
            if (kbSlideDebugDisplay)
                TheDebugOverlay::Get().DrawText2D(700, 420, xcore::tRGBA::kWhite, false, "Turn: %f Slide: %f", fakieTurn, 0.0f);
            break;
        }
        }
    }

    // 0x83051900
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Where PlayAnimation takes the value of an attribute parameter from: the last animation, an intent or a filtered intent.
enum AttributeParamType
{
    FROM_LAST_ANIM = 0,
    FROM_INTENT = 1,
    FROM_FILTERED_INTENT = 2,
};

/// One entry of PlayAnimation's mIntentAttrList (72 bytes): UpdateAttributes sets the animation attribute from
/// the last animation, an intent or a filtered intent (mType), under its own name or mRename, optionally normalized.
struct AttributeParam
{
    AttributeParamType mType;
    Util::FastString<36> mIntent;
    Util::FastString<30> mAttribute;
    Util::FastString<30> mRename;
    bool mNormalize;

    // 0x83058D50
    AttributeParam() : mType(FROM_INTENT), mIntent(nullStringName), mRename(nullStringName), mNormalize(false)
    {
    }
};

/**
  \brief Sets an animation attribute to a motion graph intent's value when the intent is present.
  \param context     The skater's state graph context.
  \param IntentName  The motion graph intent.
  \param toName      The animation attribute.
  \param normalize   Passed on to AddSettableAtt.
*/
// 0x83055880
void UpdateIntentAttrRename(StateGraph::Context &context, const Util::FastString<36> &IntentName, const Util::FastString<30> &toName, bool normalize)
{
    Anim::IAnimatable *animatable;
    IMotionGraph *motionGraph;
    if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&motionGraph))
    {
        float intentVal;
        if (motionGraph->GetMotionGraphIntents().HasIntent(IntentName, intentVal))
            animatable->AddSettableAtt(toName, intentVal, normalize);
    }
}

/**
  \brief Sets the animation attributes of attribute parameters.
  \param mIntentAttrList      The parameters.
  \param context              The skater's state graph context.
  \param updateFromLastAnim   Whether to set the parameters that come from the last animation too.
*/
// 0x83055958
void UpdateAttributes(const eastl::vector<AttributeParam, eastl::allocator> &mIntentAttrList, StateGraph::Context &context, bool updateFromLastAnim)
{
    Anim::IAnimatable *animatable;
    Skater::ISkaterMotionGraph *skaterMotionGraph;
    if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
    {
        for (eastl::vector<AttributeParam, eastl::allocator>::const_iterator param = mIntentAttrList.begin(); param != mIntentAttrList.end(); ++param)
        {
            switch (param->mType)
            {
            case FROM_LAST_ANIM:
                if (updateFromLastAnim)
                {
                    Anim::AnimTree::Attribute attribute;
                    if (animatable->GetTreeAttr(param->mAttribute, attribute))
                    {
                        switch (attribute.GetType())
                        {
                        case Anim::AnimTree::ATT_REAL:
                        case Anim::AnimTree::ATT_UNSUPPORTED:
                        {
                            const Util::FastString<30> name = param->mRename != nullStringName ? param->mRename : param->mAttribute;
                            animatable->AddSettableAtt(name, attribute.AsReal(), false);
                            break;
                        }
                        case Anim::AnimTree::ATT_VECTOR:
                        case Anim::AnimTree::ATT_CONTACT:
                            break;
                        default:
#line 5164
                            XCORE_ASSERT(0);
                            break;
                        }
                    }
                }
                break;
            case FROM_INTENT:
            {
                Util::FastString<30> name = param->mIntent;
                if (param->mRename != nullStringName)
                    name = param->mRename;
                UpdateIntentAttrRename(context, param->mIntent, name, param->mNormalize);
                break;
            }
            case FROM_FILTERED_INTENT:
            {
                float val;
                if (skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(param->mIntent, val))
                {
                    Util::FastString<30> name = param->mIntent;
                    if (param->mRename != nullStringName)
                        name = param->mRename;
                    animatable->AddSettableAtt(name, val, param->mNormalize);
                }
                break;
            }
            default:
#line 5185
                XCORE_ASSERT(0);
                break;
            }
        }
    }
}

typedef SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> > TheJuiceSkateSimManager;

/// Plays the animation "anim" ("switchAnim" when riding switch, "mirrorAnim" when mirrored; rig_Tpose with Juice's
/// T-pose) at "playBackSpeed" by play, blend (default), sequence or channel blend ("transType", "time",
/// "blendWithCurrentFrame", "transitionUnder", "useChannelFromWeights"; a pending transition override of the motion
/// graph replaces them); a missing animation is printed and KeepDefaultAnim plays. The attribute parameters
/// (AddParam) are set when it begins and on each later update.
class PlayAnimation : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the next update is the first one.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;

        // 0x83058518
        Data() : mFirstUpdate(true)
        {
        }
    };

private:
    Anim::TransitionParams mTransitionParams;
    Util::FastString<36> mAnimName;
    Util::FastString<36> mSwitchAnimName;
    Util::FastString<36> mMirrorAnimName;
    float mPlayBackSpeed;
    eastl::vector<AttributeParam, eastl::allocator> mIntentAttrList;
    unsigned int mHasSwitchAnim : 1;
    unsigned int mHasMirrorAnim : 1;

public:
    // 0x83055F48
    PlayAnimation(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mPlayBackSpeed(1.0f), mHasSwitchAnim(0), mHasMirrorAnim(0)
    {
        mTransitionParams.mTransType = Anim::TRANS_TYPE_BLEND;
        if (attr.HasAttribute("transType"))
        {
            const char *transType = attr.GetString("transType");
            if (!rw::core::stdc::StringCompare(transType, "play"))
                mTransitionParams.mTransType = Anim::TRANS_TYPE_PLAY;
            else if (!rw::core::stdc::StringCompare(transType, "sequence"))
                mTransitionParams.mTransType = Anim::TRANS_TYPE_SEQUENCE;
            else if (!rw::core::stdc::StringCompare(transType, "channelblend"))
                mTransitionParams.mTransType = Anim::TRANS_TYPE_CHANNELBLEND;
        }
#line 5238
        XCORE_ASSERT(attr.HasAttribute("anim"));
        mAnimName = Util::FastString<36>(attr.GetString("anim"));
        mHasSwitchAnim = attr.HasAttribute("switchAnim");
        mSwitchAnimName = mHasSwitchAnim ? Util::FastString<36>(attr.GetString("switchAnim")) : mAnimName;
        mHasMirrorAnim = attr.HasAttribute("mirrorAnim");
        mMirrorAnimName = mHasMirrorAnim ? Util::FastString<36>(attr.GetString("mirrorAnim")) : mAnimName;
        mPlayBackSpeed = attr.GetFloat("playBackSpeed", 1.0f);
        mTransitionParams.mBlendLength = attr.GetFloat("time", 0.2f);
        mTransitionParams.mBlendWithCurrentFrame = attr.GetBool("blendWithCurrentFrame", false);
        mTransitionParams.mTransPlacement = attr.GetBool("transitionUnder", false) ? Anim::UNDER : Anim::OVER;
        mTransitionParams.mUseChannelFromWeights = attr.GetBool("useChannelFromWeights", false);
    }

    // 0x83058F18
    virtual void Begin(StateGraph::Context &context) const
    {
        context.GetInstance<Data>()->mFirstUpdate = true;
        const Util::FastString<36> defaultAnimName = mAnimName;
        const Util::FastString<36> switchAnimName = mSwitchAnimName;
        const Util::FastString<36> mirrorAnimName = mMirrorAnimName;
        Anim::IAnimatable *animatable;
        Skater::ISkaterAnim *skaterAnim;
        IMotionGraph *motionGraph;
        if (!context.GetEntity()->QueryInterface(&animatable) || !context.GetEntity()->QueryInterface(&skaterAnim)
            || !context.GetEntity()->QueryInterface(&motionGraph))
            return;

        UpdateAttributes(mIntentAttrList, context, true);
        animatable->SetConstructionAttr(Util::FastString<30>("ProSkater"), skaterAnim->GetSelectedProSkater());

        // A pending transition override of the motion graph replaces the behaviour's transition (once).
        Anim::TransitionParams transParams = mTransitionParams;
        const Anim::TransitionParams &overide = motionGraph->GetNextAnimTransOveride();
        if (overide.mTransType != Anim::TRANS_TYPE_DEFAULT)
            transParams = overide;
        motionGraph->ClearNextAnimTransOveride();

        Util::FastString<36> animName = defaultAnimName;
        if (mHasSwitchAnim && skaterAnim->GetIsSwitch())
            animName = switchAnimName;
        if (mHasMirrorAnim && skaterAnim->GetIsMirrored())
            animName = mirrorAnimName;
        if (TheJuiceSkateSimManager::Get().GetEnableTPose())
        {
            transParams.mTransType = Anim::TRANS_TYPE_PLAY;
            animName = Util::FastString<36>("rig_Tpose");
        }

        bool played = false;
        switch (transParams.mTransType)
        {
        case Anim::TRANS_TYPE_PLAY:
            played = animatable->PlayAnim(animName, mPlayBackSpeed, 0.0f);
            break;
        case Anim::TRANS_TYPE_BLEND:
            played = animatable->TransitionBlendAnim(animName, transParams.mBlendLength, mPlayBackSpeed, 0.0f,
                                                     transParams.mBlendWithCurrentFrame, transParams.mTransPlacement);
            break;
        case Anim::TRANS_TYPE_CHANNELBLEND:
            played = animatable->TransitionChannelBlendAnim(animName, transParams.mBlendLength, mPlayBackSpeed, 0.0f,
                                                            transParams.mBlendWithCurrentFrame, transParams.mTransPlacement,
                                                            transParams.mUseChannelFromWeights);
            break;
        case Anim::TRANS_TYPE_SEQUENCE:
            played = animatable->SequenceAnim(animName, mPlayBackSpeed, 0.0f, transParams.mTransPlacement);
            break;
        default:
#line 5333
            XCORE_ASSERT(0);
            break;
        }
        if (!played)
        {
            char name[Util::FastString<36>::MAX_SIZE];
            animName.ToUpperString(name);
#line 5341
            XCORE_PRINT("Anim", "Couldn't find animation: %s\n", name);
#line 5343
            XCORE_ASSERT_MSG(animatable->PlayAnim(Util::FastString<36>("KeepDefaultAnim"), 1.0f, 0.0f), "Couldn't find KeepDefaultAnim\n");
        }
    }

    // 0x8305B250
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        if (!data->mFirstUpdate)
            UpdateAttributes(mIntentAttrList, context, false);
        data->mFirstUpdate = false;
    }

    /**
      \brief Adds an attribute parameter: "from" intent ("intent", "normalize"), lastAnim ("attribute") or
             filteredIntent ("filteredIntent", "normalize"), renamed to "rename".
      \param attr  The parameter's attributes.
    */
    // 0x83085960
    virtual void AddParam(IAttributeMap &attr)
    {
        AttributeParam param;
#line 5363
        XCORE_ASSERT(attr.HasAttribute("from"));
        const char *from = attr.GetString("from");
        if (!rw::core::stdc::StringCompare(from, "intent"))
        {
#line 5367
            XCORE_ASSERT(attr.HasAttribute("intent"));
            param.mType = FROM_INTENT;
            param.mIntent = attr.GetString("intent");
            param.mNormalize = attr.GetBool("normalize", false);
        }
        else if (!rw::core::stdc::StringCompare(from, "lastAnim"))
        {
#line 5374
            XCORE_ASSERT(attr.HasAttribute("attribute"));
            param.mType = FROM_LAST_ANIM;
            param.mAttribute = attr.GetString("attribute");
        }
        else
        {
#line 5380
            XCORE_ASSERT(!rw::core::stdc::StringCompare(from, "filteredIntent"));
            XCORE_ASSERT(attr.HasAttribute("filteredIntent"));
            param.mType = FROM_FILTERED_INTENT;
            param.mIntent = attr.GetString("filteredIntent");
            param.mNormalize = attr.GetBool("normalize", false);
        }
        if (attr.HasAttribute("rename"))
            param.mRename = attr.GetString("rename");
        else
            param.mRename = nullStringName;
        mIntentAttrList.push_back(param);
    }

    // 0x83058630
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Sets the motion graph attribute "attr" to the motion graph intent "intent" on each update while the intent is
/// present.
class AttachIntent : public StateGraph::Behaviour
{
    const Util::FastString<36> mIntent;
    const Util::FastString<30> mMGAttr;

public:
    // 0x8305B2B0
    AttachIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mIntent(attr.GetString("intent", "0")), mMGAttr(attr.GetString("attr", "0"))
    {
    }

    // 0x8305C788
    virtual void Update(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            float val;
            if (motionGraph->GetMotionGraphIntents().HasIntent(mIntent, val))
                skaterMotionGraph->AddMgAttribute(mMGAttr, val);
        }
    }

    // 0x8305C6E8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the construction attribute "Trick" to "trick" while the state runs; removes it at the end only when the
/// animation tree has the attribute "defaultcyc".
class SetTrickAttr : public StateGraph::Behaviour
{
    const Util::FastString<30> mTrick;

public:
    // 0x8305C858
    SetTrickAttr(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mTrick(attr.GetString("trick", NULL))
    {
#line 5467
        XCORE_ASSERT_MSG(attr.HasAttribute("trick"), "SetConstructionAttr - Needs both value and key arguments");
    }

    // 0x8305D230
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
            animatable->SetConstructionAttr(Util::FastString<30>("Trick"), mTrick);
    }

    // 0x8305DA60
    virtual void End(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        if (!context.GetEntity()->QueryInterface(&animatable))
            return;
        Anim::AnimTree::Attribute attribute;
        if (animatable->GetTreeAttr(Util::FastString<30>("defaultcyc"), attribute))
            animatable->RemoveConstructionAttr(Util::FastString<30>("Trick"));
    }

    // 0x8305D208
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Removes the construction attribute "Trick" when the state ends.
class ClearTrickAttr : public StateGraph::Behaviour
{
public:
    // 0x8305EB00
    ClearTrickAttr(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x8305EB78
    virtual void End(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
            animatable->RemoveConstructionAttr(Util::FastString<30>("Trick"));
    }

    // 0x8305EB50
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Sets the animation attribute "as" to the filtered motion graph intent "intent" on each update while the intent
/// is present.
class AttachFilteredIntent : public StateGraph::Behaviour
{
    const Util::FastString<36> mIntent;
    const Util::FastString<30> mAttribute;

public:
    // 0x8305F410
    AttachFilteredIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mIntent(attr.GetString("intent")), mAttribute(attr.GetString("as"))
    {
    }

    // 0x830608D0
    virtual void Update(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&animatable) && context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            float val;
            if (skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mIntent, val))
                animatable->AddSettableAtt(mAttribute, val, false);
        }
    }

    // 0x83060830
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Debug: draws the state's path and its time in the state on each update ("when" update) or when it ends
/// ("when" end, the default).
class PrintTimeInState : public StateGraph::Behaviour
{
    const Util::FastString<30> mWhen;

public:
    // 0x83060998
    PrintTimeInState(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mWhen(attr.GetString("when", "end"))
    {
    }

    // 0x83061450
    virtual void Update(StateGraph::Context &context) const
    {
        if (mWhen == Util::FastString<30>("update"))
            PrintTime(context);
    }

    // 0x83061698
    virtual void End(StateGraph::Context &context) const
    {
        if (mWhen == Util::FastString<30>("end"))
            PrintTime(context);
    }

    // 0x83061310
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }

private:
    /**
      \brief Draws the state's path and its time in the state.
      \param context  The state graph context.
    */
    // 0x83061320
    void PrintTime(StateGraph::Context &context) const
    {
        const StateGraph::State *state = GetParentState();
        const float timeInState = context.GetController()->GetTimeInState(state);
        TheDebugOverlay::Get().DrawText2D(500, 500, xcore::tRGBA::kGreen, false, "TimeInState: %s - %f", state->GetPath(), timeInState);
    }
};

/// Debug: draws the animation attribute "attribute" at "x", "y" (default 200, 200) on each update.
class PrintAnimAttribute : public StateGraph::Behaviour
{
    Util::FastString<30> mAttributeName;
    char mStr[31];
    int mX;
    int mY;

public:
    // 0x83061F50
    PrintAnimAttribute(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAttributeName(attr.GetString("attribute")), mX((int)attr.GetFloat("x", 200.0f)),
          mY((int)attr.GetFloat("y", 200.0f))
    {
#line 5639
        XCORE_ASSERT(attr.HasAttribute("attribute"));
        mAttributeName.ToUpperString(mStr);
    }

    // 0x83062C50
    virtual void Update(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        if (context.GetEntity()->QueryInterface(&animatable))
        {
            Anim::AnimTree::Attribute attribute;
            if (animatable->GetTreeAttr(mAttributeName, attribute))
            {
                switch (attribute.GetType())
                {
                case Anim::AnimTree::ATT_REAL:
                case Anim::AnimTree::ATT_UNSUPPORTED:
                case Anim::AnimTree::ATT_CONTACT:
                    TheDebugOverlay::Get().DrawText2D(mX, mY, xcore::tRGBA::kGreen, false, "Attribute: %s - %f", mStr, attribute.AsReal());
                    break;
                default:
#line 5663
                    XCORE_ASSERT(0);
                    break;
                }
            }
        }
    }

    // 0x83062C40
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Debug: draws the filtered motion graph intent "intent" at "x", "y" (default 200, 200) on each update.
class PrintFilteredIntent : public StateGraph::Behaviour
{
    Util::FastString<36> mIntentName;
    char mStr[31];
    const int mX;
    const int mY;

public:
    // 0x83062E70
    PrintFilteredIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mIntentName(attr.GetString("intent")), mX((int)attr.GetFloat("x", 200.0f)),
          mY((int)attr.GetFloat("y", 200.0f))
    {
#line 5693
        XCORE_ASSERT(attr.HasAttribute("intent"));
        // A FastString<36> decodes to 37 characters: this overruns mStr into mX (binary bug, kept).
        mIntentName.ToUpperString(mStr);
    }

    // 0x83063E68
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            float val;
            if (skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(mIntentName, val))
                TheDebugOverlay::Get().DrawText2D(mX, mY, xcore::tRGBA::kGreen, true, "FilteredIntent: %s - %f", mStr, val);
        }
    }

    // 0x83063DC8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

static cVarBoolRef kUseAutoPump("Controller", "kUseAutoPump", "Enable AutoPump", true, NULL);

/// Drives the crouch: the animation attribute "crouchName" (the height of the centre of mass between
/// anim_motion_crouching's crouching_min_height and crouching_max_height of the speed) follows the crouch intents
/// (crouch, hard turn crouch, a negative manual in a power slide), the auto pump and the physics' compressions
/// (absorption, ground normal, deck angle), with a clamped velocity and acceleration. The auto pump state machine
/// crouches on a new auto pump intent and pumps (the motion graph attribute of a new auto pump) once crouched
/// enough with pump potential.
class Crouching : public StateGraph::Behaviour
{
public:
    /// Per-context state: the smoothed skateboard vertical speed, the crouch input, crouch and its change, the
    /// pumping mode, the auto pump state and its inputs, and two debug graphs.
    class Data : public StateGraph::Instance
    {
    public:
        /// The auto pump state machine.
        enum AutoPumpState
        {
            IDLE = 0,
            CROUCHING = 1,
            STANDING = 2,
            PUMPING = 3,
        };

        float mSkateboardYSpeed;
        float mLastCrouchInput;
        float mLastCrouch;
        float mLastCrouchDelta;
        bool mPumpingMode;
        float mAutoPumpTrigger;
        Crouching::Data::AutoPumpState mAutoPumpState;
        float mAutoPumpTimeCrouching;
        float mLastAutoPumpIntentAngle;
        float mLastAutoPumpIntentMag;
        float mLastPumpPotential;
        Sk8::util::DebugGraphSignal mDebugSignal1;
        Sk8::util::DebugGraphSignal mDebugSignal2;

        // 0x83064BF0
        Data()
            : mPumpingMode(false), mAutoPumpState(IDLE), mSkateboardYSpeed(0.0f), mLastCrouchInput(0.0f), mLastCrouch(0.0f),
              mLastCrouchDelta(0.0f), mAutoPumpTrigger(0.0f), mAutoPumpTimeCrouching(0.0f), mLastAutoPumpIntentAngle(0.0f),
              mLastAutoPumpIntentMag(0.0f), mLastPumpPotential(0.0f), mDebugSignal1(300, 200, 250, 200, 3),
              mDebugSignal2(300, 420, 250, 200, 3)
        {
        }

        /**
          \brief The name of the auto pump state, for the debug display.
          \return  IDLE, CROUCHING, STANDING, PUMPING or NONE.
        */
        // 0x83064970
        const char *GetAutoPumpStateString() const
        {
            switch (mAutoPumpState)
            {
            case IDLE:
                return "IDLE";
            case CROUCHING:
                return "CROUCHING";
            case STANDING:
                return "STANDING";
            case PUMPING:
                return "PUMPING";
            default:
                return "NONE";
            }
        }
    };

private:
    const Util::FastString<30> mCrouchAttributeName;

public:
    // 0x83063F88
    Crouching(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mCrouchAttributeName(attr.GetString("crouchName"))
    {
#line 5800
        XCORE_ASSERT(attr.HasAttribute("crouchName"));
    }

    // 0x83064F60
    virtual void Begin(StateGraph::Context &context) const
    {
        Initialize(context);
    }

    // 0x83065128
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Physics::IPhysical *physical;
        IMotionGraph *motionGraph;
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (!context.GetEntity()->QueryInterface(&physical) || !context.GetEntity()->QueryInterface(&motionGraph)
            || !context.GetEntity()->QueryInterface(&skaterMotionGraph))
            return;

        // The absorption of the physics' compressions: up while crouched, down with the skateboard's vertical
        // speed, and from the ground normal.
        const float upForce = -TheGlobalAttributeCollection::Get().anim_motion_crouching->absorption_upforce().Evaluate(1.0f - data->mLastCrouch);
        const float absorptionCompression = -GetPhysOutVar(physical->GetPhysOut(), Skeleton, AbsorptionCompression);
        float absorptionForce = rw::math::fpu::Clamp(absorptionCompression / TheGlobalAttributeCollection::Get().anim_motion_crouching->absorption_maxforce(),
                                                     -1.0f, 1.0f);
        const rw::math::vpu::Vector3 deckVelocity = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, DeckVelocity);
        data->mSkateboardYSpeed = data->mSkateboardYSpeed + (float)deckVelocity.GetY();
        data->mSkateboardYSpeed = TheGlobalAttributeCollection::Get().anim_motion_crouching->absorption_skateboard_damping() * data->mSkateboardYSpeed;
        bool negativeAbsorption = false;
        if (data->mSkateboardYSpeed < 0.0f)
        {
            negativeAbsorption = true;
            absorptionForce = -absorptionForce;
        }
        const float groundNormalCompression = -GetPhysOutVar(physical->GetPhysOut(), Skeleton, GroundNormalCompression);
        float totalAbsorptionForce = absorptionForce;
        const float groundAbsorptionForce = rw::math::fpu::Clamp(groundNormalCompression / TheGlobalAttributeCollection::Get().anim_motion_crouching->absorption_ground_maxforce(),
                                                                 -1.0f, 1.0f);
        if (absorptionForce < 0.0f)
        {
            if (groundAbsorptionForce > 0.0f)
                totalAbsorptionForce = groundAbsorptionForce + absorptionForce;
        }
        else
        {
            totalAbsorptionForce = rw::math::fpu::Max(absorptionForce, groundAbsorptionForce);
        }
        if (totalAbsorptionForce < 0.0f)
        {
            if (totalAbsorptionForce >= upForce)
                totalAbsorptionForce = upForce;
        }
        else
        {
            totalAbsorptionForce = totalAbsorptionForce + upForce;
        }

        // A new auto pump intent: the intent turns from below to above its start magnitude within the angle region.
        const float lastIntentAngle = data->mLastAutoPumpIntentAngle;
        const float lastIntentMag = data->mLastAutoPumpIntentMag;
        const float minCrouch = GetPhysOutVar(physical->GetPhysOut(), Skeleton, GroundNormalMinCrouch);
        const Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        float intentValue = 0.0f;
        motionGraphIntents.HasIntent(Skater::AutoPumpAngleIntent, intentValue);
        const float intentAngle = intentValue;
        data->mLastAutoPumpIntentAngle = intentValue;
        intentValue = 0.0f;
        motionGraphIntents.HasIntent(Skater::AutoPumpMagIntent, intentValue);
        const float intentMag = intentValue;
        data->mLastAutoPumpIntentMag = intentValue;
        const float angleRegion = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_intent_angle_region();
        const float magStart = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_intent_mag_start();
        const bool wasBelowStart = fabsf(lastIntentAngle) < angleRegion && lastIntentMag < magStart;
        const bool isAboveStart = fabsf(intentAngle) < angleRegion && intentMag > magStart;
        const bool newAutoPumpIntent = wasBelowStart && isAboveStart;
        if (TheGlobalAttributeCollection::Get().anim_motion_auto_pump->show_auto_pump_debug())
        {
            TheDebugOverlay::Get().DrawText2D(600, 300, xcore::tRGBA::kRed, false, "Angle: %f (%f) Mag: %f (%f)", intentAngle, angleRegion, intentMag, magStart);
            if (newAutoPumpIntent)
                TheDebugOverlay::Get().DrawText2D(600, 320, xcore::tRGBA::kRed, false, "New Auto Pump Intent");
        }

        const float pumpPotential = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, PumpPotential);
        const Attrib::Gen::anim_motion *blendAttributes = TheGlobalAttributeCollection::Get().anim_motion_auto_pump;
        data->mLastPumpPotential = (1.0f - blendAttributes->auto_pump_potential_blend()) * data->mLastPumpPotential
                                 + blendAttributes->auto_pump_potential_blend() * pumpPotential;
        const bool hasPumpPotential = data->mLastPumpPotential >= TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_potential_thresh();
        if (TheGlobalAttributeCollection::Get().anim_motion_auto_pump->show_auto_pump_debug())
        {
            data->mDebugSignal1.Update(data->mLastPumpPotential);
            data->mDebugSignal1.Draw();
            data->mDebugSignal2.Update(hasPumpPotential ? 1.0f : 0.0f);
            data->mDebugSignal2.Draw();
            TheDebugOverlay::Get().DrawText2D(600, 340, xcore::tRGBA::kRed, false, hasPumpPotential ? "Has Pump Potential" : "No Pump Potential");
        }
        if (TheGlobalAttributeCollection::Get().anim_motion_auto_pump->show_auto_pump_debug())
            TheDebugOverlay::Get().DrawText2D(600, 440, xcore::tRGBA::kRed, false, "Last State: %s", data->GetAutoPumpStateString());

        // The auto pump state machine.
        if (newAutoPumpIntent)
        {
            data->mAutoPumpTimeCrouching = 0.0f;
            data->mAutoPumpState = Data::CROUCHING;
        }
        const float crouchTime = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_crouch_time();
        const bool crouchTimedOut = data->mAutoPumpTimeCrouching > crouchTime;
        if (data->mAutoPumpState == Data::CROUCHING && crouchTimedOut)
            data->mAutoPumpState = Data::STANDING;
        const float sufficientCrouch = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_sufficient_crouch();
        const bool hasSufficientCrouch = data->mLastCrouch > sufficientCrouch;
        if ((data->mAutoPumpState == Data::CROUCHING || data->mAutoPumpState == Data::STANDING) && hasSufficientCrouch && hasPumpPotential)
        {
            data->mAutoPumpState = Data::PUMPING;
            skaterMotionGraph->AddMgAttribute(NewAutoPumpAtt, 1.0f);
        }
        const float standingThreshold = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_standing_thresh() + minCrouch;
        const bool isFullyStanding = data->mLastCrouch <= standingThreshold;
        if ((data->mAutoPumpState == Data::STANDING || data->mAutoPumpState == Data::PUMPING) && isFullyStanding)
            data->mAutoPumpState = Data::IDLE;
        if (TheGlobalAttributeCollection::Get().anim_motion_auto_pump->show_auto_pump_debug())
        {
            TheDebugOverlay::Get().DrawText2D(600, 380, xcore::tRGBA::kRed, false, "Time Crouching: %f (%f) %s", data->mAutoPumpTimeCrouching, crouchTime,
                                              crouchTimedOut ? "Crouch Has Timed Out" : "");
            TheDebugOverlay::Get().DrawText2D(600, 400, xcore::tRGBA::kRed, false, "Crouching: %f (%f) %s", data->mLastCrouch, sufficientCrouch,
                                              hasSufficientCrouch ? "Has Sufficient Crouch For Pump" : "");
            TheDebugOverlay::Get().DrawText2D(600, 420, xcore::tRGBA::kRed, false, "Standing: %f (%f) %s", data->mLastCrouch, standingThreshold,
                                              isFullyStanding ? "Is Fully Standing" : "");
            TheDebugOverlay::Get().DrawText2D(600, 460, xcore::tRGBA::kRed, false, "New State: %s", data->GetAutoPumpStateString());
        }
        switch (data->mAutoPumpState)
        {
        case Data::IDLE:
            data->mAutoPumpTrigger = 0.0f;
            break;
        case Data::CROUCHING:
        {
            const float maxCrouch = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_max_crouch();
            const float crouchSpeed = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_crouch_speed();
            const float maxTimeCrouching = TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_crouch_time() + 1.0f;
            data->mAutoPumpTrigger = rw::math::fpu::Min(maxCrouch, data->mAutoPumpTrigger + crouchSpeed);
            data->mAutoPumpTimeCrouching += context.GetController()->GetDeltaTime();
            data->mAutoPumpTimeCrouching = rw::math::fpu::Min(maxTimeCrouching, data->mAutoPumpTimeCrouching);
            break;
        }
        case Data::STANDING:
            data->mAutoPumpTrigger = rw::math::fpu::Max(0.0f, data->mAutoPumpTrigger - TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_rise_speed());
            break;
        case Data::PUMPING:
            data->mAutoPumpTrigger = rw::math::fpu::Max(0.0f, data->mAutoPumpTrigger - TheGlobalAttributeCollection::Get().anim_motion_auto_pump->auto_pump_pump_speed());
            break;
        }
        if (TheGlobalAttributeCollection::Get().anim_motion_auto_pump->show_auto_pump_debug())
            TheDebugOverlay::Get().DrawText2D(600, 480, xcore::tRGBA::kRed, false, "AutoPump: %f", data->mAutoPumpTrigger);

        // The crouch input: the crouch intent (or the hard turn crouch, out of a power slide; a negative manual in a
        // power slide crouches at least 0.4), or the auto pump.
        const float autoPump = data->mAutoPumpTrigger;
        float crouch = 0.0f;
        IMotionGraph *crouchMotionGraph;
        context.GetEntity()->QueryInterface(&crouchMotionGraph);
#line 6033
        XCORE_ASSERT_MSG(crouchMotionGraph, "There should be an motion graph interface and an animatable");
        const Intents &crouchIntents = crouchMotionGraph->GetMotionGraphIntents();
        crouchIntents.HasIntent(Skater::CrouchIntent, crouch);
        float crouchInput;
        if (skaterMotionGraph->IsPowerSliding())
        {
            crouchInput = crouch;
        }
        else
        {
            float hardTurnCrouch = 0.0f;
            crouchIntents.HasIntent(Skater::HardTurnCrouchIntent, hardTurnCrouch);
            crouchInput = rw::math::fpu::Max(crouch, hardTurnCrouch);
        }
        float manual = 0.0f;
        const bool hasManual = crouchIntents.HasIntent(Skater::ManualIntent, manual);
        if (skaterMotionGraph->IsPowerSliding() && hasManual && manual < 0.0f)
            crouchInput = rw::math::fpu::Max(crouchInput, 0.4f);
        const float autoPumpInput = kUseAutoPump ? autoPump : 0.0f;
        const float blendInput = rw::math::fpu::Clamp(TheGlobalAttributeCollection::Get().anim_motion_crouching->crouch_blend_input(), 0.0f, 1.0f);
        data->mLastCrouchInput = rw::math::fpu::Max(crouchInput, autoPumpInput) * blendInput + (1.0f - blendInput) * data->mLastCrouchInput;
        float smoothedCrouchInput = data->mLastCrouchInput;

        // Pumping mode follows the input (at most crouch_max_delta down per update); otherwise the absorption.
        float crouchDelta = TheGlobalAttributeCollection::Get().anim_motion_crouching->absorption_factor() * totalAbsorptionForce;
        if (crouchInput > 0.0f || autoPump > 0.0f || (data->mPumpingMode && data->mLastCrouch > minCrouch))
        {
            const float lastCrouch = data->mLastCrouch;
            data->mPumpingMode = true;
            smoothedCrouchInput = rw::math::fpu::Clamp(smoothedCrouchInput, minCrouch, 1.0f);
            totalAbsorptionForce = smoothedCrouchInput - lastCrouch;
            crouchDelta = rw::math::fpu::Max(totalAbsorptionForce, -TheGlobalAttributeCollection::Get().anim_motion_crouching->crouch_max_delta());
        }
        else
        {
            data->mPumpingMode = false;
        }

        // The change is limited by the pump speed graph and its own change by crouch_max_delta_delta.
        const Attrib::Gen::anim_motion *downAttributes = TheGlobalAttributeCollection::Get().anim_motion_crouching;
        const float maxDown = -(downAttributes->pump_maxspeed_yaxis()
                                * TheGlobalAttributeCollection::Get().anim_motion_crouching->pump_maxspeed().Evaluate(1.0f - data->mLastCrouch));
        const Attrib::Gen::anim_motion *upAttributes = TheGlobalAttributeCollection::Get().anim_motion_crouching;
        const float maxUp = upAttributes->pump_maxspeed_yaxis() * TheGlobalAttributeCollection::Get().anim_motion_crouching->pump_maxspeed().Evaluate(data->mLastCrouch);
        crouchDelta = rw::math::fpu::Clamp(crouchDelta, maxDown, maxUp);
        const float minDelta = data->mLastCrouchDelta - TheGlobalAttributeCollection::Get().anim_motion_crouching->crouch_max_delta_delta();
        const Attrib::Gen::anim_motion *deltaAttributes = TheGlobalAttributeCollection::Get().anim_motion_crouching;
        const float lastCrouch = data->mLastCrouch;
        const float maxDelta = deltaAttributes->crouch_max_delta_delta() + data->mLastCrouchDelta;
        data->mLastCrouchDelta = rw::math::fpu::Clamp(crouchDelta, minDelta, maxDelta);
        data->mLastCrouch = data->mLastCrouchDelta + lastCrouch;
        data->mLastCrouch = rw::math::fpu::Clamp(data->mLastCrouch, minCrouch, 1.0f);
        const float deckAngleCompression = GetPhysOutVar(physical->GetPhysOut(), Skeleton, DeckAngleCompression);
        const Attrib::Gen::anim_motion *deckAttributes = TheGlobalAttributeCollection::Get().anim_motion_crouching;
        if (deckAttributes->MaxCrouchFromDeckAngle() * deckAngleCompression > data->mLastCrouch)
            data->mLastCrouch = deckAttributes->MaxCrouchFromDeckAngle() * deckAngleCompression;

        // The crouch lowers the height of the centre of mass from the speed's maximum to the minimum.
        const float standRatio = rw::math::fpu::Clamp(1.0f - TheGlobalAttributeCollection::Get().anim_motion_crouching->crouch_max_ratio() * data->mLastCrouch,
                                                      0.0f, 1.0f);
        const float speed = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardSurfaceSpeed);
        const float maxHeight = TheGlobalAttributeCollection::Get().anim_motion_crouching->crouching_max_height().Evaluate(speed);
        const Attrib::Gen::anim_motion *heightAttributes = TheGlobalAttributeCollection::Get().anim_motion_crouching;
        const float height = standRatio * (maxHeight - heightAttributes->crouching_min_height()) + heightAttributes->crouching_min_height();
        Anim::IAnimatable *animatable;
        context.GetEntity()->QueryInterface(&animatable);
#line 6118
        XCORE_ASSERT_MSG(animatable, "There should be an motion graph interface and an animatable");
        animatable->AddSettableAtt(mCrouchAttributeName, height, false);

        if (TheGlobalAttributeCollection::Get().anim_motion_crouching->CrouchingDebugDisplay())
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            overlay.DrawText2D(600, 586, xcore::tRGBA::kRed, false, " rawCrouchInput = %f : smoothedCrouchInput = %f", crouchInput, smoothedCrouchInput);
            overlay.DrawText2D(600, 598, xcore::tRGBA::kRed, false, data->mPumpingMode ? " mPumpingMode = true" : " mPumpingMode = false");
            overlay.DrawText2D(600, 610, xcore::tRGBA::kRed, false, " upforce =%f", upForce);
            if (negativeAbsorption)
                overlay.DrawText2D(600, 622, xcore::tRGBA::kRed, false, "(-ve) absorpforce =%f", absorptionForce);
            else
                overlay.DrawText2D(600, 622, xcore::tRGBA::kRed, false, " absorptionforce =%f", absorptionForce);
            overlay.DrawText2D(600, 634, xcore::tRGBA::kRed, false, " groundAbsorptionforce =%f", groundAbsorptionForce);
            overlay.DrawText2D(600, 646, xcore::tRGBA::kRed, false, " totalAbsorptionForce =%f", totalAbsorptionForce);
            overlay.DrawText2D(600, 658, xcore::tRGBA::kRed, false, " mLastCrouch = %f", data->mLastCrouch);
            overlay.DrawText2D(600, 670, xcore::tRGBA::kRed, false, " minDelta=%f, maxDelta=%f", minDelta, maxDelta);
            overlay.DrawText2D(600, 682, xcore::tRGBA::kRed, false, " mLastCrouchDelta=%f", data->mLastCrouchDelta);
        }
    }

    // 0x83064F68
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    /**
      \brief Resets the per-context state; the crouch starts from the physics' distance from the centre of mass to
             the deck within the crouching heights of the speed.
      \param context  The skater's state graph context.
    */
    // 0x83064D58
    void Initialize(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mSkateboardYSpeed = 0.0f;
        data->mPumpingMode = false;
        data->mLastCrouchInput = 0.0f;
        data->mAutoPumpState = Data::IDLE;
        data->mLastCrouchDelta = 0.0f;
        data->mAutoPumpTrigger = 0.0f;
        data->mAutoPumpTimeCrouching = 0.0f;
        data->mLastAutoPumpIntentAngle = 0.0f;
        data->mLastAutoPumpIntentMag = 0.0f;
        data->mLastPumpPotential = 0.0f;
        data->mLastCrouch = 0.0f;
        Physics::IPhysical *physical;
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&motionGraph))
        {
            const float distComToDeck = GetPhysOutVar(physical->GetPhysOut(), Animation, CentreOfMassToDeck);
            const float speed = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, SkateboardSurfaceSpeed);
            const float maxHeight = TheGlobalAttributeCollection::Get().anim_motion_crouching->crouching_max_height().Evaluate(speed);
            const float minHeight = TheGlobalAttributeCollection::Get().anim_motion_crouching->crouching_min_height();
            data->mLastCrouch = 1.0f - rw::math::fpu::Clamp((distComToDeck - minHeight) / (maxHeight - minHeight), 0.0f, 1.0f);
        }
    }
};

/// Debug: draws the deck velocity, the nose direction, the sign of their cross product and whether the skater
/// faces forwards.
class PrintFacingDirection : public StateGraph::Behaviour
{
public:
    // 0x830665F8
    PrintFacingDirection(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83066648
    virtual void Update(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&physical) && context.GetEntity()->QueryInterface(&skaterAnim))
        {
            Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
            const rw::math::vpu::Vector3 velocity = GetPhysOutVar(physical->GetPhysOut(), SkateboardMotion, DeckVelocity);
            const rw::math::vpu::Vector3 nose = GetPhysOutVar(physical->GetPhysOut(), SkateboardReckoning, DeckNoseDir);
            overlay.DrawText2D(300, 630, xcore::tRGBA::kWhite, false, "Vel: %f %f %f", (float)velocity.GetX(), (float)velocity.GetY(), (float)velocity.GetZ());
            overlay.DrawText2D(300, 650, xcore::tRGBA::kWhite, false, "Nose: %f %f %f", (float)nose.GetX(), (float)nose.GetY(), (float)nose.GetZ());
            const rw::math::vpu::Vector3 side = rw::math::vpu::Cross(velocity, nose);
            const bool mirrored = skaterAnim->GetIsMirrored();
            if (side.GetY() > 0.0f)
            {
                overlay.DrawText2D(300, 670, xcore::tRGBA::kWhite, false, "%s", "Positive");
                overlay.DrawText2D(300, 690, xcore::tRGBA::kWhite, false, "%s", mirrored ? "Facing forwards" : "Facing backwards");
            }
            else
            {
                overlay.DrawText2D(300, 670, xcore::tRGBA::kWhite, false, "%s", "Negative");
                overlay.DrawText2D(300, 690, xcore::tRGBA::kWhite, false, "%s", mirrored ? "Facing backwards" : "Facing forwards");
            }
        }
    }

    // 0x830669D8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

static cVarFloatRef kSmoothTest("Animation_Skater", "kSmoothTest", "Smooth Test", 0.1f, 0.005f, 1.0, NULL);

/// Debug: draws the centre of mass's vertical velocity and the ground slope.
class PrintOverlay : public StateGraph::Behaviour
{
public:
    /// Per-context state: two debug graphs and a time.
    class Data : public StateGraph::Instance
    {
    public:
        Sk8::util::DebugGraphSignal mDebugSignal1;
        Sk8::util::DebugGraphSignal mDebugSignal2;
        float mTime;

        // 0x83066AC8
        Data() : mDebugSignal1(300, 200, 250, 200, 3), mDebugSignal2(300, 200, 250, 200, 3), mTime(0.0f)
        {
        }
    };

    // 0x83066A78
    PrintOverlay(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83066C00
    virtual void Update(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            const rw::math::vpu::Vector3 velocity = GetPhysOutVar(physical->GetPhysOut(), SystemReckoning, CentreOfMassVelocity);
            const rw::math::vpu::Vector3 &norm = GetPhysOutVar(physical->GetPhysOut(), Ground, GroundUpVector);
            const float slope = 90.0f - rw::math::vpu::RadToDeg(rw::math::vpu::ASin(norm.GetY()));
            TheDebugOverlay::Get().DrawText2D(200, 220, xcore::tRGBA::kGreen, false, "Y-Vel: %f Slope: %f", (float)velocity.GetY(), slope);
        }
    }

    // 0x83066DE8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Debug: draws the height of the centre of mass.
class PrintHeightOfCom : public StateGraph::Behaviour
{
public:
    // 0x83066FA8
    PrintHeightOfCom(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83067010
    virtual void Update(StateGraph::Context &context) const
    {
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
            TheDebugOverlay::Get().DrawText2D(200, 220, xcore::tRGBA::kGreen, false, "Height of Com: %f",
                                              fabsf(physical->GetPhysOut()->GetAir()->GetHeightOfCOM(0)));
    }

    // 0x83067120
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// When the state ends, overrides the transition of the motion graph's next animation (attributes as
/// PlayAnimation's: "transType", "time", "blendWithCurrentFrame", "transitionUnder", "useChannelFromWeights").
class OverideNextAnimTransition : public StateGraph::Behaviour
{
    Anim::TransitionParams mTransitionParams;

public:
    // 0x830671C0
    OverideNextAnimTransition(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
        mTransitionParams.mTransType = Anim::TRANS_TYPE_BLEND;
        if (attr.HasAttribute("transType"))
        {
            const char *transType = attr.GetString("transType");
            if (!rw::core::stdc::StringCompare(transType, "play"))
                mTransitionParams.mTransType = Anim::TRANS_TYPE_PLAY;
            else if (!rw::core::stdc::StringCompare(transType, "sequence"))
                mTransitionParams.mTransType = Anim::TRANS_TYPE_SEQUENCE;
            else if (!rw::core::stdc::StringCompare(transType, "channelblend"))
                mTransitionParams.mTransType = Anim::TRANS_TYPE_CHANNELBLEND;
        }
        mTransitionParams.mBlendLength = attr.GetFloat("time", 0.2f);
        mTransitionParams.mBlendWithCurrentFrame = attr.GetBool("blendWithCurrentFrame", false);
        mTransitionParams.mTransPlacement = attr.GetBool("transitionUnder", false) ? Anim::UNDER : Anim::OVER;
        mTransitionParams.mUseChannelFromWeights = attr.GetBool("useChannelFromWeights", false);
    }

    // 0x83067400
    virtual void End(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            motionGraph->NextAnimTransOveride(mTransitionParams);
    }

    // 0x83067470
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// State graph behaviour that sends a cMsgRumble for the local skater when its state begins
/// ("rumbleIntensity" is read but unused).
class Rumble : public StateGraph::Behaviour
{
    const float mRumbleIntensity;

public:
    // 0x83067510
    Rumble(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mRumbleIntensity(attr.GetFloat("rumbleIntensity", 1.0f))
    {
    }

    /**
      \brief Rumbles the controller of the local skater.
      \param context  The skater's state graph context.
    */
    // 0x830675B8
    virtual void Begin(StateGraph::Context &context) const
    {
        const int playerId = context.GetEntity()->GetPlayerID();
        if (playerId == TheSimulation::Get().GetSkaterManager().GetLocalIndex())
        {
            cMsgRumble msg(0.5f, 0.5f, 1.2f, playerId);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }
    }

    // 0x830675A0
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x830675A8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Disallows tricks for "length" seconds (default 0.5) after the state begins, and allows them again when it ends.
class DisableTricks : public StateGraph::Behaviour
{
public:
    /// Per-context state: the time left and whether it has run out.
    class Data : public StateGraph::Instance
    {
    public:
        float mTimer;
        bool mExpired;

        // 0x83067868
        Data() : mExpired(false), mTimer(0.0f)
        {
        }
    };

private:
    float mTimerLength;

public:
    // 0x830677C8
    DisableTricks(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mTimerLength(attr.GetFloat("length", 0.5f))
    {
    }

    // 0x830678C8
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            skaterMotionGraph->SetAllowTrick(false);
            data->mTimer = mTimerLength;
            data->mExpired = false;
        }
    }

    // 0x83067960
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        if (!data->mExpired)
        {
            data->mTimer -= context.GetController()->GetDeltaTime();
            if (data->mTimer < 0.0f)
            {
                Skater::ISkaterMotionGraph *skaterMotionGraph;
                if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
                {
                    skaterMotionGraph->SetAllowTrick(true);
                    data->mExpired = true;
                }
            }
        }
    }

    // 0x83067A18
    virtual void End(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SetAllowTrick(true);
    }

    // 0x83067A90
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Resets the skater's action graph, motion graph and animation when the state begins.
class ResetSkaterAnimation : public StateGraph::Behaviour
{
public:
    // 0x83067C98
    ResetSkaterAnimation(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83067CE8
    virtual void Begin(StateGraph::Context &context) const
    {
        IActionGraph *actionGraph;
        if (context.GetEntity()->QueryInterface(&actionGraph))
            actionGraph->Reset();
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
            skaterMotionGraph->SkaterMotionGraphReset();
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
            skaterAnim->ResetSkaterAnim();
    }

    // 0x83067DC0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// Updates the skater motion graph's time since the last teleport (reset while teleporting).
class UpdateTimeSinceTeleport : public StateGraph::Behaviour
{
public:
    // 0x83067E60
    UpdateTimeSinceTeleport(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83067EB0
    virtual void Update(StateGraph::Context &context) const
    {
        Skater::ISkaterMotionGraph *skaterMotionGraph;
        Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph) && context.GetEntity()->QueryInterface(&physical))
        {
            const bool teleporting = GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) == Physics::FILTERED_PHYSICS_STATE_TELEPORT;
            if (teleporting)
                skaterMotionGraph->ResetTimeSinceTeleport();
            else
                skaterMotionGraph->UpdateTimeSinceTeleport(context.GetController()->GetDeltaTime());
        }
    }

    // 0x83067F98
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return NULL;
    }
};

/// The factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// Registration with the behaviour factory: 0x841EE460 ... 0x841EFBD0, dynamic initializers in this order.
static bool RegisteredResetSkaterAnimation = tBehaviourFactorySingleton::Instance().RegisterNewClass<ResetSkaterAnimation>("ResetSkaterAnimation");
static bool RegisteredUpdateTimeSinceTeleport = tBehaviourFactorySingleton::Instance().RegisterNewClass<UpdateTimeSinceTeleport>("UpdateTimeSinceTeleport");
static bool RegisteredPrintTimeInState = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintTimeInState>("PrintTimeInState");
static bool RegisteredPrintAnimAttribute = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintAnimAttribute>("PrintAnimAttribute");
static bool RegisteredPrintFilteredIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintFilteredIntent>("PrintFilteredIntent");
static bool RegisteredPrintFacingDirection = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintFacingDirection>("PrintFacingDirection");
static bool RegisteredPrintOverlay = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintOverlay>("PrintOverlay");
static bool RegisteredPrintHeightOfCom = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintHeightOfCom>("PrintHeightOfCom");
static bool RegisteredDebugPush = tBehaviourFactorySingleton::Instance().RegisterNewClass<DebugPush>("DebugPush");
static bool RegisteredScoringTrick = tBehaviourFactorySingleton::Instance().RegisterNewClass<ScoringTrick>("ScoringTrick");
static bool RegisteredScoringGrabs = tBehaviourFactorySingleton::Instance().RegisterNewClass<ScoringGrabs>("ScoringGrabs");
static bool RegisteredSetScoreAugmentation = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetScoreAugmentation>("SetScoreAugmentation");
static bool RegisteredOverideNextAnimTransition = tBehaviourFactorySingleton::Instance().RegisterNewClass<OverideNextAnimTransition>("OverideNextAnimTransition");
static bool RegisteredPlayAnimation = tBehaviourFactorySingleton::Instance().RegisterNewClass<PlayAnimation>("PlayAnimation");
static bool RegisteredForcePhysics = tBehaviourFactorySingleton::Instance().RegisterNewClass<ForcePhysics>("ForcePhysics");
static bool RegisteredCreateAttribute = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateAttribute>("CreateAttribute");
static bool RegisteredAttachIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<AttachIntent>("AttachIntent");
static bool RegisteredAttachFilteredIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<AttachFilteredIntent>("AttachFilteredIntent");
static bool RegisteredSetDistComToBoard = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetDistComToBoard>("SetDistComToBoard");
static bool RegisteredSetSpeed = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetSpeed>("SetSpeed");
static bool RegisteredSetTurning = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetTurning>("SetTurning");
static bool RegisteredKickTurnSteering = tBehaviourFactorySingleton::Instance().RegisterNewClass<KickTurnSteering>("KickTurnSteering");
static bool RegisteredSetBumpCoefficients = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetBumpCoefficients>("SetBumpCoefficients");
static bool RegisteredApplyingBodyTilt = tBehaviourFactorySingleton::Instance().RegisterNewClass<ApplyingBodyTilt>("ApplyingBodyTilt");
static bool RegisteredSettingBodyTilt = tBehaviourFactorySingleton::Instance().RegisterNewClass<SettingBodyTilt>("SettingBodyTilt");
static bool RegisteredStoreLandingData = tBehaviourFactorySingleton::Instance().RegisterNewClass<StoreLandingData>("StoreLandingData");
static bool RegisteredSetLandingData = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetLandingData>("SetLandingData");
static bool RegisteredChooseRandomSketchyLanding = tBehaviourFactorySingleton::Instance().RegisterNewClass<ChooseRandomSketchyLanding>("ChooseRandomSketchyLanding");
static bool RegisteredControlAirLegExtension = tBehaviourFactorySingleton::Instance().RegisterNewClass<ControlAirLegExtension>("ControlAirLegExtension");
static bool RegisteredSetTrickAttr = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetTrickAttr>("SetTrickAttr");
static bool RegisteredClearTrickAttr = tBehaviourFactorySingleton::Instance().RegisterNewClass<ClearTrickAttr>("ClearTrickAttr");
static bool RegisteredSetTrickHeight = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetTrickHeight>("SetTrickHeight");
static bool RegisteredJumpInto = tBehaviourFactorySingleton::Instance().RegisterNewClass<JumpInto>("JumpInto");
static bool RegisteredSetDeckPitchAndYaw = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetDeckPitchAndYaw>("SetDeckPitchAndYaw");
static bool RegisteredInitPush = tBehaviourFactorySingleton::Instance().RegisterNewClass<InitPush>("InitPush");
static bool RegisteredComputeFirstPushStrength = tBehaviourFactorySingleton::Instance().RegisterNewClass<ComputeFirstPushStrength>("ComputeFirstPushStrength");
static bool RegisteredComputeRepushDeadline = tBehaviourFactorySingleton::Instance().RegisterNewClass<ComputeRepushDeadline>("ComputeRepushDeadline");
static bool RegisteredPushCycle = tBehaviourFactorySingleton::Instance().RegisterNewClass<PushCycle>("PushCycle");
static bool RegisteredSetPushCoefs = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetPushCoefs>("SetPushCoefs");
static bool RegisteredPushOut = tBehaviourFactorySingleton::Instance().RegisterNewClass<PushOut>("PushOut");
static bool RegisteredComputeTargetCoefsFromSpeedAndStrength = tBehaviourFactorySingleton::Instance().RegisterNewClass<ComputeTargetCoefsFromSpeedAndStrength>("ComputeTargetCoefsFromSpeedAndStrength");
static bool RegisteredCrouching = tBehaviourFactorySingleton::Instance().RegisterNewClass<Crouching>("Crouching");
static bool RegisteredPumping = tBehaviourFactorySingleton::Instance().RegisterNewClass<Pumping>("Pumping");
static bool RegisteredEndPumping = tBehaviourFactorySingleton::Instance().RegisterNewClass<EndPumping>("EndPumping");
static bool RegisteredGrindControlFade = tBehaviourFactorySingleton::Instance().RegisterNewClass<GrindControlFade>("GrindControlFade");
static bool RegisteredCreateGrindAttributes = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateGrindAttributes>("CreateGrindAttributes");
static bool RegisteredControlGrindCrouch = tBehaviourFactorySingleton::Instance().RegisterNewClass<ControlGrindCrouch>("ControlGrindCrouch");
static bool RegisteredPlayWipeoutRecoverAnim = tBehaviourFactorySingleton::Instance().RegisterNewClass<PlayWipeoutRecoverAnim>("PlayWipeoutRecoverAnim");
static bool RegisteredWipeout = tBehaviourFactorySingleton::Instance().RegisterNewClass<Wipeout>("Wipeout");
static bool RegisteredCharacterGesture = tBehaviourFactorySingleton::Instance().RegisterNewClass<CharacterGesture>("CharacterGesture");
static bool RegisteredEndGesture = tBehaviourFactorySingleton::Instance().RegisterNewClass<EndGesture>("EndGesture");
static bool RegisteredHandBusy = tBehaviourFactorySingleton::Instance().RegisterNewClass<HandBusy>("HandBusy");
static bool RegisteredBodySpin = tBehaviourFactorySingleton::Instance().RegisterNewClass<BodySpin>("BodySpin");
static bool RegisteredIsDoingTrick = tBehaviourFactorySingleton::Instance().RegisterNewClass<IsDoingTrick>("IsDoingTrick");
static bool RegisteredFakieHeadChannel = tBehaviourFactorySingleton::Instance().RegisterNewClass<FakieHeadChannel>("FakieHeadChannel");
static bool RegisteredIsAnticipating = tBehaviourFactorySingleton::Instance().RegisterNewClass<IsAnticipating>("IsAnticipating");
static bool RegisteredIsLanding = tBehaviourFactorySingleton::Instance().RegisterNewClass<IsLanding>("IsLanding");
static bool RegisteredIsManualing = tBehaviourFactorySingleton::Instance().RegisterNewClass<IsManualing>("IsManualing");
static bool RegisteredUpdateTimeSinceKickturn = tBehaviourFactorySingleton::Instance().RegisterNewClass<UpdateTimeSinceKickturn>("UpdateTimeSinceKickturn");
static bool RegisteredResetTimeSinceKickturn = tBehaviourFactorySingleton::Instance().RegisterNewClass<ResetTimeSinceKickturn>("ResetTimeSinceKickturn");
static bool RegisteredPowerSliding = tBehaviourFactorySingleton::Instance().RegisterNewClass<PowerSliding>("PowerSliding");
static bool RegisteredCreateSlide = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateSlide>("CreateSlide");
static bool RegisteredPowerSlideDecel = tBehaviourFactorySingleton::Instance().RegisterNewClass<PowerSlideDecel>("PowerSlideDecel");
static bool RegisteredPowerSlideSpin = tBehaviourFactorySingleton::Instance().RegisterNewClass<PowerSlideSpin>("PowerSlideSpin");
static bool RegisteredPowerSlideManualAtt = tBehaviourFactorySingleton::Instance().RegisterNewClass<PowerSlideManualAtt>("PowerSlideManualAtt");
static bool RegisteredInCandidateSlidingState = tBehaviourFactorySingleton::Instance().RegisterNewClass<InCandidateSlidingState>("InCandidateSlidingState");
static bool RegisteredIsPowerSliding = tBehaviourFactorySingleton::Instance().RegisterNewClass<IsPowerSliding>("IsPowerSliding");
static bool RegisteredTweakProject = tBehaviourFactorySingleton::Instance().RegisterNewClass<TweakProject>("TweakProject");
static bool RegisteredSetManualAngle = tBehaviourFactorySingleton::Instance().RegisterNewClass<SetManualAngle>("SetManualAngle");
static bool RegisteredFilterMotionGraphIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<FilterMotionGraphIntent>("FilterMotionGraphIntent");
static bool RegisteredUpdateRidingFakie = tBehaviourFactorySingleton::Instance().RegisterNewClass<UpdateRidingFakie>("UpdateRidingFakie");
static bool RegisteredUpdateIsWeightOnNose = tBehaviourFactorySingleton::Instance().RegisterNewClass<UpdateIsWeightOnNose>("UpdateIsWeightOnNose");
static bool RegisteredResetToGivenStance = tBehaviourFactorySingleton::Instance().RegisterNewClass<ResetToGivenStance>("ResetToGivenStance");
static bool RegisteredSlowMotionController = tBehaviourFactorySingleton::Instance().RegisterNewClass<SlowMotionController>("SlowMotionController");
static bool RegisteredRumble = tBehaviourFactorySingleton::Instance().RegisterNewClass<Rumble>("Rumble");
static bool RegisteredDisableTricks = tBehaviourFactorySingleton::Instance().RegisterNewClass<DisableTricks>("DisableTricks");

} // namespace Behaviours
} // namespace Sk8
