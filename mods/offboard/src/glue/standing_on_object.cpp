// glue/standing_on_object.cpp - RETAIL Skate 3: the object the off-board Biped stands on, for the OffBoard graph's
// OnCar stand layer (session 28: standing on Skate 1's cars).
//
// Retail's Biped tracks the ground object (UpdateMovement 0x82D7EDC8, ground motion 0x82D800C0) and ProcessOutput
// (0x82DB6EC0) copies three of its floats to PhysOut_OffBoard +256 / +260 / +264:
//   +256 = Biped +348 = min(|ground velocity xz| * 0.05, 1)                         (objSpeed)
//   +260 / +264 = Biped +320 x / z = 0.96 * last + 0.04 * clampLength(0.025 * v, 1), v a ground motion vector in the
//                 Biped's frame                                                    (xdisp / zDisp)
// The graph reads them: IsStandingOnMovingObject (0x82BA5B80: |y| + |z| + x > 0.01) enters
// OBGround.Locomotion.Stand.OnCar (PB_STAND_ON_CAR), whose UpdateStandingOnCar (0x82BBB660) sets the anim attributes
// xdisp = clamp(-[+260], -1, 1), zDisp = clamp([+264], -1, 1), objSpeed = clamp([+256], 0, 1).
//
// The mod's Biped is sk83's: its ground motion is the ground transform's change (Biped::UpdateMovement 0x83061938,
// mGroundVelocity; the ground transform of a car is the vehicle's, glue/worldquery.cpp). APPROXIMATION: retail's v
// (Biped +304) is not decoded; the ground object's acceleration in the Biped's frame is used, so the stand layer
// leans when the car speeds up, brakes or turns.

#include "glue/player.h"
#include "glue/player_systems.h"
#include "glue/ob_views.h"
#include "glue/worldquery.h"
#include "offboard_hooks.h"
#include "physics/output/data/physout.h"   // decomp PhysOut_OffBoard (view)

#include <math.h>

namespace Mods {
namespace OffBoard {

namespace {

struct ObjectTrack
{
    bool valid;
    float lastVel[3];
    float disp[2];
};
ObjectTrack gTrack[kMaxPlayers];

} // namespace

void UpdateStandingOnObject(Player &p, int state)
{
    if (p.id < 0 || p.id >= kMaxPlayers)
        return;
    UpdateVehicleProbes(p);   // next update's analyzer probes: cars included while over one
    ObjectTrack &tr = gTrack[p.id];
    OBP::PhysOut_OffBoard &ob = p.offBoard;
    if (state != kState_BipedGround || p.systems == NULL || p.systems->biped == NULL)
    {
        tr.valid = false;
        tr.disp[0] = tr.disp[1] = 0.0f;
        ob.mStandingObjSpeed = ob.mStandingObjDispX = ob.mStandingObjDispZ = 0.0f;
        return;
    }
    const OBP::Biped &biped = *p.systems->biped;
    const rw::math::vpu::Vector3 gv = biped.mGroundVelocity;
    const float vx = (float)gv.GetX(), vy = (float)gv.GetY(), vz = (float)gv.GetZ();
    float speed = sqrtf(vx * vx + vz * vz) * 0.05f;
    ob.mStandingObjSpeed = speed > 1.0f ? 1.0f : speed;

    // the ground object's acceleration in the Biped's frame (x right, z forward), * 0.025, length <= 1, smoothed 0.96
    float lx = 0.0f, lz = 0.0f;
    if (tr.valid)
    {
        const float ax = (vx - tr.lastVel[0]) * 60.0f, ay = (vy - tr.lastVel[1]) * 60.0f, az = (vz - tr.lastVel[2]) * 60.0f;
        const rw::math::vpu::Matrix44Affine &m = biped.mTransform;
        lx = (ax * (float)m.GetX().GetX() + ay * (float)m.GetX().GetY() + az * (float)m.GetX().GetZ()) * 0.025f;
        lz = (ax * (float)m.GetZ().GetX() + ay * (float)m.GetZ().GetY() + az * (float)m.GetZ().GetZ()) * 0.025f;
        const float len = sqrtf(lx * lx + lz * lz);
        if (len > 1.0f)
        {
            lx /= len;
            lz /= len;
        }
    }
    tr.valid = true;
    tr.lastVel[0] = vx;
    tr.lastVel[1] = vy;
    tr.lastVel[2] = vz;
    tr.disp[0] = tr.disp[0] * 0.96f + lx * 0.04f;
    tr.disp[1] = tr.disp[1] * 0.96f + lz * 0.04f;
    ob.mStandingObjDispX = tr.disp[0];
    ob.mStandingObjDispZ = tr.disp[1];
}

} // namespace OffBoard
} // namespace Mods
