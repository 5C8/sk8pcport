// graph/ob_subclasses.cpp - the renamed Skate 1 graph classes (OB_*) and the graph names whose sk83 classes are not
// decompiled (pushing objects, camera IsPreviousShot).
//
// lane F's converter renames exactly the graph rows that use keys / values Skate 1's classes do not know
// (offboard_data graph/ob_renames.tsv, ob_class_keys.tsv), so Skate 1's own classes and names stay untouched:
//   OB_PlayAnimation          sk83's PlayAnimation itself (the decomp class, port/src/skater/state/
//                             motiongraphbehaviours_offboard.cpp, registers under this name): noBoardAnim, applyPosture,
//                             blendMatchPhase. Skate 1's PlayAnimation is private to its .cpp (no subclass possible).
//   OB_PhysFilteredState      state=offboard|offboardair: the mod's condition on the filtered state 6 / 7 (H16);
//                             every other value: Skate 1's own PhysFilteredState, built by Skate 1's factory.
//   OB_CameraChooseShot       derives from Skate 1's Sk8::Camera::CameraChooseShot (public header); transitionIn parsed.
//   OB_ControlAirLegExtension Skate 1's own ControlAirLegExtension, built by Skate 1's factory (private class);
//                             the "bone" key is ignored (Skate 1's class has no bone choice).
// A factory entry that builds Skate 1's class uses a renamed attribute map (the "name" lookup answers Skate 1's name)
// and Skate 1's public factory Create: no Skate 1 code changes, no wrapper object in the state.

#include "glue/port_prelude.h"
#include "graph/graph_internal.h"

#include "camera/controllers/game/cameragraph.h"
#include "camera/controllers/game/gamecameracontroller.h"
#include "camera/controllers/game/shotinstance.h"
#include "camera/controllers/game/shotmanager.h"
#include "glue/mod_state.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_filtered.h"
#include "rw/core/stdc/string.h"
#include "state/StateCommon.h"
#include "state/statefactory.h"
#include "state/statebehaviour.h"
#include "state/statecondition.h"
#include "state/statecontext.h"

#include <string.h>

