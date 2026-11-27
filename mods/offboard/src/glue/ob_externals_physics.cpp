// glue/ob_externals_physics.cpp - sk83 functions the physics port copies call but the decomp did not decompile, bound to
// Skate 1 (the Skate 1 equivalent named per function) or written from the sk83 listing (address given).
// Physics-systems lane; see also glue/ob_views.cpp (the proxies' methods) and glue/worldquery.cpp (world queries).

#include "glue/port_prelude.h"
#include "glue/access.h"
#include "glue/worldquery.h"
#include "glue/ob_views.h"

#include "physics/phystypes_trajectory.h"
#include "physics/physicsprediction.h"
#include "physics/physicsworld.h"
#include "physics/collision/grinddata.h"
#include "physics/collision/grindgeometry.h"
#include "sim/sim.h"
#include "graph/sk83_anim_iface.h"
#include "xcore/impl/assert.h"
#include "sk8pc/log.h"

#include <math.h>

#include <string.h>

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

namespace {

typedef ::Sk8::Physics::tTrajectory S1Trajectory;
typedef ::Sk8::OB::Physics::tTrajectory OBTrajectory;

S1Trajectory ToS1(const OBTrajectory &t)
{
    return S1Trajectory(t.m_p0, t.m_v0, t.m_g, t.m_T);
}

void FromS1(OBTrajectory &out, S1Trajectory &t)
{
    out.m_p0 = ::Mods::OffBoard::Access::TrajP0(t);
    out.m_v0 = ::Mods::OffBoard::Access::TrajV0(t);
    out.m_g = ::Mods::OffBoard::Access::TrajG(t);
    out.m_T = ::Mods::OffBoard::Access::TrajT(t);
}

} // namespace

