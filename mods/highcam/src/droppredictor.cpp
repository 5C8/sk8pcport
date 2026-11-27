// droppredictor.cpp - the High Cam mod's port of Skate 3's chase-camera drop predictor (hooks HC8 / HC9).
//
// Retail Skate 3 (the TU default.xex, skate3recomp) Sk8::Camera::DropPredictor (vtable 0x8232A2A4; sk83_na_m 0x824371D4,
// decompiled in skate3-offboard-decomp src/packages/skate/gameplay/sk8gamecamera/dev/source/DropPredictor.cpp): every
// camera update Iris::CameraMan::UpdateDropPrediction (retail 0x82E00B60) feeds it the subject's position, the rig
// subject velocity (or the forward x MinTestDistance when slower than that) and the current shot's
// OptionUseDropPredictor. Update (0x82DF84F8) tests 5 points ahead, spacing min(speed x TotalTestTime,
// MaxLookAheadDistance) / 5: a clear path from the deck to the point (GatherDrops 0x82DF89B0: radius 0.01) and the drop
// below it (radius 0.1, MaxDropDistance when nothing is hit); the results are read the next update
// (AnalyzeBatchResults 0x82DF8BC0) and the largest valid drop picked.
//
// Retail rewrote the elevation maths (UpdateCameraValues 0x82DF8740; the sk83_na_m dev build used a 45 deg x
// ElevationDropCurve target with smoothing-time curves, a tracker and a 0.5 deg per update cap, which the mod ported up to
// session 30): the target is the angle down to the largest valid drop, atan2(drop, (index + 1) x spacing), at most 70 deg
// (a literal in retail's code), used only when the shot uses the predictor and the angle is at least 15 deg; the offset
// steps toward it by clamp(0.1 + (|target - offset| - 7) / 22, 0.1, 1.6) deg per update (snaps when closer than that).
// CameraMan::UpdateRig (retail 0x82DFEE80) then scales it by clamp(1 - (|anchor velocity| - 4) x 0.025, 0.9, 1) and adds
// it to the rig elevation after the elevation tracker (HC9; added before the tracker, its smoothing ate ~40%, dp1).
// Retail still reads MinTestDistance, TotalTestTime, MaxLookAheadDistance and MaxDropDistance from the vault row
// "default" (the overlay file data/script/camera/highcam_droppredictor.txt, built from the player's Skate 3 copy by
// `sk8convert --skate3`, read at boot by LoadDropData; the file's other values, sk83's curves and tracker, are kept in the
// format but unused). Measured in retail (session 31, hc31 stairs): -14 -> -30 deg over ~0.4 s at 10 m/s.
// Differences: Skate 3 queues its 10 line tests as a batch and reads them the next update; here they run at once through
// Skate 1's camera line test (the visual island octree, as GameCameraController::CheckAirCameraCollision), and their
// results are used one update later, as Skate 3's Update does. Skate 3's per-update steps assume its 60 Hz camera; they
// are scaled by dT x 60 here.

#include "highcam_hooks.h"
#include "highcam_internal.h"
#include "camera/controllers/game/gamecameracontroller.h"
#include "camera/controllers/game/rig.h"
#include "camera/controllers/game/shotmanager.h"
#include "camera/controllers/game/shotinstance.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/physicsworld.h"
#include "physics/physicsisland.h"
#include "rw/collision/volumelinequery.h"
#include "sim/sim.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"
#include "sk8pc/options.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mutex>

