// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics island: the RenderWare physics world of the game, its bodies, collision jobs and solver.

#ifndef PHYSICS_PHYSICSISLAND_H
#define PHYSICS_PHYSICSISLAND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physdata.h"
#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xfixed_vector.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xvector.h"
#include "xcore/containers/xmap.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "command/commanddata.h"
#include "debug/debuggraph.h"
#include "generated/attribsys/classes/physics.h"
#include "job_manager/job.h"
#include "rw/physics/assembly.h"
#include "util/Inventory.h"
#include "util/synclog.h"
#include "xcore/containers/xlist.h"
namespace Sk8 {

class Actor;
namespace Physics {

class Body;
class OctreeLineQueryBuffer;
class World;

} // namespace Physics

namespace Render {
namespace Debug {

class Mesh;

} // namespace Debug
} // namespace Render
} // namespace Sk8

namespace rw {
namespace collision {

class ClusteredMesh;
class Volume;
class VolumeLineQuery;

} // namespace collision

namespace physics {

class Assembly;

} // namespace physics
} // namespace rw

namespace Sk8 {
namespace Physics {

/// The game's physics simulation: owns the RenderWare physics world (static and dynamic bodies, the
/// assembly to body map, contact spies and network contacts), runs the collision and solver jobs
/// and answers line, box and sphere queries against the world octree.
class Island
{
    typedef eastl::vector<rw::collision::Volume const *,eastl::allocator> tBBoxToWorldOctTreeResults;
public:
    /// The game body and tag registered for a spied rigid body.
    struct RigidBodyInfo
    {
        Body *body;
        unsigned int tag;

        // 0x82D04FE0
        RigidBodyInfo(Body *b, unsigned int t)
        : body(b),
              tag(t)
        {
        }

        // 0x82D04FC8
        RigidBodyInfo()
        : body(NULL),
              tag(0)
        {
        }
    };

    /// A contact reported by the network: the other rigid body, point and normal.
    struct NetworkContact
    {
        rw::physics::RigidBody *bodyB;
        rw::math::vpu::Vector3 pt;
        rw::math::vpu::Vector3 normal;
    };

    enum
    {
        MAX_NETWORK_CONTACTS = 336,
    };

    typedef xcore::xmap<rw::physics::RigidBody *,Island::RigidBodyInfo,34,0,eastl::less<rw::physics::RigidBody *> > RigidBodyTargets;
    typedef xcore::xmap<Body *,eastl::fixed_vector<ContactInfo,16,1,eastl::allocator>,34,0,eastl::less<Body *> > RigidBodyContacts;
    typedef xcore::xlist<Body *,34,0> BodyList;
    typedef xcore::xvector<Body *,34,0> AssemblyToBodyList;
    typedef xcore::xmap<Body const *,Sk8::Net::Ptr<Sk8::SyncLog>,34,0,eastl::less<Body const *> > SyncLogMap;
    typedef xcore::xfixed_vector<Island::NetworkContact,336,34,0,0> NetworkContactList;
    /// The solver job stages (mSolver_Jobs).
    enum SolverJobNames
    {
        CONTACT_COMPILER = 0,
        JOINT_COMPILER = 1,
        DRIVE_COMPILER = 2,
        ITERATIONS = 3,
        CONTACT_SPIES = 4,
        NUM_SOLVERJOBS = 5,
    };

    /// A snapshot of one rigid body's solver state (_TakeSolverStateSnapShot).
    struct RigidBodyStateInfo
    {
        float _InverseMass;
        rw::math::vpu::Matrix33 _WorldSpaceInverseInertia;
        rw::math::vpu::Vector3 _Position;
        rw::math::vpu::Vector3 _Displacement;
        rw::math::vpu::Vector3 _Velocity;
        rw::math::vpu::Vector3 _AngularDisplacement;
        rw::math::vpu::Vector3 _AngularVelocity;
        rw::math::vpu::Quaternion _Quaternion;
        rw::math::vpu::Matrix33 _Orientation;
        rw::math::vpu::QuatPos _QuatPos;
        rw::math::vpu::Matrix44Affine _Transform;
        rw::math::vpu::Vector3 _ForceDisplacement;
        rw::math::vpu::Vector3 _TorqueDisplacement;
        float _KineticEnergy;
        unsigned int _CoolDown;
        unsigned int _Tag;
        rw::physics::BodyState _State;
        int mAssemblyIndex;
        int mPartIndex;
    };

