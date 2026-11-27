// graph/ob_retail_graph.cpp - the graph classes the RETAIL Skate 3 OffBoard graphs use that sk83_na_m did not have
// (session 24, phase C: the mod's graphs are retail's since then).
//
// Source: retail TU default.xex, hand-decompiled in skate3-offboard-decomp/retail/src/offboard_phase_c.cpp (factory
// initializers 0x82F86C78.. -> creators -> vtable slot 12 ActivationFunc / slots 13-14 Update / End). Every class reads
// what retail reads, through the mod's PhysOut view (retail offsets in brackets) or Skate 1's PhysOut:
//   DisableDismount           ground up y < 0.64 || skeleton TellAnimDontPushOrBrake (0x82BA5368; sk83's DisablePushBrake
//                             with the vault slope replaced by the constant)
//   IsDeckFree                PhysOut_OffBoard [+312] board FREE / HIDING / RETURNING (0x82BA5E80)
//   CanBipedLand              PhysOut_OffBoard [+192] landing normal y > 0.85 (0x82BA8180)
//   IsArmChannelPlaying       channel GestureBoth / GestureLeft / GestureRight / Shove playing (0x82BA84F0)
//   IsBipedGroundThin         PhysOut_OffBoard [+330] (0x82BA8110; Biped_Ground::FillPhysOut writes it)
//   IsDropInWithoutTransition PhysOut_Grinds [+325] = retail's drop-in physics state byte +98 (0x82BA4268, writer
//                             0x82D42788). Skate 1's drop-in has no such state: false (OutOfDropIn then leaves on its
//                             WillExpire / Nose transitions, as retail does when the byte is 0).
//   IsStandingOnMovingObject  x + |y| + |z| > 0.01 of PhysOut_OffBoard [+256 / +260 / +264] (the object under the Biped:
//                             speed factor and lean; 0x82BA5B80). Session 28: the mod's queries see Skate 1's cars and
//                             glue/standing_on_object.cpp fills the three floats, so standing on a moving car enters
//                             the OnCar stand layer (PB_STAND_ON_CAR).
//   UpdateStandingOnCar       behaviour (0x82BBB660, Update): the anim attributes xdisp = clamp(-[+260], -1, 1),
//                             zDisp = clamp([+264], -1, 1), objSpeed = clamp([+256], 0, 1).
//   MaintainShove             behaviour on OBGround: Update tells the entity's take-down component (entity +1800, slot
//                             54) to keep the shove armed, End disarms it and ends a playing "SkitchAntic" channel
//                             (0x82BBD690 / 0x82BBD6E8). Take-downs are not ported (PhysOut_Intents mCanTakeDown is never
//                             set in the mod): only the End channel clean-up does something.
//   IsInOnBoardAir (camera)   the subject flag written from PhysOut_State category == 200 (on-board air; subject update
//                             0x82DF69C0 setter 220 / getter 572, condition 0x82DF54E0)
//   OB_ComVelCompare          retail ComVelCompare (0x82BA3FA8): axis x / z = the COM velocity along the effective
//                             skeleton root's x / z axis (PhysOut_Skeleton [+432] / [+464]); y and none as Skate 1. The
//                             converter renames the rows with axis x / z (graph_mod.py); Skate 1's own rows stay
//                             Skate 1's ComVelCompare.

#include "glue/port_prelude.h"
#include "graph/graph_internal.h"

#include "camera/controllers/game/gamecameracontroller.h"
#include "entity/iskatermotiongraph.h"
#include "interfaces/ichannelanimatable.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physdata.h"
#include "rw/core/stdc/string.h"
#include "state/statefactory.h"
#include "state/statebehaviour.h"
#include "state/statecomparisoncondition.h"
#include "state/statecondition.h"
#include "state/statecontext.h"

#include <math.h>

