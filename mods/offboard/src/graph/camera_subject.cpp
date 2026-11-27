// graph/camera_subject.cpp - the sk83 camera Subject flags the OffBoard camera conditions read
// (camera/cameragraph_offboard_subject.h, native branch), computed from the followed skater's PhysOut.
//
// sk83 writes them once per frame in the game camera's subject update (0x830EDB10) from the skater's PhysOut; Skate 1's
// camera has no such subject, so the mod fills the same flags when a condition asks: the physics state from Skate 1's
// PhysOut (states 800..803 are the mod's, H15/H16), the sk83-only fields from the mod's PhysOut view (all zero for an
// unknown skater). No camera hook (MOD_DESIGN 1.8 "Camera").

#include "glue/port_prelude.h"
#include "camera/cameragraph_offboard_subject.h"

#include "camera/controllers/game/gamecameracontroller.h"
#include "glue/mod_state.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"

namespace Sk8 {
namespace OB {
namespace Camera {

const Iris::Subject *SubjectOf(const ::Sk8::Camera::GameCameraController *controller)
{
    static Iris::Subject subject;
    subject = Iris::Subject();
    if (controller == NULL || !::Mods::OffBoard::Active())
        return &subject;
    const ::Sk8::Physics::PhysOut *s1 = controller->GetPhysOut();
    if (s1 == NULL)
        return &subject;
    const int state = static_cast<int>(GetPhysOutVar(s1, State, PhysicsState));
    const Physics::PhysOut *view = Physics::ViewOf(s1);

    subject.mIsOffboardCategory = (state >= Physics::PHYSICS_STATE_BIPED_GROUND && state <= Physics::PHYSICS_STATE_LANDINGONDECK)
                                  || view->mState->mIsOffboard;
    subject.mIsBipedAir = state == Physics::PHYSICS_STATE_BIPED_AIR;
    subject.mIsAnimOffboard = false;   // PhysOut_Animation +0xA0: not part of the mod's view
    subject.mIsHippyJumping = view->mGround->mIsHippyJump;
    subject.mIsHippyHurdling = view->mOffBoard->mIsHippyHurdling;
    subject.mIsRunningOut = view->mAnimation->mRunningOut;
    subject.mIsMovingObject = state == Physics::PHYSICS_STATE_OFFBOARD_PUSHING;
    subject.mIsDroppingIn = view->mGrinds->mIsDroppingIn;
    return &subject;
}

} // namespace Camera
} // namespace OB
} // namespace Sk8