    typedef eastl::vector<Island::RigidBodyStateInfo,eastl::allocator> tRigidBodyStateContainer;
private:
    Sk8::Render::Debug::Mesh *mMesh[10];
    rw::collision::Volume *mpVol[10];
    World &mWorld;
    Sk8::SimulationFlags mFlags;
    rw::physics::World *mRWPhysicsWorld;
    Sk8::Inventory::Ref<rw::BitTable> mCullingTable;
    Sk8::Inventory::Ref<rw::BitTable> mPrimCullingTable;
    Attrib::Gen::physics mAttributes;
    xcore::xlist<Body *,34,0> mStatic;
    xcore::xlist<Body *,34,0> mDynamic;
    xcore::xvector<Body *,34,0> mAssemblyToBodyMap;
    unsigned int mNextID;
    xcore::xmap<rw::physics::RigidBody *,Island::RigidBodyInfo,34,0,eastl::less<rw::physics::RigidBody *> > mRigidBodyTargets;
    xcore::xmap<Body *,eastl::fixed_vector<ContactInfo,16,1,eastl::allocator>,34,0,eastl::less<Body *> > mRigidBodyContacts;
    unsigned int mMaxNormalContacts;
    xcore::xfixed_vector<Island::NetworkContact,336,34,0,0> mNetworkContacts;
    Body *mDummyRigBody;
    xcore::xmap<Body const *,Sk8::Net::Ptr<Sk8::SyncLog>,34,0,eastl::less<Body const *> > mSyncLogMap;
    Sk8::Debug::GraphHandle mContactHandle;
    CollisionJobData *mCollisionJobData;
    EA::Jobs::Job mCollision_Jobs[14];
    EA::Jobs::Job mRootCollisionJob;
    EA::Jobs::Job mSolver_Jobs[5];
    EA::Jobs::Job mRootSolverJob;
    static const int MaxRigidBodyStateHistory = 3;
    eastl::vector<Island::RigidBodyStateInfo,eastl::allocator> mRigidBodyStates[3];
    int mCurRigidBodyState;

public:
    Island(World &world, Sk8::SimulationFlags flags);

    ~Island();

    void Step(float dT);

    void ResolveContactSpyList();

    const World &GetWorld() const;

    World &GetWorld();

    Sk8::SimulationFlags GetFlags() const;

    void AddBody(Body *obj, rw::physics::BodyState bodyState);

    void RemoveBody(Body *obj);

    void SyncCheckCache(Sk8::SyncLog &log, const rw::physics::Assembly *assembly) const;

    void SyncCheckBody(const Body *obj);

    void AppendSyncLog(const Body *obj, Sk8::SyncLog &log) const;

    void Reset();

    void ResetGame();

    rw::collision::VolumeLineSegIntersectResult *LineCollisionTestOctree(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness, bool includeVehicles, OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery) const;

    rw::collision::VolumeLineSegIntersectResult *LineCollisionTestOctree(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness, bool includeVehicles) const;

    unsigned int LineCollisionTestOctreeComprehensive(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, rw::collision::VolumeLineSegIntersectResult *resultsBuf, unsigned int maxResults, bool includeVehicles) const;

    void BBoxWorldTestOctree(eastl::vector<rw::collision::Volume const *,eastl::allocator> &bboxtoworldresults, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, bool includeVehicles) const;

    rw::collision::VolumeLineSegIntersectResult *LineCollisionTest(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness) const;

    unsigned int LineCollisionTestComprehensive(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, rw::collision::VolumeLineSegIntersectResult *pVolumeBuffer, unsigned int maxBufferMembers) const;

    rw::math::vpu::Vector3 GetGroundNormal(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &landingVel, float radius) const;

    bool BBoxWorldTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox) const;

    rw::collision::VolumeLineSegIntersectResult *LineCollisionTestCached(const rw::physics::Assembly *assembly, const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness) const;

    void UpdateWorldFromAttributes();

    void RegisterSpyTarget(rw::physics::RigidBody *rigidBody, Body *body, unsigned int tag);

    void RemoveSpyTarget(rw::physics::RigidBody *rigidBody);

    eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &GetCollisions(Body *body);

    rw::math::vpu::Vector3 GetGravity() const;

    const rw::physics::World *GetRWPhysicsWorld() const;

    // 0x82D04FB8
    rw::physics::World *GetRWPhysicsWorld()
    {
        return mRWPhysicsWorld;
    }

    // 0x82D11478
    Body *GetBodyFromAssembly(const rw::physics::Assembly *assembly)
    {
        return mAssemblyToBodyMap[assembly->GetWorldIndex()];
    }

    const Body *GetBodyFromAssembly(const rw::physics::Assembly *) const;

    void AddNetworkContact(rw::physics::RigidBody *rbB, const rw::math::vpu::Vector3 &pt, const rw::math::vpu::Vector3 &normal);

    void ChangeFlags(Sk8::SimulationFlags flags);

    void DisplayClusteredMeshIds(rw::collision::ClusteredMesh *cm);

    void DisplayClusteredMeshIdsInAssembly(rw::physics::Assembly *assembly, unsigned int gID);

    void DisplayTrianglesIds(unsigned int gID);

