// camera/camera_offboard.cpp - Skate 3's off-board camera in Skate 1's camera (hooks H27..H34, H42..H44).
//
// Skate 1's off-board shots used its velocity compass (CompassNorth 0) behind the skateboard anchor: the camera swung
// behind wherever the skater moved, so a camera-relative stick that was not straight ahead chased the camera (spins,
// "walking backwards"). sk83's off-board shots (vault camera_shots offboard_ground / _air / _low_air / runout) are
// CompassNorth 6, Anchor 5 (DampedCOM) and, on the ground, UseFreeCamStick. Static RE (sk83_na_m) and the measured
// behaviour (verifier + read-only sampler of sk83ov.exe, ob_walkcam 2026-11-22):
//   * CompassNorth 6 = the leash (CameraCompass 0x830E89C0, heading slot +320): a point L kept kfCameraDist (2.0 m)
//     from the subject S (the effective skeleton root), dragged behind it like a trailer, never more than 30 deg from
//     the real camera; the right stick X turns it about S at up to kfMaxRotRate (180 deg/s), eased by kfRotBlend 0.9 /
//     kfRotBlendStop 0.95. Shot heading = HeadingOf(S - L) + PositionHeading (180). Measured: right stick full right
//     -> yaw step -0.0524 rad/frame (-180 deg/s), the camera orbits; released it coasts out in ~0.5 s.
//   * Anchor 5 = the damped COM (Iris::Subject +544 from PhysOut_SystemReckoning +0x40, the filter
//     PhysOutConditioner_Physics::UpdateDampedComPos 0x830DD9B0, clamped to kDampedCOMLimit 0.145 m of the COM).
//   * UseFreeCamStick = FreeCamManager::Update 0x830F5AE8: the elevation offset eases (FreeCamElevationSpeed 2 / 60
//     per frame) to right stick Y * FreeCamElevationOffset (30 deg) and back to 0 when released or on another shot;
//     Rig::UpdateCameraPositioner adds it after the elevation tracker. Measured: stick up 25 -> ~55 deg, down -> -5.
// The right stick reaches the camera only through the off-board look-at intents (OB_LookAtX / Y -> PPI +0xA64 / +0xA68,
// ActionGraphInputListener 0x827088C0): on board they are never set, so Skate 1's right-stick tricks are untouched.

#include "glue/port_prelude.h"
#include "offboard_hooks.h"

#include "glue/mod_state.h"
#include "glue/player.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "generated/attribsys/classes/camera_shots.h"

#include "camera/controllers/game/shotinstance.h"
#include "entity/actor.h"
#include "physics/iphysical.h"
#include "presentation/presentation.h"
#include "sk8pc/log.h"

