// glue/worldquery.cpp - the sk83 world queries on Skate 1's collision world (see glue/worldquery.h).

#include "glue/worldquery.h"
#include "sk8pc/log.h"

#include "glue/ob_views.h"
#include "glue/access.h"
#include "physics/linetestbatch.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "rw/physics/world.h"
#include "rw/collision/volumelinequery.h"
#include "sim/sim.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/collision/livingworldcollision.h"
#include "livingworld/collision/livingworldcollisionbody.h"

#include <string.h>
#include <math.h>
#include <stdlib.h>

using rw::math::vpu::Matrix44Affine;
using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

// ---- the decomp's interface classes: base definitions (their slots are declared virtual, not pure) --------------------

namespace Sk8 {
namespace OB {
namespace Physics {

void TrajectoryBatch::Begin() {}
void TrajectoryBatch::End() {}
void TrajectoryBatch::Sync() {}
void TrajectoryBatch::Release() {}
bool TrajectoryBatch::AddTest(const Vector3 &, const Vector3 &, const Vector3 &, float, float, float, float, unsigned int,
                              unsigned int, int)
{
    return false;
}
const TrajectoryBatchResult *TrajectoryBatch::GetResult(int) const { return NULL; }

LineBatch *WorldBatchSlots::AcquireLineBatch(const char *, int, int) { return NULL; }
TrajectoryBatch *WorldBatchSlots::AcquireTrajectoryBatchFlags(const char *, int, int) { return NULL; }
TrajectoryBatch *WorldBatchSlots::AcquireTrajectoryBatch(const char *, unsigned int) { return NULL; }

LineBatch *IWorld::AcquireLineBatch(const char *, int, unsigned int) { return NULL; }
LineBatch *IWorld::AcquireLineBatch(const char *, unsigned int) { return NULL; }

} // namespace Physics
} // namespace OB
} // namespace Sk8

namespace Mods {
namespace OffBoard {

namespace {

/// The sk83 line-test hit layout (decomp LineBatchResult / LineBatchHit).
struct LineHitSk83
{
    Vector3 position;                         // +0x00
    Vector3 normal;                           // +0x10
    unsigned char mPad_20[0x60 - 0x20];
    float lineParam;                          // +0x60
    unsigned char mPad_64[4];
    const rw::physics::Assembly *owner;       // +0x68
    unsigned char mPad_6C[0x70 - 0x6C];
};

/// PORT-FIX: Skate 1's line tests can return a non-finite hit: a test that starts touching a volume (line parameter 0,
/// e.g. a proxy sweep resting against a wall, a ground probe starting on a ledge edge) comes back with a NaN position
/// but a valid normal. sk83's queries never hand one out; the OffBoard systems carried it into the skeleton (the NaN
/// root climbing the ledge near the test spawn). The position is rebuilt from the line (start + t (end - start), minus
/// normal * fatness as the fat test does); a hit whose normal or parameter is not finite counts as a miss.
bool IsFinite3(const Vector3 &v)
{
    const float x = v.GetX(), y = v.GetY(), z = v.GetZ();
    return x - x == 0.0f && y - y == 0.0f && z - z == 0.0f;
}

bool FixHit(Vector3 &position, const Vector3 &normal, float lineParam, const Vector3 &start, const Vector3 &end,
            float fatness)
{
    if (!IsFinite3(normal) || !(lineParam - lineParam == 0.0f))
    {
        static int logged = 0;
        if (logged++ < 10)
            sk8pc::Logf("[offboard] worldquery: non-finite hit dropped n=%.3f,%.3f,%.3f t=%.3f\n", (float)normal.GetX(),
                        (float)normal.GetY(), (float)normal.GetZ(), lineParam);
        return false;
    }
    if (!IsFinite3(position))
    {
        static int logged = 0;
        position = start + (end - start) * VecFloat(lineParam) - normal * VecFloat(fatness);
        if (logged++ < 10)
            sk8pc::Logf("[offboard] worldquery: NaN hit position rebuilt t=%.3f pos=%.3f,%.3f,%.3f\n", lineParam,
                        (float)position.GetX(), (float)position.GetY(), (float)position.GetZ());
    }
    return true;
}

/// PORT-FIX (session 28): the island's line test with the volumes' transforms. Skate 1's LineTestBatch::EndBatch hands
/// the octree volumes to its VolumeLineQuery without their transforms (InitQuery(volumes, NULL, ...)): the static world
/// (identity) is found, but a body that moves - the living world's vehicles (GR_LW_VEHICLE_SKATER, which the octree
/// query includes) - is tested at the world origin and never hit. sk83's queries see vehicles where they are: the
/// skater walked into cars with no push-out (proxy) and could not land on them (ground analyzer, trajectories).
/// Island::LineCollisionTestOctree (as Skate 1's camera uses it) passes the transforms; Skate 1's own batch is unchanged.
struct IslandLineQuery
{
    ::Sk8::Physics::OctreeLineQueryBuffer buffer;
    rw::collision::VolumeLineQuery *query;
    rw::Resource resource;