    void DisplayNearestVolumeToPosition(const rw::math::vpu::Vector4 vPos, const float fRadius);

    void RebuildWorldBBox(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bounds);

    void RunMultithreadedSolver1_DrivesAndJoints();

    void RunMultithreadedSolver2_ContactsAndSolver();

    void _VerifySolverIntegrity() const;

    void _VerifySolverInputs1_DrivesAndJoints() const;

    void _VerifySolverInputs2_Contacts() const;

    void _TakeSolverStateSnapShot();

private:
    void Initialize();

    void InitWorld();

    void InitCullingTable();

    void InitPrimitiveCullingTable();

    void Shutdown();

    void ShutdownPrimitiveCullingTable();

    void ShutdownCullingTable();

    void ShutdownWorld();

    void ActiveSetClosure(unsigned int depthLimit, unsigned int pairCountLimit, unsigned int bodyCountLimit);

    void BuildPartOverlaps(unsigned int assemblyIndex0, unsigned int assemblyIndex1);

    void WorldUpdate();

    void RecomputeOverlapsForDirty();

    unsigned int BuildAssemblyOverlaps(unsigned int assemblyIndex, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox);

    void CollisionUpdate();

    bool AddContactsToSimulation(rw::physics::ContactGenerator &cGen, rw::collision::PrimitivePairIntersectResult *ppir, unsigned int ppirCount, rw::physics::Pair *pair);

    void AddNetworkContacts();

    void CreateContactSpyList();

    void CleanUpBody(Body *obj);

    void SyncCheckContactPairs();

    void SyncCheckContacts();

public:
    unsigned int OctreeLineQuery(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness, bool includeVehicles, OctreeLineQueryBuffer &buffer) const;

    unsigned int OctreeBBoxQuery(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, bool includeVehicles) const;

    void ReinstanceCollisionParts(const Sk8::Actor *actor);

    bool SphereSkeletonCollisionTest(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &sphereCentre, const float sphereRadius) const;

    bool SphereSkateboardCollisionTest(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &sphereCentre, const float sphereRadius) const;

private:
    bool FindAssemblyInCollisionCache(const rw::physics::Assembly *assembly, unsigned int &index) const;

    bool FindCachedDataForAssembly(const rw::physics::Assembly *assembly, const CollisionJobAssemblyData *&data, const TriangleCache *&triangleCache, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *&bbox) const;

    void RemoveCachedDataForAssembly(const rw::physics::Assembly *assembly);

    void OptimizedCollisionUpdateMP(bool runMP);

    void BuildOnlineOctree();

    void HandleNormalCollisions();

    void FilterAssembliesJobStage(CollisionJobData *collisionJobData);
};

/// Scratch buffers for octree line queries: the volumes found and their transforms.
class OctreeLineQueryBuffer
{
    static const unsigned int kMaxVolumeResults = 256;
    const rw::collision::Volume *mVolumes[256];
    rw::math::vpu::Matrix44Affine mTransforms[256];
    const rw::math::vpu::Matrix44Affine *mTransformsPtr[256];

public:
    OctreeLineQueryBuffer();

    // 0x82D04F80
    const rw::collision::Volume **GetVolumes()
    {
        return mVolumes;
    }

    // 0x82D04F88
    rw::math::vpu::Matrix44Affine *GetTransforms()
    {
        return mTransforms;
    }

    // 0x82D04F98
    const rw::math::vpu::Matrix44Affine **GetTransformsPtrArray()
    {
        return mTransformsPtr;
    }

    // 0x82D04FA8
    static const unsigned int GetCapacity()
    {
        return kMaxVolumeResults;
    }
};

/// A pair of primitive collision groups that do not collide.
struct PrimitiveCullingInfo
{
    PrimitiveCollisionGroup CullA;
    PrimitiveCollisionGroup CullB;

    PrimitiveCullingInfo(PrimitiveCollisionGroup cullA, PrimitiveCollisionGroup cullB);
};

void DebugPrintBuilderDiskWriterJob(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3);

unsigned int GetPartIndex(const rw::physics::RigidBody *rb, const rw::physics::Assembly *asm1);

bool CrappyPointInBoxTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const rw::math::vpu::Vector3 &pt);

void ContactBatchBuildJob(unsigned int, unsigned int, unsigned int, unsigned int);

void JointBatchBuildJob(unsigned int, unsigned int, unsigned int, unsigned int);

void DriveBatchBuildJob(unsigned int, unsigned int, unsigned int, unsigned int);

void IterationsJob(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3);

void SpyContactJacobiansJob(unsigned int, unsigned int, unsigned int, unsigned int);

void DrawContactSpies(rw::physics::Simulation *simulation);

extern rw::collision::VolumeLineSegIntersectResult gCachedLineResult;
extern OctreeLineQueryBuffer gOctreeLineQueryBuffer;

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICSISLAND_H
