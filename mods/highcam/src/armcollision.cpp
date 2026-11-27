// armcollision.cpp - the High Cam mod's port of Skate 3's camera arm collision test (hooks HC10 / HC11 / HC12).
//
// Skate 1's LogicalCameraPositioner line tests the camera arm from its anchor. HC6 moves that anchor down to Skate 3's
// arm pivot (0.3 m along the up axis, Skate 1 hangs the arm 1.0 m up), so while a converted high shot plays the arm
// test starts 0.3 m above the deck: a low rail beside the board then touches the swept sphere at its start. Skate 1
// takes that as an anchor inside collision (anchor pushed 0.37 m up or down, every update) or as a camera too close to
// the subject (heading / elevation cut to the avoidance angles): one-update camera jumps of 1.6 - 2.4 m (hdm8 2.4 m
// riding into the 0.56 m tutorial rail; cc2r 1.59 / 2.14 / 1.97 m riding along it, Skate 3 cc_along1 never collides).
//
// Skate 3 (sk83_na_m) keeps the arm pivot and the collision starts apart. Iris::Rig::UpdateCameraPositioner
// (0x830FCA38) hands the positioner three collision start positions (LogicalCameraPositioner::AddCollisionStartPosition
// 0x830F13B8): the subject's reference positions 3 (the centre of mass, PhysOut SystemReckoning), 0 (the skeleton head)
// and 7 (the skeleton root) + 0.15 m along the subject's up axis (filled by 0x830E91A0; measured standing: 1.04 m,
// 1.68 m, 0.15 m above the root, sk83col.py). LogicalCameraPositioner::PositionCamera (0x830FC628):
//  - the first attempt (0x830FC310) line tests the arm from all three starts to the camera in one batch: any clear line
//    and the camera is valid as it is; only when all three hit is the hit of the first (centre of mass) line used;
//  - a hit moves the camera to start + (camera - start) x t; a camera within minimum distance + radius of the start is too
//    close. sk83 pushed a start hit at its own position 0.05 m out of the surface and retried from there (0x830F43E8 /
//    0x830F6EB0): retail (PositionCamera 0x82E01BA0) removed that, the cut-short arm stands;
//  - a too-close camera without retrying keeps the cut-short arm (as a colliding one); Skate 3 has no move to the
//    avoidance heading / elevation there (Skate 1's mUsesAvoidance branch, skipped by HC12).
// Kept from Skate 1: the arm sphere radius (the PC near-plane radius; Skate 3's is 0.13 m), its minimum distance and its
// line test (the simulation island octree, the positioner's own query buffers). Retail adds a collision lift (the arm
// rises when the ideal camera position is blocked close behind the skater, UpdateLift) and clamps the elevation to
// +-80 deg. With the mod off, or while no converted high shot plays, Skate 1's positioner runs as is.

#include "highcam_hooks.h"
#include "highcam_internal.h"
#include "camera/controllers/game/rig.h"
#include "camera/controllers/game/LogicalCameraPositioner.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicsworld.h"
#include "physics/physicsisland.h"
#include "rw/collision/volumelinequery.h"
#include "sim/sim.h"
#include "sk8pc/log.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <mutex>