namespace Mods {
namespace OffBoard {
namespace {

const ::Sk8::Physics::PhysOut *PhysOutOf(const StateGraph::Context &context)
{
    const ::Sk8::Physics::IPhysical *physical;
    const ::Sk8::Entity *entity = context.GetEntity();
    if (entity != NULL && entity->QueryInterface(&physical))
        return physical->GetPhysOut();
    return NULL;
}

/// A condition whose value is one function of the PhysOut (false without one).
template <bool (*TEST)(const ::Sk8::Physics::PhysOut *)>
class PhysOutCondition : public StateGraph::Condition
{
public:
    PhysOutCondition(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Sk8::Physics::PhysOut *physOut = PhysOutOf(context);
        return physOut != NULL && TEST(physOut);
    }
};

// 0x82BA5368: (PhysOut_Ground +80).y < 0.64 || PhysOut_Skeleton +598 (retail's TellAnimDontPushOrBrake; both read first)
bool TestDisableDismount(const ::Sk8::Physics::PhysOut *p)
{
    const bool steep = 0.64f > (float)GetPhysOutVar(p, Ground, GroundUpVector).GetY();
    const bool dontPushOrBrake = GetPhysOutVar(p, Skeleton, TellAnimDontPushOrBrake);
    return steep || dontPushOrBrake;
}

bool TestIsDeckFree(const ::Sk8::Physics::PhysOut *p)
{
    return ::Sk8::OB::Physics::ViewOf(p)->mOffBoard->mIsDeckFree;
}

// 0x82BA8180: landing normal y > 0.85 (vcmpgtfp)
bool TestCanBipedLand(const ::Sk8::Physics::PhysOut *p)
{
    return (float)::Sk8::OB::Physics::ViewOf(p)->mOffBoard->mLandingNormal.GetY() > 0.85f;
}

bool TestIsBipedGroundThin(const ::Sk8::Physics::PhysOut *p)
{
    return ::Sk8::OB::Physics::ViewOf(p)->mOffBoard->mIsBipedGroundThin;
}

bool TestFalse(const ::Sk8::Physics::PhysOut *)
{
    return false;
}

typedef PhysOutCondition<TestDisableDismount> DisableDismount;
typedef PhysOutCondition<TestIsDeckFree> IsDeckFree;
typedef PhysOutCondition<TestCanBipedLand> CanBipedLand;
typedef PhysOutCondition<TestIsBipedGroundThin> IsBipedGroundThin;
typedef PhysOutCondition<TestFalse> IsDropInWithoutTransition;   // see the file comment
bool TestIsStandingOnMovingObject(const ::Sk8::Physics::PhysOut *p)
{
    const ::Sk8::OB::Physics::PhysOut_OffBoard *ob = ::Sk8::OB::Physics::ViewOf(p)->mOffBoard;
    return fabsf(ob->mStandingObjDispX) + fabsf(ob->mStandingObjDispZ) + ob->mStandingObjSpeed > 0.01f;   // x without fabs, as retail
}

typedef PhysOutCondition<TestIsStandingOnMovingObject> IsStandingOnMovingObject;    // see the file comment

const Util::FastString<36> kGestureBothChannel("GestureBoth");    // retail 0x830BExxx statics (inits 0x82F87428..)
const Util::FastString<36> kGestureLeftChannel("GestureLeft");
const Util::FastString<36> kGestureRightChannel("GestureRight");
const Util::FastString<36> kShoveChannelName("Shove");
const Util::FastString<36> kSkitchAnticChannelName("SkitchAntic");

/// 0x82BA84F0: one of the arm channels plays (entity +28 = the channel animatable, slot 24 = HasChannel).
class IsArmChannelPlaying : public StateGraph::Condition
{
public:
    IsArmChannelPlaying(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Anim::IChannelAnimatable *channels = NULL;
        const ::Sk8::Entity *entity = context.GetEntity();
        if (entity == NULL || !entity->QueryInterface(&channels) || channels == NULL)
            return false;
        return channels->HasChannel(kGestureBothChannel) || channels->HasChannel(kGestureLeftChannel)
               || channels->HasChannel(kShoveChannelName) || channels->HasChannel(kGestureRightChannel);
    }
};

/// Behaviour without instance data.
class RetailBehaviour : public StateGraph::Behaviour
{
public:
    RetailBehaviour(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const { return NULL; }
};

/// 0x82BBD690 / 0x82BBD6E8. Update: take-down component SetMaintainShove(true) (not ported, see the file comment).
/// End: SetMaintainShove(false), then the shove anticipation channel ends if it plays.
class MaintainShove : public RetailBehaviour
{
public:
    MaintainShove(StateGraph::State *parent, IAttributeMap &attr) : RetailBehaviour(parent, attr) {}

    virtual void End(StateGraph::Context &context) const
    {
        ::Anim::IChannelAnimatable *channels = NULL;
        ::Sk8::Entity *entity = context.GetEntity();
        if (entity == NULL || !entity->QueryInterface(&channels) || channels == NULL)
            return;
        if (channels->HasChannel(kSkitchAnticChannelName))
            channels->EndChannelPrematurely(kSkitchAnticChannelName);
    }
};

const Util::FastString<30> kXDispAttribute("xdisp");          // retail 0x8231DE04 / 0x8231DE0C / 0x8231DE14
const Util::FastString<30> kZDispAttribute("zDisp");
const Util::FastString<30> kObjSpeedAttribute("objSpeed");

/// 0x82BBB660 (Update): PB_STAND_ON_CAR's blend attributes from the object under the Biped (see the file comment).
class UpdateStandingOnCar : public RetailBehaviour
{
public:
    UpdateStandingOnCar(StateGraph::State *parent, IAttributeMap &attr) : RetailBehaviour(parent, attr) {}