#include <atomic>
#include <chrono>
#include <thread>

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace Mods {
namespace OffBoard {
namespace {

// sk83 cvars (group Camera_Biped_GTA, defaults; 0x833DCF68 / 0x833DD10C / 0x833DCF10 / 0x833DCFF0)
const float kfMaxRotRate = 180.0f;       // deg/s
const float kfCameraDist = 2.0f;         // m
const float kfRotBlend = 0.9f;
const float kfRotBlendStop = 0.95f;
const float kStickDeadZone = 0.3f;       // 0x830E89C0
const float kMaxLeashAngleCos = 0.866f;  // 30 deg
const float kDegToRad = 0.0174532925f;
// sk83 Physics cvars (UpdateDampedComPos 0x830DD9B0) and kDampedCOMLimit (0x833DD138)
const float kDampedComBlend = 0.05f, kDampedComBlendY = 0.03f;
const float kDampedComVelBlend = 0.05f, kDampedComVelBlendY = 0.03f;
const float kDampedComErrorBlend = 0.08f, kDampedComErrorIterBlend = 0.05f;
const float kDampedCOMLimit = 0.145f;
// sk83 vault camera / freecam (FreeCamManager 0x830F5AE8 through GameCameraParameters +936 / +944)
const float kFreeCamElevationOffset = 30.0f;   // deg
const float kFreeCamElevationSpeed = 2.0f;     // per second of 60 frames (no dt in sk83)
const float kFreeCamMaxElevation = 85.0f;      // deg
// the on-board camera anchor above the deck: anchorpoint.cpp up offset 0.5 + the rig YOffset 0.5
const float kOnBoardAnchorUp = 0.5f + 0.5f;

struct V
{
    float x, y, z;
};
inline V Make(float x, float y, float z) { V v = {x, y, z}; return v; }
inline V Of(const rw::math::vpu::Vector3 &v) { return Make((float)v.GetX(), (float)v.GetY(), (float)v.GetZ()); }
inline V Load(const float *f) { return Make(f[0], f[1], f[2]); }
inline void Store(float *f, const V &v) { f[0] = v.x; f[1] = v.y; f[2] = v.z; }
inline V Add(const V &a, const V &b) { return Make(a.x + b.x, a.y + b.y, a.z + b.z); }
inline V Sub(const V &a, const V &b) { return Make(a.x - b.x, a.y - b.y, a.z - b.z); }
inline V Mul(const V &a, float s) { return Make(a.x * s, a.y * s, a.z * s); }
inline float Dot(const V &a, const V &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V Cross(const V &a, const V &b) { return Make(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline float Len(const V &a) { return sqrtf(Dot(a, a)); }
inline V Norm(const V &a) { const float l = Len(a); return l > 0.0f ? Mul(a, 1.0f / l) : a; }

/// Rotation of v about the unit axis by angle (right-handed, as a quaternion rotation).
V Rotate(const V &v, const V &axis, float angle)
{
    const float c = cosf(angle), s = sinf(angle);
    return Add(Add(Mul(v, c), Mul(Cross(axis, v), s)), Mul(axis, Dot(axis, v) * (1.0f - c)));
}

/// sk83 0x830E87B0 / Skate 1 CameraCompass::HeadingFromDirection.
float HeadingOf(const V &v)
{
    if (v.y > 0.9998f)
        return 0.0f;
    return atan2f(-v.x, v.z);
}

float WrapPi(float a)
{
    const float twoPi = 6.28318548f;
    a = fmodf(a + 3.14159274f, twoPi);
    if (a < 0.0f)
        a += twoPi;
    return a - 3.14159274f;
}

/// ReferenceWeightDampedCOM of the sk83 camera_shots row named like the Skate 1 shot (0 when there is none).
float ShotDampedComWeight(const char *name)
{
    if (name == NULL || *name == '\0')
        return 0.0f;
    const Attrib::Collection *collection = Attrib::FindCollection(Attrib::Gen::camera_shots::ClassKey(), Attrib::StringToKey(name));
    if (collection == NULL)
        return 0.0f;
    const Attrib::Gen::camera_shots row(collection, 0);
    return row.ReferenceWeightDampedCOM();
}

/// UseFreeCamStick of the sk83 camera_shots row named like the Skate 1 shot (the mod's vault carries the off-board
/// shots' rows); false when there is none.
bool ShotUsesFreeCamStick(const char *name)
{
    if (name == NULL || *name == '\0')
        return false;
    const Attrib::Collection *collection = Attrib::FindCollection(Attrib::Gen::camera_shots::ClassKey(), Attrib::StringToKey(name));
    if (collection == NULL)
        return false;
    const Attrib::Gen::camera_shots row(collection, 0);
    return row.OptionUseFreeCamStick();
}

// OFFBOARD_TRACE_CAMR=1 (tests): the PRESENTED camera, as the Skate 3 sampler reads it. A thread polls the render
// thread's restored camera (CameraPresentation, ~1 kHz) and logs each new matrix ('[offboard] rc'), with player 0's
// last physics update (root, COM, damped COM anchor). Reads are racy; a torn matrix shows as a single odd row.
struct CamTraceSim
{
    std::atomic<int> seq;
    int u, off;
    float root[3], com[3], anchor[3];
};
CamTraceSim gCamTrace;

void CamTracePoller()
{
    using namespace std::chrono;
    const steady_clock::time_point t0 = steady_clock::now();
    float last[6] = {0, 0, 0, 0, 0, 0};
    for (;;)
    {
        std::this_thread::sleep_for(microseconds(500));
        ::Sk8::Presentation *pres = ::Sk8::Presentation::Get();
        if (pres == NULL)
            continue;
        const rw::math::vpu::Matrix44Affine m = pres->GetCameraPresentation().GetMatrix();
        const float c[6] = {(float)m.GetW().GetX(), (float)m.GetW().GetY(), (float)m.GetW().GetZ(),
                            (float)m.GetZ().GetX(), (float)m.GetZ().GetY(), (float)m.GetZ().GetZ()};
        if (memcmp(c, last, sizeof(c)) == 0)
            continue;
        memcpy(last, c, sizeof(c));
        int s0, u, off;
        float r[3], cm[3], a[3];
        do
        {
            s0 = gCamTrace.seq.load(std::memory_order_acquire);
            u = gCamTrace.u; off = gCamTrace.off;
            memcpy(r, gCamTrace.root, sizeof(r)); memcpy(cm, gCamTrace.com, sizeof(cm)); memcpy(a, gCamTrace.anchor, sizeof(a));
        } while ((s0 & 1) || gCamTrace.seq.load(std::memory_order_acquire) != s0);
        const float pitch = asinf(c[4] < -1.0f ? -1.0f : (c[4] > 1.0f ? 1.0f : c[4])) * 57.29578f;
        sk8pc::Logf("[offboard] rc t=%.6f u=%d st=%d cam=%.4f,%.4f,%.4f cpitch=%.4f root=%.4f,%.4f,%.4f com=%.4f,%.4f,%.4f dcom=%.4f,%.4f,%.4f\n",
                    duration<double>(steady_clock::now() - t0).count(), u, off ? 800 : 0, c[0], c[1], c[2], pitch,
                    r[0], r[1], r[2], cm[0], cm[1], cm[2], a[0], a[1], a[2]);
    }
}

void CamTracePublish(const Player &p, const V &com, const float *anchor)
{
    static int on = -1;
    if (on < 0)
    {
        on = getenv("OFFBOARD_TRACE_CAMR") ? 1 : 0;
        if (on)
            std::thread(CamTracePoller).detach();
    }
    if (!on || p.id != 0)
        return;
    const V r = Of(p.skeleton.mEffectiveSkeletonRootMatrix.GetW());
    gCamTrace.seq.fetch_add(1, std::memory_order_acq_rel);
    gCamTrace.u = p.s1Ppi != NULL ? p.s1Ppi->mUpdateCount : 0;
    gCamTrace.off = p.state.mIsOffboard ? 1 : 0;
    Store(gCamTrace.root, r); Store(gCamTrace.com, com); memcpy(gCamTrace.anchor, anchor, sizeof(gCamTrace.anchor));
    gCamTrace.seq.fetch_add(1, std::memory_order_acq_rel);
}

} // namespace

// Per physics update (H12, every state): sk83 PhysOutConditioner_Physics::UpdateDampedComPos (0x830DD9B0) on the COM and
// its velocity, and the camera's copy clamped to kDampedCOMLimit of the COM (sk83 Iris::Subject update 0x830EDB10).
// RETAIL (session 25, retail/src/offboard_phase_d.cpp): the filter is 0x82DE5978 with the same constants; the subject
// update 0x82DF69C0 steps the 7 camera anchor points with a fixed 1/60 where sk83 passed the frame dt (the anchor
// velocity = (position - previous) / dt, AnchorPoint::Update 0x82DF2950). Skate 1 already steps its whole camera with
// kUpdateTime (Sim.cpp: CameraManager::Update(kUpdateTime)) and this filter once per physics update with 1/60, so the
// retail fixed step is what the mod does at any frame rate (the presented camera is a blend of those sim updates).
void UpdateDampedCom(Player &p)
{
    if (p.s1PhysOut == NULL)
        return;
    Player::CameraState &c = p.camera;
    const V com = Of(GetPhysOutVar(p.s1PhysOut, SystemReckoning, CentreOfMass));
    const V comVel = Of(GetPhysOutVar(p.s1PhysOut, SystemReckoning, CentreOfMassVelocity));
    if (!c.dampedComValid)
    {
        Store(c.dampedCom, com);
        Store(c.dampedComVel, Make(0.0f, 0.0f, 0.0f));
        Store(c.dampedComErr, Make(0.0f, 0.0f, 0.0f));
        c.dampedComValid = true;
    }
    else
    {
        V v = Load(c.dampedComVel);
        v.x = v.x * (1.0f - kDampedComVelBlend) + comVel.x * kDampedComVelBlend;
        v.y = v.y * (1.0f - kDampedComVelBlendY) + comVel.y * kDampedComVelBlendY;
        v.z = v.z * (1.0f - kDampedComVelBlend) + comVel.z * kDampedComVelBlend;
        V pos = Add(Load(c.dampedCom), Mul(v, 1.0f / 60.0f));
        pos.x = pos.x * (1.0f - kDampedComBlend) + com.x * kDampedComBlend;
        pos.y = pos.y * (1.0f - kDampedComBlendY) + com.y * kDampedComBlendY;
        pos.z = pos.z * (1.0f - kDampedComBlend) + com.z * kDampedComBlend;
        V e = Load(c.dampedComErr);
        if (Dot(Sub(com, pos), e) > 0.0f)
            pos = Add(pos, Mul(e, kDampedComErrorBlend));
        e = Add(Mul(e, 1.0f - kDampedComErrorIterBlend), Mul(Sub(com, pos), kDampedComErrorIterBlend));
        Store(c.dampedCom, pos);
        Store(c.dampedComVel, v);
        Store(c.dampedComErr, e);
    }
    V out = Load(c.dampedCom);
    const V d = Sub(out, com);
    const float l = Len(d);
    if (l > kDampedCOMLimit)
        out = Add(com, Mul(d, kDampedCOMLimit / l));
    Store(c.dampedComOut, out);

    // Anchor hand-over (mount / dismount). Off board the camera hangs from the damped COM with no rig Y offset (H28 /
    // H33); on board Skate 1's rig hangs it from the deck + 0.5 (SkateboardAnchorPoint) + the rig Y offset (0.5) along
    // up. Switching the source at once moved the camera 0.2-0.6 m in one update for ~5 updates (mtm1: max step 0.32 /
    // 0.63 m at a standing / running mount, 0.27 m at dismounts), while Skate 3's camera blends shot results across the
    // change (mt83: max step 0.06-0.14 m). Here the presented anchor keeps the offset it had to the new source when the
    // switch happened and lets it go over kAnchorBlendTime (smoothstep); meanwhile the Y offset stays 0 (H33 sees an
    // anchor) and the anchor carries the on-board 0.5 itself.
    const float kAnchorBlendTime = 0.5f;
    const V up = Of(GetPhysOutVar(p.s1PhysOut, SystemReckoning, UpVector));
    const V deck = Of(GetPhysOutVar(p.s1PhysOut, SkateboardReckoning, DeckPosition));
    const bool off = p.state.mIsOffboard;
    const V target = off ? out : Add(deck, Mul(up, kOnBoardAnchorUp));
    if (c.anchorValid && off != c.anchorOffboard)
    {
        Store(c.anchorDelta, Sub(Load(c.anchorOut), target));
        c.anchorBlend = 1.0f;
    }
    else if (c.anchorBlend > 0.0f)
    {
        c.anchorBlend -= (1.0f / 60.0f) / kAnchorBlendTime;
        if (c.anchorBlend < 0.0f)
            c.anchorBlend = 0.0f;
    }
    if (!c.anchorValid)
        c.anchorBlend = 0.0f;
    c.anchorValid = true;
    c.anchorOffboard = off;
    const float b = c.anchorBlend, w = b * b * (3.0f - 2.0f * b);
    Store(c.anchorOut, Add(target, Mul(Load(c.anchorDelta), w)));
    CamTracePublish(p, com, c.anchorOut);
}

// H28 SkateboardAnchorPoint::GetRawPosition: off board the anchor is the damped COM (sk83 DampedCOMAnchorPoint
// 0x830E4AF0; the off-board shots are Anchor 5, which H30 maps to Skate 1's skateboard anchor source).
const rw::math::vpu::Vector3 *OffBoardCameraAnchor(const ::Sk8::Physics::PhysOut *physOut)
{
    static rw::math::vpu::Vector3 sAnchor;
    if (!Active())
        return NULL;
    const Player *p = FindPlayerByPhysOut(physOut);
    if (p == NULL || !p->camera.dampedComValid || !p->camera.anchorValid || (!p->state.mIsOffboard && p->camera.anchorBlend <= 0.0f))
        return NULL;
    sAnchor = rw::math::vpu::Vector3(p->camera.anchorOut[0], p->camera.anchorOut[1], p->camera.anchorOut[2]);
    return &sAnchor;
}

// The leash and the free-cam elevation are per camera rig (sk83: per CameraCompass / FreeCamManager): Skate 1 runs more
// than one GameCameraController on the same skater's PhysOut, and a shared state made them fight (the leash flipped
// between the two cameras' positions every frame).
namespace {
struct CameraLeash
{
    const void *rig;
    bool valid;
    float leash[3];
    float yawStep;
    float heading;             // CameraCompass +320 (compass north 6)
    float freeCamElevation;    // FreeCamManager +4, radians
};
enum { kMaxCameraLeashes = 8 };
CameraLeash gLeashes[kMaxCameraLeashes];

CameraLeash *LeashOf(const void *rig, bool create)
{
    for (int i = 0; i < kMaxCameraLeashes; ++i)
        if (gLeashes[i].rig == rig)
            return &gLeashes[i];
    if (!create)
        return NULL;
    for (int i = 0; i < kMaxCameraLeashes; ++i)
        if (gLeashes[i].rig == NULL)
        {
            memset(&gLeashes[i], 0, sizeof(gLeashes[i]));
            gLeashes[i].rig = rig;
            return &gLeashes[i];
        }
    memset(&gLeashes[0], 0, sizeof(gLeashes[0]));   // more rigs than expected: reuse the first slot
    gLeashes[0].rig = rig;
    return &gLeashes[0];
}
} // namespace

// H31 GameCameraController::UpdateSubjectHeading, once per camera update after the compass: sk83 CameraCompass 0x830E89C0
// (compass north 6) and FreeCamManager::Update 0x830F5AE8.
void UpdateCameraOffBoard(const void *rig, const ::Sk8::Physics::PhysOut *physOut, int compassNorth, const char *shotName,
                          const rw::math::vpu::Vector3 &cameraPosition, float dt)
{
    if (!Active())
        return;
    Player *p = FindPlayerByPhysOut(physOut);
    if (p == NULL)
        return;
    CameraLeash &c = *LeashOf(rig, true);
    if (p->id == 0 && getenv("OFFBOARD_TRACE_MOVE"))
    {
        // test trace: the shot each camera rig plays, on change ('[offboard] shot')
        static const void *sRig[kMaxCameraLeashes];
        static char sShot[kMaxCameraLeashes][48];
        const int i = (int)(&c - gLeashes);
        const char *name = shotName != NULL ? shotName : "";
        if (sRig[i] != rig || strncmp(sShot[i], name, sizeof(sShot[i]) - 1) != 0)
        {
            sRig[i] = rig;
            strncpy(sShot[i], name, sizeof(sShot[i]) - 1);
            sShot[i][sizeof(sShot[i]) - 1] = '\0';
            sk8pc::Logf("[offboard] shot rig=%d u=%d off=%d north=%d %s\n", i, p->s1Ppi != NULL ? p->s1Ppi->mUpdateCount : 0,
                        p->state.mIsOffboard ? 1 : 0, compassNorth, name);
        }
    }
    const V S =Of(p->skeleton.mEffectiveSkeletonRootMatrix.GetW());
    const V C = Of(cameraPosition);
    const bool offBoard = p->state.mIsOffboard;
    const float stickX = offBoard ? p->ppi.mOffBoardLookAtX : 0.0f;
    const float stickY = offBoard ? p->ppi.mOffBoardLookAtY : 0.0f;

    // the free-cam elevation (only the shots with UseFreeCamStick take the stick; any other shot eases it back to 0)
    float target = 0.0f;
    if (offBoard && ShotUsesFreeCamStick(shotName))
    {
        target = stickY * kFreeCamElevationOffset * kDegToRad;
        const float maxElevation = kFreeCamMaxElevation * kDegToRad;
        target = target > maxElevation ? maxElevation : (target < -maxElevation ? -maxElevation : target);
    }
    c.freeCamElevation += (target - c.freeCamElevation) * (kFreeCamElevationSpeed / 60.0f);

    // the leash
    // RETAIL (CameraCompass 0x82DF4100): the reset branch also runs when dt == 0 (H31 passes 0 on the update after a
    // teleport / respawn): the leash point becomes the camera position, the heading is taken from the flattened
    // subject - camera direction, the turn step is cleared, and nothing else of the leash runs that update (sk83 reset
    // only when the compass was not north 6, so a respawn dragged the old, far-away leash point round the new subject).
    if (dt == 0.0f && compassNorth == 6 && offBoard)
    {
        Store(c.leash, C);
        c.yawStep = 0.0f;
        c.valid = true;
        V flat = Sub(S, C);
        flat.y = 0.0f;
        c.heading = HeadingOf(flat);
        return;
    }
    if (compassNorth != 6 || !offBoard || !c.valid)
    {
        Store(c.leash, C);
        c.yawStep = 0.0f;
        c.valid = compassNorth == 6 && offBoard;
        c.heading = HeadingOf(Sub(S, C));
        if (!c.valid)
            return;
    }
    const float x = -stickX;
    float rate = 0.0f;
    float blend = kfRotBlendStop;
    if (fabsf(x) > kStickDeadZone)
    {
        const float sign = x > 0.0f ? 1.0f : -1.0f;
        rate = (x - sign * kStickDeadZone) / (1.0f - kStickDeadZone) * kfMaxRotRate * kDegToRad * dt;
        blend = kfRotBlend;
    }
    c.yawStep = WrapPi(c.yawStep * blend + (1.0f - blend) * rate);
    const V yAxis = Make(0.0f, 1.0f, 0.0f);
    V L = Add(S, Rotate(Sub(Load(c.leash), S), yAxis, c.yawStep));
    // the 30 degree test and the pull towards the camera are horizontal: 0x830E89C0 stores 0 into the y of both
    // L - S and C - S (stfs f31,100(r1) / 84(r1)) before normalising, and rotates the flattened C - S, so a dragged
    // leash point sits at the subject's height (measured: L - S y 0.06..0.12 while the camera is 2.2 m up)
    V leashFlat = Sub(L, S);
    leashFlat.y = 0.0f;
    V cameraFlat = Sub(C, S);
    cameraFlat.y = 0.0f;
    const V toLeash = Norm(leashFlat);
    const V toCamera = Norm(cameraFlat);
    if (Dot(toLeash, toCamera) < kMaxLeashAngleCos)
    {
        const V axis = Cross(toLeash, toCamera);
        if (Len(axis) < 0.001f)
            L = C;
        else
            L = Add(S, Rotate(cameraFlat, Norm(axis), -30.0f * kDegToRad));
    }
    const V fromLeash = Sub(S, L);
    if (Len(fromLeash) > 0.001f)
        L = Sub(S, Mul(Norm(fromLeash), kfCameraDist));
    Store(c.leash, L);
    c.heading = HeadingOf(Sub(S, L));
    if (p->id == 0 && getenv("OFFBOARD_TRACE_MOVE"))
    {
        p->camera.traceRig = rig;
        p->camera.traceHeading = c.heading;
        p->camera.traceYawStep = c.yawStep;
        p->camera.traceFreeCamElevation = c.freeCamElevation;
    }
}

// H29 GameCameraController::GetCompassNorth, compass north 6.
float CameraLeashHeading(const void *rig)
{
    const CameraLeash *c = Active() ? LeashOf(rig, false) : NULL;
    return c != NULL ? c->heading : 0.0f;
}

// H32 Rig::UpdateCameraPositioner: the free-cam elevation offset added after the elevation tracker.
float CameraFreeCamElevation(const void *rig)
{
    const CameraLeash *c = Active() ? LeashOf(rig, false) : NULL;
    return c != NULL ? c->freeCamElevation : 0.0f;
}
// H45 FrameComposer::DoSingleFraming. sk83's off-board shots (offboard_ground / _air / _low_air, runout, drop_in) look
// at the damped COM (camera_shots ReferenceWeightDampedCOM 1, COM 0), the same filtered point the camera hangs from
// (Anchor 5); Skate 1 has no damped COM, so the converter made it COMWeight and the camera aimed at the raw COM. While
// walking the raw COM bobs ~60 mm p-p per step while the camera, hung from the damped COM, moves ~15 mm: the pitch
// rocked 1.5 deg p-p per step (Skate 3 0.12). The shot's reference point is moved by the damped COM's share of its
// weights times (damped COM - COM): Iris::Subject +544, clamped to kDampedCOMLimit of the COM (UpdateDampedCom).
rw::math::vpu::Vector3 OffBoardCameraReferenceDelta(const ::Sk8::Actor *actor, const ::Sk8::Camera::ShotInstance &shot)
{
    using namespace ::Sk8::Camera;
    const ::Sk8::Physics::IPhysical *physical = NULL;
    if (!Active() || actor == NULL || !actor->QueryInterface(&physical) || physical == NULL)
        return rw::math::vpu::GetVector3_Zero();
    const ::Sk8::Physics::PhysOut *physOut = physical->GetPhysOut();
    const Player *p = FindPlayerByPhysOut(physOut);
    const float damped = p != NULL && p->camera.dampedComValid ? ShotDampedComWeight(shot.GetName()) : 0.0f;
    const float total = shot.GetFloatParameterValue(HeadWeight) + shot.GetFloatParameterValue(HipsWeight) +
                        shot.GetFloatParameterValue(GrindWeight) + shot.GetFloatParameterValue(COMWeight) +
                        shot.GetFloatParameterValue(BoardWeight) + shot.GetFloatParameterValue(TrajectoryWeight) +
                        shot.GetFloatParameterValue(AnchorWeight);
    if (damped <= 0.0f || total < 0.0001f)
        return rw::math::vpu::GetVector3_Zero();
    const float share = (damped < shot.GetFloatParameterValue(COMWeight) ? damped : shot.GetFloatParameterValue(COMWeight)) / total;
    const V d = Mul(Sub(Load(p->camera.dampedComOut), Of(GetPhysOutVar(physOut, SystemReckoning, CentreOfMass))), share);
    return rw::math::vpu::Vector3(d.x, d.y, d.z);
}

// H42: the camera's board point off board (see offboard_hooks.h): the presented anchor without the on-board lift, so it
// is the deck when a hand-over starts and the damped COM 1.0 m down the up vector once it is over. While the board is
// dropped, thrown or rolling away, nothing in the camera looks at it.
const rw::math::vpu::Vector3 *OffBoardCameraBoardPoint(const ::Sk8::Physics::PhysOut *physOut)
{
    static rw::math::vpu::Vector3 sPoint;
    if (OffBoardCameraAnchor(physOut) == NULL)
        return NULL;
    const Player *p = FindPlayerByPhysOut(physOut);
    const V up = Of(GetPhysOutVar(physOut, SystemReckoning, UpVector));
    const V point = Sub(Load(p->camera.anchorOut), Mul(up, kOnBoardAnchorUp));
    sPoint = rw::math::vpu::Vector3(point.x, point.y, point.z);
    return &sPoint;
}

// H42 in expressions: the deck position minus the camera's board point off board (0 otherwise), so a hook subtracts it
// from Skate 1's deck position and a removed hook leaves Skate 1's line as it was.
rw::math::vpu::Vector3 OffBoardCameraDeckDelta(const ::Sk8::Physics::PhysOut *physOut)
{
    const rw::math::vpu::Vector3 *point = OffBoardCameraBoardPoint(physOut);
    return point != NULL ? GetPhysOutVar(physOut, SkateboardReckoning, DeckPosition) - *point : rw::math::vpu::GetVector3_Zero();
}

} // namespace OffBoard
} // namespace Mods
