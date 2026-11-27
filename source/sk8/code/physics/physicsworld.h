// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skate physics world: the simulation and visual islands, the level's gameplay and boundary
/// collision volumes with the line and box tests against them, and the staged physics update.

#ifndef PHYSICS_PHYSICSWORLD_H
#define PHYSICS_PHYSICSWORLD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/scoped_ptr.h"
#include "generated/attribsys/classes/physics.h"
#include "interfaces/inotifiable.h"
#include "rw/collision/triangle.h"
#include "scaffold/core/math/math.h"
#include "util/Inventory.h"
#include "xcore/impl/assert.h"
#include "entity/Entity.h"
namespace pegasus { struct tInstance; }

namespace rw {
namespace collision {

class ClusteredMesh;
class VolumeBBoxQuery;
class VolumeLineQuery;
struct VolumeLineSegIntersectResult;

} // namespace collision
} // namespace rw

namespace Sk8 {
namespace Physics {

class Body;
class Island;
class LineTestBatch;
class PhysicsOutput;
class Predictor;

} // namespace Physics

class PhysicalCollection;
class SyncLog;

namespace Physics {

/**
  \brief The game's physics world: the islands the rigid bodies are simulated in, the level's
         gameplay and boundary collision volumes, line and box tests against them, the physical
         objects (skaters), the physics output and the predictor, and the staged update.
*/
class World
{
public:
    World();

    ~World();

    /**
      \brief One physics update for updateMask: stages 0 to 3, the island step, stages 4 and 5,
             the conditioners, the physics output and the prediction.
    */
    void Update(float dT, Sk8::SimulationFlags updateMask);

    /**
      \brief The islands.

      The simulation island must exist (GetSimulationIsland asserts it). The visual island is
      optional: while it exists and is enabled (mVisualIslandEnabled), the updates without
      FLAG_Simulation in their mask use it; otherwise the simulation island serves those too.
      GetIsland picks the island for an update mask in the same way.
    */
    const Island &GetSimulationIsland() const;

    // 0x827FDFC8: XCORE_ASSERT(mSimulationIsland) spelled out on mpValue (as the binary tests; unfolded bool_ tests &get).
    Island &GetSimulationIsland() { ((void)(mSimulationIsland.get() != NULL || (xcore::FailAssert("mSimulationIsland", __FILE__, __LINE__), DebugBreak(), 0))); return *mSimulationIsland; }

    const Island &GetVisualIsland() const;
    // 0x82988460
    Island &GetVisualIsland() { return (mVisualIsland && mVisualIslandEnabled) ? *mVisualIsland : *mSimulationIsland; }

    const Island &GetIsland(Sk8::SimulationFlags) const;
    // 0x82A43810
    Island &GetIsland(Sk8::SimulationFlags flags) { return (flags & Sk8::FLAG_Simulation) ? GetSimulationIsland() : GetVisualIsland(); }

    /// The gravity of the world (physics attribute WorldGravity), and its vertical (y) component.

    rw::math::vpu::Vector3 GetGravity() const { return mAttributes.WorldGravity(); }      // 0x82D111E0
    float GetGravityAsFloat() const { return mAttributes.WorldGravity().GetY(); }         // 0x82D18A90

    float GetMassFactor() const;

    void Initialize();

    void ShutDown();

    void Reset();

    void ResetGame();

    void ReplaceSkateboards();

    void ReplaceSkeletons();

    void UpdateWorldFromAttributes();

    void GetSyncLog(Sk8::SyncLog &log) const;

    /// The physical objects (skaters) the world updates, the physics output modules and the
    /// predictor.
    Sk8::PhysicalCollection &GetPhysicalCollection() { return *mPhysicalCollection; }   // 0x82D111F8
    PhysicsOutput &GetPhysicsOutput() { return *mPhysicsOutput; }                      // 0x82BF2ED0
    Predictor &GetPredictor() { return *mPredictor; }                                  // 0x829746B0

    void AddVolume(pegasus::tInstance *pInstance);
    void RemoveVolume(pegasus::tInstance *pInstance);