    virtual void Update(StateGraph::Context &context) const
    {
        const ::Sk8::Physics::PhysOut *physOut = PhysOutOf(context);
        ::Sk8::Skater::ISkaterMotionGraph *mg = NULL;
        if (physOut == NULL || context.GetEntity() == NULL || !context.GetEntity()->QueryInterface(&mg) || mg == NULL)
            return;
        const ::Sk8::OB::Physics::PhysOut_OffBoard *ob = ::Sk8::OB::Physics::ViewOf(physOut)->mOffBoard;
        const float objSpeed = ob->mStandingObjSpeed > 0.0f ? ob->mStandingObjSpeed : 0.0f;
        const float x = -ob->mStandingObjDispX >= 1.0f ? -1.0f : -ob->mStandingObjDispX;   // retail: v >= 1 -> -1, else -v
        const float z = -1.0f - ob->mStandingObjDispZ >= 0.0f ? -1.0f : ob->mStandingObjDispZ;
        // PORT-FIX: Skate 1's MgAttributes is a fixed vector of 10 without overflow (session 24): only while room is left
        const ::Sk8::Skater::MgAttributes &attrs = mg->GetMgAttributes();
        if (attrs.size() + 3 > 10u)   // xfixed_vector<MgAttribute, 10, ...>
            return;
        mg->AddMgAttribute(kXDispAttribute, x < 1.0f ? x : 1.0f);
        mg->AddMgAttribute(kZDispAttribute, z < 1.0f ? z : 1.0f);
        mg->AddMgAttribute(kObjSpeedAttribute, objSpeed < 1.0f ? objSpeed : 1.0f);
    }
};

/// Camera 0x82DF54E0: the followed skater is in Skate's on-board air category (PHYSICS_CATEGORY_AIR 200).
class IsInOnBoardAir : public StateGraph::Condition
{
public:
    IsInOnBoardAir(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Sk8::Camera::GameCameraController *controller = context.GetGameCameraController();
        if (controller == NULL || controller->GetPhysOut() == NULL)
            return false;
        return static_cast<int>(GetPhysOutVar(controller->GetPhysOut(), State, PhysicsStateCategory))
               == static_cast<int>(::Sk8::Physics::PHYSICS_CATEGORY_AIR);
    }
};

/// Retail ComVelCompare (0x82BA3FA8) for axis x / z: the COM velocity along the effective skeleton root's axis.
class OBComVelCompare : public StateGraph::CompareCondition
{
    int mAxis;   // 0 x, 1 y, 2 z, 3 all (retail +40)

public:
    OBComVelCompare(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::CompareCondition(parent, attr), mAxis(3)
    {
        switch (attr.GetString("axis", "0")[0])
        {
        case 'X': case 'x': mAxis = 0; break;
        case 'Y': case 'y': mAxis = 1; break;
        case 'Z': case 'z': mAxis = 2; break;
        default: mAxis = 3; break;
        }
    }

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Sk8::Physics::PhysOut *physOut = PhysOutOf(context);
        if (physOut == NULL)
            return false;
        // The mod's PhysOut view (SystemReckoning +0x10, the PPI COM velocity copied every update): Skate 1's own
        // SystemReckoning block is not written in the mod's states 800..803.
        const rw::math::vpu::Vector3 v = ::Sk8::OB::Physics::ViewOf(physOut)->mSystemReckoning->mCentreOfMassVelocity;
        if (mAxis == 3)
            return EvalCompare((float)rw::math::vpu::Magnitude(v));
        if (mAxis == 1)
            return EvalCompare((float)v.GetY());
        const rw::math::vpu::Matrix44Affine &root = ::Sk8::OB::Physics::ViewOf(physOut)->mSkeleton->mEffectiveSkeletonRootMatrix;
        const rw::math::vpu::Vector3 axis = (mAxis == 0) ? root.GetX() : root.GetZ();
        return EvalCompare((float)rw::math::vpu::Dot(v, axis));
    }
};

} // namespace

int RegisterRetailGraphClasses()
{
    int n = 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<DisableDismount>("DisableDismount") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<IsDeckFree>("IsDeckFree") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<CanBipedLand>("CanBipedLand") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<IsArmChannelPlaying>("IsArmChannelPlaying") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<IsBipedGroundThin>("IsBipedGroundThin") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<IsDropInWithoutTransition>("IsDropInWithoutTransition") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<IsStandingOnMovingObject>("IsStandingOnMovingObject") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<IsInOnBoardAir>("IsInOnBoardAir") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<OBComVelCompare>("OB_ComVelCompare") ? 1 : 0;
    n += tBehaviourFactorySingleton::Instance().RegisterNewClass<MaintainShove>("MaintainShove") ? 1 : 0;
    n += tBehaviourFactorySingleton::Instance().RegisterNewClass<UpdateStandingOnCar>("UpdateStandingOnCar") ? 1 : 0;
    return n;
}

} // namespace OffBoard
} // namespace Mods
