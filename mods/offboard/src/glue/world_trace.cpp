// glue/world_trace.cpp - TEST ONLY (OFFBOARD_TRACE_WORLD=1): which position Skate 1's world systems follow, and the
// living-world entities that go away, as evidence for "off board the cars / NPCs unload while I look at them"
// (session 33).
//
//   [offboard] world u=.. : every 30 updates: physics state, the skater's root (PhysOut_Skeleton root matrix), the
//                           board deck (Skate 1's Actor::GetPosition = PhysOut_SkateboardReckoning transform), what
//                           Actor::GetPosition returns now, the stream focus, the game (sim) camera and the presented
//                           camera, the vehicle / pedestrian counts within 250 m of the camera
//   [offboard] world1 u=..: OFFBOARD_TRACE_WORLD=2 only: root and board every update
//   [offboard] gone u=..  : a vehicle / pedestrian seen at the previous sample (every 10 updates) and not now: its last
//                           position, distance to the skater root / the board / the camera, the angle between the
//                           camera's look direction and it, and in-view (angle < 40 deg, closer than 90 m)

#include "glue/player.h"
#include "sk8pc/log.h"

#include "sim/sim.h"
#include "assets/gameassetmanager.h"
#include "camera/cameramanager.h"
#include "interfaces/icamera.h"
#include "presentation/presentation.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/rainman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "entity/actor.h"

#include <math.h>
#include <stdlib.h>

