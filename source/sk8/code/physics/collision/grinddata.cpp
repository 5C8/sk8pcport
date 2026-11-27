// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindData: the grind spline segments of the loaded world assets, kept in an octree per asset, and the box queries
/// the grind collision and trajectory code runs on them.

#include "grinddata.h"
#include "EASTL/map.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xless.h"
#include "assets/gameassetmanager.h"
#include "debug/debugoverlay.h"
#include "physics/collision/grindcollision.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/systems/grindmanager.h"
#include "presentation/presentation.h"
#include "rw/collision/octree.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "pegasus/splinedata.h"

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine, rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> AABBox;

static Sk8::Physics::GrindData::Implementation *mpImpl;
namespace Sk8 {
namespace Debug { typedef SingletonHolder<DebugOverlay, DynamicMemorySingletonTypeTraits<DebugOverlay> > TheDebugOverlay; }
namespace Physics {

/**
  \brief The point of a cubic spline segment at parameter _t.
  \param mat  The segment's basis: row x holds the t^3 coefficients, y the t^2, z the t and w the constant ones.
  \param _t   The parameter, 0 at the start and 1 at the end of the segment.
  \return     mat.x * t^3 + mat.y * t^2 + mat.z * t + mat.w, evaluated per component.
*/
// 0x82D4A950
rw::math::vpu::Vector3 SplineEval(const rw::math::vpu::Matrix44 &mat, float _t)
{
    const rw::math::vpu::VecFloat t(_t);
    const rw::math::vpu::VecFloat t2 = t * t;
    const rw::math::vpu::VecFloat t3 = t2 * t;
    const rw::math::vpu::VecFloat x = mat.xAxis.X() * t3 + mat.yAxis.X() * t2 + mat.zAxis.X() * t + mat.wAxis.X();
    const rw::math::vpu::VecFloat y = mat.xAxis.Y() * t3 + mat.yAxis.Y() * t2 + mat.zAxis.Y() * t + mat.wAxis.Y();
    const rw::math::vpu::VecFloat z = mat.xAxis.Z() * t3 + mat.yAxis.Z() * t2 + mat.zAxis.Z() * t + mat.wAxis.Z();
    return rw::math::vpu::Vector3(x, y, z);
}

/**
  \brief The start (t = 0) of a cubic spline segment: the constant coefficients.
*/
// 0x82D49910
rw::math::vpu::Vector3 SplineEval_Zero(const rw::math::vpu::Matrix44 &mat)
{
    return rw::math::vpu::GetXYZ(mat.wAxis);
}

/**
  \brief The end (t = 1) of a cubic spline segment: the sum of all coefficients.
*/
// 0x82D4AA40
rw::math::vpu::Vector3 SplineEval_One(const rw::math::vpu::Matrix44 &mat)
{
    const rw::math::vpu::Vector4 sum = (mat.xAxis + mat.yAxis) + (mat.zAxis + mat.wAxis);
    return rw::math::vpu::Vector3(sum.X(), sum.Y(), sum.Z());
}

/**
  \brief The grind primitive of a spline segment: the segment's start and end points and its spline.
*/
// 0x82D4AA98
GrindPrimitive::GrindPrimitive(const pegasus::tSplineSegment *segment)
: mStartPoint(SplineEval_Zero(segment->m_BasisMatrix)),
  mEndPoint(SplineEval_One(segment->m_BasisMatrix)),
  mpSplineHeader(segment->m_Spline.Pointer)
{
}

/// An implementation with no asset records.
// 0x82D505A0
GrindData::Implementation::Implementation()
{
}

/**
  \brief Destroys the asset records.
*/
// 0x82D503A0
GrindData::Implementation::~Implementation()
{
    for (AssetCollection_t::iterator assetit = mKnownSplines.begin(), end = mKnownSplines.end(); assetit != end; ++assetit)
    {
        delete assetit->second;
    }
}

/**
  \brief Builds the record of a spline asset: one box per grind segment and an octree over the boxes.
  \param pSplines  The asset's spline data.
  \param bbox      Not used: the octree's extent is the bounding box of the segments.
*/
// 0x82D505F0
GrindData::Implementation::AssetRecord::AssetRecord(pegasus::tSplineData *pSplines, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
#line 161
{
    // Segments steeper than this (the y component of their direction, about cos 25 degrees) are not grindable.
    const float kMaxVerticalComponent = 0.906f;
    // The bounding box of all segments.
    const pegasus::tSplineSegment *segments = pSplines->m_Segments.Pointer;
    const unsigned int numSegments = pSplines->m_uiNumSegments;
    rw::math::vpu::Vector3 minCorner = rw::math::vpu::GetXYZ(segments->m_BBox.m_Min);
    rw::math::vpu::Vector3 maxCorner = rw::math::vpu::GetXYZ(segments->m_BBox.m_Max);
    ++segments;
    for (unsigned int i = 1; i < numSegments; ++i, ++segments)
    {
        minCorner = rw::math::vpu::Min(minCorner, rw::math::vpu::GetXYZ(segments->m_BBox.m_Min));
        maxCorner = rw::math::vpu::Max(maxCorner, rw::math::vpu::GetXYZ(segments->m_BBox.m_Max));
    }
    const BBox_t splinesBoundingBox(minCorner, maxCorner);
    const rw::ResourceDescriptor descriptor = SpacialMap_t::GetResourceDescriptor(numSegments, splinesBoundingBox);
    _SpatialMapResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(descriptor);
    _SpatialMap = SpacialMap_t::Initialize(_SpatialMapResource, pSplines->m_uiNumSegments, splinesBoundingBox);
    XCORE_ASSERT(_SpatialMap != 0);

    _SegmentBoxes.reserve(pSplines->m_uiNumSegments);
    const pegasus::tSplineSegment *segment = pSplines->m_Segments.Pointer;
    for (unsigned int i = 0; i < pSplines->m_uiNumSegments; ++i, ++segment)
    {
        const GrindPrimitive primitive(segment);
        const rw::math::vpu::Vector3 direction = rw::math::vpu::Normalize(primitive.mStartPoint - primitive.mEndPoint);
        if (fabsf(direction.GetY()) < kMaxVerticalComponent)
        {
            _SegmentBoxes.push_back(SegmentBox_t(primitive, BBox_t(rw::math::vpu::GetXYZ(segment->m_BBox.m_Min), rw::math::vpu::GetXYZ(segment->m_BBox.m_Max))));
            _SpatialMap->Insert(_SegmentBoxes.size() - 1, _SegmentBoxes.rbegin()->second);
        }
    }
}

/**
  \brief Releases the octree and gives its memory back to the physics resource allocator.
*/
// 0x82D4E778
GrindData::Implementation::AssetRecord::~AssetRecord()
{
    if (_SpatialMap != NULL)
    {
        _SpatialMap->Release();
        TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(_SpatialMapResource);
        _SpatialMap = NULL;
    }
}

// Only the grind segments within this distance of the camera are drawn.
static cVarFloatRef kPrimitiveRenderRadius("Physics_Debug", "kPrimitiveRenderRadius", "Primitive Render Radius", 20.0, 0.0, 40.0, NULL);

/**
  \brief Draws the grind segments near the camera (orange).
  \param debugoverlay  The overlay to draw on.
  \param addto         Offset added to every point drawn.
  \param camPos        The camera position.
*/
// 0x82D4AB08
void GrindData::Implementation::AssetRecord::DebugRender(Sk8::Debug::DebugOverlay &debugoverlay, const rw::math::vpu::Vector3 &addto, const rw::math::vpu::Vector3 &camPos)
{
    for (SegmentBoxCollection_t::iterator it = _SegmentBoxes.begin(), end = _SegmentBoxes.end(); it != end; ++it)
    {
        const GrindPrimitive &primitive = it->first;
        const float startDistSqr = rw::math::vpu::MagnitudeSquared(primitive.mStartPoint - camPos);
        const float endDistSqr = rw::math::vpu::MagnitudeSquared(primitive.mEndPoint - camPos);
        const float renderRadiusSquared = kPrimitiveRenderRadius * kPrimitiveRenderRadius;
        if (startDistSqr < renderRadiusSquared || endDistSqr < renderRadiusSquared)
        {
            debugoverlay.DrawLine3D(primitive.mStartPoint + addto, primitive.mEndPoint + addto, 2, xcore::tRGBA::kOrange, 1);
        }
    }
}

/**
  \brief Collects the grind primitives whose boxes overlap a box, from every asset, into result_outArg.
  \param bbox           The query box.
  \param result_outArg  Receives at most GrindDataQueryResult::kMaxNumResults primitives.
  \return               Whether any primitive was found (false for a null result or a box of no size).
*/
// 0x82D4E888
bool GrindData::Implementation::BoxTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, GrindDataQueryResult *result_outArg)
{
    static const rw::math::vpu::VecFloat kSmallVecFloat(rw::math::SMALL_FLOAT);

    int numResults = 0;
    if (result_outArg != NULL)
    {
        if (rw::math::vpu::MagnitudeSquared(bbox.m_min - bbox.m_max) > kSmallVecFloat)
        {
            for (AssetCollection_t::iterator assetit = mKnownSplines.begin(), end = mKnownSplines.end(); numResults < GrindDataQueryResult::kMaxNumResults && assetit != end; ++assetit)
            {
                const AssetRecord *record = assetit->second;
                rw::collision::Octree::BBoxQuery query(record->_SpatialMap, bbox);
                unsigned int entry;
                while (numResults < GrindDataQueryResult::kMaxNumResults && query.GetNext(entry))
                {
                    result_outArg->mPrimitives[numResults] = record->_SegmentBoxes[entry].first;
                    ++numResults;
                }
            }
        }

        result_outArg->mNumResults = numResults;
    }

    return numResults > 0;
}

/**
  \brief Fills the nearby grind primitives of every skater that updateMask selects: clears each skater's result,
         then queries every asset with a box of 0.8 around the skateboard.
  \param skaters     The physicals to update.
  \param updateMask  Simulation flags; skaters whose flags share none are skipped.
*/
// 0x82D4F9E8
void GrindData::Implementation::BoxTestAllSkaters(Sk8::PhysicalCollection &skaters, Sk8::SimulationFlags updateMask)
#line 298
{
    PROFILE_SCOPE(BoxTestAllSkaters);

    // Size of the arrays below (from the stack frame; the collection holds at most 7 skaters).
    enum { kMaxTestedSkaters = 10 };

    const rw::math::vpu::VecFloat halfExtent(0.8f);
    const rw::math::vpu::Vector3 halfSize(halfExtent, halfExtent, halfExtent);

    GrindDataQueryResult *results[kMaxTestedSkaters];
    AABBox testBoxes[kMaxTestedSkaters];
    int skaterIndex = 0;
    for (IPhysical **skater = skaters.begin(), **skatersEnd = skaters.end(); skater != skatersEnd; ++skater, ++skaterIndex)
    {
        if ((*skater)->GetFlags() & updateMask)
        {
            GrindDataQueryResult *result = &(*skater)->GetGrindManager()->GetGrindCollision()->GetNearbyPrimitives();
            result->mNumResults = 0;
            results[skaterIndex] = result;

            // Note the box's corners are given as (max, min).
            const rw::math::vpu::Vector3 &position = GetPhysOutVar((*skater)->GetPhysOut(), SkateboardReckoning, Transform).wAxis;
            testBoxes[skaterIndex] = AABBox(position + halfSize, position - halfSize);
        }
    }

    static const rw::math::vpu::VecFloat kSmallVecFloat(rw::math::SMALL_FLOAT);

    for (AssetCollection_t::iterator assetit = mKnownSplines.begin(), end = mKnownSplines.end(); assetit != end; ++assetit)
    {
        const AssetRecord *record = assetit->second;
        skaterIndex = 0;
        for (IPhysical **skater = skaters.begin(), **skatersEnd = skaters.end(); skater != skatersEnd; ++skater, ++skaterIndex)
        {
            if ((*skater)->GetFlags() & updateMask)
            {
                GrindDataQueryResult *result = results[skaterIndex];
                rw::collision::Octree::BBoxQuery query(record->_SpatialMap, testBoxes[skaterIndex]);
                unsigned int entry;
                while (result->mNumResults < GrindDataQueryResult::kMaxNumResults && query.GetNext(entry))
                {
                    result->mPrimitives[result->mNumResults] = record->_SegmentBoxes[entry].first;
                    ++result->mNumResults;
                }
            }
        }
    }
}

static cVarBoolRef kDrawGrindPrimatives("Physics_Debug", "kDrawGrindPrimatives", "Draw Grind Primatives", false, NULL);

/**
  \brief Draws the grind segments of every asset near the camera, when kDrawGrindPrimatives is on.
*/
// 0x82D4EAD8
void GrindData::Implementation::DebugRender()
{
    if (kDrawGrindPrimatives)
    {
        const rw::math::vpu::Vector3 cameraPos = Sk8::Presentation::Get()->GetCameraPresentation().GetPosition();
        Sk8::Debug::DebugOverlay &overlay = Debug::TheDebugOverlay::Get();
        overlay.BeginBlock(this);

        const rw::math::vpu::Vector3 adder(0.0f, 0.0f, 0.0f);
        for (AssetCollection_t::iterator assetit = mKnownSplines.begin(), end = mKnownSplines.end(); assetit != end; ++assetit)
        {
            assetit->second->DebugRender(overlay, adder, cameraPos);
        }

        overlay.EndBlock(this);
    }
}

/**
  \brief Builds the record of a spline asset and adds it under the asset's id.
*/
// 0x82D509D0
void GrindData::Implementation::AddSplineData(assman::cAssetID assetID)
{
    pegasus::tSplineData *pSplines = TheGameAssetManager::Get().GetRegistryObject<pegasus::tSplineData>(assetID);
    AssetRecord *record = new (kMemCategory_Physics, "GrindData_AssetRecord", 0) AssetRecord(pSplines, TheGameAssetManager::Get().GetWorldBBox());
    mKnownSplines.insert(eastl::make_pair(assetID, record));
}

/**
  \brief Destroys the record of a spline asset, if there is one.
*/
// 0x82D4FDA8
void GrindData::Implementation::RemoveSplineData(assman::cAssetID assetID)
{
    AssetCollection_t::iterator foundit = mKnownSplines.find(assetID);
    if (foundit != mKnownSplines.end())
    {
        delete foundit->second;
        mKnownSplines.erase(foundit);
    }
}

/// Draws the grind segments near the camera (kDrawGrindPrimatives).
// 0x82D4EC58
void GrindData::DebugRender()
{
    mpImpl->DebugRender();
}

/// Creates the implementation (physics memory category).
// 0x82D50B08
void GrindData::Init()
{
    mpImpl = new (kMemCategory_Physics, "GrindData_Implementation", 1) Implementation;
}

/// Destroys the implementation and its asset records.
// 0x82D50BD0
void GrindData::ShutDown()
{
    delete mpImpl;
    mpImpl = NULL;
}

/// Adds the grind segments of a spline asset.
// 0x82D50C40
void GrindData::AddSplineData(assman::cAssetID assetID)
{
    mpImpl->AddSplineData(assetID);
}

/// Removes the grind segments of a spline asset.
// 0x82D4FE50
void GrindData::RemoveSplineData(assman::cAssetID assetID)
{
    mpImpl->RemoveSplineData(assetID);
}

/**
  \brief Collects the grind primitives whose boxes overlap the box with corners aabbCorner0 and aabbCorner1.
*/
// 0x82D4EC68
bool GrindData::BoxTest(const rw::math::vpu::Vector3 &aabbCorner0, const rw::math::vpu::Vector3 &aabbCorner1, GrindDataQueryResult *result_outArg)
{
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(aabbCorner0, aabbCorner1);
    return mpImpl->BoxTest(bbox, result_outArg);
}

/// Fills the nearby grind primitives of the skaters updateMask selects.
// 0x82D4FE68
void GrindData::BoxTestAllSkaters(Sk8::PhysicalCollection &skaters, Sk8::SimulationFlags updateMask)
{
    mpImpl->BoxTestAllSkaters(skaters, updateMask);
}

// Pair detection of TrajectoryBoxTest: parallel primitives this far apart (from the first, squared against
// the second) are a pair, of which only the one nearer the takeoff position is kept.
static cVarFloatRef kMinPairDist("Physics_Grinds_Pairs", "kMinPairDist", "Min Pair Dist", 0.01f, 0.0, 1.0, NULL);
static cVarFloatRef kMaxPairDist("Physics_Grinds_Pairs", "kMaxPairDist", "Max Pair Dist", 0.6f, 0.0, 1.0, NULL);

static cVarBoolRef kDrawGrindPairDetection("Physics_Debug", "kDrawGrindPairDetection", "Draw Grind Pair Detection", false, NULL);

/**
  \brief BoxTest for a jump: of two parallel primitives close to each other (both rails of a pair), only the one
         nearer the takeoff position is kept.
  \param aabbCorner0, aabbCorner1  The query box.
  \param result_outArg             Receives the primitives kept.
  \param takeoffPosition           Where the jump starts.
  \return                          Whether any primitive was kept.
*/
// 0x82D4ECC0
bool GrindData::TrajectoryBoxTest(const rw::math::vpu::Vector3 &aabbCorner0, const rw::math::vpu::Vector3 &aabbCorner1, GrindDataQueryResult *result_outArg, const rw::math::vpu::Vector3 &takeoffPosition)
{
    // Primitives whose directions' cross product is shorter than this (squared) are parallel.
    const float kParallelCrossProductSqr = 0.0001f;

    GrindDataQueryResult query;
    BoxTest(aabbCorner0, aabbCorner1, &query);
    const int numResults = query.mNumResults;
    result_outArg->mNumResults = 0;

    rw::math::vpu::Vector3 primitiveDir[GrindDataQueryResult::kMaxNumResults];
    for (int i = 0; i < numResults; ++i)
    {
        primitiveDir[i] = rw::math::vpu::Normalize(query.mPrimitives[i].mEndPoint - query.mPrimitives[i].mStartPoint);
    }

    // The squared length of the cross product of every two directions (symmetric: computed below the diagonal,
    // then copied above it).
    float crossProductsSqr[GrindDataQueryResult::kMaxNumResults][GrindDataQueryResult::kMaxNumResults];
    for (int i = 0; i < numResults; ++i)
    {
        for (int j = 0; j < i; ++j)
        {
            crossProductsSqr[i][j] = rw::math::vpu::MagnitudeSquared(rw::math::vpu::Cross(primitiveDir[i], primitiveDir[j]));
        }
    }
    for (int i = 0; i < numResults; ++i)
    {
        for (int j = i + 1; j < numResults; ++j)
        {
            crossProductsSqr[i][j] = crossProductsSqr[j][i];
        }
    }

    for (int i = 0; i < numResults; ++i)
    {
        const GrindPrimitive &primitive = query.mPrimitives[i];
        bool keep = true;
        for (int j = 0; j < numResults; ++j)
        {
            if (i != j && crossProductsSqr[i][j] < kParallelCrossProductSqr)
            {
                const GrindPrimitive &other = query.mPrimitives[j];

                // The distance between the two parallel lines.
                const rw::math::vpu::Vector3 toOther = other.mStartPoint - primitive.mStartPoint;
                const rw::math::vpu::Vector3 toOtherPerp = toOther - primitiveDir[j] * rw::math::vpu::Dot(primitiveDir[j], toOther);
                const float distSqr = rw::math::vpu::MagnitudeSquared(toOtherPerp);
                const bool isPair = distSqr > kMinPairDist * kMinPairDist && distSqr < kMaxPairDist * kMaxPairDist;
                if (isPair)
                {
                    // Only where the middle of this primitive lies between the ends of the other.
                    const rw::math::vpu::Vector3 midPoint = (primitive.mStartPoint + primitive.mEndPoint) * 0.5f;
                    const rw::math::vpu::Vector3 midToOtherStart = other.mStartPoint - midPoint;
                    if (rw::math::vpu::Dot(midToOtherStart, other.mEndPoint - midPoint) < 0.0f)
                    {
                        // Keep the primitive nearer the takeoff position: the other one's nearest point to the
                        // middle of this one against the middle itself.
                        const rw::math::vpu::Vector3 otherPoint = midPoint + (midToOtherStart - primitiveDir[j] * rw::math::vpu::Dot(primitiveDir[j], midToOtherStart));
                        if ((float)rw::math::vpu::MagnitudeSquared(midPoint - takeoffPosition) > (float)rw::math::vpu::MagnitudeSquared(otherPoint - takeoffPosition))
                        {
                            keep = false;
                            if (kDrawGrindPairDetection)
                            {
                                Debug::TheDebugOverlay::Get().DrawLine3D(primitive.mStartPoint, primitive.mEndPoint, 1, xcore::tRGBA::kRed, 1);
                            }
                        }
                    }
                }
            }
        }

        if (keep)
        {
            result_outArg->mPrimitives[result_outArg->mNumResults] = primitive;
            ++result_outArg->mNumResults;
        }
    }

    if (kDrawGrindPairDetection)
    {
        for (int i = 0; i < result_outArg->mNumResults; ++i)
        {
            Debug::TheDebugOverlay::Get().DrawLine3D(result_outArg->mPrimitives[i].mStartPoint, result_outArg->mPrimitives[i].mEndPoint, 1, xcore::tRGBA::kGreen, 1);
        }
    }

    return result_outArg->mNumResults > 0;
}

} // namespace Physics
} // namespace Sk8