    IslandLineQuery()
    {
        const rw::ResourceDescriptor desc = rw::collision::VolumeLineQuery::GetResourceDescriptor(128, 128);   // as LineTestBatch
        resource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(desc);
        query = rw::collision::VolumeLineQuery::Initialize(resource, 128, 128);
    }
    ~IslandLineQuery() { TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(resource); }

    /// The nearest hit of a (fat) line, copied to out; false for a miss or a zero-length line.
    bool Test(::Sk8::Physics::Island *island, const Vector3 &start, const Vector3 &end, float fatness,
              rw::collision::VolumeLineSegIntersectResult &out, bool includeVehicles = true)
    {
        if (island == NULL || rw::math::vpu::IsSimilar(start, end, rw::math::vpu::VecFloat(rw::math::fpu::SMALL_FLOAT)))
            return false;
        const rw::collision::VolumeLineSegIntersectResult *hit = island->LineCollisionTestOctree(start, end, fatness, includeVehicles, buffer, query);
        if (hit == NULL)
            return false;
        out = *hit;
        return true;
    }
};

/// The living-world vehicle whose collision volume a hit is on (its skater or world body), or NULL. Its presented
/// transform is the hit object's transform (sk83 TrajectoryBatchResult +0x40: the Biped follows the ground object's
/// motion, Biped::UpdateMovement), its skater body's assembly the line hit's owner (+0x68).
const ::Sk8::ILivingEntity *VehicleOfHit(const rw::collision::Volume *volume, const Vector3 &position, const rw::physics::Assembly **owner)
{
    if (volume == NULL)
        return NULL;
    enum { kMax = 6 };
    ::Sk8::ILivingEntity *list[kMax];
    float dist[kMax];
    unsigned int n = 0;
    ::Sk8::TheSimulation::Get().GetLivingWorldManager().GetVehiclesWithinRange(rw::math::vpu::Vector2(position.GetX(), position.GetZ()),
                                                                               8.0f, kMax, list, dist, n);
    for (unsigned int i = 0; i < n; ++i)
    {
        ::Sk8::LivingWorld::cLivingWorldCollision *col = list[i]->GetLivingWorldCollision();
        if (col == NULL)
            continue;
        ::Sk8::LivingWorld::cLivingWorldCollisionBody *bodies[2] = { col->GetSkaterCollisionBody(), col->GetWorldCollisionBodyHiLOD() };
        for (int b = 0; b < 2; ++b)
        {
            const rw::physics::Assembly *a = bodies[b] ? bodies[b]->GetAssembly() : NULL;
            for (unsigned int k = 0; a && k < a->GetNumParts(); ++k)
                if (&a->Part(k).Volume() == volume)
                {
                    if (owner)
                        *owner = a;
                    return list[i];
                }
        }
    }
    return NULL;
}

/// sk83 LineBatch on Skate 1's island (IslandLineQuery; Skate 1's LineTestBatch without an island).
class ModLineBatch : public OBP::LineBatch
{
public:
    ModLineBatch(::Sk8::Physics::Island *island, IslandLineQuery *query, bool vehicles = true)
        : mIsland(island), mQuery(query), mVehicles(vehicles), mNumHits(0)
    {
        mBatch.SetWorld(&::Sk8::TheSimulation::Get().GetPhysicsWorld());
    }
    virtual ~ModLineBatch() {}
    virtual void Begin()
    {
        mNumTests = 0;
        if (!mQuery)
        {
            mBatch.BeginBatch();
            mBatch.BeginSubBatch();   // Skate 1 adds tests inside a sub batch
        }
    }
    virtual void End()
    {
        if (!mQuery)
        {
            mBatch.EndSubBatch();
            mBatch.EndBatch(mIsland);
        }
    }
    virtual void Sync()
    {
        if (!mQuery)
            mBatch.Sync();
        mNumHits = mNumTests;
        for (unsigned int i = 0; i < mNumTests; ++i)
        {
            rw::collision::VolumeLineSegIntersectResult hit;
            const rw::collision::VolumeLineSegIntersectResult *r =
                mQuery ? (mQuery->Test(mIsland, mStart[i], mEnd[i], mFatness[i], hit, mVehicles) ? &hit : NULL) : mBatch.GetResult(i);
            Vector3 position = r ? Vector3(r->position) : Vector3(0.0f, 0.0f, 0.0f);
            if (r != NULL && !FixHit(position, r->normal, r->lineParam, mStart[i], mEnd[i], mFatness[i]))
                r = NULL;
            mValid[i] = (r != NULL);
            if (r)
            {
                memset(&mHits[i], 0, sizeof(mHits[i]));
                mHits[i].position = position;
                mHits[i].normal = r->normal;
                mHits[i].lineParam = r->lineParam;
                mHits[i].owner = NULL;
                VehicleOfHit(r->v, position, &mHits[i].owner);
            }
        }
    }
    virtual void Release() { delete this; }
    virtual unsigned int GetNumResults() { return mNumHits; }
    virtual void Slot6() {}
    virtual void AddTest(const Vector3 &start, const Vector3 &end, float fatness, unsigned int, int, int, int)
    {
        if (mNumTests < kMaxTests - 1 && (mQuery || mBatch.AddTest(start, end, fatness)))
        {
            mStart[mNumTests] = start;
            mEnd[mNumTests] = end;
            mFatness[mNumTests] = fatness;
            ++mNumTests;
        }
    }
    virtual const OBP::LineBatchResult *GetResult(unsigned int index)
    {
        if (index >= mNumHits || !mValid[index])
            return NULL;
        return reinterpret_cast<const OBP::LineBatchResult *>(&mHits[index]);
    }

private:
    enum { kMaxTests = ::Sk8::Physics::LineTestBatch::MAX_LINE_TESTS };
    ::Sk8::Physics::LineTestBatch mBatch;
    ::Sk8::Physics::Island *mIsland;
    IslandLineQuery *mQuery;
    bool mVehicles;
    unsigned int mNumTests;
    unsigned int mNumHits;
    bool mValid[kMaxTests];
    LineHitSk83 mHits[kMaxTests];
    Vector3 mStart[kMaxTests], mEnd[kMaxTests];
    float mFatness[kMaxTests];
};

/// sk83 TrajectoryBatch: the parabola walked as kTrajectorySteps line segments (see glue/worldquery.h).
class ModTrajectoryBatch : public OBP::TrajectoryBatch
{
public:
    enum { kTrajectorySteps = 24, kMaxTests = 4 };