namespace Sk8 {
namespace OB {
namespace Physics {

// ---- tTrajectory (sk83 phystypes_trajectory.h; Skate 1 has every one of these, same layout) ------------------------------

// 0x8300B498 = Skate 1 _GetHeighestPosition (through the public GetHeighestPosition(float &)).
tTrajectory::tVector tTrajectory::GetHeighestPosition(tVecFloat &t_at_max) const
{
    float t = 0.0f;
    const tVector p = ToS1(*this).GetHeighestPosition(t);
    t_at_max = tVecFloat(t);
    return p;
}

// 0x8303CE98 = Skate 1 GetTimeToApex (externals_map: same-alias).
tTrajectory::tVecFloat tTrajectory::GetTimeAtHighestPos() const
{
    return ToS1(*this).GetTimeToApex();
}

// 0x8300B418 = Skate 1 GetPositionNFramesFromStart.
tTrajectory::tVector tTrajectory::GetPositionNFramesFromStart(int framesfromstart) const
{
    return ToS1(*this).GetPositionNFramesFromStart(framesfromstart);
}

// 0x8303CC28 = Skate 1 AdjustTrajectory(int, const Vector3 &, float) (Skate 1 0x82DD1038).
void tTrajectory::AdjustTrajectory(int frametoadjust, const tVector &Adjustment, float maxAdjustment)
{
    S1Trajectory t = ToS1(*this);
    t.AdjustTrajectory(frametoadjust, Adjustment, maxAdjustment);
    FromS1(*this, t);
}

// 0x8303CD98 = Skate 1 CalcGreatestTimeToIntersectPlane.
bool tTrajectory::CalcGreatestTimeToIntersectPlane(tVector point, tVector normal, tVecFloat &t) const
{
    return ToS1(*this).CalcGreatestTimeToIntersectPlane(point, normal, t);
}

// ---- PredictionResults (sk83 physicsprediction.h) -------------------------------------------------------------------

// 0x83004130 (Skate 1 PredictionResults::GetContactPosition, same body).
Vector3 PredictionResults::GetContactPosition() const
{
    if (CollisionFound())
        return mCollisionInfo.mCollisionPos;
    return rw::math::vpu::GetVector3_Zero();
}

// 0x8303D198 (Skate 1 GetCollisionPosition / TimeToCollision, same bodies: asserts |t| < 100, line 109 in sk83).
Vector3 PredictionResults::GetCollisionPosition() const
{
    const float collisionTime = mCollisionInfo.mCollisionT.GetFloat();
#line 109
    XCORE_ASSERT_MSG(rw::math::vpu::Abs(collisionTime) < 100.0f, "Bad collision Time %0.5f", collisionTime);
    return mTrajectory.GetPositionAtT(tTrajectory::tVecFloat(collisionTime));
}

// ---- Predictor (sk83 0x83100EE8 AddTrajectoryQuery on gPredictorImplementation 0x833CD3C0) ------------------------------
//
// Skate 1's Predictor answers through future<Sk8::Physics::PredictionResults> (Skate 1 layout) when its Update runs in the
// physics world update; sk83's fills the caller's future<sk83 PredictionResults> the same way (a frame later: the
// selector reads them in Tick). The mod queues the query on Skate 1's predictor (SetupFakeBodyPrediction with the
// trajectory) into a Skate 1 future it owns, and PumpPredictions (each frame, glue/ob_views.cpp SyncPhysicsViews) copies
// a ready result into the caller's sk83 future: collision pos / normal (as both the landing normal and the raw normal) /
// t / frame / surface id, the trajectory, radius and errors. Not used (Skate 1's predictor has none): the two filter
// words and the query flags.

namespace {

struct PendingPrediction
{
    future<PredictionResults, 1> *out;
    future< ::Sk8::Physics::PredictionResults, 1> in;
};

enum { kMaxPendingPredictions = 64 };
PendingPrediction gPending[kMaxPendingPredictions];

Predictor::Implementation gPredictorImplementationObject;

void CopyResult(PredictionResults &out, const ::Sk8::Physics::PredictionResults &in)
{
    memset(&out.mCollisionInfo, 0, sizeof(out.mCollisionInfo));
    out.mCollisionInfo.mCollisionPos = in.mCollisionInfo.mCollisionPos;
    out.mCollisionInfo.mCollisionNormal = in.mCollisionInfo.mCollisionNormal;
    out.mCollisionInfo.mRawCollisionNormal = in.mCollisionInfo.mCollisionNormal;
    out.mCollisionInfo.mCollisionT = in.mCollisionInfo.mCollisionT;
    out.mCollisionInfo.mCollisionFrame = in.mCollisionInfo.mCollisionFrame;
    out.mCollisionInfo.mSurfaceID = in.mCollisionInfo.mSurfaceID;
    const ::Sk8::Physics::tTrajectory &t = in.GetTrajectory();
    out.mTrajectory.InitializeTrajectory(t.Get_p0(), t.Get_v0(), t.Get_G(), t.Get_T());
    out.mRadius = in.mRadius;
    out.mMaxErrorStart = in.mMaxErrorStart;
    out.mMaxErrorEnd = in.mMaxErrorEnd;
    out.mDrawTrue = in.mDrawTrue;
}

} // namespace

Predictor::Implementation *gPredictorImplementation = &gPredictorImplementationObject;

bool Predictor::Implementation::AddTrajectoryQuery(future<PredictionResults, 1> &results, unsigned int filter0,
                                                   unsigned int filter1, const tTrajectory &trajectory, float radius,
                                                   float t, bool drawFlag, float maxerror_start, float maxerror_end,
                                                   unsigned int queryFlags)
{
    (void)filter0;
    (void)filter1;
    (void)queryFlags;
    PendingPrediction *slot = NULL;
    for (int i = 0; i < kMaxPendingPredictions && !slot; ++i)
        if (gPending[i].out == &results)
            slot = &gPending[i];
    for (int i = 0; i < kMaxPendingPredictions && !slot; ++i)
        if (gPending[i].out == NULL)
            slot = &gPending[i];
    if (!slot)
        return false;
    slot->out = &results;
    slot->in.SetReady(false);
    results.SetReady(false);
    const ::Sk8::Physics::tTrajectory s1Trajectory(trajectory.m_p0, trajectory.m_v0, trajectory.m_g, trajectory.m_T);
    const bool queued = ::Sk8::TheSimulation::Get().GetPhysicsWorld().GetPredictor().SetupFakeBodyPrediction(
        slot->in, s1Trajectory, radius, t, drawFlag, maxerror_start, maxerror_end);
    if (!queued)
        slot->out = NULL;
    return queued;
}

} // namespace Physics
} // namespace OB
} // namespace Sk8

