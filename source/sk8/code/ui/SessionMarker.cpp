// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SessionMarker: the session marker, a position the player can set and teleport back to.

#include "SessionMarker.h"

#include "challenge/activitymanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/breadcrumbmanager.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_state.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"

namespace Sk8 {

/// Wheels that must touch the ground for the marker to be set or used.
enum { kMinWheelsInContact = 3 };

/// The local player's actor, or NULL.
// 0x8309AA00
#line 37
const Actor *GetLocal()
{
    return TheSimulation::Get().GetSkaterManager().GetLocal();
}

/// The main challenge being played, or NULL.
// 0x8309AAB0
#line 43
ChallengeRuntime::cActivity *GetMainActivity()
{
    return TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
}

/// An unset marker that may be neither set nor used yet; listens for the world painter key
/// changes that tell whether the player is in a no-skate zone.
// 0x8309C5A8
#line 52
SessionMarker::SessionMarker()
    : mValid(false),
      mCanSet(false),
      mCanUse(false),
      mInNoSkateZone(false),
      mSessionMarker(rw::math::vpu::GetMatrix44Affine_Identity()),
      mFootForward(Skater::FOOTFORWARD_RIGHT)
{
    mWorldPainterHandle = TheSimulation::Get().GetWorldPainter().GetBroadcaster().AddHandler(this, &SessionMarker::WorldPainterKeyChangeMessageHandler, 0);
}

/// Decides whether the marker may be set and used this frame (see the class).
// 0x8309C910
#line 64
void SessionMarker::Update()
{
    PROFILE_FUNCTION();

    // Inside a no-skate zone only online.
    if (TheSimulation::Get().IsNetworkGame())
    {
        mCanSet = true;
    }
    else
    {
        mCanSet = !mInNoSkateZone;
    }

    if (mCanSet && !VerifyLocalPlayerOkToSet())
    {
        mCanSet = false;
    }

    if (mCanSet && !VerifyChallengeOkToSet())
    {
        mCanSet = false;
    }

    mCanUse = mValid;
    if (mCanUse && !VerifyLocalPlayerOkToUse())
    {
        mCanUse = false;
    }

    if (mCanUse && !VerifyChallengeOkToUse())
    {
        mCanUse = false;
    }

    // Not on stairs.
    if (mCanSet)
    {
        const Actor *local = GetLocal();
        if (local != NULL && GetPhysOutVar(local->GetPhysOut(), Collision, PhysicsSurfaceType) == pegasus::ePhysicsSurfaceType_Stair)
        {
            mCanSet = false;
        }
    }
}

/**
  \brief Sets the marker.
  \param marker       Where.
  \param footForward  The stance to teleport back with.
  \param force        Set it whatever the rules say (else it must be allowed and the position fit).
  \return             Whether it was set.
*/
// 0x8309BDE8
#line 121
bool SessionMarker::SetSessionMarker(const rw::math::vpu::Matrix44Affine &marker, Skater::FootForward footForward, bool force)
{
    const bool canSet = force || (IsSetAllowed() && VerifyPosition(marker));
    if (canSet)
    {
        mSessionMarker = marker;
        mFootForward = footForward;
        mValid = true;
        SK8_MOD_offboard(::Mods::OffBoard::SessionMarkerStored(marker);)  // MOD(offboard) H47: on / off board with the marker
        return true;
    }

    return false;
}

/**
  \brief Whether marker is a place for the session marker: not in a no-skate zone (security guard
         areas layer of the world painter) unless online, and a position the local skater's
         bread crumbs accept.
  \param marker  The transform.
*/
// 0x8309AB78
#line 138
bool SessionMarker::VerifyPosition(const rw::math::vpu::Matrix44Affine &marker) const
{
    WorldPainter::LayerMan &layerMan = TheSimulation::Get().GetWorldPainter();
    const unsigned __int64 key = layerMan.GetAttribData(WorldPainter::eSecurityGuardAreas, rw::math::vpu::Vector2(marker.GetW().GetX(), marker.GetW().GetZ()), NULL);
    if (WorldPainter::LayerMan::KeyIsNoSkateZoneKey(key) && !TheSimulation::Get().IsNetworkGame())
    {
        return false;
    }

    const Actor *local = GetLocal();
    if (local != NULL)
    {
        return local->GetBreadCrumbSystem()->IsPostionOk(marker);
    }

    return true;
}

/// Whether the skater may set the marker: on the ground with enough wheels down.
// 0x83098A68
#line 163
bool SessionMarker::VerifySkatingSessionMarkerRules(const Actor *local) const
{
    bool ok = false;
    const Physics::PhysOut *physOut = local->GetPhysOut();
    SK8_MOD_offboard(const int obRule = ::Mods::OffBoard::SessionMarkerRule(physOut, false); if (obRule >= 0) return obRule != 0;)  // MOD(offboard) H47: retail off-board set rule (0x8289B928)
    if (GetPhysOutVar(physOut, State, PhysicsStateCategory) == Physics::PHYSICS_CATEGORY_GROUND && GetPhysOutVar(physOut, Collision, NumWheelsInContact) >= kMinWheelsInContact)
    {
        ok = true;
    }

    return ok;
}

/// Whether the skater may use the marker: on the ground with enough wheels down, or in a wipeout
/// it may leave.
// 0x83098AE8
#line 180
bool SessionMarker::VerifySkatingSessionMarkerRulesToUse(const Actor *local) const
{
    bool ok = false;
    const Physics::PhysOut *physOut = local->GetPhysOut();
    SK8_MOD_offboard(const int obRule = ::Mods::OffBoard::SessionMarkerRule(physOut, true); if (obRule >= 0) return obRule != 0;)  // MOD(offboard) H47: retail off-board use rule (0x828977A8)
    const bool grounded = GetPhysOutVar(physOut, State, PhysicsStateCategory) == Physics::PHYSICS_CATEGORY_GROUND && GetPhysOutVar(physOut, Collision, NumWheelsInContact) >= kMinWheelsInContact;
    const bool canLeaveWipeout = GetPhysOutVar(physOut, State, IsWipingOut) && GetPhysOutVar(physOut, State, CanLeaveWipeout);
    if (grounded || canLeaveWipeout)
    {
        ok = true;
    }

    return ok;
}

/// The skating rules for setting, for the local skater (true without one).
// 0x8309ACE8
#line 200
bool SessionMarker::VerifyLocalPlayerOkToSet() const
{
    bool ok = true;
    const Actor *local = GetLocal();
    if (local != NULL)
    {
        ok = VerifySkatingSessionMarkerRules(local);
    }

    return ok;
}

/// The skating rules for using, for the local skater (false without one).
// 0x8309AD58
#line 215
bool SessionMarker::VerifyLocalPlayerOkToUse() const
{
    bool ok = false;
    const Actor *local = GetLocal();
    if (local != NULL)
    {
        ok = VerifySkatingSessionMarkerRulesToUse(local);
    }

    return ok;
}

/// Whether the main challenge (if any) allows setting the marker, special cases included.
// 0x8309ADC8
#line 230
bool SessionMarker::VerifyChallengeOkToSet() const
{
    ChallengeRuntime::cActivity *activity = GetMainActivity();
    if (activity != NULL && !activity->AllowSessionMarkersToBeSet())
    {
        return false;
    }

    return TheSimulation::Get().GetChallengeSys().CheckSpecialSessionMarkerCases(activity);
}

/// Whether the marker may be used: no chase going on, and the main challenge (if any) allows it.
// 0x8309AED0
#line 244
bool SessionMarker::VerifyChallengeOkToUse() const
{
    if (TheSimulation::Get().GetLivingWorldManager().GetChaseManager().ChaseIsOn())
    {
        return false;
    }

    ChallengeRuntime::cActivity *activity = GetMainActivity();
    if (activity != NULL && !activity->AllowSessionMarkersToBeUsed())
    {
        return false;
    }

    return true;
}

/// A world painter key change: on the security guard areas layer it tells whether the player is
/// in a no-skate zone.
// 0x8309B010
#line 266
void SessionMarker::WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg)
{
    if (msg.GetLayerID() == WorldPainter::eSecurityGuardAreas)
    {
        mInNoSkateZone = TheSimulation::Get().GetWorldPainter().KeyIsNoSkateZoneKey(msg.GetKey());
    }
}

} // namespace Sk8