    ModTrajectoryBatch(::Sk8::Physics::Island *island, IslandLineQuery *query, bool vehicles = true)
        : mIsland(island), mQuery(query), mVehicles(vehicles), mNumTests(0)
    {
        mBatch.SetWorld(&::Sk8::TheSimulation::Get().GetPhysicsWorld());
    }
    virtual ~ModTrajectoryBatch() {}
    virtual void Begin()
    {
        mNumTests = 0;
        if (!mQuery)
        {
            mBatch.BeginBatch();
            mBatch.BeginSubBatch();   // Skate 1 adds tests inside a sub batch
        }
    }
    virtual void End()
    {
        if (!mQuery)
        {
            mBatch.EndSubBatch();
            mBatch.EndBatch(mIsland);
        }
    }
    virtual void Sync()
    {
        if (!mQuery)
            mBatch.Sync();
        for (int test = 0; test < mNumTests; ++test)
        {
            mValid[test] = false;
            for (int step = 0; step < kTrajectorySteps; ++step)
            {
                rw::collision::VolumeLineSegIntersectResult hit;
                const rw::collision::VolumeLineSegIntersectResult *r =
                    mQuery ? (mQuery->Test(mIsland, mSegStart[test][step], mSegEnd[test][step], mRadius[test], hit, mVehicles) ? &hit : NULL)
                            : mBatch.GetResult(test * kTrajectorySteps + step);
                if (!r)
                    continue;
                Vector3 position = r->position;
                if (!FixHit(position, r->normal, r->lineParam, mSegStart[test][step], mSegEnd[test][step], mRadius[test]))
                    continue;
                OBP::TrajectoryBatchResult &out = mResults[test];
                out.pos = position;
                out.normal = r->normal;
                out.groundNormal = r->normal;
                const float t = (step + r->lineParam) * (mMaxTime[test] / kTrajectorySteps);
                out.unknown30 = Vector3(t, 0.0f, 0.0f);
                out.transform = rw::math::vpu::GetMatrix44Affine_Identity();
                out.transform.wAxis = rw::math::vpu::GetVector3_Zero();
                // a vehicle's hit carries its transform: standing on it, the Biped moves with it (session 28)
                if (const ::Sk8::ILivingEntity *vehicle = VehicleOfHit(r->v, position, NULL))
                    out.transform = vehicle->GetTransform();
                mValid[test] = true;
                break;
            }
        }
    }
    virtual void Release() { delete this; }
    virtual bool AddTest(const Vector3 &pos, const Vector3 &vel, const Vector3 &accel, float radius, float maxTime,
                         float, float, unsigned int, unsigned int, int)
    {
        if (mNumTests >= kMaxTests || maxTime <= 0.0f)
            return false;
        mMaxTime[mNumTests] = maxTime;
        mRadius[mNumTests] = radius;
        const VecFloat half(0.5f);
        Vector3 prev = pos;
        for (int step = 1; step <= kTrajectorySteps; ++step)
        {
            const VecFloat t((maxTime * step) / kTrajectorySteps);
            const Vector3 next = pos + vel * t + accel * (half * t * t);
            if (!mQuery)
                mBatch.AddTest(prev, next, radius);
            mSegStart[mNumTests][step - 1] = prev;
            mSegEnd[mNumTests][step - 1] = next;
            prev = next;
        }
        ++mNumTests;
        return true;
    }
    virtual const OBP::TrajectoryBatchResult *GetResult(int index) const
    {
        return (index >= 0 && index < mNumTests && mValid[index]) ? &mResults[index] : NULL;
    }

private:
    ::Sk8::Physics::LineTestBatch mBatch;
    ::Sk8::Physics::Island *mIsland;
    IslandLineQuery *mQuery;
    bool mVehicles;
    int mNumTests;
    float mMaxTime[kMaxTests], mRadius[kMaxTests];
    Vector3 mSegStart[kMaxTests][kTrajectorySteps], mSegEnd[kMaxTests][kTrajectorySteps];
    bool mValid[kMaxTests];
    OBP::TrajectoryBatchResult mResults[kMaxTests];
};

class ModWorldSlots : public OBP::WorldBatchSlots
{
public:
    ::Sk8::Physics::Island *mIsland;
    IslandLineQuery *mQuery;
    // The ground analyzer's probe lines (ground, steps, stairs, ramps, walls ahead, edges, the thin-ground diagonals) see
    // the vehicles only while the skater is over one (mVehicles, UpdateVehicleProbes): from the street a car's rounded
    // side and roof edge read as a stair up at a run (ClassifySlope kSlopeStairUp, 0.59 rise per metre) and the Biped
    // stepped onto the 1.45 m roof and over the car within 0.3 s (s28a_run0); on the car without them there was no ground
    // and he stayed in the off-board air / falling state on the roof (user playtest). The proxy (GrabWorldOf's batch) and
    // the trajectory batch always see cars. TEST ONLY: OFFBOARD_TEST_ANALYZER_VEH=1 always includes them.
    bool mVehicles;
    virtual OBP::LineBatch *AcquireLineBatch(const char *, int, int)
    {
        static const bool always = getenv("OFFBOARD_TEST_ANALYZER_VEH") != NULL;
        return new ModLineBatch(mIsland, mQuery, always || mVehicles);
    }
    // Session 29: the analyzer's / landing manager's trajectory (ground) tests follow the same rule: from the street the
    // car's nose read as ground under the next step and the skater walked up the bumper onto the bonnet and over the
    // car (s29i_walkfr / s29i_runfr, also in the session 28 build: s29gb_runfr). Landing on a car from a jump comes from
    // the trajectory selector's prediction (VehicleOnTrajectory), standing on one from the over-a-car probes.
    virtual OBP::TrajectoryBatch *AcquireTrajectoryBatchFlags(const char *, int, int)
    {
        static const bool always = getenv("OFFBOARD_TEST_ANALYZER_VEH") != NULL;
        return new ModTrajectoryBatch(mIsland, mQuery, always || mVehicles);
    }
    virtual OBP::TrajectoryBatch *AcquireTrajectoryBatch(const char *, unsigned int)
    {
        static const bool always = getenv("OFFBOARD_TEST_ANALYZER_VEH") != NULL;
        return new ModTrajectoryBatch(mIsland, mQuery, always || mVehicles);
    }
};

class ModGrabWorld : public OBP::IWorld
{
public:
    ::Sk8::Physics::Island *mIsland;
    IslandLineQuery *mQuery;
    // Session 29: the off-board proxy's batch leaves the cars out while the skater is in the air (SetProxyVehicles).
    bool mVehicles;
    ModGrabWorld() : mIsland(NULL), mQuery(NULL), mVehicles(true) {}
    virtual OBP::LineBatch *AcquireLineBatch(const char *, int, unsigned int) { return new ModLineBatch(mIsland, mQuery, mVehicles); }
    virtual OBP::LineBatch *AcquireLineBatch(const char *, unsigned int) { return new ModLineBatch(mIsland, mQuery, mVehicles); }
};

class ModIsland : public OBP::IIsland
{
public:
    ::Sk8::Physics::Island *mIsland;
    virtual rw::physics::Simulation *GetSimulation() { return &mIsland->GetRWPhysicsWorld()->Simulation(); }
};

} // namespace

class WorldQuery
{
public:
    ModWorldSlots slots;
    ModGrabWorld grab;
    ModIsland island;
    IslandLineQuery query;   // the batches' island line test (one at a time: every batch runs and reads back in place)
};

WorldQuery *CreateWorldQuery(Player &p)
{
    WorldQuery *w = new WorldQuery();
    // the skater's island: the board body's (Skate 1 adds the board's drives there)
    ::Sk8::Physics::Island *island = p.s1Skateboard ? Access::BoardIsland(*Access::BoardBody(*p.s1Skateboard)) : NULL;
    w->slots.mIsland = island;
    w->grab.mIsland = island;
    // TEST ONLY (OFFBOARD_TEST_OLDQUERY=1): Skate 1's LineTestBatch as before session 28 (vehicles not hit), for A / B runs
    IslandLineQuery *query = (island && !getenv("OFFBOARD_TEST_OLDQUERY")) ? &w->query : NULL;
    w->slots.mQuery = query;
    w->slots.mVehicles = false;
    w->grab.mQuery = query;
    w->island.mIsland = island;
    return w;
}

void DestroyWorldQuery(WorldQuery *world)
{
    delete world;
}

OBP::IWorld *WorldOf(Player &p)
{
    // OffboardGroundAnalyzer / LandingOnDeckManager reach the batches through BatchSlots(world), a reinterpret of the
    // pointer they were given (decomp physics/trajectorybatch.h): hand them the WorldBatchSlots object.
    return (p.views && p.views->world) ? reinterpret_cast<OBP::IWorld *>(static_cast<OBP::WorldBatchSlots *>(&p.views->world->slots)) : NULL;
}

void UpdateVehicleProbes(Player &p)
{
    if (!(p.views && p.views->world && p.views->skeleton))
        return;
    // over a car: the root inside its footprint (+0.35 m) and more than 0.5 m above its base (the street beside it is not;
    // session 29: 0.7 -> 0.5, a low bonnet is ~0.6 m and every ground test now leaves the cars out from the street)
    const Vector3 root = p.views->skeleton->GetEffectiveAnimToWorldTransform().GetW();
    enum { kMax = 6 };
    ::Sk8::ILivingEntity *list[kMax];
    float dist[kMax];
    unsigned int n = 0;
    ::Sk8::TheSimulation::Get().GetLivingWorldManager().GetVehiclesWithinRange(rw::math::vpu::Vector2(root.GetX(), root.GetZ()), 8.0f,
                                                                               kMax, list, dist, n);
    bool over = false;
    for (unsigned int i = 0; i < n && !over; ++i)
    {
        const Matrix44Affine t = list[i]->GetTransform();
        const Vector3 rel = root - t.GetW();
        const float lx = fabsf((float)rw::math::vpu::Dot(rel, t.GetX()).GetFloat());
        const float ly = (float)rw::math::vpu::Dot(rel, t.GetY()).GetFloat();
        const float lz = fabsf((float)rw::math::vpu::Dot(rel, t.GetZ()).GetFloat());
        over = lx < 0.5f * (float)list[i]->GetWidth().GetFloat() + 0.35f && lz < 0.5f * (float)list[i]->GetLength().GetFloat() + 0.35f &&
               ly > 0.5f;
    }
    if (over != p.views->world->slots.mVehicles && p.id == 0)
        sk8pc::Logf("[offboard] over a car %d\n", (int)over);
    p.views->world->slots.mVehicles = over;
}

// H53 (glue/world_focus.cpp): the root is over a car (last update's probe test above)
bool IsOverVehicle(const Player &p)
{
    return p.views && p.views->world && p.views->world->slots.mVehicles;
}

bool VehicleOnTrajectory(const Vector3 &p0, const Vector3 &v0, const Vector3 &g, float duration, float radius, float &t,
                         Vector3 &pos, Vector3 &normal)
{
    // the island / query of a player with a world (the predictions are global; every player shares the island)
    WorldQuery *w = NULL;
    for (int i = 0; i < kMaxPlayers && w == NULL; ++i)
        if (Players()[i].used && Players()[i].views && Players()[i].views->world && Players()[i].views->world->slots.mIsland)
            w = Players()[i].views->world;
    if (w == NULL || duration <= 0.0f)
        return false;
    // only when a vehicle is near the arc (its chord between start and end, plus the car's size)
    const Vector3 end = p0 + v0 * VecFloat(duration) + g * VecFloat(0.5f * duration * duration);
    const Vector3 mid = (p0 + end) * VecFloat(0.5f);
    const float reach = 0.5f * (float)rw::math::vpu::Magnitude(end - p0).GetFloat() + (float)rw::math::vpu::Magnitude(v0).GetFloat() * 0.25f * duration + 4.0f;
    enum { kMax = 4 };
    ::Sk8::ILivingEntity *list[kMax];
    float dist[kMax];
    unsigned int n = 0;
    ::Sk8::TheSimulation::Get().GetLivingWorldManager().GetVehiclesWithinRange(rw::math::vpu::Vector2(mid.GetX(), mid.GetZ()), reach, kMax,
                                                                               list, dist, n);
    if (n == 0)
        return false;
    // chords of four updates along the arc, fat line tests (the sphere's radius) with the vehicles; the first hit wins,
    // and a static hit first means the world prediction already has the earlier collision
    const float step = 4.0f / 60.0f;
    Vector3 a = p0;
    for (float t0 = 0.0f; t0 < duration; t0 += step)
    {
        const float t1 = t0 + step < duration ? t0 + step : duration;
        const Vector3 b = p0 + v0 * VecFloat(t1) + g * VecFloat(0.5f * t1 * t1);
        rw::collision::VolumeLineSegIntersectResult hit;
        if (w->query.Test(w->slots.mIsland, a, b, radius, hit, true))
        {
            Vector3 position = hit.position;
            if (!FixHit(position, hit.normal, hit.lineParam, a, b, radius) || VehicleOfHit(hit.v, position, NULL) == NULL)
                return false;
            t = t0 + hit.lineParam * (t1 - t0);
            pos = position;
            normal = hit.normal;
            return true;
        }
        a = b;
    }
    return false;
}

void SetProxyVehicles(Player &p, bool vehicles)
{
    if (p.views && p.views->world)
        p.views->world->grab.mVehicles = vehicles;
}

OBP::IWorld *GrabWorldOf(Player &p)
{
    return (p.views && p.views->world) ? &p.views->world->grab : NULL;
}

OBP::IIsland *IslandOf(Player &p)
{
    return (p.views && p.views->world) ? &p.views->world->island : NULL;
}

::Sk8::Physics::Island *S1IslandOf(OBP::IIsland *island)
{
    return island ? static_cast<ModIsland *>(island)->mIsland : NULL;
}

} // namespace OffBoard
} // namespace Mods