    void AddBoundaryVolume(const Sk8::Inventory::Ref<rw::collision::Volume> &volume);
    void RemoveBoundaryVolume(const Sk8::Inventory::Ref<rw::collision::Volume> &volume);

    rw::collision::VolumeLineSegIntersectResult *LineCollisionTest(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness) const;
    void LineCollisionTest(rw::collision::VolumeLineQuery *res, const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness);
    unsigned int LineCollisionTestComprehensive(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, rw::collision::VolumeLineSegIntersectResult *pVolumeBuffer, unsigned int maxBufferMembers, float fatness);
    rw::math::vpu::Vector3 GetGroundNormal(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &landingVel, float radius);
    bool BBoxWorldTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox) const;

    rw::collision::VolumeLineQuery *GetLineQuery() { return mLineQuery; }             // 0x82D04F38
    rw::collision::VolumeBBoxQuery *GetBBoxQuery();

    void RegisterLineTestBatch(LineTestBatch &batch);
    void UnregisterLineTestBatch(const LineTestBatch &batch);
    void WaitOnLineTestBatches();

    unsigned int GetGameplayVolumeCount() const { return mGamePlayVolumes.size(); }     // 0x82C33490

private:
    void UpdateWorldAABBox();
    void Update0PhysicalGatherPrimitives(Sk8::SimulationFlags updateMask);
    void Update1PhysicalProcessInput(Sk8::SimulationFlags updateMask);
    void Update2PhysicalSystemLogic(Sk8::SimulationFlags updateMask);
    void Update3PhysicalState(Sk8::SimulationFlags updateMask);
    void Update4PostEngineAdjust(Sk8::SimulationFlags updateMask);
    void Update5ProcessOutput(Sk8::SimulationFlags updateMask);
    void UpdateConditioners(Sk8::SimulationFlags updateMask);
    bool TriangleSphereTestFast(const rw::collision::TriangleVolume *tri, const rw::math::vpu::Vector3 &pos, rw::math::vpu::VecFloat radius);

public:
    /// Per gameplay volume (mGamePlayVolumes): name, bodies in both islands, asset, bounding box.
    struct ExtraVolumeData
    {
        const char *mpName;
        Body *mpSimulationIslandBody;
        Body *mpVisualIslandBody;
        unsigned __int64 mAssetId;
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> mAABBox;

        // 0x82D11208
        ExtraVolumeData(const char *name, Body *simulationbody, Body *visualbody, unsigned __int64 assetId, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox)
          : mpName(name), mpSimulationIslandBody(simulationbody), mpVisualIslandBody(visualbody),
            mAssetId(assetId), mAABBox(aabbox)
        {
        }
    };

    /// A boundary volume of the level (held by reference) and its bodies in the two islands.
    struct BoundaryData
    {
        Sk8::Inventory::Ref<rw::collision::Volume> mpVolume;
        Body *mpSimulationIslandBody;
        Body *mpVisualIslandBody;

        // 0x82D29228
        BoundaryData(const Sk8::Inventory::Ref<rw::collision::Volume> &volume, Body *simulationbody, Body *visualbody)
          : mpVolume(volume), mpSimulationIslandBody(simulationbody),
            mpVisualIslandBody(visualbody)
        {
        }
    };

    /// Attribute change watcher: a notification flags a skateboard, skeleton or physics change, and
    /// Update() then replaces the skateboards or skeletons or refreshes both islands' attributes.
    class AttribWatcherTask : public Sk8::IAttributeChangedNotifiable
    {
        World &mPhysicsWorld;
        bool mChangedSkateboard;
        bool mChangedSkeleton;
        bool mChangedPhysics;

    public:
        AttribWatcherTask(World &world);

        virtual ~AttribWatcherTask();

        void Update();

        virtual void OnAttributeChangedNotify(unsigned __int64);
    };

