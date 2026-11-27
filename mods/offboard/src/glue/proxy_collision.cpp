// glue/proxy_collision.cpp - the off-board proxy collision (MOD_DESIGN R2) on Skate 1's collision world.
//
// sk83 gives the off-board skeleton two extra simulated parts, 24 (inner) and 25 (outer): capsules of half height 0.1
// and radius 0.3 / 0.6 (read from sk83_na_m's SkeletonBody mVolumes[24] / [25]: type 2, hh 0.1, radius 0.3 / 0.6,
// world group), driven every update to the Biped's proxy transform (Skeleton::UpdateProxyTransform 0x82E750C8, at
// BipedOutput::mProxyCentre, about 1.25 m above the ground). After the physics step, Skeleton::UpdateRecords with the
// proxy volume on (0x82E81C88) copies the two parts' translation errors (SkeletonState +0x2D50 / +0x2D60: physics
// position - drive target) into Skeleton +0x3F20 / +0x3F30, the Biped's inner / outer collision push-out
// (BipedInput +0xB0 / +0xC0: UpdateCollisionAdjust moves the root out of the wall, UpdateVelocity removes the velocity
// into it, the intents turn the skater away from it). With the proxy volume off (0x82E79330) both are 0.
//
// Skate 1's SkeletonBody has no such parts, and the mod left both inputs at 0: running into a wall the Biped kept
// walking into it while the ragdoll parts were stopped by it (the glitch). Here each part is a body of its own kept
// by the mod (Player::proxyBody): every update it sweeps (a fat line test, i.e. a swept sphere of the part's radius)
// from where it was towards the new proxy centre and, on a hit, stops at the surface and slides along it (3 sweeps),
// as the hard-driven rigid part does; its error (body - target) is the push-out. Being swept, it cannot tunnel
// through thin walls or fences at a sprint, and as a sphere it is stopped by ledges below its centre too (the first
// version cast 16 horizontal rays at the centre's height: waist-high walls were missed, the hips hit them and the
// collision wipeout fired at a run). The capsules' half heights (along the proxy's forward axis) are left out.
//
// RETAIL (session 35; Skate 3 TU default.xex, the user's reference): the parts are smaller and placed differently.
// SkeletonBody set-up 0x82BE4900 -> 0x82BE5180(part, radius, half height, mass): part 24 (inner) radius 0.23, hh 0.1,
// mass 0.1; part 25 (outer) radius 0.36, hh 0.26, mass 0.01 (sk83's kSkeleton_Proxy* cvars 0.3 / 0.1 and 0.6 / 0.1,
// folded to these constants). Skeleton::UpdateHookPositions 0x82BE18B8 hooks part 25 to the proxy transform, whose
// centre is the Biped's UpdateProxyCentre 0x82D80548 (0.95 m above the ground under the predicted COM; sk83 1.25 m),
// and part 24 to a second copy raised by height + 0.3 (UpdateProxyTransform 0x82BDE310; 0.24 walking: 1.49 m). With
// sk83's 0.6 m outer part the skater could not pass any opening under 1.2 m (a gate between posts stopped him on its
// sides, user report 2026-11-28); retail's outer part is 0.72 m wide.

#include "glue/proxy_collision.h"
#include "glue/worldquery.h"
#include "glue/ob_views.h"

#include "sk8pc/log.h"
#include <math.h>
#include <stdlib.h>