namespace Mods {
namespace HighCam {

namespace {

const int kNumTests = 5;
const float kDropTestRadius = 0.1f;   // Skate 3 cvar kbDropTestRadius (sk83 0x8305D084, default 0.1; retail: the literal 0.1)
const float kPathTestRadius = 0.01f;  // retail GatherDrops: the forward (clear path) line's radius (sk83: 0)
const float kDeg = 0.017453292f;
const float kMaxAngle = 70.0f * kDeg;      // retail UpdateCameraValues: the target angle's cap on board (40 deg in BipedAir)
const float kMinAngle = 15.0f * kDeg;      // retail: a smaller angle is no drop (target 0)

// ---- Skate 3's parameters (highcam_droppredictor.txt, LoadDropData) ----------------------------------------------
const char kDropFile[] = "data\\script\\camera\\highcam_droppredictor.txt";
enum { kMaxDropShots = 32, kDropShotNameLen = 64, kGraphPoints = 8 };

/// Sk8::PointGraphData8: missing points are 0, as the generated header's initialisers had them.
struct Graph { float x[kGraphPoints]; float y[kGraphPoints]; };

/// Skate 3's camera_droppredictor row "default" (GameCameraParameters +128..+684) and the converted shots whose
/// camera_shots row has OptionUseDropPredictor.
struct DropParams
{
    float MaxElevationOffset, MinTestDistance, TotalTestTime, MaxLookAheadDistance, MinDropDistance, MaxDropDistance,
        TrackerSpeedClamp, TrackerAccelerationClamp, TrackerSmoothing, MinActorVelocity;
    Graph ElevationDropCurve, SmoothingTimeCurve, ReturningSmoothingTimeCurve;
    char shots[kMaxDropShots][kDropShotNameLen];
    int numShots;
};
DropParams gDrop;
bool gDropLoaded = false;

/// strtof of one whole token (the file's numbers are "%.9g": the exact floats round-trip).
bool ParseFloat(const char *token, float *out)
{
    if (token == NULL || !*token)
        return false;
    char *end = NULL;
    const float v = strtof(token, &end);
    if (end == token || *end != 0)
        return false;
    *out = v;
    return true;
}

/// One line of the file ('\r' / '\n' already cut): false = malformed. `seen` gets a bit per scalar / curve half.
bool ParseDropLine(char *line, DropParams &d, unsigned int &seen)
{
    char *save = NULL;
    const char *key = strtok_s(line, " \t", &save);
    if (key == NULL || key[0] == '#')
        return true;
    if (strcmp(key, "shot") == 0)
    {
        const char *name = strtok_s(NULL, " \t", &save);
        if (name == NULL || strtok_s(NULL, " \t", &save) != NULL || strlen(name) >= kDropShotNameLen || d.numShots >= kMaxDropShots)
            return false;
        strcpy_s(d.shots[d.numShots++], kDropShotNameLen, name);
        return true;
    }
    struct { const char *name; float *value; } const scalars[] = {
        { "MaxElevationOffset", &d.MaxElevationOffset }, { "MinTestDistance", &d.MinTestDistance },
        { "TotalTestTime", &d.TotalTestTime }, { "MaxLookAheadDistance", &d.MaxLookAheadDistance },
        { "MinDropDistance", &d.MinDropDistance }, { "MaxDropDistance", &d.MaxDropDistance },
        { "TrackerSpeedClamp", &d.TrackerSpeedClamp }, { "TrackerAccelerationClamp", &d.TrackerAccelerationClamp },
        { "TrackerSmoothing", &d.TrackerSmoothing }, { "MinActorVelocity", &d.MinActorVelocity },
    };
    const int numScalars = sizeof(scalars) / sizeof(scalars[0]);
    for (int i = 0; i < numScalars; ++i)
        if (strcmp(key, scalars[i].name) == 0)
        {
            if (!ParseFloat(strtok_s(NULL, " \t", &save), scalars[i].value) || strtok_s(NULL, " \t", &save) != NULL)
                return false;
            seen |= 1u << i;
            return true;
        }
    struct { const char *name; Graph *graph; } const curves[] = {
        { "ElevationDropCurve", &d.ElevationDropCurve }, { "SmoothingTimeCurve", &d.SmoothingTimeCurve },
        { "ReturningSmoothingTimeCurve", &d.ReturningSmoothingTimeCurve },
    };
    for (int i = 0; i < 3; ++i)
    {
        const size_t n = strlen(curves[i].name);
        if (strncmp(key, curves[i].name, n) != 0 || key[n] != '.' || (key[n + 1] != 'x' && key[n + 1] != 'y') || key[n + 2] != 0)
            continue;
        float *values = key[n + 1] == 'x' ? curves[i].graph->x : curves[i].graph->y;
        int count = 0;
        for (const char *t = strtok_s(NULL, " \t", &save); t != NULL; t = strtok_s(NULL, " \t", &save))
            if (count >= kGraphPoints || !ParseFloat(t, &values[count++]))
                return false;
        if (count == 0)
            return false;
        for (; count < kGraphPoints; ++count)
            values[count] = 0.0f;
        seen |= 1u << (numScalars + 2 * i + (key[n + 1] == 'y' ? 1 : 0));
        return true;
    }
    return false;   // an unknown key
}
const unsigned int kDropAllSeen = (1u << (10 + 6)) - 1;   // 10 scalars, 3 curves x (x, y)

struct DropTest
{
    float drop;
    bool valid;
};

struct Predictor
{
    const Sk8::Camera::GameCameraController *controller;
    const Sk8::Camera::Rig *rig;
    DropTest tests[kNumTests];
    DropTest pending[kNumTests];   // this update's tests, analysed next update (Skate 3's batch)
    bool batchPending;
    int largest;
    float elevationOffset, target, appliedOffset;
    bool traced;
};

Predictor gPredictors[4];
std::mutex gPredictorLock;   // the line query scratch below is shared by the cameras
Sk8::Physics::OctreeLineQueryBuffer *gBuffer = NULL;
rw::collision::VolumeLineQuery *gLineQuery = NULL;

Predictor *PredictorOf(const Sk8::Camera::GameCameraController *controller)
{
    for (int i = 0; i < 4; ++i)
        if (gPredictors[i].controller == controller)
            return &gPredictors[i];
    for (int i = 0; i < 4; ++i)
        if (gPredictors[i].controller == NULL)
        {
            memset(&gPredictors[i], 0, sizeof(gPredictors[i]));
            gPredictors[i].controller = controller;
            return &gPredictors[i];
        }
    return NULL;
}

bool UsesDropPredictor(const char *shot)
{
    if (shot == NULL || !gDropLoaded)
        return false;
    for (int i = 0; i < gDrop.numShots; ++i)
        if (_stricmp(shot, gDrop.shots[i]) == 0)
            return true;
    return false;
}

const rw::collision::VolumeLineSegIntersectResult *LineTest(const rw::math::vpu::Vector3 &a, const rw::math::vpu::Vector3 &b, float radius)
{
    if (gLineQuery == NULL)
    {
        // as GameCameraController's own (128 / 128), allocated once from the camera's resource allocator
        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Camera);
        const rw::ResourceDescriptor desc = rw::collision::VolumeLineQuery::GetResourceDescriptor(128, 128);
        static rw::Resource resource = allocator.Allocate(desc, NULL);
        gLineQuery = rw::collision::VolumeLineQuery::Initialize(resource, 128, 128);
        gBuffer = new (kMemCategory_Camera, "HighCamDropPredictor", EA::Allocator::MEM_PERM) Sk8::Physics::OctreeLineQueryBuffer;
    }
    return Sk8::TheSimulation::Get().GetPhysicsWorld().GetVisualIsland().LineCollisionTestOctree(a, b, radius, true, *gBuffer, gLineQuery);
}

} // namespace

bool LoadDropData()
{
    gDropLoaded = false;
    char path[sk8pc::kMaxPath];
    if (!sk8pc::MapGamePath(kDropFile, path, sizeof(path)))
        return false;
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        sk8pc::Logf("[highcam] no drop predictor data %s\n", path);
        return false;
    }
    static DropParams d;   // parsed into a copy: gDrop changes only when the whole file is good
    memset(&d, 0, sizeof(d));
    unsigned int seen = 0;
    bool ok = true;
    int lineNo = 0;
    char line[512];
    while (ok && fgets(line, sizeof(line), f) != NULL)
    {
        ++lineNo;
        size_t n = strlen(line);
        if (n + 1 == sizeof(line) && line[n - 1] != '\n')
            ok = false;   // a line longer than the buffer
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = 0;
        if (ok)
            ok = ParseDropLine(line, d, seen);
    }
    fclose(f);
    if (ok && seen != kDropAllSeen)
    {
        sk8pc::Logf("[highcam] drop predictor data %s: missing values (0x%x of 0x%x)\n", path, seen, kDropAllSeen);
        return false;
    }
    if (!ok)
    {
        sk8pc::Logf("[highcam] drop predictor data %s: bad line %d\n", path, lineNo);
        return false;
    }
    gDrop = d;
    gDropLoaded = true;
    sk8pc::Logf("[highcam] drop predictor data: %d shots\n", gDrop.numShots);
    return true;
}