namespace Mods {
namespace OffBoard {
namespace {

/// The definition's attributes with another "name": what Skate 1's factory and Base read to pick and name the class.
class RenamedAttributeMap : public IAttributeMap
{
    IAttributeMap &mBase;
    const char *mName;

public:
    RenamedAttributeMap(IAttributeMap &base, const char *name) : mBase(base), mName(name) {}
    virtual ~RenamedAttributeMap() {}
    virtual bool HasAttribute(const char *name) const { return mBase.HasAttribute(name); }
    virtual const char *GetString(const char *name) const
    {
        return strcmp(name, "name") == 0 ? mName : mBase.GetString(name);
    }
    virtual const char *GetString(const char *name, const char *defvalue) const
    {
        return strcmp(name, "name") == 0 ? mName : mBase.GetString(name, defvalue);
    }
    virtual bool GetBool(const char *name, bool defvalue) const { return mBase.GetBool(name, defvalue); }
    virtual float GetFloat(const char *name) const { return mBase.GetFloat(name); }
    virtual float GetFloat(const char *name, float defvalue) const { return mBase.GetFloat(name, defvalue); }
};

// ---- OB_PhysFilteredState ------------------------------------------------------------------------------------------

/// sk83 PhysFilteredState with state=offboard (eFilteredPhysicsState 6) / offboardair (7): Skate 1's filtered state
/// takes those values only through H16 for the mod's states (FilteredStateOf), so the condition is false whenever no
/// skater is off board (mod off, unknown skater).
class OBPhysFilteredStateOffBoard : public StateGraph::Condition
{
    int mState;

public:
    OBPhysFilteredStateOffBoard(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mState(0)
    {
        const char *state = attr.GetString("state", "");
        mState = rw::core::stdc::StringCompare(state, "offboardair") == 0 ? kFiltered_OffBoardAir : kFiltered_OffBoard;
    }

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Sk8::Physics::IPhysical *physical;
        const ::Sk8::Entity *entity = context.GetEntity();
        if (entity != NULL && entity->QueryInterface(&physical))
            return static_cast<int>(GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState)) == mState;
        return false;
    }
};

StateGraph::Condition *CreateOBPhysFilteredState(const char *name, StateGraph::ExpressionOperator *parent,
                                                  IAttributeMap &attr)
{
    const char *state = attr.GetString("state", "");
    if (rw::core::stdc::StringCompare(state, "offboard") == 0 || rw::core::stdc::StringCompare(state, "offboardair") == 0)
        return new (name) OBPhysFilteredStateOffBoard(parent, attr);
    RenamedAttributeMap renamed(attr, "PhysFilteredState");
    return tConditionFactorySingleton::Instance().Create(parent, renamed);
}

// ---- OB_ControlAirLegExtension ---------------------------------------------------------------------------------------

StateGraph::Behaviour *CreateOBControlAirLegExtension(const char *, StateGraph::State *parent, IAttributeMap &attr)
{
    RenamedAttributeMap renamed(attr, "ControlAirLegExtension");   // "bone" (all 4 uses RightToeBase): not read
    return tBehaviourFactorySingleton::Instance().Create(parent, renamed);
}

// ---- OB_CameraChooseShot ---------------------------------------------------------------------------------------------

/// Skate 1's CameraChooseShot plus sk83's transitionIn (blend-in time of the chosen shot; sk83 class not decompiled).
/// Skate 1's ShotManager::MakeShotChoice takes only the transition-out time, so the value is kept but not applied.
class OBCameraChooseShot : public ::Sk8::Camera::CameraChooseShot
{
    float mTransitionInTime;

public:
    OBCameraChooseShot(StateGraph::State *parent, IAttributeMap &attr)
        : ::Sk8::Camera::CameraChooseShot(parent, attr), mTransitionInTime(attr.GetFloat("transitionIn", -1.0f))
    {
    }
};

// ---- names whose sk83 classes are not decompiled ---------------------------------------------------------------------

/// MovingObject / InitMovingObjects (pushing objects, phase 2: DECISIONS default 6). The states using them are only
/// reached in OFFBOARD_PUSHING (802), which the phase-1 physics never enters: inert placeholders so the graph loads.
class OBInertBehaviour : public StateGraph::Behaviour
{
public:
    OBInertBehaviour(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const { return NULL; }
};

/// IsMovingObject: the skater is pushing / pulling an object = PhysOut_OffBoard mIsGrabbingObject (the field the
/// pushing state reports; always false in phase 1).
class OBIsMovingObject : public StateGraph::Condition
{
public:
    OBIsMovingObject(StateGraph::ExpressionOperator *parent, IAttributeMap &attr) : StateGraph::Condition(parent, attr) {}

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Sk8::Physics::IPhysical *physical;
        const ::Sk8::Entity *entity = context.GetEntity();
        if (entity != NULL && entity->QueryInterface(&physical))
            return ::Sk8::OB::Physics::ViewOf(physical->GetPhysOut())->mOffBoard->mIsGrabbingObject;
        return false;
    }
};

/// Camera IsPreviousShot shot1..N (sk83 class not decompiled; meaning inferred from the name and the camera graph):
/// the shot that was playing before this state chose one is one of the listed shots. Read as the shot manager's
/// current shot (the transition is tested before the new state's CameraChooseShot runs), else its previous shot.
class OBIsPreviousShot : public StateGraph::Condition
{
    enum { kMaxShots = 8 };
    char mShots[kMaxShots][64];
    int mNumShots;

public:
    OBIsPreviousShot(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr), mNumShots(0)
    {
        for (const char *shot = ::Sk8::Camera::CameraChooseShot::GetShotAttribute(attr, mNumShots);
             shot != NULL && mNumShots < kMaxShots; shot = ::Sk8::Camera::CameraChooseShot::GetShotAttribute(attr, mNumShots))
        {
            strncpy(mShots[mNumShots], shot, sizeof(mShots[0]) - 1);
            mShots[mNumShots][sizeof(mShots[0]) - 1] = 0;
            ++mNumShots;
        }
    }

private:
    bool Listed(const ::Sk8::Camera::ShotInstance *shot) const
    {
        if (shot == NULL)
            return false;
        const char *name = shot->GetName();
        for (int i = 0; name != NULL && i < mNumShots; ++i)
            if (rw::core::stdc::StringCompare(name, mShots[i]) == 0)
                return true;
        return false;
    }

    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        const ::Sk8::Camera::GameCameraController *controller = context.GetGameCameraController();
        if (controller == NULL || controller->GetShotManager() == NULL)
            return false;
        const ::Sk8::Camera::ShotManager *shots = controller->GetShotManager();
        return Listed(const_cast< ::Sk8::Camera::ShotManager *>(shots)->GetCurrentShot()) || Listed(shots->GetPreviousShot());   // Skate 1 defines only the non-const getter
    }
};

} // namespace

int RegisterOBSubclasses()
{
    int n = 0;
    n += tBehaviourFactorySingleton::Instance().Register("OB_ControlAirLegExtension", CreateOBControlAirLegExtension) ? 1 : 0;
    n += tConditionFactorySingleton::Instance().Register("OB_PhysFilteredState", CreateOBPhysFilteredState) ? 1 : 0;
    n += tBehaviourFactorySingleton::Instance().RegisterNewClass<OBCameraChooseShot>("OB_CameraChooseShot") ? 1 : 0;
    // OB_PlayAnimation: port/src/skater/state/motiongraphbehaviours_offboard.cpp (RegisterGraphClasses_BehavioursOffBoard)
    return n;
}

int RegisterUndecompiledGraphClasses()
{
    int n = 0;
    n += tBehaviourFactorySingleton::Instance().RegisterNewClass<OBInertBehaviour>("MovingObject") ? 1 : 0;
    n += tBehaviourFactorySingleton::Instance().RegisterNewClass<OBInertBehaviour>("InitMovingObjects") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<OBIsMovingObject>("IsMovingObject") ? 1 : 0;
    n += tConditionFactorySingleton::Instance().RegisterNewClass<OBIsPreviousShot>("IsPreviousShot") ? 1 : 0;
    return n;
}

} // namespace OffBoard
} // namespace Mods