    typedef eastl::fixed_vector<rw::collision::Volume const *,128,1,eastl::allocator> GamePlayVolumesCollection_t;
    typedef eastl::fixed_vector<World::ExtraVolumeData,128,1,eastl::allocator> GamePlayVolumeExtrasCollection_t;
    typedef eastl::fixed_vector<World::BoundaryData,4,1,eastl::allocator> BoundaryDataCollection_t;
    typedef eastl::fixed_vector<LineTestBatch *,10,0,eastl::allocator> LineTestBatches_t;
private:
    Attrib::Gen::physics mAttributes;
    World::AttribWatcherTask mAttribWatcher;
    eastl::scoped_ptr<Island,eastl::smart_ptr_deleter<Island> > mSimulationIsland;
    eastl::scoped_ptr<Island,eastl::smart_ptr_deleter<Island> > mVisualIsland;
    bool mVisualIslandEnabled;
    eastl::fixed_vector<rw::collision::Volume const *,128,1,eastl::allocator> mGamePlayVolumes;
    eastl::fixed_vector<World::ExtraVolumeData,128,1,eastl::allocator> mGamePlayVolumeExtras;
    eastl::fixed_vector<World::BoundaryData,4,1,eastl::allocator> mBoundaryVolumes;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> mWorldAABBox;
    bool mWorldAABBoxDirty;
    eastl::scoped_ptr<Sk8::PhysicalCollection,eastl::smart_ptr_deleter<Sk8::PhysicalCollection> > mPhysicalCollection;
    eastl::scoped_ptr<PhysicsOutput,eastl::smart_ptr_deleter<PhysicsOutput> > mPhysicsOutput;
    eastl::scoped_ptr<Predictor,eastl::smart_ptr_deleter<Predictor> > mPredictor;
    rw::Resource mLineQueryResource;
    rw::collision::VolumeLineQuery *mLineQuery;
    rw::Resource mBBoxQueryResource;
    rw::collision::VolumeBBoxQuery *mBBoxQuery;
    eastl::fixed_vector<LineTestBatch *,10,0,eastl::allocator> mLineTestBatches;
};

void FixClusteredMeshVertexFlags(rw::collision::ClusteredMesh *cm);
void FixClusteredMeshVertexFlags(const rw::collision::Volume &vol);

void IslandStepProxy(unsigned int id, unsigned int data, unsigned int dataSize, unsigned int formal);

extern bool wereJobsRunning;

/**
  \brief Fast test whether a sphere touches a triangle: its centre lies within radius of the
         triangle's plane and no farther than radius outside each of the three edges.
  \param tri     The triangle (points and normal in its own frame).
  \param pos     The centre of the sphere.
  \param radius  The radius of the sphere.
  \return        True when all four distances are less than radius. Near the corners this can
                 pass for a sphere that misses the triangle.
*/
// 0x82D11240
inline bool World::TriangleSphereTestFast(const rw::collision::TriangleVolume *tri, const rw::math::vpu::Vector3 &pos, rw::math::vpu::VecFloat radius)
{
    namespace vpu = rw::math::vpu;

    vpu::Vector3 normal;
    tri->GetNormal(normal, NULL);

    vpu::Vector3 p0, p1, p2;
    tri->GetPoints(p0, p1, p2, NULL);

    // Distance from the triangle's plane, on either side.
    vpu::VecFloat planeDistance = vpu::Abs(vpu::Dot(pos - p0, normal));

    // Signed distances outside the edges p0p1, p1p2 and p2p0: edge x normal is the normal of
    // the plane through the edge, pointing away from the triangle.
    vpu::Vector3 edgeNormal1 = Math::NormalizeSafe(vpu::Cross(p1 - p0, normal));
    vpu::VecFloat edgeDistance1 = vpu::Dot(edgeNormal1, pos - p0);

    vpu::Vector3 edgeNormal2 = Math::NormalizeSafe(vpu::Cross(p2 - p1, normal));
    vpu::VecFloat edgeDistance2 = vpu::Dot(edgeNormal2, pos - p1);

    vpu::Vector3 edgeNormal3 = Math::NormalizeSafe(vpu::Cross(p0 - p2, normal));
    vpu::VecFloat edgeDistance3 = vpu::Dot(edgeNormal3, pos - p2);

    return radius > vpu::Max(vpu::Max(vpu::Max(planeDistance, edgeDistance1), edgeDistance2), edgeDistance3);
}

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICSWORLD_H
