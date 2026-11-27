// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindData: collision data of the grind splines.

#ifndef PHYSICS_COLLISION_GRINDDATA_H
#define PHYSICS_COLLISION_GRINDDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"  // xcore::xvector
#include "assman/assetid.h"
#include "physics/physdata.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xhash_map.h"
#include "entity/entitymanager.h"

namespace pegasus {

struct tSplineData;

} // namespace pegasus

namespace rw {
namespace collision {

class Octree;

} // namespace collision
} // namespace rw

namespace Sk8 {

class PhysicalCollection;
enum SimulationFlags : int;   // entity/Entity.h

namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace Physics {

struct GrindPrimitive;          // physics/physdata.h
/// Grind primitives found near a position (GrindCollision::GetNearbyPrimitives), at most
/// kMaxNumResults.
struct GrindDataQueryResult
{
    /// Capacity of mPrimitives.
    enum
    {
        kMaxNumResults = 20,
    };

    int mNumResults;
    GrindPrimitive mPrimitives[kMaxNumResults];
};

/// Static interface of the collision data of the grind splines: Init and ShutDown create and destroy the
/// Implementation; AddSplineData and RemoveSplineData add and remove the splines of an asset; BoxTest,
/// TrajectoryBoxTest (with the takeoff position of the jump) and BoxTestAllSkaters (for every skater of a collection)
/// search the splines for grind primitives inside a box; DebugRender draws the boxes.
class GrindData
{
public:
    /// The state behind GrindData (32 bytes, allocated in the physics memory category): the AssetRecord of every known
    /// spline asset by asset id (mKnownSplines); AddSplineData gets the tSplineData of an asset from the game asset
    /// manager and builds its AssetRecord.
    class Implementation
    {
    public:
        /// The grind segments of one spline asset (40 bytes): a box for every segment (a GrindPrimitive with its
        /// AABBox) and the octree over them (_SpatialMap in _SpatialMapResource), built by the constructor from the
        /// spline data and its bounding box; DebugRender draws them.
        class AssetRecord
        {
            typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> BBox_t;
            typedef rw::collision::Octree SpacialMap_t;
            typedef eastl::pair<GrindPrimitive,AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> > SegmentBox_t;
            typedef xcore::xvector<eastl::pair<GrindPrimitive,AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> >,34,0> SegmentBoxCollection_t;
        public:
            xcore::xvector<eastl::pair<GrindPrimitive,AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> >,34,0> _SegmentBoxes;
            rw::collision::Octree *_SpatialMap;
            rw::Resource _SpatialMapResource;

            AssetRecord(pegasus::tSplineData *pSplines, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox);

            AssetRecord();

            ~AssetRecord();

            void DebugRender(Sk8::Debug::DebugOverlay &debugoverlay, const rw::math::vpu::Vector3 &addto, const rw::math::vpu::Vector3 &camPos);
        };

        typedef xcore::xhash_map<unsigned __int64,GrindData::Implementation::AssetRecord *,34,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> AssetCollection_t;
    private:
        xcore::xhash_map<unsigned __int64,GrindData::Implementation::AssetRecord *,34,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> mKnownSplines;

    public:
        Implementation();

        ~Implementation();

        void DebugRender();

        void AddSplineData(assman::cAssetID assetID);

        void RemoveSplineData(assman::cAssetID assetID);

        bool BoxTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, GrindDataQueryResult *result_outArg);

        void BoxTestAllSkaters(Sk8::PhysicalCollection &skaters, Sk8::SimulationFlags updateMask);
    };

    static void Init();

    static void ShutDown();

    static void DebugRender();

    static void AddSplineData(assman::cAssetID assetID);

    static void RemoveSplineData(assman::cAssetID assetID);

    static bool BoxTest(const rw::math::vpu::Vector3 &aabbCorner0, const rw::math::vpu::Vector3 &aabbCorner1, GrindDataQueryResult *result_outArg);

    static bool TrajectoryBoxTest(const rw::math::vpu::Vector3 &aabbCorner0, const rw::math::vpu::Vector3 &aabbCorner1, GrindDataQueryResult *result_outArg, const rw::math::vpu::Vector3 &takeoffPosition);

    static void BoxTestAllSkaters(Sk8::PhysicalCollection &skaters, Sk8::SimulationFlags updateMask);
};

/// Cubic splines stored as a Matrix44 of coefficients (rows x, y, z, w for t cubed, t squared, t and 1): SplineEval gives
/// the point at _t, SplineEval_Zero the start (_t = 0) and SplineEval_One the end (_t = 1).
rw::math::vpu::Vector3 SplineEval(const rw::math::vpu::Matrix44 &mat, float _t);

rw::math::vpu::Vector3 SplineEval_Zero(const rw::math::vpu::Matrix44 &mat);

rw::math::vpu::Vector3 SplineEval_One(const rw::math::vpu::Matrix44 &mat);

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_COLLISION_GRINDDATA_H