namespace Mods {
namespace OffBoard {

void PumpPredictions()
{
    for (int i = 0; i < OBP::kMaxPendingPredictions; ++i)
    {
        OBP::PendingPrediction &p = OBP::gPending[i];
        if (p.out && p.in.IsReady())
        {
            OBP::CopyResult(p.out->_GetResult(), p.in._GetResult());
            // Session 29: Skate 1's predictor tests the static world only (BBoxWorldTestOctree without vehicles), so the
            // off-board landing prediction never met a car: a jump passed through it (s29e_rl_side) and nothing could land
            // on one. sk83's predictor query takes the living world too (the skater lands on car roofs / bonnets in
            // Skate 3); the cars are tested along the same arc up to the static collision and an earlier car hit replaces it.
            OBP::PredictionResults &r = p.out->_GetResult();
            const float staticT = rw::math::vpu::VecFloat(r.mCollisionInfo.mCollisionT).GetFloat();
            const float duration = staticT >= 0.0f ? staticT : rw::math::vpu::VecFloat(r.mTrajectory.m_T).GetFloat();
            float t;
            rw::math::vpu::Vector3 pos, normal;
            if (VehicleOnTrajectory(r.mTrajectory.m_p0, r.mTrajectory.m_v0, r.mTrajectory.m_g, duration, r.mRadius, t, pos, normal))
            {
                r.mCollisionInfo.mCollisionT = rw::math::vpu::VecFloat(t);
                r.mCollisionInfo.mCollisionPos = pos;
                r.mCollisionInfo.mCollisionNormal = normal;
                r.mCollisionInfo.mRawCollisionNormal = normal;
                r.mCollisionInfo.mCollisionFrame = (int)(t * 60.0f + 0.5f);
                r.mCollisionInfo.mSurfaceID = 0;
            }
            p.out->SetReady(true);
            p.out = NULL;
        }
    }
}

void CancelPredictions(const void *begin, const void *end)
{
    for (int i = 0; i < OBP::kMaxPendingPredictions; ++i)
    {
        const void *o = OBP::gPending[i].out;
        if (o >= begin && o < end)
            OBP::gPending[i].out = NULL;
    }
}

} // namespace OffBoard
} // namespace Mods