namespace Mods {
namespace OffBoard {

namespace {

using rw::math::vpu::Vector3;
using rw::math::vpu::Matrix44Affine;

typedef SingletonHolder< ::cGameAssetManager, DynamicMemorySingletonTypeTraits< ::cGameAssetManager> > GameAssets;

struct Seen
{
    unsigned int id;
    char kind;   // 'v' vehicle, 'p' pedestrian
    float x, y, z;
};

enum { kMaxSeen = 128 };
Seen gSeen[kMaxSeen];
int gNumSeen = 0;

float Dist(const Vector3 &a, float x, float y, float z)
{
    const float dx = (float)a.GetX() - x, dy = (float)a.GetY() - y, dz = (float)a.GetZ() - z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

int Collect(::Sk8::LivingWorld::Manager &lw, const Vector3 &centre, Seen *out, int max, int &numVehicles, int &numPeds)
{
    enum { kMax = 64 };
    ::Sk8::ILivingEntity *list[kMax];
    float dist[kMax];
    unsigned int n = 0;
    int count = 0;
    const rw::math::vpu::Vector2 c2(centre.GetX(), centre.GetZ());
    lw.GetVehiclesWithinRange(c2, 250.0f, kMax, list, dist, n);
    numVehicles = (int)n;
    for (unsigned int i = 0; i < n && count < max; ++i, ++count)
    {
        const Vector3 pos = list[i]->GetPosition();
        out[count].id = list[i]->GetID();
        out[count].kind = 'v';
        out[count].x = pos.GetX();
        out[count].y = pos.GetY();
        out[count].z = pos.GetZ();
    }
    n = 0;
    lw.GetPedestriansWithinRange(c2, 250.0f, kMax, list, dist, n);
    numPeds = (int)n;
    for (unsigned int i = 0; i < n && count < max; ++i, ++count)
    {
        const Vector3 pos = list[i]->GetPosition();
        out[count].id = list[i]->GetID();
        out[count].kind = 'p';
        out[count].x = pos.GetX();
        out[count].y = pos.GetY();
        out[count].z = pos.GetZ();
    }
    return count;
}

} // namespace

void TraceWorld(Player &p, int state)
{
    static int on = -1;
    if (on < 0)
        on = getenv("OFFBOARD_TRACE_WORLD") ? 1 : 0;
    if (!on || p.id != 0 || p.s1Ppi == NULL || p.actor == NULL || p.s1PhysOut == NULL)
        return;
    const int u = p.s1Ppi->mUpdateCount;
    // OFFBOARD_TEST_HIT=N (test only): at update N, while off board, a living-world hit from 1 m beside the skater
    // (Actor::LivingWorldWipeOut, as a car's contact): an off-board wipeout at a known moment
    static const int hitAt = getenv("OFFBOARD_TEST_HIT") ? atoi(getenv("OFFBOARD_TEST_HIT")) : -1;
    static bool hitDone = false;
    if (hitAt >= 0 && !hitDone && u >= hitAt && IsModState(state))
    {
        hitDone = true;
        const Vector3 r = p.s1PhysOut->GetSkeleton()->GetSkeletonRootMatrix().GetW();
        p.actor->LivingWorldWipeOut(Vector3((float)r.GetX() + 1.0f, (float)r.GetY() + 0.5f, (float)r.GetZ()));
        ::sk8pc::Logf("[offboard] TEST: hit at update %d (state %d)\n", u, state);
    }
    static const int every = getenv("OFFBOARD_TRACE_WORLD") && atoi(getenv("OFFBOARD_TRACE_WORLD")) == 2 ? 1 : 0;   // 2: a world line every update
    if (every && (u % 30) != 0)
    {
        const Vector3 r = p.s1PhysOut->GetSkeleton()->GetSkeletonRootMatrix().GetW();
        const Vector3 d = const_cast< ::Sk8::Physics::PhysOut *>(p.s1PhysOut)->GetSkateboardReckoning()->GetTransform().GetW();
        ::sk8pc::Logf("[offboard] world1 u=%d st=%d root=%.2f,%.2f,%.2f deck=%.2f,%.2f,%.2f\n", u, state, (float)r.GetX(), (float)r.GetY(),
                      (float)r.GetZ(), (float)d.GetX(), (float)d.GetY(), (float)d.GetZ());
    }
    if ((u % 10) != 0)
        return;
    ::Sk8::Physics::PhysOut *physOut = const_cast< ::Sk8::Physics::PhysOut *>(p.s1PhysOut);
    const Vector3 root = physOut->GetSkeleton()->GetSkeletonRootMatrix().GetW();
    const Vector3 deck = physOut->GetSkateboardReckoning()->GetTransform().GetW();
    const Vector3 actorPos = p.actor->GetPosition();
    Vector3 focus(0.0f, 0.0f, 0.0f);
    if (GameAssets::Get().IsStreamFocusValid())
        GameAssets::Get().GetStreamFocus(focus);
    ::Sk8::Camera::ICamera *simCam = ::Sk8::TheSimulation::Get().GetCameraManager().GetCamera(::Sk8::Camera::CameraManager::eCameraID_Game);
    const Vector3 simCamPos = simCam != NULL ? simCam->GetPosition() : Vector3(0.0f, 0.0f, 0.0f);
    const Matrix44Affine cam = ::Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
    const Vector3 camPos = cam.GetW();
    const Vector3 camZ = cam.GetZ();

    ::Sk8::LivingWorld::Manager &lw = ::Sk8::TheSimulation::Get().GetLivingWorldManager();
    Seen now[kMaxSeen];
    int numVehicles = 0, numPeds = 0;
    const int numNow = Collect(lw, camPos, now, kMaxSeen, numVehicles, numPeds);

    if ((u % 10) == 0)
    {
        // the traffic's view of the skater (H53): the skater points on the road network and the nearest car's speed
        ::Sk8::LivingWorld::RAINMan &rain = lw.GetRAINMan();
        const unsigned int numPoints = (unsigned int)rain.GetSkaterPointsOnRoadNetwork().size();
        float nearestD = 1e9f, nearestSpeed = -1.0f, nearestAhead = 0.0f;
        enum { kMaxCars = 8 };
        ::Sk8::ILivingEntity *cars[kMaxCars];
        float carDist[kMaxCars];
        unsigned int numCars = 0;
        lw.GetVehiclesWithinRange(rw::math::vpu::Vector2(root.GetX(), root.GetZ()), 30.0f, kMaxCars, cars, carDist, numCars);
        for (unsigned int i = 0; i < numCars; ++i)
        {
            const Matrix44Affine t = cars[i]->GetTransform();
            const Vector3 rel = root - t.GetW();
            const float d = sqrtf((float)rel.GetX() * (float)rel.GetX() + (float)rel.GetZ() * (float)rel.GetZ());
            if (d < nearestD)
            {
                nearestD = d;
                nearestSpeed = static_cast< ::Sk8::Vehicle *>(cars[i])->GetSpeed();
                nearestAhead = (float)rw::math::vpu::Dot(rel, t.GetZ()).GetFloat();
            }
        }
        ::sk8pc::Logf("[offboard] traffic u=%d st=%d points=%u car d=%.2f ahead=%.2f speed=%.2f\n", u, state, numPoints,
                      nearestD, nearestAhead, nearestSpeed);
    }
    if ((u % 30) == 0)
        ::sk8pc::Logf("[offboard] world u=%d st=%d root=%.2f,%.2f,%.2f deck=%.2f,%.2f,%.2f actor=%.2f,%.2f,%.2f focus=%.2f,%.2f,%.2f "
                      "simcam=%.2f,%.2f,%.2f cam=%.2f,%.2f,%.2f deck-root=%.2f actor-root=%.2f veh=%d ped=%d\n",
                      u, state, (float)root.GetX(), (float)root.GetY(), (float)root.GetZ(), (float)deck.GetX(), (float)deck.GetY(),
                      (float)deck.GetZ(), (float)actorPos.GetX(), (float)actorPos.GetY(), (float)actorPos.GetZ(), (float)focus.GetX(),
                      (float)focus.GetY(), (float)focus.GetZ(), (float)simCamPos.GetX(), (float)simCamPos.GetY(), (float)simCamPos.GetZ(),
                      (float)camPos.GetX(), (float)camPos.GetY(), (float)camPos.GetZ(), Dist(deck, root.GetX(), root.GetY(), root.GetZ()),
                      Dist(actorPos, root.GetX(), root.GetY(), root.GetZ()), numVehicles, numPeds);

    for (int i = 0; i < gNumSeen; ++i)
    {
        bool found = false;
        for (int j = 0; j < numNow && !found; ++j)
            found = now[j].id == gSeen[i].id && now[j].kind == gSeen[i].kind;
        if (found)
            continue;
        const Seen &s = gSeen[i];
        const float dCam = Dist(camPos, s.x, s.y, s.z);
        const float dx = s.x - (float)camPos.GetX(), dy = s.y - (float)camPos.GetY(), dz = s.z - (float)camPos.GetZ();
        const float len = dCam > 1e-4f ? dCam : 1e-4f;
        float c = (dx * (float)camZ.GetX() + dy * (float)camZ.GetY() + dz * (float)camZ.GetZ()) / len;
        c = c > 1.0f ? 1.0f : (c < -1.0f ? -1.0f : c);
        const float angle = acosf(c) * 57.29578f;
        ::sk8pc::Logf("[offboard] gone u=%d st=%d %c id=%u at=%.2f,%.2f,%.2f dRoot=%.1f dDeck=%.1f dActor=%.1f dCam=%.1f angle=%.0f inview=%d\n",
                      u, state, s.kind, s.id, s.x, s.y, s.z, Dist(root, s.x, s.y, s.z), Dist(deck, s.x, s.y, s.z),
                      Dist(actorPos, s.x, s.y, s.z), dCam, angle, (int)(angle < 40.0f && dCam < 90.0f));
    }
    for (int i = 0; i < numNow; ++i)
        gSeen[i] = now[i];
    gNumSeen = numNow;
}

} // namespace OffBoard
} // namespace Mods