void UpdateDropPredictor(Sk8::Camera::GameCameraController *controller, float dT)
{
    if (controller == NULL || !Active() || !gDropLoaded)
    {
        std::lock_guard<std::mutex> guard(gPredictorLock);
        for (int i = 0; i < 4; ++i)
            if (gPredictors[i].controller == controller)
                gPredictors[i].controller = NULL;
        return;
    }
    std::lock_guard<std::mutex> guard(gPredictorLock);
    Predictor *p = PredictorOf(controller);
    if (p == NULL || dT <= 0.0f)
        return;
    p->rig = controller->GetRig();

    // CameraMan::UpdateDropPrediction: the shot's flag, the deck, the subject velocity (or the forward x
    // MinTestDistance when slower than that)
    const Sk8::Camera::ShotInstance *shot = controller->GetShotManager()->GetCurrentShot();
    const Sk8::Physics::PhysOut *physOut = controller->GetPhysOut();
    const bool offBoard = SkaterOffBoard(physOut);   // off board the camera is the OffBoard mod's: no tests, the offset returns
    const bool use = shot != NULL && UsesDropPredictor(shot->GetName()) && !offBoard;
    const rw::math::vpu::Vector3 deck = physOut->GetSkateboardReckoning()->GetDeckPosition();
    rw::math::vpu::Vector3 v = controller->GetRig()->GetSubjectVelocity();
    float vx = static_cast<float>(v.GetX()), vz = static_cast<float>(v.GetZ());
    float vy = static_cast<float>(v.GetY());
    if (vx * vx + vy * vy + vz * vz < gDrop.MinTestDistance * gDrop.MinTestDistance)
    {
        const rw::math::vpu::Vector3 forward = physOut->GetSkateboardReckoning()->GetEffectiveTransform().GetZ();
        vx = static_cast<float>(forward.GetX()) * gDrop.MinTestDistance;
        vz = static_cast<float>(forward.GetZ()) * gDrop.MinTestDistance;
    }
    const float speed = sqrtf(vx * vx + vz * vz);   // DropPredictor::Update keeps the horizontal velocity

    // DropPredictor::Update
    float spacing = 0.0f;
    if (use && speed > 0.0f)
    {
        spacing = (speed * gDrop.TotalTestTime < gDrop.MaxLookAheadDistance ? speed * gDrop.TotalTestTime : gDrop.MaxLookAheadDistance) / kNumTests;
        // GatherDrops + AnalyzeBatchResults: for test i the way from the deck to the point (i + 1) x spacing ahead must
        // be clear (else it and the rest are invalid); its drop is the distance down to the ground, MaxDropDistance
        // when nothing is hit
        // AnalyzeBatchResults: the tests gathered last update
        if (p->batchPending)
            memcpy(p->tests, p->pending, sizeof(p->tests));
        const float dx = vx / speed, dz = vz / speed;
        bool blocked = false;
        for (int i = 0; i < kNumTests; ++i)
        {
            DropTest &t = p->pending[i];
            const float s = spacing * static_cast<float>(i + 1);
            const rw::math::vpu::Vector3 point(static_cast<float>(deck.GetX()) + dx * s, static_cast<float>(deck.GetY()), static_cast<float>(deck.GetZ()) + dz * s);
            if (!blocked && LineTest(deck, point, kPathTestRadius) != NULL)
                blocked = true;
            if (blocked)
            {
                t.valid = false;
                t.drop = 0.0f;
                continue;
            }
            const rw::math::vpu::Vector3 down(static_cast<float>(point.GetX()), static_cast<float>(point.GetY()) - gDrop.MaxDropDistance, static_cast<float>(point.GetZ()));
            const rw::collision::VolumeLineSegIntersectResult *hit = LineTest(point, down, kDropTestRadius);
            t.valid = true;
            t.drop = gDrop.MaxDropDistance;
            if (hit != NULL)
            {
                const float hx = static_cast<float>(hit->position.GetX()) - static_cast<float>(point.GetX());
                const float hy = static_cast<float>(hit->position.GetY()) - static_cast<float>(point.GetY());
                const float hz = static_cast<float>(hit->position.GetZ()) - static_cast<float>(point.GetZ());
                t.drop = sqrtf(hx * hx + hy * hy + hz * hz);
            }
        }
        p->batchPending = true;
        // FindLargestDropIndex
        p->largest = 0;
        float largest = 0.0f;
        for (int i = 0; i < kNumTests && p->tests[i].valid; ++i)
            if (p->tests[i].drop > largest)
            {
                p->largest = i;
                largest = p->tests[i].drop;
            }
    }
    else
    {
        p->largest = 0;
        for (int i = 0; i < kNumTests; ++i)
        {
            p->tests[i].valid = false;
            p->tests[i].drop = 0.0f;
        }
    }

    // UpdateCameraValues (retail 0x82DF8740): the angle down to the largest valid drop, at most 70 deg, used from 15 deg
    const DropTest &largestTest = p->tests[p->largest];
    float angle = 0.0f;
    if (largestTest.valid && spacing > 0.0f)
    {
        angle = atan2f(largestTest.drop, static_cast<float>(p->largest + 1) * spacing);
        angle = angle > kMaxAngle ? kMaxAngle : angle;
    }
    p->target = (use && angle >= kMinAngle) ? angle : 0.0f;
    const float diffDeg = fabsf(p->target - p->elevationOffset) / kDeg;
    float stepDeg = 0.1f + (diffDeg - 7.0f) * (1.0f / 22.0f);
    stepDeg = stepDeg < 0.1f ? 0.1f : (stepDeg > 1.6f ? 1.6f : stepDeg);
    stepDeg *= dT * 60.0f;
    if (diffDeg > stepDeg)
        p->elevationOffset += (p->target > p->elevationOffset ? stepDeg : -stepDeg) * kDeg;
    else
        p->elevationOffset = p->target;
    // CameraMan::UpdateRig: the offset applied is scaled down a little at speed (anchor velocity above 4 m/s, at most 10%)
    const float anchorSpeed = static_cast<float>(rw::math::vpu::Magnitude(controller->GetRig()->GetSubjectVelocity()));
    float scale = 1.0f - (anchorSpeed - 4.0f) * 0.025f;
    scale = scale < 0.9f ? 0.9f : (scale > 1.0f ? 1.0f : scale);
    p->appliedOffset = p->elevationOffset * scale;
    const int numValid = [&] { int n = 0; while (n < kNumTests && p->tests[n].valid) ++n; return n; }();

    static int trace = -1;   // HIGHCAM_TRACE=1: the predictor per update while it is doing something
    if (trace < 0)
        trace = getenv("HIGHCAM_TRACE") ? 1 : 0;
    if (trace && (p->target > 0.0f || p->elevationOffset > 0.001f))
    {
        sk8pc::Logf("[highcam] drop use=%d speed=%.2f spacing=%.2f drops=%.2f,%.2f,%.2f,%.2f,%.2f valid=%d target=%.1f offset=%.1f\n",
                    use ? 1 : 0, speed, spacing, p->tests[0].drop, p->tests[1].drop, p->tests[2].drop, p->tests[3].drop, p->tests[4].drop,
                    numValid, p->target * 57.29578f, p->appliedOffset * 57.29578f);
    }
}

float RigElevationOffset(const Sk8::Camera::Rig *rig)
{
    std::lock_guard<std::mutex> guard(gPredictorLock);
    for (int i = 0; i < 4; ++i)
        if (gPredictors[i].controller != NULL && gPredictors[i].rig == rig)
            return gPredictors[i].appliedOffset;
    return 0.0f;
}

} // namespace HighCam
} // namespace Mods