namespace Sk8 {
namespace OB {
namespace Physics {

// ---- GrindData (sk83 physgrindcollision; Skate 1 GrindData) -------------------------------------------------------------

// 0x82ECB980 = Skate 1 GrindData::BoxTest(min, max, result). Not used (Skate 1's grind data is one global set and has no
// filters): islandSelect, filter, ignoreVertical, debugDraw.
bool GrindData::BoxTest(const Vector3 &min, const Vector3 &max, GrindDataQueryResult *result, int islandSelect,
                        unsigned int filter, int ignoreVertical, int debugDraw)
{
    (void)islandSelect;
    (void)filter;
    (void)ignoreVertical;
    (void)debugDraw;
    return ::Sk8::Physics::GrindData::BoxTest(min, max, result);
}

// 0x82ECB9F0 = Skate 1 GrindData::TrajectoryBoxTest(min, max, results, takeoffPos) (the filters are not used).
bool GrindData::TrajectoryBoxTest(const Vector3 &boxMin, const Vector3 &boxMax, GrindDataQueryResult *results,
                                  unsigned int filter0, unsigned int filter1, const Vector3 &takeoffPos)
{
    (void)filter0;
    (void)filter1;
    return ::Sk8::Physics::GrindData::TrajectoryBoxTest(boxMin, boxMax, results, takeoffPos);
}

// ---- GrindGeometryAnalyzer (sk83 object; Skate 1 static CalcGrindGeometry(primitive, grindPosition, island)) -----------

// 0x82E9EDA0
GrindGeometry::GrindGeometry()
{
    memset(this, 0, sizeof(*this));
}

// 0x82ECAF30: four zero vectors and a zero byte.
GrindGeometryAnalyzer::Query::Query()
    : mStartPoint(0.0f, 0.0f, 0.0f), mEndPoint(0.0f, 0.0f, 0.0f), mGrindPosition(0.0f, 0.0f, 0.0f),
      mUnknown30(0.0f, 0.0f, 0.0f), mUnknown40(false)
{
}

namespace {
/// The analyzer's state in its sk83-sized storage: the island and the query.
struct AnalyzerState
{
    ::Sk8::Physics::Island *island;
    unsigned int filter;
    bool hasQuery;
    GrindGeometryAnalyzer::Query query;
};
static_assert(sizeof(AnalyzerState) <= 0x1D0, "GrindGeometryAnalyzer storage");
AnalyzerState &StateOf(unsigned char *storage) { return *reinterpret_cast<AnalyzerState *>(storage); }
} // namespace

// 0x82ECCCD0
GrindGeometryAnalyzer::GrindGeometryAnalyzer(IIsland *island, unsigned int filter)
{
    memset(mStorage, 0, sizeof(mStorage));
    AnalyzerState &s = *new (mStorage) AnalyzerState();
    s.island = ::Mods::OffBoard::S1IslandOf(island);
    s.filter = filter;
    s.hasQuery = false;
}

// 0x82ECCD98
GrindGeometryAnalyzer::~GrindGeometryAnalyzer()
{
    Reset();
}

void GrindGeometryAnalyzer::Reset()
{
    StateOf(mStorage).hasQuery = false;
}

// 0x82ECCE48: sk83 starts its line tests around the segment here; Skate 1's analysis runs them inside
// CalcGrindGeometry (synchronously), so the query is only kept.
void GrindGeometryAnalyzer::SetQuery(const Query &query)
{
    AnalyzerState &s = StateOf(mStorage);
    s.query = query;
    s.hasQuery = true;
}

// 0x82ECE4A8 (sk83) / 0x82C20C08 (retail) = Skate 1 GrindGeometryAnalyzer::CalcGrindGeometry(primitive, grindPosition,
// island), with the sk83 layout filled (grindgeometry.h: Skate 1's fields 0x10 further on from +0x20).
// - The query is used up: sk83 / retail clear the pending query (sk83 [this+8] = 0, retail byte +8 = 0) when the result
//   is read, and without one return the uncertain default (false). Session 26: the mod kept the last query for ever, so
//   a coping seen once stayed the foot target after walking away.
// - mPoint (+0x00) is the query's grind position projected onto the primitive's line (sk83 SetQuery 0x82ECCE48 keeps it
//   at analyzer +16 and CalcGrindGeometry copies it to +0x00): the point on the coping / ledge line. Skate 1's
//   mLine1HitPos is a line-test hit on the low side's face (0.25 m out, 0.26 m down at a bowl coping); taking it put the
//   drop-in foot target into the coping (session 26: root 0.25 m too low, board in the bowl, DistToEdge 0.3 m long).
// false when there is no query, no island, or Skate 1 marks the result uncertain.
bool GrindGeometryAnalyzer::CalcGrindGeometry(GrindGeometry &geometry)
{
    AnalyzerState &s = StateOf(mStorage);
    if (!s.hasQuery || !s.island)
        return false;
    s.hasQuery = false;
    ::Sk8::Physics::GrindPrimitive primitive;
    primitive.mStartPoint = s.query.mStartPoint;
    primitive.mEndPoint = s.query.mEndPoint;
    primitive.mpSplineHeader = NULL;
    const ::Sk8::Physics::GrindGeometry g =
        ::Sk8::Physics::GrindGeometryAnalyzer::CalcGrindGeometry(primitive, s.query.mGrindPosition, *s.island);
    Vector3 point = s.query.mGrindPosition;
    const Vector3 along = Vector3(s.query.mEndPoint) - Vector3(s.query.mStartPoint);
    const float length = (float)rw::math::vpu::Magnitude(along);
    if (length > 1e-5f)   // sk83 SetQuery: 1e-5 < |end - start|
    {
        const Vector3 dir = along * VecFloat(1.0f / length);
        point = Vector3(s.query.mStartPoint) + dir * rw::math::vpu::Dot(point - Vector3(s.query.mStartPoint), dir);
    }
    geometry.mPoint = point;
    geometry.mLine2HitPos = g.mLine2HitPos;
    geometry.mUnknown20 = g.mLine1HitPos;   // (not read; keeps Skate 1's hit for traces)
    geometry.mUpmostNormal = g.mUpmostNormal;
    geometry.mPrimitiveDir = g.mPrimitiveDir;
    geometry.mDirection = g.mHighSideDir;
    geometry.mLoNormalLimitAngle = g.mLoNormalLimitAngle;
    geometry.mHiNormalLimitAngle = g.mHiNormalLimitAngle;
    geometry.mGeometryType = (int)g.mGrindGeometryType;
    geometry.mSurfaceInfo[0] = (int)g.mGrindSurfaceInfo.mAudioSurfaceType;
    geometry.mSurfaceInfo[1] = (int)g.mGrindSurfaceInfo.mPhysicsSurfaceType;
    geometry.mFlags = (g.mUncertain ? (unsigned)GrindGeometry::kUncertain : 0u) | (g.mIsCurb ? (unsigned)GrindGeometry::kIsCurb : 0u) |
                      (g.mIsApex ? (unsigned)GrindGeometry::kIsApex : 0u) | (g.mIsStair ? (unsigned)GrindGeometry::kIsStair : 0u);
    return !g.mUncertain;
}

// TEST ONLY (OFFBOARD_TEST_GRINDSCAN=<radius m>, session 26): logs every grind primitive within radius of pos (box queries
// over a 4 m grid) with Skate 1's geometry analysis at its point nearest pos: finds copings / ledges for drop-in tests.
void DebugGrindScan(GrindGeometryAnalyzer &analyzer, const Vector3 &pos, float radius)
{
    AnalyzerState &s = StateOf(analyzer.DebugStorage());
    if (!s.island)
        return;
    const float cell = 4.0f;
    Vector3 seen[256];
    int numSeen = 0;
    for (float x = -radius; x < radius; x += cell)
        for (float z = -radius; z < radius; z += cell)
        {
            const Vector3 lo = pos + Vector3(x, -3.0f, z), hi = pos + Vector3(x + cell, 3.0f, z + cell);
            ::Sk8::Physics::GrindDataQueryResult r;
            r.mNumResults = 0;
            ::Sk8::Physics::GrindData::BoxTest(lo, hi, &r);
            for (int i = 0; i < r.mNumResults; ++i)
            {
                const ::Sk8::Physics::GrindPrimitive &prim = r.mPrimitives[i];
                bool dup = false;
                for (int k = 0; k < numSeen && !dup; ++k)
                    dup = (float)rw::math::vpu::Magnitude(seen[k] - prim.mStartPoint) < 0.001f;
                if (dup || numSeen >= 256)
                    continue;
                seen[numSeen++] = prim.mStartPoint;
                const Vector3 a = prim.mStartPoint, b = prim.mEndPoint, ab = b - a;
                float t = (float)rw::math::vpu::Dot(pos - a, ab) / fmaxf((float)rw::math::vpu::Dot(ab, ab), 1e-6f);
                t = fminf(fmaxf(t, 0.0f), 1.0f);
                const Vector3 c = a + ab * VecFloat(t);
                const ::Sk8::Physics::GrindGeometry g = ::Sk8::Physics::GrindGeometryAnalyzer::CalcGrindGeometry(prim, c, *s.island);
                sk8pc::Logf("[offboard] grindscan a=%.2f,%.2f,%.2f b=%.2f,%.2f,%.2f type=%d unc=%d curb=%d stair=%d hit=%.2f,%.2f,%.2f "
                            "up=%.2f,%.2f,%.2f dir=%.2f,%.2f,%.2f high=%.2f,%.2f,%.2f\n",
                            (float)a.GetX(), (float)a.GetY(), (float)a.GetZ(), (float)b.GetX(), (float)b.GetY(), (float)b.GetZ(),
                            (int)g.mGrindGeometryType, (int)g.mUncertain, (int)g.mIsCurb, (int)g.mIsStair, (float)g.mLine1HitPos.GetX(),
                            (float)g.mLine1HitPos.GetY(), (float)g.mLine1HitPos.GetZ(), (float)g.mUpmostNormal.GetX(),
                            (float)g.mUpmostNormal.GetY(), (float)g.mUpmostNormal.GetZ(), (float)g.mPrimitiveDir.GetX(),
                            (float)g.mPrimitiveDir.GetY(), (float)g.mPrimitiveDir.GetZ(), (float)g.mHighSideDir.GetX(),
                            (float)g.mHighSideDir.GetY(), (float)g.mHighSideDir.GetZ());
            }
        }
    sk8pc::Logf("[offboard] grindscan done: %d primitives within %.0f m of %.2f,%.2f,%.2f\n", numSeen, radius, (float)pos.GetX(),
                (float)pos.GetY(), (float)pos.GetZ());
}

} // namespace Physics
} // namespace OB
} // namespace Sk8

// ---- Andale (sk83 0x82FFC288) -----------------------------------------------------------------------------------------

namespace Andale {

bool GetClipAttribute(const char *dataBase, const char *clip, const char *attribute, Attribute *result)
{
    ClipAttribute found;
    memset(&found, 0, sizeof(found));
    if (!GetClipAttribute(dataBase, clip, attribute, found))
        return false;
    // the value (+0x00) and the clip length as the end time (+0x1C), the two fields sk83's callers read
    *result = Attribute();
    result->AsReal() = found.mValue;
    result->SetLength(found.mEnd);
    return true;
}

} // namespace Andale