namespace Mods {
namespace HighCam {

namespace {

const float kRootStartUp = 0.15f;          // Skate 3: reference position 7 + 0.15 x the subject's up axis (0x820AA4C8)
const float kDeg = 0.017453292f;
const float kMaxElevation = 80.0f * kDeg;  // retail Rig::UpdateCameraPositioner (0x82E037F0): elevation clamp +-80 deg (sk83 84.27)
const float kLiftCap = 50.0f * kDeg;       // retail collision lift cap on board (60 in BipedAir)
const float kLiftArm = 2.5f;               // the lift looks at the first 2.5 m of the arm
const float kStickDownSign = 1.0f;         // Skate 1's right stick up / down value is negative pulled down, as retail's (session 31 stick1: RDOWN -> -1)
enum { kNumStarts = 3, kMaxPositioners = 8 };

struct PositionerRecord
{
    const Sk8::Camera::LogicalCameraPositioner *positioner;
    bool owned;        // a converted high shot plays for this camera: Skate 3's test
    bool first;        // the next attempt is the first of this update (the batched test)
    float starts[kNumStarts][3];
    float start[3];    // Skate 3's positioner +240: the first start, pushed out of collision by retries
    float distValue, distVelocity;   // Skate 3's distance tracker (value as left last update, velocity)
    float distOverride;              // HC14: the arm length measured at an anchor change, taken by this update's positioning
    bool distOverrideSet;
    float requested;                 // the arm length requested (last DistanceTracker call)
    // retail's collision lift (CameraMan::UpdateRig 0x82DFEE80, rig +364): raises the arm when the ideal camera position
    // (no lift) is blocked closer than 2.5 m; the ideal probe runs with the first attempt and is used the next update
    float lift;                      // radians added to the elevation (after the drop predictor offset)
    float clearLength;               // the ideal probe's clear length (metres; large: clear)
    bool probe;                      // this update's first attempt probes the ideal position
    float idealElevation, idealHeading;
    rw::math::vpu::Matrix44Affine anchor;
    // retail Rig::UpdateAnchorChange extrapolates the camera by its velocity unless it collided last update
    float lastCam[3];
    bool lastCamValid, collided;
    float collidedArm;     // retail PositionCamera: a colliding camera snaps the arm to |camera - pivot|, at rest
    bool trackedEarly;     // the arm tracker ran before this update's positioning (ArmBeforePositioning)
};
PositionerRecord gPositioners[kMaxPositioners];
std::recursive_mutex gPositionerLock;   // recursive: HC14 sets the rig elevation (-> HC15) while it is held
int gTrace = -1;

PositionerRecord *RecordOf(const Sk8::Camera::LogicalCameraPositioner *positioner, bool create)
{
    for (int i = 0; i < kMaxPositioners; ++i)
        if (gPositioners[i].positioner == positioner)
            return &gPositioners[i];
    if (!create)
        return NULL;
    for (int i = 0; i < kMaxPositioners; ++i)
        if (gPositioners[i].positioner == NULL)
        {
            gPositioners[i] = PositionerRecord();   // zeroed (value-initialised)
            gPositioners[i].positioner = positioner;
            gPositioners[i].clearLength = 1e6f;   // no probe yet: clear
            return &gPositioners[i];
        }
    return NULL;
}

struct Hit
{
    bool hit;
    float t, pos[3], normal[3];
};

Hit LineTest(const float a[3], const float b[3], float radius, Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery)
{
    Hit h;
    h.hit = false;
    const rw::math::vpu::Vector3 va(a[0], a[1], a[2]), vb(b[0], b[1], b[2]);
    // Skate 1's ArmCollisionTest: no test for an arm of no length
    if (fabsf(a[0] - b[0]) <= rw::math::fpu::SMALL_FLOAT && fabsf(a[1] - b[1]) <= rw::math::fpu::SMALL_FLOAT && fabsf(a[2] - b[2]) <= rw::math::fpu::SMALL_FLOAT)
        return h;
    const rw::collision::VolumeLineSegIntersectResult *r =
        Sk8::TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland().LineCollisionTestOctree(va, vb, radius, true, buffer, lineQuery);
    if (r == NULL || rw::math::vpu::IsAnyNaN(r->position))
        return h;
    h.hit = true;
    h.t = r->lineParam;
    h.pos[0] = static_cast<float>(r->position.GetX()); h.pos[1] = static_cast<float>(r->position.GetY()); h.pos[2] = static_cast<float>(r->position.GetZ());
    h.normal[0] = static_cast<float>(r->normal.GetX()); h.normal[1] = static_cast<float>(r->normal.GetY()); h.normal[2] = static_cast<float>(r->normal.GetZ());
    return h;
}

float Dist2(const float a[3], const float b[3])
{
    const float d[3] = { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
    return d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
}

/// sub_830F43E8: the result of one arm line from `start` (= p->start) to the camera.
int Resolve(PositionerRecord *p, const float start[3], const Hit &h, float radius, float minDistance, float cam[3])
{
    if (h.hit)
    {
        const float t = h.t < 0.0f ? 0.0f : (h.t > 1.0f ? 1.0f : h.t);
        for (int i = 0; i < 3; ++i)
            cam[i] = start[i] + (cam[i] - start[i]) * t;
        // sk83 pushed the start out of a surface hit at the start and retried (0x830F43E8 / 0x830F6EB0); retail removed both
        // (PositionCamera 0x82E01BA0): the cut-short arm stands (too close / colliding)
    }
    const float nearDistance = minDistance + radius;
    if (Dist2(cam, p->start) <= nearDistance * nearDistance)
        return Sk8::Camera::LogicalCameraPositioner::ePositionResult_TooClose;
    return h.hit ? Sk8::Camera::LogicalCameraPositioner::ePositionResult_ValidButColliding : Sk8::Camera::LogicalCameraPositioner::ePositionResult_Valid;
}

// HC14 (with HC6 / HC10): Skate 3's Rig::UpdateAnchorChange (0x830F74D0). When the rig is flagged (byte +473 bit 0x40,
// set by CameraMan::UpdateRigSubjectMatrix on an anchor change, the new anchor taken without a velocity), the rig
// measures the camera from the new pivot (anchor x / z, pivot height +384): delta = camera - pivot, Euler angles of its
// direction (Math::EulerXYZFromNormalizedVector) -> requested heading +304 and elevation +316 (less the subject's +324 /
// +320), arm length +404 = |delta|, then UpdateHeadingTrackerInstant / UpdateElevationTrackerInstant: the camera stays
// where it is and the trackers start from rest. The grind start is one (air -> grind anchor): Skate 3's arm goes 3.00 ->
// 3.25 m there (rl4 u421, tracker velocity 0) and closes on the grind's 2.30 m from that, which the anchor carry (session
// 11) never did (the arm stayed at the air arm, 0.2 s early). Here (HC6 takes the new anchor point at once): the
// heading / elevation of the last camera position from it go to the rig (as Skate 1's own avoidance re-target does) and
// the positioner, and the arm length to HC13's tracker at rest.
void ApplyAnchorChange(Sk8::Camera::Rig *rig, Sk8::Camera::LogicalCameraPositioner *positioner, const rw::math::vpu::Matrix44Affine &anchor,
                       PositionerRecord *p)
{
    using namespace rw::math::vpu;
    // retail (UpdateAnchorChange 0x82E03560) measures from the camera moved on by its velocity x dT (the positioner +288)
    // unless the positioner collided last update; the camera update is the fixed 1/60 s step, so the step is the last one
    Vector3 cam = positioner->GetCameraPosition();
    if (p->lastCamValid && !p->collided)
        cam = cam + (cam - Vector3(p->lastCam[0], p->lastCam[1], p->lastCam[2]));
    const Vector3 delta = cam - anchor.GetW();
    const float d = static_cast<float>(Magnitude(delta));
    if (d < 0.1f)
        return;
    const float dx = static_cast<float>(delta.GetX()), dy = static_cast<float>(delta.GetY()), dz = static_cast<float>(delta.GetZ());
    float s = dy / d;
    s = s > 1.0f ? 1.0f : (s < -1.0f ? -1.0f : s);
    const float e0 = asinf(s), h0 = atan2f(dx, dz);
    // CalculateCameraPosition's conventions (elevation / heading signs) are checked numerically: the pair that puts the
    // camera back where it is
    const float es[2] = { e0, -e0 }, hs[4] = { h0, -h0, h0 + 3.14159265f, 3.14159265f - h0 };
    float bestE = e0, bestH = h0, best = 1e30f;
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 4; ++j)
        {
            const Vector3 c = Sk8::Camera::LogicalCameraPositioner::CalculateCameraPosition(anchor, GetVector3_Zero(), es[i], hs[j], d);
            const float err = static_cast<float>(MagnitudeSquared(c - cam));
            if (err < best) { best = err; bestE = es[i]; bestH = hs[j]; }
        }
    rig->SetRequestedHeading(bestH);
    // The rig's elevation leaves out what is added after its tracker (retail UpdateAnchorChange 0x82E03560: the angle less
    // the drop predictor offset, rig +360, and the collision lift, +364; HC9 / the lift add them back)
    const float rigE = bestE - RigElevationOffset(rig) - p->lift;
    // High Cam switched on live (highcam.cpp AdjustAnchor (c)): the rig's request still comes from the low shot (its
    // corrected elevation now, before the re-derivation); the difference to the camera's elevation from the high pivot
    // stays on the low shot's side of the transition (HC15)
    const bool liveSwitch = LiveSwitchAnchorChange(rig);
    const float lowRequest = static_cast<float>(rig->GetRequestedElevation().Radians());
    // Rig::SetRequestedElevation corrects its input for the rig's height offset (CorrectElevation, + the crouch angle):
    // find the input whose corrected elevation is the measured one (secant steps; the correction is smooth)
    float x0 = rigE, x1 = rigE + 0.1f;
    rig->SetRequestedElevation(x0);
    float f0 = static_cast<float>(rig->GetRequestedElevation().Radians()) - rigE;
    for (int it = 0; it < 8 && fabsf(f0) > 1e-4f; ++it)
    {
        rig->SetRequestedElevation(x1);
        const float f1 = static_cast<float>(rig->GetRequestedElevation().Radians()) - rigE;
        if (fabsf(f1 - f0) < 1e-7f)
            break;
        const float x2 = x1 - f1 * (x1 - x0) / (f1 - f0);
        x0 = x1; f0 = f1; x1 = x2;
    }
    rig->SetRequestedElevation(fabsf(f0) <= 1e-4f ? x0 : x1);
    if (liveSwitch)
    {
        SetLiveSwitchBias(rig, rigE - lowRequest);   // next update: the low shot's request + this = the camera's elevation
    }
    rig->UpdateHeadingTrackerInstant();
    rig->UpdateElevationTrackerInstant();
    positioner->SetRequestedHeading(Math::Angle(bestH));
    positioner->SetRequestedElevation(Math::Angle(bestE));
    p->distOverride = d;
    p->distOverrideSet = true;
    p->distVelocity = 0.0f;
    if (gTrace < 0)
        gTrace = getenv("HIGHCAM_TRACE_ARM") ? 1 : 0;
    if (gTrace)
        sk8pc::Logf("[highcam] anchor change: arm %.3f heading %.3f elevation %.3f (fit error %.4f)\n", d, bestH, bestE, sqrtf(best));
}

// Retail's collision lift (CameraMan::UpdateRig 0x82DFEE80, rig +364, new since sk83) and elevation clamp (Rig::
// UpdateCameraPositioner 0x82E037F0, +-80 deg). Each update the camera's ideal position (the requested arm, heading and
// elevation without the lift) is line tested from the collision starts; when it is blocked within the first 2.5 m of the
// arm (clear length L, read the update after the probe), the arm rises: target = max(50 deg x (min(arm, 2.5) - L) /
// min(arm, 2.5) - drop predictor offset, 0), approached at 50 / 15 deg per update while it grows, 0.5 deg per update
// otherwise. Retail negates the target on the ground for one input it reads (subject +480 .y < -0.2, not identified): not
// ported. The lift and the clamp apply to the positioner's elevation (the rig's tracker does not see them).
void UpdateLift(const Sk8::Camera::Rig *rig, Sk8::Camera::LogicalCameraPositioner *positioner, const rw::math::vpu::Matrix44Affine &anchor,
                PositionerRecord *p)
{
    const float elevation = static_cast<float>(positioner->GetElevation().Radians());
    p->idealElevation = elevation;
    p->idealHeading = static_cast<float>(positioner->GetHeading().Radians());
    p->anchor = anchor;
    p->probe = true;
    float target = 0.0f;
    const float arm = p->requested > 0.0f ? (p->requested < kLiftArm ? p->requested : kLiftArm) : 0.0f;
    if (arm > 0.0f && p->clearLength < arm)
    {
        float ratio = (arm - p->clearLength) / arm;
        ratio = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
        target = kLiftCap * ratio - RigElevationOffset(rig);
        target = target > 0.0f ? target : 0.0f;
        // retail: on the ground with the look stick (Subject::GetLookStickPosition, the right stick) pulled down past 0.2
        // the arm goes down instead (CameraMan::UpdateRig 0x82DFF578: GetIsSubjectOnGround, then .y < -0.2)
        if (rig->GetSubjectState() == Sk8::Camera::Rig::SS_ONGROUND && kStickDownSign * LookStickUpDown(rig) < -0.2f)
            target = -target;
    }
    const bool growing = (target > 0.0f && p->lift < target) || (target < 0.0f && p->lift > target);
    const float step = growing ? kLiftCap / 15.0f : kLiftCap * 0.01f;
    const float d = target - p->lift;
    p->lift = fabsf(d) <= step ? target : p->lift + (d > 0.0f ? step : -step);
    p->lift = p->lift > kMaxElevation ? kMaxElevation : (p->lift < -kMaxElevation ? -kMaxElevation : p->lift);
    float e = elevation + p->lift;
    e = e > kMaxElevation ? kMaxElevation : (e < -kMaxElevation ? -kMaxElevation : e);
    positioner->SetRequestedElevation(Math::Angle(e));
    if (gTrace < 0)
        gTrace = getenv("HIGHCAM_TRACE_ARM") ? 1 : 0;
    if (gTrace)
    {
        const float stick = LookStickUpDown(rig);
        if (fabsf(stick) > 0.3f)
            sk8pc::Logf("[highcam] look stick up/down %.2f\n", stick);
    }
    if (gTrace && (p->lift != 0.0f || target != 0.0f))
        sk8pc::Logf("[highcam] lift clear %.2f target %.1f lift %.1f deg\n", p->clearLength, target / kDeg, p->lift / kDeg);
}

} // namespace

void BindPositioner(const Sk8::Camera::Rig *rig, const Sk8::Camera::LogicalCameraPositioner *positioner, const rw::math::vpu::Matrix44Affine &anchor)
{
    if (rig == NULL || positioner == NULL)
        return;
    const bool owned = HighShotWeightOfRig(rig) > 0.0f;
    const bool anchorChange = TakeAnchorChange(rig) && owned;
    std::lock_guard<std::recursive_mutex> guard(gPositionerLock);
    PositionerRecord *p = RecordOf(positioner, owned);
    if (p == NULL)
        return;
    p->owned = owned;
    p->first = true;
    p->trackedEarly = false;
    if (!owned)
        return;
    // Skate 3's collision starts (Iris::Rig::UpdateCameraPositioner): the centre of mass, the head and the root + 0.15 m up
    const Sk8::Physics::PhysOut *physOut = rig->GetPhysOut();
    const rw::math::vpu::Vector3 com = physOut->GetSystemReckoning()->GetCentreOfMass();
    const rw::math::vpu::Vector3 head = physOut->GetSkeleton()->GetSkeletonHeadPos();
    const rw::math::vpu::Matrix44Affine &root = physOut->GetSkeleton()->GetSkeletonRootMatrix();
    const rw::math::vpu::Vector3 low = root.GetW() + root.GetY() * rw::math::vpu::VecFloat(kRootStartUp);
    const rw::math::vpu::Vector3 *v[kNumStarts] = { &com, &head, &low };
    for (int s = 0; s < kNumStarts; ++s)
    {
        p->starts[s][0] = static_cast<float>(v[s]->GetX());
        p->starts[s][1] = static_cast<float>(v[s]->GetY());
        p->starts[s][2] = static_cast<float>(v[s]->GetZ());
    }
    if (anchorChange)
        ApplyAnchorChange(const_cast<Sk8::Camera::Rig *>(rig), const_cast<Sk8::Camera::LogicalCameraPositioner *>(positioner), anchor, p);
    UpdateLift(rig, const_cast<Sk8::Camera::LogicalCameraPositioner *>(positioner), anchor, p);
    const rw::math::vpu::Vector3 camNow = positioner->GetCameraPosition();
    p->lastCam[0] = static_cast<float>(camNow.GetX());
    p->lastCam[1] = static_cast<float>(camNow.GetY());
    p->lastCam[2] = static_cast<float>(camNow.GetZ());
    p->lastCamValid = true;
    static int posTrace = -1;   // HIGHCAM_TRACE_POS=1: the rig / positioner state per update (offboard_runs\s18\postrace.py)
    if (posTrace < 0)
        posTrace = getenv("HIGHCAM_TRACE_POS") ? 1 : 0;
    if (posTrace)
    {
        Sk8::Camera::Rig *r = const_cast<Sk8::Camera::Rig *>(rig);
        const rw::math::vpu::Vector3 cam = positioner->GetCameraPosition();
        sk8pc::Logf("[highcam] pos ss=%d ac=%d subj_y=%.3f ref=%.3f anc=%.3f,%.3f,%.3f root_y=%.3f etrk=%.4f ereq=%.4f epos=%.4f arm=%.3f cam_y=%.3f htrk=%.1f hreq=%.1f hpos=%.1f mir=%.2f\n",
                    (int)rig->GetSubjectState(), anchorChange ? 1 : 0, static_cast<float>(r->GetSubjectMatrix().GetW().GetY()), rig->GetReferenceHeight(),
                    static_cast<float>(anchor.GetW().GetX()), static_cast<float>(anchor.GetW().GetY()), static_cast<float>(anchor.GetW().GetZ()), static_cast<float>(root.GetW().GetY()),
                    static_cast<float>(rig->GetCurrentElevation().Radians()), static_cast<float>(rig->GetRequestedElevation().Radians()),
                    static_cast<float>(positioner->GetElevation().Radians()), p->distValue, static_cast<float>(cam.GetY()),
                    static_cast<float>(rig->GetCurrentHeading().Degrees()), static_cast<float>(r->GetRequestedHeading(false).Degrees()),
                    static_cast<float>(positioner->GetHeading().Degrees()), rig->GetHeadingMirroringMultiplier());
    }
}

// HC15 Rig::CorrectElevation: Skate 1 turns the shot's elevation into the arm's (the camera height less the rig's
// YOffset) with the REQUESTED arm length, which matched the arm Skate 1 pulls in at once. With HC13 the arm closes on the
// request over a second (a grind: 3.25 -> 2.30 m) and the correction for 2.3 m on a 3.2 m arm put the camera ~0.6 m low
// (gr6: 1.07 m above the deck at +20 updates, Skate 3 rl3 1.52; pitch -3.6 vs -13.1). While HC13 runs, the correction
// uses the arm as tracked (last update's value).
// Rig::CorrectElevation (HC15) asks this, then corrects with `arm` and adds `bias`; that inner call asks again and gets
// false (gInnerCorrection), so it corrects as Skate 1 does.
bool ElevationCorrection(const Sk8::Camera::Rig *rig, const Sk8::Camera::LogicalCameraPositioner *positioner, float armLength, float &arm,
                         float &bias)
{
    static thread_local bool gInnerCorrection = false;
    if (gInnerCorrection)
    {
        gInnerCorrection = false;
        return false;
    }
    arm = armLength;
    {
        std::lock_guard<std::recursive_mutex> guard(gPositionerLock);
        const PositionerRecord *p = RecordOf(positioner, false);
        if (p != NULL && p->owned && p->distValue > 0.0f)
            arm = p->distValue;
    }
    bias = LiveSwitchBias(rig);
    if (arm == armLength && bias == 0.0f)
        return false;
    gInnerCorrection = true;
    return true;
}

// HC14 (LogicalCameraPositioner::Update, before PositionCamera): the arm length measured at an anchor change goes into the
// positioner's distance tracker at rest for this update's position. The positioner places the camera with last update's
// tracker value and only then updates the tracker: set from UpdateDistanceTracker (HC13), the measured arm came one
// update late and the camera stepped by the difference (gr11: air -> skateboard -> grind anchors on two updates, a
// 0.5 m step out and back).
static bool TakeArmOverride(PositionerRecord *p, float &armLength)
{
    if (p == NULL || !p->owned || !p->distOverrideSet)
        return false;
    p->distOverrideSet = false;
    p->distValue = p->distOverride;
    p->distVelocity = 0.0f;
    armLength = p->distOverride;
    return true;
}

bool OwnsPositioner(const Sk8::Camera::LogicalCameraPositioner *positioner)
{
    std::lock_guard<std::recursive_mutex> guard(gPositionerLock);
    const PositionerRecord *p = RecordOf(positioner, false);
    return p != NULL && p->owned;
}

bool ArmCollision(const Sk8::Camera::LogicalCameraPositioner *positioner, float radius, float minDistance, bool retrying,
                  Sk8::Physics::OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery,
                  rw::math::vpu::Vector3 &cameraPos, int &result)
{
    std::lock_guard<std::recursive_mutex> guard(gPositionerLock);
    PositionerRecord *p = RecordOf(positioner, false);
    if (p == NULL || !p->owned)
        return false;
    float cam[3] = { static_cast<float>(cameraPos.GetX()), static_cast<float>(cameraPos.GetY()), static_cast<float>(cameraPos.GetZ()) };
    const float cam0[3] = { cam[0], cam[1], cam[2] };
    int clear = -1;
    if (p->first)
    {
        // sub_830FC310: every start's line in one batch; one clear line and the camera stays
        p->first = false;
        memcpy(p->start, p->starts[0], sizeof(p->start));
        Hit first;
        first.hit = false;
        for (int s = 0; s < kNumStarts && clear < 0; ++s)
        {
            const Hit h = LineTest(p->starts[s], cam, radius, buffer, lineQuery);
            if (!h.hit)
                clear = s;
            else if (s == 0)
                first = h;
        }
        result = clear >= 0 ? Sk8::Camera::LogicalCameraPositioner::ePositionResult_Valid : Resolve(p, p->starts[0], first, radius, minDistance, cam);
        if (p->probe)
        {
            // retail's ideal-camera probe (0x82E01EA8): the camera without the lift, from the same starts; any clear line is
            // clear, else the longest clear stretch
            p->probe = false;
            const rw::math::vpu::Vector3 ideal = Sk8::Camera::LogicalCameraPositioner::CalculateCameraPosition(
                p->anchor, rw::math::vpu::GetVector3_Zero(), p->idealElevation, p->idealHeading, p->requested);
            const float idealPos[3] = { static_cast<float>(ideal.GetX()), static_cast<float>(ideal.GetY()), static_cast<float>(ideal.GetZ()) };
            float clearLength = 0.0f;
            for (int s = 0; s < kNumStarts; ++s)
            {
                const Hit h = LineTest(p->starts[s], idealPos, radius, buffer, lineQuery);
                if (!h.hit)
                {
                    clearLength = 1e6f;
                    break;
                }
                const float len = sqrtf(Dist2(p->starts[s], idealPos)) * (h.t < 0.0f ? 0.0f : (h.t > 1.0f ? 1.0f : h.t));
                clearLength = len > clearLength ? len : clearLength;
            }
            p->clearLength = clearLength;
        }
    }
    else
    {
        // sub_830F6EB0: a retry, one line from the (pushed) start
        if (Dist2(p->start, cam) <= 1.5e-5f * 1.5e-5f)
        {
            const float nearDistance = minDistance + radius;
            result = Dist2(cam, p->start) <= nearDistance * nearDistance ? Sk8::Camera::LogicalCameraPositioner::ePositionResult_TooClose
                                                         : Sk8::Camera::LogicalCameraPositioner::ePositionResult_Valid;
        }
        else
        {
            const float start[3] = { p->start[0], p->start[1], p->start[2] };
            result = Resolve(p, start, LineTest(start, cam, radius, buffer, lineQuery), radius, minDistance, cam);
        }
    }
    // Retail keeps a too-close camera's cut-short arm as a colliding camera (PositionCamera 0x82E01BA0: results 1 and 2 snap
    // the arm, no retry); sk83 retried it while retrying (turning around the anchor, 0x830FC884), Skate 1 goes back to its
    // last good position or the avoidance angles
    (void)retrying;
    if (result == Sk8::Camera::LogicalCameraPositioner::ePositionResult_TooClose)
        result = Sk8::Camera::LogicalCameraPositioner::ePositionResult_ValidButColliding;
    cameraPos.Set(cam[0], cam[1], cam[2]);
    p->collided = result != Sk8::Camera::LogicalCameraPositioner::ePositionResult_Valid;
    if (p->collided)
    {
        const rw::math::vpu::Vector3 pivot = p->anchor.GetW();
        const float pv[3] = { static_cast<float>(pivot.GetX()), static_cast<float>(pivot.GetY()), static_cast<float>(pivot.GetZ()) };
        p->collidedArm = sqrtf(Dist2(cam, pv));
    }
    if (gTrace < 0)
        gTrace = getenv("HIGHCAM_TRACE_ARM") ? 1 : 0;
    if (gTrace && result != Sk8::Camera::LogicalCameraPositioner::ePositionResult_Valid)
        sk8pc::Logf("[highcam] arm result %d clear %d cam %.3f,%.3f,%.3f -> %.3f,%.3f,%.3f start %.3f,%.3f,%.3f\n", result, clear,
                    cam0[0], cam0[1], cam0[2], cam[0], cam[1], cam[2], p->start[0], p->start[1], p->start[2]);
    return true;
}

namespace {
// Iris::LogicalCameraPositioner::UpdateDistanceTracker (sk83 0x830F6E28; retail inlined in the positioner update
// 0x82E01948): without a collision (and no hard cut) the arm length follows the request both ways with Iris::Tracker<float>
// (0x830EA2F0, retail 0x82E08640): speed clamp 7, acceleration clamp 10 (100 below 1.05 m), smoothing 0.8, flag +56 on
// (moving away from the target stops at once) (measured, rl4). Skate 1 pulls the arm in at once whenever the request is
// shorter: the high grind shot's shorter arm arrived within 30 updates (gr2) where Skate 3 is still closing in at the
// grind's end (rl3 / rl4: 3.10 -> 2.30 m over 65 updates).
float TrackArm(PositionerRecord *p, float dT, float value, float requested)
{
    const float kSpeedClamp = 7.0f, kAccelerationClamp = 10.0f, kShortAccelerationClamp = 100.0f, kShortArm = 1.05f;
    const float kSmoothing = 0.8f;
    p->requested = requested;
    if (fabsf(value - p->distValue) > 1e-4f)   // set from outside (a teleport): Skate 3 zeroes the speed
        p->distVelocity = 0.0f;
    const float diff = requested - value;
    if (p->distVelocity * diff < 0.0f)
        p->distVelocity = 0.0f;
    const float invDT = 1.0f / dT;
    float acceleration = (invDT * diff - p->distVelocity) * invDT;
    const float accelerationClamp = value < kShortArm ? kShortAccelerationClamp : kAccelerationClamp;
    if (acceleration * diff > 0.0f && fabsf(acceleration) > accelerationClamp)
        acceleration = acceleration / fabsf(acceleration) * accelerationClamp;
    p->distVelocity = acceleration * dT + p->distVelocity;
    if (fabsf(p->distVelocity) > kSpeedClamp)
        p->distVelocity = p->distVelocity / fabsf(p->distVelocity) * kSpeedClamp;
    const float next = p->distVelocity * dT + value;
    const float out = (next - value) * (1.0f - kSmoothing) + value;
    p->distValue = out;
    return out;
}
} // namespace

// HC14 / HC13 (LogicalCameraPositioner::Update, before PositionCamera). (1) The arm length measured at an anchor change
// goes into the positioner's distance tracker at rest for this update's position (set from UpdateDistanceTracker, the
// measured arm came one update late and the camera stepped by the difference, gr11). (2) Otherwise retail runs its arm
// tracker before positioning (sk83 and Skate 1: after), from the arm a colliding camera snapped to (|camera - pivot|, at
// rest; Skate 1 snaps the tracker to the request instead).
bool ArmBeforePositioning(const Sk8::Camera::LogicalCameraPositioner *positioner, float dT, float value, float requested, float &armLength)
{
    std::lock_guard<std::recursive_mutex> guard(gPositionerLock);
    PositionerRecord *p = RecordOf(positioner, false);
    if (p == NULL || !p->owned)
        return false;
    if (TakeArmOverride(p, armLength))
    {
        p->collided = false;
        p->trackedEarly = true;
        return true;
    }
    if (dT <= 0.0f)
        return false;
    if (p->collided)
    {
        value = p->collidedArm;
        p->distValue = value;
        p->distVelocity = 0.0f;
        p->collided = false;
    }
    armLength = TrackArm(p, dT, value, requested);
    p->trackedEarly = true;
    return true;
}

// HC13 LogicalCameraPositioner::UpdateDistanceTracker (after PositionCamera, no collision): the tracker already ran
// before this update's position (ArmBeforePositioning); the value stands.
bool DistanceTracker(const Sk8::Camera::LogicalCameraPositioner *positioner, float dT, float value, float requested, float &out)
{
    std::lock_guard<std::recursive_mutex> guard(gPositionerLock);
    PositionerRecord *p = RecordOf(positioner, false);
    if (p == NULL || !p->owned || dT <= 0.0f)
        return false;
    if (p->trackedEarly)
    {
        out = p->distValue;
        return true;
    }
    out = TrackArm(p, dT, value, requested);
    return true;
}

} // namespace HighCam
} // namespace Mods