namespace Mods {
namespace OffBoard {

namespace {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

const float kProxyRadius[2] = { 0.23f, 0.36f };   // RETAIL parts 24 / 25 (0x82BE4900; sk83 0.3 / 0.6)
const int kSlideIterations = 3;
const float kContactGap = 0.002f;   // a part stops this short of the surface it hits (m)
const float kMaxBodyLag = 1.0f;     // a part further than this from its target starts at it (teleports)

// TEST ONLY (OFFBOARD_TRACE_WALL=1): every 300 calls, the nearest walls around the proxy (72 horizontal rays, 40 m),
// to find walls to run into from the test spawn.
void ProbeWalls(OBP::IWorld *world, const Vector3 &centre)
{
    static int calls = 0;
    if ((calls++ % 300) != 0)
        return;
    sk8pc::Logf("[offboard] wallprobe from %.2f,%.2f,%.2f\n", (float)centre.GetX(), (float)centre.GetY(), (float)centre.GetZ());
    for (int chunk = 0; chunk < 72; chunk += 24)
    {
        OBP::LineBatch *batch = world->AcquireLineBatch("ProxyProbe", 0u);
        if (batch == NULL)
            return;
        batch->Begin();
        for (int i = 0; i < 24; ++i)
        {
            const float a = 6.2831853f * (float)(chunk + i) / 72.0f;
            const Vector3 d(sinf(a), 0.0f, cosf(a));
            batch->AddTest(centre, centre + d * VecFloat(40.0f), 0.0f, 0u, 0, 0, 0);
        }
        batch->End();
        batch->Sync();
        for (int i = 0; i < 24; ++i)
        {
            const OBP::LineBatchResult *hit = batch->GetResult(i);
            if (hit == NULL)
                continue;
            const Vector3 hp = *reinterpret_cast<const Vector3 *>(hit);
            const Vector3 n = *(reinterpret_cast<const Vector3 *>(hit) + 1);
            sk8pc::Logf("[offboard] wallprobe dir=%d deg (x=sin z=cos) dist=%.2f hit=%.2f,%.2f,%.2f n=%.2f,%.2f,%.2f\n",
                        (chunk + i) * 5, rw::math::vpu::Magnitude(hp - centre).GetFloat(), (float)hp.GetX(), (float)hp.GetY(),
                        (float)hp.GetZ(), (float)n.GetX(), (float)n.GetY(), (float)n.GetZ());
        }
        batch->Release();
    }
}

} // namespace

void UpdateProxyCollision(Player &p, OBP::Skeleton &skel, bool inAir)
{
    static int traceWall = -1;
    if (traceWall < 0)
        traceWall = getenv("OFFBOARD_TRACE_WALL") ? 1 : 0;
    const Vector3 zero(0.0f, 0.0f, 0.0f);
    if (!skel.mSkeletonProxyVolumeEnabled)
    {
        skel.mBipedJobInput0 = zero;   // sk83 0x82E79330 with the proxy volume off
        skel.mBipedJobInput1 = zero;
        p.proxyBodyValid = false;
        return;
    }
    // Session 29: in the air (Biped_Air / LandingOnDeck) the parts do not collide with the cars. sk83 puts the proxy parts in
    // group 20 (SkeletonBody::SetUpNoCollision(20), Skeleton::SetOffBoardCollision 0x82E8CF18, also in Biped_Air: Enter sets
    // SCS_OFFBOARD) and gives the living world (cars, pedestrians) to the core body parts only (group 18, cvar
    // kSkeletonOB_CoreCollideWithLW "Core Collide with LW"; Skate 1's island likewise lets GR_LW_VEHICLE_SKATER hit only
    // the board / skeleton / ragdoll groups). The mod's ground proxy keeps the cars (session 28: the walking skater stops
    // at a car's side, user-approved), but in the air the 0.6 m outer part, centred on the COM, caught a car's roof edge
    // with the feet above it and the air push-out wipeouts (OB_30 / OB_32) bailed every jump onto a car (s29a_rl_*).
    // In the air the car is met by the trajectory (landing) tests and by Skate 1's skeleton parts (vehicle contact).
    // The air's car-free parts can end up overlapping a car (a jump that comes down under a bonnet's nose): for
    // kNoCarUpdatesAfterAir updates after the air the cars stay out (the air state still reads the push-out on its last
    // update, OB_32 bailed s29e_sj_front at 0.3 m), then the parts restart at the proxy centre.
    const int kNoCarUpdatesAfterAir = 10;
    if (inAir)
        p.proxyNoCarUpdates = kNoCarUpdatesAfterAir;
    else if (p.proxyNoCarUpdates > 0 && --p.proxyNoCarUpdates == 0)
        p.proxyBodyValid = false;
    SetProxyVehicles(p, p.proxyNoCarUpdates == 0);
    OBP::IWorld *world = GrabWorldOf(p);
    OBP::LineBatch *batch = world ? world->AcquireLineBatch("ProxyCollision", 0u) : NULL;
    SetProxyVehicles(p, true);   // every other user of GrabWorldOf (grab splines, tests) sees the cars
    if (batch == NULL)
        return;

    const rw::math::vpu::Matrix44Affine &proxy = skel.mProxyTransform;
    const Vector3 centre = proxy.wAxis;
    // RETAIL: part 24 (inner) is driven to the raised copy of the proxy transform, part 25 (outer) to the proxy transform
    const Vector3 targets[2] = { skel.mProxyTransformInner.wAxis, centre };
    if (traceWall && p.id == 0)
    {
        batch->Release();
        ProbeWalls(world, centre);
        batch = world->AcquireLineBatch("ProxyCollision", 0u);
        if (batch == NULL)
            return;
    }
    // Each proxy part is a body hard-driven to the proxy centre and stopped by the world: from where it was last
    // update it sweeps (fat line test = swept sphere of the part's radius) towards the new centre, and on a hit
    // slides along the surface it touched (up to kSlideIterations sweeps). Its error (body - target) is the push-out.
    // A part whose body is far from the target (teleport, first update) starts at the target.
    float pen[2] = { 0.0f, 0.0f };
    int hits[2] = { 0, 0 };
    for (int k = 0; k < 2; ++k)
    {
        const Vector3 target = targets[k];
        Vector3 body(p.proxyBody[k][0], p.proxyBody[k][1], p.proxyBody[k][2]);
        if (!p.proxyBodyValid || rw::math::vpu::Magnitude(body - target).GetFloat() > kMaxBodyLag)
            body = target;
        Vector3 goal = target;
        for (int it = 0; it < kSlideIterations; ++it)
        {
            const Vector3 delta = goal - body;
            const float len = rw::math::vpu::Magnitude(delta).GetFloat();
            if (len < 1.0e-4f)
                break;
            batch->Begin();
            batch->AddTest(body, goal, kProxyRadius[k], 0u, 0, 0, 0);
            batch->End();
            batch->Sync();
            const OBP::LineBatchResult *hit = batch->GetResult(0);
            if (hit == NULL)
            {
                body = goal;
                break;
            }
            ++hits[k];
            const float t = *reinterpret_cast<const float *>(reinterpret_cast<const char *>(hit) + 0x60);   // line parameter
            Vector3 n = *(reinterpret_cast<const Vector3 *>(hit) + 1);
            if (rw::math::vpu::Dot(n, delta).GetFloat() > 0.0f)
                n = -n;   // against the motion
            float back = t - kContactGap / len;
            if (back < 0.0f)
                back = 0.0f;
            body = body + delta * VecFloat(back);
            // slide: the rest of the way to the target, without the part into the surface
            const Vector3 rest = target - body;
            const float into = rw::math::vpu::Dot(rest, n).GetFloat();
            goal = body + (into < 0.0f ? rest - n * VecFloat(into) : rest);
        }
        p.proxyBody[k][0] = (float)body.GetX();
        p.proxyBody[k][1] = (float)body.GetY();
        p.proxyBody[k][2] = (float)body.GetZ();
        const Vector3 disp = body - target;
        pen[k] = rw::math::vpu::Magnitude(disp).GetFloat();
        (k == 0 ? skel.mBipedJobInput0 : skel.mBipedJobInput1) = disp;
    }
    p.proxyBodyValid = true;
    batch->Release();
    const int numWalls = hits[0] * 10 + hits[1];
    const float *wallDist = pen;

    if (traceWall && p.id == 0)
    {
        const Vector3 root = skel.mAnimToWorldTransform.wAxis;
        const Vector3 i0 = skel.mBipedJobInput0, o0 = skel.mBipedJobInput1;
        const Vector3 ic = targets[0];
        sk8pc::Logf("[offboard] wall root=%.3f,%.3f,%.3f proxy=%.3f,%.3f,%.3f hits=%02d pen=%.3f inner=%.3f,%.3f,%.3f outer=%.3f,%.3f,%.3f innerc=%.3f,%.3f,%.3f\n",
                    (float)root.GetX(), (float)root.GetY(), (float)root.GetZ(), (float)centre.GetX(), (float)centre.GetY(),
                    (float)centre.GetZ(), numWalls, wallDist[1], (float)i0.GetX(), (float)i0.GetY(),
                    (float)i0.GetZ(), (float)o0.GetX(), (float)o0.GetY(), (float)o0.GetZ(), (float)ic.GetX(),
                    (float)ic.GetY(), (float)ic.GetZ());
    }
}

} // namespace OffBoard
} // namespace Mods
