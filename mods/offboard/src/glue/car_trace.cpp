// glue/car_trace.cpp - TEST ONLY (OFFBOARD_TRACE_CAR=1): the living-world vehicles around player 0 and the skater
// against them, per update, as evidence for off-board walking into cars (session 28).
//
//   [offboard] cars u=.. : every 60 updates, the vehicles within 60 m (position, yaw, speed, parked, size)
//   [offboard] car u=..  : every update with a vehicle within 7 m: the skater (state, root, velocity, proxy push-outs,
//                          Skate 1's vehicle contact), the nearest vehicle (presented transform, target, the skater /
//                          world collision bodies' part 0 position + velocity, colliding-with-skater, board inside it)

#include "glue/player.h"
#include "glue/ob_views.h"
#include "glue/access.h"
#include "glue/worldquery.h"
#include "physics/physicsisland.h"
#include "sk8pc/log.h"

#include "sim/sim.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/collision/livingworldcollisionbody.h"
#include "physics/physicalplayer.h"
#include "physics/systems/physicswipeout.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "physics/skeleton/physicsskeletoncollision.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "entity/actor.h"
#include "rw/physics/assembly.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

namespace Mods {
namespace OffBoard {

namespace {

using rw::math::vpu::Vector3;
using rw::math::vpu::Matrix44Affine;

float Yaw(const Matrix44Affine &m)
{
    return atan2f((float)m.GetZ().GetX(), (float)m.GetZ().GetZ()) * 57.29578f;
}

void BodyPart0(const ::Sk8::LivingWorld::cLivingWorldCollisionBody *body, Vector3 &pos, Vector3 &vel, int &inWorld)
{
    pos = vel = Vector3(0.0f, 0.0f, 0.0f);
    inWorld = 0;
    if (body == NULL || !body->IsInWorld())
        return;
    inWorld = 1;
    const rw::physics::Assembly *a = const_cast< ::Sk8::LivingWorld::cLivingWorldCollisionBody *>(body)->GetAssembly();
    if (a == NULL || a->GetNumParts() == 0)
        return;
    pos = a->Part(0).GetTransform().GetW();
    const rw::physics::RigidBody *rb = const_cast<rw::physics::Assembly *>(a)->Part(0).GetBody();
    if (rb)
        vel = rb->GetVelocity();
}

} // namespace

float gTestStickYaw = 0.0f;   // input/input_offboard.cpp: the test world stick's yaw offset
const void *gTestCar = NULL;   // the car-spot vehicle: the per-update trace follows it

/// TEST ONLY (OFFBOARD_TEST_CARSPOT="N:mode:gap:angle"): N updates after the first one seen, player 0 (on the board) is
/// teleported next to the nearest vehicle within 80 m, facing it, and the test world stick turns so that stick up heads
/// towards it. mode s: a stopped vehicle (speed < 0.1); the skater stands gap m off its body along the direction that is
/// the vehicle's right side (x) turned by angle degrees about y (0 = square to the side, 90 = in front of the bonnet).
/// mode r: a stopped vehicle, the skater dropped onto its roof (gap = height above its origin), facing along it.
/// mode R: as r on a moving vehicle (speed > 3; session 29: riding a car).
/// mode m: a moving vehicle (speed > 3); the skater stands gap m beside its path, angle s ahead of it (default 4.5), facing the lane.
void TestCarSpot(Player &p)
{
    static const char *spec = getenv("OFFBOARD_TEST_CARSPOT");
    static int first = -1;
    static bool done = false;
    if (spec == NULL || done || p.id != 0 || p.actor == NULL || p.s1Ppi == NULL)
        return;
    const int now = p.s1Ppi->mUpdateCount;
    if (first < 0)
        first = now;
    const int at = atoi(spec);
    if (now - first < at)
        return;
    const char *f1 = strchr(spec, ':');
    const char mode = f1 ? f1[1] : 's';
    const char *f2 = f1 ? strchr(f1 + 1, ':') : NULL;
    const float gap = f2 ? (float)atof(f2 + 1) : 1.0f;
    const char *f3 = f2 ? strchr(f2 + 1, ':') : NULL;
    const float angle = (f3 ? (float)atof(f3 + 1) : 0.0f) * 0.0174532925f;

    ::Sk8::LivingWorld::Manager &lw = ::Sk8::TheSimulation::Get().GetLivingWorldManager();
    const Vector3 root = p.views->skeleton->GetEffectiveAnimToWorldTransform().GetW();
    enum { kMax = 12 };
    ::Sk8::ILivingEntity *list[kMax];
    float dist[kMax];
    unsigned int n = 0;
    lw.GetVehiclesWithinRange(rw::math::vpu::Vector2(root.GetX(), root.GetZ()), 80.0f, kMax, list, dist, n);
    ::Sk8::Vehicle *car = NULL;
    for (unsigned int i = 0; i < n && car == NULL; ++i)   // nearest first
    {
        ::Sk8::Vehicle *v = static_cast< ::Sk8::Vehicle *>(list[i]);
        const float speed = (float)rw::math::vpu::Magnitude(v->GetVelocity()).GetFloat();
        if ((mode == 'm' || mode == 'R') ? speed > 3.0f : speed < 0.1f)
            car = v;
    }
    if (car == NULL)
    {
        if (now - first > at + 1200)
        {
            done = true;
            ::sk8pc::Logf("[offboard] TEST: carspot: no %s vehicle found\n", mode == 'm' ? "moving" : "stopped");
        }
        return;
    }
    done = true;
    const Matrix44Affine t = car->GetTransform();
    const Vector3 up(0.0f, 1.0f, 0.0f);
    const Vector3 cx = rw::math::vpu::Normalize(Vector3(t.GetX().GetX(), 0.0f, t.GetX().GetZ()));
    const Vector3 cz = rw::math::vpu::Normalize(Vector3(t.GetZ().GetX(), 0.0f, t.GetZ().GetZ()));
    const float halfW = 0.5f * (float)car->GetWidth().GetFloat(), halfL = 0.5f * (float)car->GetLength().GetFloat();
    Vector3 pos, face;
    if (mode == 'r' || mode == 'R')
    {
        // on the roof (gap = height above the car's origin), facing along the car
        pos = t.GetW() + up * rw::math::vpu::VecFloat(gap - 0.3f);
        face = cz;
    }
    else if (mode == 'm')
    {
        const float speed = (float)rw::math::vpu::Magnitude(car->GetVelocity()).GetFloat();
        pos = t.GetW() + cz * rw::math::vpu::VecFloat(speed * (f3 ? (float)atof(f3 + 1) : 4.5f)) + cx * rw::math::vpu::VecFloat(halfW + gap);
        face = -cx;
    }
    else
    {
        const float c = cosf(angle), s = sinf(angle);
        const Vector3 out = cx * rw::math::vpu::VecFloat(c) + cz * rw::math::vpu::VecFloat(s);
        const float support = fabsf(c) * halfW + fabsf(s) * halfL;
        pos = t.GetW() + out * rw::math::vpu::VecFloat(support + gap);
        face = -out;
    }
    pos = pos + up * rw::math::vpu::VecFloat(0.3f);   // the car's origin is on the road: drop the skater onto it
    const Vector3 x = rw::math::vpu::Normalize(rw::math::vpu::Cross(up, face));
    Matrix44Affine xf(x, up, face, pos);
    gTestStickYaw = atan2f((float)face.GetX(), (float)face.GetZ());
    gTestCar = car;
    ::sk8pc::Logf("[offboard] TEST: carspot %c car=%p car pos=%.3f,%.3f,%.3f yaw=%.1f W=%.2f L=%.2f -> skater %.3f,%.3f,%.3f facing yaw %.1f\n",
                  mode, (void *)car, (float)t.GetW().GetX(), (float)t.GetW().GetY(), (float)t.GetW().GetZ(), Yaw(t), 2.0f * halfW, 2.0f * halfL,
                  (float)pos.GetX(), (float)pos.GetY(), (float)pos.GetZ(), gTestStickYaw * 57.29578f);
    p.actor->Teleport(xf);
    // the car's skater collision volumes (type, world box), to see what can be stood on
    ::Sk8::LivingWorld::cLivingWorldCollision *col = car->GetLivingWorldCollision();
    const rw::physics::Assembly *sa = (col && col->GetSkaterCollisionBody()) ? col->GetSkaterCollisionBody()->GetAssembly() : NULL;
    for (unsigned int k = 0; sa && k < sa->GetNumParts(); ++k)
    {
        const rw::collision::Volume &vol = sa->Part(k).Volume();
        const Matrix44Affine tm = sa->Part(k).GetTransform();
        AABBoxTemplate<rw::math::vpu::Matrix44Affine, rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> box;
        vol.GetBBox(&tm, 1, box);
        ::sk8pc::Logf("[offboard] TEST: carspot skater volume %u type=%d box=%.2f,%.2f,%.2f .. %.2f,%.2f,%.2f (above road %.2f)\n", k, (int)vol.GetType(),
                      (float)box.m_min.GetX(), (float)box.m_min.GetY(), (float)box.m_min.GetZ(), (float)box.m_max.GetX(), (float)box.m_max.GetY(),
                      (float)box.m_max.GetZ(), (float)box.m_max.GetY() - (float)t.GetW().GetY());
    }
    // OFFBOARD_TEST_CARSHAPE=1: the car's top surface as the mod's queries see it (session 29: Skate 1's car shape vs
    // Skate 3's). Vertical line tests from 3 m above the car's base down to it on a grid in the car's frame (x across
    // in 0.2 * half-width steps, z along in 0.3 m steps): per row the hit height above the base ('-' = miss) and the
    // body hit (s = skater collision body, w = world collision body, o = anything else).
    if (getenv("OFFBOARD_TEST_CARSHAPE"))
    {
        OBP::IWorld *world = GrabWorldOf(p);
        const rw::physics::Assembly *wa = (col && col->GetWorldCollisionBodyHiLOD()) ? col->GetWorldCollisionBodyHiLOD()->GetAssembly() : NULL;
        for (float z = -halfL - 0.3f; world && z <= halfL + 0.31f; z += 0.3f)
        {
            OBP::LineBatch *batch = world->AcquireLineBatch("CarShape", 0u);
            if (batch == NULL)
                break;
            enum { kCols = 13 };
            batch->Begin();
            for (int i = 0; i < kCols; ++i)
            {
                const float x = halfW * (-1.2f + 0.2f * (float)i);
                const Vector3 base = t.GetW() + cx * rw::math::vpu::VecFloat(x) + cz * rw::math::vpu::VecFloat(z);
                batch->AddTest(base + up * rw::math::vpu::VecFloat(3.0f), base, 0.0f, 0u, 0, 0, 0);
            }
            batch->End();
            batch->Sync();
            char row[kCols * 8 + 1];
            int len = 0;
            for (int i = 0; i < kCols; ++i)
            {
                const OBP::LineBatchResult *hit = batch->GetResult(i);
                if (hit == NULL)
                {
                    len += snprintf(row + len, sizeof(row) - len, "    -  ");
                    continue;
                }
                const Vector3 hp = *reinterpret_cast<const Vector3 *>(hit);
                const rw::physics::Assembly *owner = *reinterpret_cast<const rw::physics::Assembly *const *>(reinterpret_cast<const char *>(hit) + 0x68);
                const char who = owner == NULL ? 'o' : owner == sa ? 's' : owner == wa ? 'w' : 'o';
                len += snprintf(row + len, sizeof(row) - len, " %5.2f%c", (float)hp.GetY() - (float)t.GetW().GetY(), who);
            }
            batch->Release();
            ::sk8pc::Logf("[offboard] TEST: carshape z=%+5.2f |%s\n", z, row);
        }
    }
}

void TraceCars(Player &p, int state)
{
    TestCarSpot(p);
    static int on = -1;
    if (on < 0)
        on = getenv("OFFBOARD_TRACE_CAR") ? 1 : 0;
    (void)state;
    if (!on || p.id != 0 || p.s1Ppi == NULL || p.s1Skeleton == NULL)
        return;
    ::Sk8::LivingWorld::Manager &lw = ::Sk8::TheSimulation::Get().GetLivingWorldManager();
    const ::Sk8::Physics::ProcessedPhysIn &s = *p.s1Ppi;
    const Vector3 root = p.views->skeleton->GetEffectiveAnimToWorldTransform().GetW();
    const rw::math::vpu::Vector2 pos2(root.GetX(), root.GetZ());
    enum { kMax = 12 };
    ::Sk8::ILivingEntity *list[kMax];
    float dist[kMax];
    unsigned int n = 0;
    if ((s.mUpdateCount % 60) == 0)
    {
        lw.GetVehiclesWithinRange(pos2, 60.0f, kMax, list, dist, n);
        ::sk8pc::Logf("[offboard] cars u=%d st=%d root=%.2f,%.2f,%.2f n=%u\n", s.mUpdateCount, state, (float)root.GetX(), (float)root.GetY(),
                    (float)root.GetZ(), n);
        for (unsigned int i = 0; i < n; ++i)
        {
            ::Sk8::Vehicle *v = static_cast< ::Sk8::Vehicle *>(list[i]);
            const Matrix44Affine t = v->GetTransform();
            ::sk8pc::Logf("[offboard] cars  %p d=%.2f pos=%.2f,%.2f,%.2f yaw=%.1f speed=%.2f parked=%d L=%.2f W=%.2f\n", (void *)v, dist[i],
                        (float)t.GetW().GetX(), (float)t.GetW().GetY(), (float)t.GetW().GetZ(), Yaw(t),
                        (float)rw::math::vpu::Magnitude(v->GetVelocity()).GetFloat(), (int)v->GetParked(), (float)v->GetLength().GetFloat(),
                        (float)v->GetWidth().GetFloat());
        }
    }
    n = 0;
    lw.GetVehiclesWithinRange(pos2, 7.0f, kMax, list, dist, n);
    if (n == 0)
        return;
    unsigned int pick = 0;   // the car-spot vehicle when it is near, else the nearest
    for (unsigned int i = 0; i < n; ++i)
        if (gTestCar != NULL ? (const void *)list[i] == gTestCar : dist[i] < dist[pick])
            pick = i;
    ::Sk8::Vehicle *v = static_cast< ::Sk8::Vehicle *>(list[pick]);
    const Matrix44Affine t = v->GetTransform();
    const Matrix44Affine tt = v->GetTargetTransform();
    ::Sk8::LivingWorld::cLivingWorldCollision *col = v->GetLivingWorldCollision();
    Vector3 sp, sv, wp, wv;
    int sin = 0, win = 0;
    BodyPart0(col ? col->GetSkaterCollisionBody() : NULL, sp, sv, sin);
    BodyPart0(col ? col->GetWorldCollisionBodyHiLOD() : NULL, wp, wv, win);
    // the skater relative to the car (car frame: x right, y up, z forward)
    const Vector3 rel = root - t.GetW();
    const float lx = (float)rw::math::vpu::Dot(rel, t.GetX()).GetFloat(), ly = (float)rw::math::vpu::Dot(rel, t.GetY()).GetFloat(),
                lz = (float)rw::math::vpu::Dot(rel, t.GetZ()).GetFloat();
    ::Sk8::Physics::SkeletonCollision &sc = Access::SkeletonBody(*p.s1Skeleton)->GetCollisionInfo();
    const Vector3 i0 = p.views->skeleton->mBipedJobInput0, o0 = p.views->skeleton->mBipedJobInput1;
    const Vector3 v0 = s.mVelocity, d = s.mDeckTransform.GetW();
    const int wiping = p.s1PhysOut ? (int)GetPhysOutVar(p.s1PhysOut, State, IsWipingOut) : -1;
    ::sk8pc::Logf("[offboard] car u=%d st=%d wo=%d root=%.3f,%.3f,%.3f vel=%.2f,%.2f,%.2f rel=%.2f,%.2f,%.2f in=%.3f,%.3f,%.3f out=%.3f,%.3f,%.3f "
                "vc=%.2f hv=%d deckIn=%d | car=%p pos=%.3f,%.3f,%.3f yaw=%.2f tgt=%.3f,%.3f,%.3f spd=%.2f pk=%d sb=%d %.3f,%.3f,%.3f v=%.2f,%.2f,%.2f "
                "wb=%d %.3f,%.3f,%.3f v=%.2f,%.2f,%.2f cws=%d\n",
                s.mUpdateCount, state, wiping, (float)root.GetX(), (float)root.GetY(), (float)root.GetZ(), (float)v0.GetX(), (float)v0.GetY(),
                (float)v0.GetZ(), lx, ly, lz, (float)i0.GetX(), (float)i0.GetY(), (float)i0.GetZ(), (float)o0.GetX(), (float)o0.GetY(),
                (float)o0.GetZ(), sc.GetVehicleContact(), (int)(bool)p.views->skeleton->mSkeletonBody->mSkeletonCollision->mHitVehicle, (int)lw.IsPositionInsideAnyVehicle(d), (void *)v,
                (float)t.GetW().GetX(), (float)t.GetW().GetY(), (float)t.GetW().GetZ(), Yaw(t), (float)tt.GetW().GetX(), (float)tt.GetW().GetY(),
                (float)tt.GetW().GetZ(), (float)rw::math::vpu::Magnitude(v->GetVelocity()).GetFloat(), (int)v->GetParked(), sin,
                (float)sp.GetX(), (float)sp.GetY(), (float)sp.GetZ(), (float)sv.GetX(), (float)sv.GetY(), (float)sv.GetZ(), win,
                (float)wp.GetX(), (float)wp.GetY(), (float)wp.GetZ(), (float)wv.GetX(), (float)wv.GetY(), (float)wv.GetZ(),
                col ? (int)col->IsCollidingWithSkater() : -1);
    // the wipeout requests of this update (which check fired)
    if (p.hilod != NULL)
    {
        ::Sk8::Physics::Wipeout *w = Access::Wipeout(*p.hilod);
        for (int k = 0; w && k < ::Sk8::Physics::Wipeout::kNumWipeoutTypes; ++k)
            if (w->DoesPlayerRequestWipeoutOfType(static_cast< ::Sk8::Physics::Wipeout::WipeoutType>(k)))
                ::sk8pc::Logf("[offboard] car wipeout request %d u=%d st=%d\n", k, s.mUpdateCount, state);
    }
    // every 10 updates: line probes from the skater towards the car centre at three heights, through the mod's line
    // batch (the proxy's query) and Skate 1's island octree test (vehicles included)
    if ((s.mUpdateCount % 10) == 0)
    {
        ::Sk8::Physics::Island *island = S1IslandOf(IslandOf(p));
        OBP::IWorld *world = GrabWorldOf(p);
        const rw::physics::Assembly *sa = (col && col->GetSkaterCollisionBody()) ? col->GetSkaterCollisionBody()->GetAssembly() : NULL;
        const rw::physics::Assembly *wa = (col && col->GetWorldCollisionBodyHiLOD()) ? col->GetWorldCollisionBodyHiLOD()->GetAssembly() : NULL;
        static const float kH[3] = { 0.5f, 1.0f, 1.25f };
        for (int h = 0; h < 3; ++h)
        {
            const Vector3 a = root + Vector3(0.0f, kH[h], 0.0f), b = Vector3(t.GetW().GetX(), root.GetY() + kH[h], t.GetW().GetZ());
            float tb = -1.0f, ti = -1.0f;
            int which = -1;
            OBP::LineBatch *batch = world ? world->AcquireLineBatch("CarProbe", 0u) : NULL;
            if (batch)
            {
                batch->Begin();
                batch->AddTest(a, b, 0.0f, 0u, 0, 0, 0);
                batch->End();
                batch->Sync();
                const OBP::LineBatchResult *hit = batch->GetResult(0);
                if (hit)
                    tb = *reinterpret_cast<const float *>(reinterpret_cast<const char *>(hit) + 0x60);
                batch->Release();
            }
            if (island)
            {
                const rw::collision::VolumeLineSegIntersectResult *r = island->LineCollisionTestOctree(a, b, 0.0f, true);
                if (r)
                {
                    ti = r->lineParam;
                    which = 0;
                    if (sa) for (unsigned int k = 0; k < sa->GetNumParts(); ++k) if (r->v == &sa->Part(k).Volume()) which = 1;
                    if (wa) for (unsigned int k = 0; k < wa->GetNumParts(); ++k) if (r->v == &wa->Part(k).Volume()) which = 2;
                }
            }
            ::sk8pc::Logf("[offboard] carprobe u=%d h=%.2f len=%.2f batch_t=%.3f island_t=%.3f owner=%d\n", s.mUpdateCount, kH[h],
                          (float)rw::math::vpu::Magnitude(b - a).GetFloat(), tb, ti, which);
        }
    }
}

} // namespace OffBoard
} // namespace Mods
