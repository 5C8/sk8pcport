// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics world: its islands, the level's gameplay and boundary volumes and tests against them, the
/// staged physics update, the attribute watcher, and the batched line tests.
#include "physicsworld.h"

#include "linetestbatch.h"
#include "physicsbody.h"
#include "physicsisland.h"
#include "physicsprediction.h"
#include "physicsutility.h"
#include "ai/aipaths/aipathmanager.h"
#include "be/be_players.h"
#include "be/missions/be_missionmanager.h"
#include "debug/debugoverlay.h"
#include "EASTL/internal/smart_ptr.h"
#include "entity/entitymanager.h"
#include "entity/iskateboard.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "be/be_game.h"
#include "generated/attribsys/classes/physics_hat.h"
#include "generated/attribsys/classes/physics_skeleton.h"
#include "generated/attribsys/classes/physics_skeleton_bones.h"
#include "generated/attribsys/classes/physics_skeleton_drives.h"
#include "generated/attribsys/classes/physics_skeleton_joints.h"
#include "generated/attribsys/classes/physicstrucks.h"
#include "generated/attribsys/classes/physicstrucks_drives.h"
#include "generated/attribsys/classes/physicswheels.h"
#include "main/skater_attribsys.h"
#include "physics/collision/grinddata.h"
#include "physics/output/physicsoutput.h"
#include "physics/skeleton/physicsskeleton.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/clusteredmesh.h"
#include "rw/collision/triangle.h"
#include "rw/collision/volumebboxquery.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/stdc/memory.h"
#include "rw/physics/assembly.h"
#include "rw/physics/world.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"
#include "physics/output/conditioners/externaldata.h"

/// The "default" attribute collection key.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > TheJobManager;
typedef SingletonHolder<Sk8::AttribSys, DynamicMemorySingletonTypeTraits<Sk8::AttribSys> > TheAttribSys;

bool wereJobsRunning;

#line 75
static cVarBoolRef kbDrawBoundaries("Physics", "kbDrawBoundaries", "Draw Challenge Boundy Volumes", false, NULL);
#line 84
static cVarBoolRef kbFixClustedMeshFlags("Physics", "kbFixClustedMeshFlags", "Fixup Clustered mesh Flags", false, NULL);
#line 94
static cVarBoolRef kbDrawGroundNormalTris("Physics_Collision", "kbDrawGroundNormalTris", "Draw Ground Normal Tris ", false, NULL);
#line 99
static cVarBoolRef kRunLineTestsAsJobs("Physics", "kRunLineTestsAsJobs", "Run Line Tests As Jobs ", false, NULL);

/**
  \brief Marks every edge of a clustered mesh's units as disabling its vertex, and unmatched edges as flat.
*/
// 0x82D2E2C8
#line 102
void FixClusteredMeshVertexFlags(rw::collision::ClusteredMesh *cm)
{
    PROFILE_FUNCTION();
    for (unsigned int clusterIndex = 0; clusterIndex < cm->GetNumCluster(); ++clusterIndex)
    {
        for (rw::collision::ClusteredMeshUnit unit(cm, clusterIndex); !unit.AtEnd(); unit.Next())
        {
            if (unit.GetTypeAndFlags() & rw::collision::UNITFLAG_EDGEANGLE)
            {
                for (unsigned int edgeIndex = 0; edgeIndex < unit.GetEdgeCount(); ++edgeIndex)
                {
                    unit.SetEdgeData(edgeIndex, unit.GetEdgeData(edgeIndex) | rw::collision::EDGEFLAG_VERTEXDISABLE);
                    if (unit.GetEdgeData(edgeIndex) & rw::collision::EDGEFLAG_EDGEUNMATCHED)
                    {
                        unit.SetEdgeData(edgeIndex, rw::collision::EDGEFLAG_ANGLEZERO);
                    }
                }
            }
        }
    }
}

/**
  \brief Fixes the edge flags of a volume that is a clustered mesh aggregate.
*/
// 0x82D2E568
#line 130
void FixClusteredMeshVertexFlags(const rw::collision::Volume &vol)
{
    if (vol.GetType() == rw::collision::VOLUMETYPEAGGREGATE)
    {
        rw::collision::Aggregate *aggregate = static_cast<const rw::collision::AggregateVolume &>(vol).GetAggregate();
        if (aggregate->GetType() == rw::collision::RWCOBJECTTYPE_CLUSTEREDMESH)
        {
            FixClusteredMeshVertexFlags(static_cast<rw::collision::ClusteredMesh *>(aggregate));
        }
    }
}

/**
  \brief Creates the physical collection, the physics output, the predictor and the line and box queries
         (128 volumes, 128 results each); the islands come with Initialize.
*/
// 0x82D44C38
#line 152
World::World()
    : mAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mAttribWatcher(*this)
    , mWorldAABBoxDirty(true)
{
    rw::collision::Volume::InitializeVTable();
    mPhysicalCollection.reset(new (kMemCategory_Physics, "PhysicalCollection", 1) Sk8::PhysicalCollection);
    mPhysicsOutput.reset(new (kMemCategory_Physics, "PhysicsOutput", 1) PhysicsOutput);
    mPredictor.reset(new (kMemCategory_Physics, "Predictor", 1) Predictor(*this));

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    mLineQueryResource = allocator.Allocate(rw::collision::VolumeLineQuery::GetResourceDescriptor(128, 128));
    mLineQuery = rw::collision::VolumeLineQuery::Initialize(mLineQueryResource, 128, 128);
    mBBoxQueryResource = allocator.Allocate(rw::collision::VolumeBBoxQuery::GetResourceDescriptor(128, 128));
    mBBoxQuery = rw::collision::VolumeBBoxQuery::Initialize(mBBoxQueryResource, 128, 128);
}

// 0x82D45040
#line 174
World::~World()
{
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(mLineQueryResource);
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(mBBoxQueryResource);
}

/**
  \brief Sets up a line query against the gameplay volumes (all intersections; the caller runs it).
*/
// 0x82D12D28
#line 188
void World::LineCollisionTest(rw::collision::VolumeLineQuery *res, const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness)
{
    res->InitQuery(mGamePlayVolumes.begin(), NULL, mGamePlayVolumes.size(), pt1, pt2, fatness);
}

/**
  \brief The nearest hit of a line against the gameplay volumes, or NULL.
*/
// 0x82D12DD0
#line 193
rw::collision::VolumeLineSegIntersectResult *World::LineCollisionTest(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness) const
{
    mLineQuery->InitQuery(const_cast<const rw::collision::Volume **>(mGamePlayVolumes.begin()), NULL, mGamePlayVolumes.size(), pt1, pt2, fatness);
    return mLineQuery->GetNearestIntersection();
}

/**
  \brief Copies every hit of a line against the gameplay volumes into a buffer.
  \return  The number of hits copied (at most maxBufferMembers).
*/
// 0x82D12EB0
#line 203
unsigned int World::LineCollisionTestComprehensive(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, rw::collision::VolumeLineSegIntersectResult *pVolumeBuffer, unsigned int maxBufferMembers, float fatness)
{
    unsigned int numResults = 0;
    bool bufferFull = false;
    mLineQuery->InitQuery(mGamePlayVolumes.begin(), NULL, mGamePlayVolumes.size(), pt1, pt2, fatness);
    do
    {
        if (mLineQuery->Finished())
        {
            break;
        }
        const unsigned int numIntersections = mLineQuery->GetAllIntersections();
        unsigned int numToCopy = maxBufferMembers - numResults;
        if (numToCopy >= numIntersections)
        {
            numToCopy = numIntersections;
        }
        rw::core::stdc::MemCopy(&pVolumeBuffer[numResults], mLineQuery->m_resBuffer, numToCopy * sizeof(rw::collision::VolumeLineSegIntersectResult));
        numResults += numToCopy;
        if (numResults >= maxBufferMembers)
        {
            bufferFull = true;
        }
    }
    while (!bufferFull);
    return numResults;
}

/**
  \brief Whether a box overlaps any gameplay volume.
*/
// 0x82D13030
#line 232
bool World::BBoxWorldTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox) const
{
    mBBoxQuery->InitQuery(const_cast<const rw::collision::Volume **>(mGamePlayVolumes.begin()), NULL, mGamePlayVolumes.size(), bbox);
    return (int)mBBoxQuery->GetOverlaps() > 0;
}

/**
  \brief The ground normal under a sphere: the triangles it touches that face up (y above 0.7) or against
         the landing velocity are gathered (at most 200); the normals within 60 degrees of the most upward
         one are averaged.
  \param pos         The centre of the sphere.
  \param landingVel  The velocity it lands with.
  \param radius      Its radius.
  \return            The averaged normal, or the y axis when no triangle qualifies.
*/
// 0x82D1E568
#line 241
rw::math::vpu::Vector3 World::GetGroundNormal(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &landingVel, float radius)
{
    enum { kMaxNormals = 200 };
    rw::math::vpu::Vector3 normals[kMaxNormals];
    rw::math::vpu::Vector3 groundNormal = rw::math::vpu::GetVector3_YAxis();
    rw::math::vpu::Vector3 mostUpwardNormal(0.0f, 0.0f, 0.0f);
    rw::math::vpu::VecFloat mostUpward(-1.0f);
    const rw::math::vpu::VecFloat radiusV(radius);
    int numNormals = 0;
#line 254
    XCORE_ASSERT(mBBoxQuery);
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(
        rw::math::vpu::Vector3(pos.GetX() - radiusV, pos.GetY() - radiusV, pos.GetZ() - radiusV),
        rw::math::vpu::Vector3(pos.GetX() + radiusV, pos.GetY() + radiusV, pos.GetZ() + radiusV));
    mBBoxQuery->InitQuery(mGamePlayVolumes.begin(), NULL, mGamePlayVolumes.size(), bbox);

    while (!mBBoxQuery->Finished())
    {
        const unsigned int numOverlaps = mBBoxQuery->GetOverlaps();
        const rw::collision::VolRef *overlaps = mBBoxQuery->GetOverlapResultsBuffer();
        for (unsigned int i = 0; i < numOverlaps && numNormals < kMaxNormals; ++i)
        {
            const rw::collision::Volume *volume = overlaps[i].volume;
            if (volume->GetType() != rw::collision::VOLUMETYPETRIANGLE)
            {
                continue;
            }
            const rw::collision::TriangleVolume *triangle = static_cast<const rw::collision::TriangleVolume *>(volume);
            if (!TriangleSphereTestFast(triangle, pos, radiusV))
            {
                continue;
            }

            rw::math::vpu::Vector3 normal;
            triangle->GetNormal(normal, NULL);
            if (normal.GetY() > 0.7f || rw::math::vpu::Dot(normal, landingVel) <= 0.0f)
            {
                if (kbDrawGroundNormalTris)
                {
                    TheDebugOverlay::Get().DrawPhysicsVolume(rw::math::vpu::GetMatrix44Affine_Identity(), *volume, xcore::tRGBA::kYellow, xcore::tRGBA(0.0f, 1.0f, 0.0f, 0.1f), 1);
                }
                normals[numNormals] = normal;
                const rw::math::vpu::VecFloat upward = rw::math::vpu::Dot(normal, rw::math::vpu::GetVector3_YAxis());
                if (upward > mostUpward)
                {
                    mostUpward = upward;
                    mostUpwardNormal = normals[numNormals];
                }
                ++numNormals;
            }
        }
    }

    if (numNormals > 0)
    {
        rw::math::vpu::Vector3 sum(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < numNormals; ++i)
        {
            if (rw::math::vpu::Dot(mostUpwardNormal, normals[i]) > rw::math::vpu::VecFloat(0.5f))
            {
                sum += normals[i];
            }
        }
        groundNormal = Math::NormalizeSafe(sum);
    }
    return groundNormal;
}

/**
  \brief Recomputes the box around every gameplay volume and rebuilds the islands' octrees with it.
*/
// 0x82D36EE0
#line 348
void World::UpdateWorldAABBox()
{
    PROFILE_FUNCTION();
    if (mGamePlayVolumeExtras.empty())
    {
        mWorldAABBox.m_min = rw::math::vpu::GetVector3_Zero();
        mWorldAABBox.m_max = rw::math::vpu::GetVector3_Zero();
    }
    else
    {
#line 354
        PROFILE_SCOPE(Union);
        mWorldAABBox = mGamePlayVolumeExtras.front().mAABBox;
        for (GamePlayVolumeExtrasCollection_t::iterator it = mGamePlayVolumeExtras.begin() + 1, itEnd = mGamePlayVolumeExtras.end(); it != itEnd; ++it)
        {
            mWorldAABBox.Union(it->mAABBox);
        }
    }
    mWorldAABBoxDirty = false;

#line 371
    XCORE_PRINT("Physics", "Rebuilding world octree min[%.02f,%.02f,%.02f], max[%.02f,%.02f,%.02f] \n",
        (float)mWorldAABBox.m_min.GetX(), (float)mWorldAABBox.m_min.GetY(), (float)mWorldAABBox.m_min.GetZ(),
        (float)mWorldAABBox.m_max.GetX(), (float)mWorldAABBox.m_max.GetY(), (float)mWorldAABBox.m_max.GetZ());
    mSimulationIsland->RebuildWorldBBox(mWorldAABBox);
    if (mVisualIsland)
    {
        mVisualIsland->RebuildWorldBBox(mWorldAABBox);
    }
}

/**
  \brief Adds the collision meshes of a world instance: each becomes a gameplay volume with a static body in
         each island, and its box goes into the world box.
*/
// 0x82D3F1C0
#line 383
void World::AddVolume(pegasus::tInstance *pInstance)
{
    PROFILE_FUNCTION();
    if (pInstance == NULL || pInstance->m_pCModel == NULL)
    {
        return;
    }

    const pegasus::tCModelData *cmodel = pInstance->m_pCModel;
    const unsigned int numMeshes = cmodel->m_iNumMeshes;
    const unsigned __int64 assetId = pInstance->m_uiGuid;
    mGamePlayVolumes.reserve(mGamePlayVolumes.size() + numMeshes);
    mGamePlayVolumeExtras.reserve(mGamePlayVolumeExtras.size() + numMeshes);
    for (unsigned int meshIndex = 0; meshIndex < numMeshes; ++meshIndex)
    {
        mGamePlayVolumes.push_back(cmodel->m_pMeshTable[meshIndex].m_Mesh.m_pVolume);
        if (kbFixClustedMeshFlags)
        {
            FixClusteredMeshVertexFlags(*mGamePlayVolumes.back());
        }

        Body *visualBody = NULL;
        Body *simulationBody = PhysicsUtility::CreateStaticBody(mGamePlayVolumes.back(), "static");
        mSimulationIsland->AddBody(simulationBody, rw::physics::STATIC_BODY);
        if (mVisualIsland)
        {
            visualBody = PhysicsUtility::CreateStaticBody(mGamePlayVolumes.back(), "static");
            mVisualIsland->AddBody(visualBody, rw::physics::STATIC_BODY);
        }

        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        {
#line 427
            PROFILE_SCOPE(BBox);
            XCORE_ASSERT(mGamePlayVolumes.back()->GetBBox(0,false,bbox));
        }
        mGamePlayVolumeExtras.push_back(ExtraVolumeData(NULL, simulationBody, visualBody, assetId, bbox));
        mWorldAABBoxDirty = true;
    }
}

/**
  \brief Removes the collision meshes of a world instance and the bodies made for them.
  \note    The extras are matched by the low word of the asset id only.
*/
// 0x82D42830
#line 443
void World::RemoveVolume(pegasus::tInstance *pInstance)
{
    if (pInstance == NULL || pInstance->m_pCModel == NULL)
    {
        return;
    }

    const pegasus::tCModelData *cmodel = pInstance->m_pCModel;
    const unsigned __int64 assetId = pInstance->m_uiGuid;
    for (unsigned int meshIndex = 0; meshIndex < cmodel->m_iNumMeshes; ++meshIndex)
    {
        GamePlayVolumesCollection_t::iterator it = eastl::find(mGamePlayVolumes.begin(), mGamePlayVolumes.end(), cmodel->m_pMeshTable[meshIndex].m_Mesh.m_pVolume);
        if (it != mGamePlayVolumes.end())
        {
            mGamePlayVolumes.erase(it);
        }
    }

    GamePlayVolumeExtrasCollection_t::iterator extra = mGamePlayVolumeExtras.begin();
    while (extra != mGamePlayVolumeExtras.end())
    {
        if ((unsigned int)extra->mAssetId == (unsigned int)assetId)
        {
            mSimulationIsland->RemoveBody(extra->mpSimulationIslandBody);
            delete extra->mpSimulationIslandBody;
            extra->mpSimulationIslandBody = NULL;
            if (mVisualIsland)
            {
                mVisualIsland->RemoveBody(extra->mpVisualIslandBody);
                delete extra->mpVisualIslandBody;
                extra->mpVisualIslandBody = NULL;
            }
            extra = xcore::vector_eraseback(mGamePlayVolumeExtras, extra);
        }
        else
        {
            ++extra;
        }
    }
    mWorldAABBoxDirty = true;
}

/**
  \brief Adds a challenge boundary volume: static bodies in the islands and a gameplay volume.
*/
// 0x82D42AA8
#line 497
void World::AddBoundaryVolume(const Sk8::Inventory::Ref<rw::collision::Volume> &volume)
{
    XCORE_ASSERT(volume.IsValid());
    Body *visualBody = NULL;
    Body *simulationBody = PhysicsUtility::CreateStaticBody(&*volume, "static");
    mSimulationIsland->AddBody(simulationBody, rw::physics::STATIC_BODY);
    if (mVisualIsland)
    {
        visualBody = PhysicsUtility::CreateStaticBody(&*volume, "static");
        mVisualIsland->AddBody(visualBody, rw::physics::STATIC_BODY);
    }
    mBoundaryVolumes.push_back(BoundaryData(volume, simulationBody, visualBody));
    mGamePlayVolumes.push_back(&*volume);
    mWorldAABBoxDirty = true;
}

/**
  \brief Removes a challenge boundary volume and its bodies.
*/
// 0x82D42E10
#line 521
void World::RemoveBoundaryVolume(const Sk8::Inventory::Ref<rw::collision::Volume> &volume)
{
    GamePlayVolumesCollection_t::iterator gpVol = eastl::find(mGamePlayVolumes.begin(), mGamePlayVolumes.end(), &*volume);
#line 525
    XCORE_ASSERT(gpVol != mGamePlayVolumes.end());
    mGamePlayVolumes.erase(gpVol);

    for (BoundaryDataCollection_t::iterator boundary = mBoundaryVolumes.begin(), boundaryEnd = mBoundaryVolumes.end(); boundary != boundaryEnd; ++boundary)
    {
        if (&*boundary->mpVolume == &*volume)
        {
            mSimulationIsland->RemoveBody(boundary->mpSimulationIslandBody);
            delete boundary->mpSimulationIslandBody;
            boundary->mpSimulationIslandBody = NULL;
            if (mVisualIsland)
            {
                mVisualIsland->RemoveBody(boundary->mpVisualIslandBody);
                delete boundary->mpVisualIslandBody;
                boundary->mpVisualIslandBody = NULL;
            }
            xcore::vector_eraseback(mBoundaryVolumes, boundary);
            return;
        }
    }
}

static IslandContext gContext;

/**
  \brief Job entry: steps the island of an IslandContext.
*/
// 0x82D49258
#line 558
void IslandStepProxy(unsigned int id, unsigned int data, unsigned int dataSize, unsigned int formal)
{
    IslandContext *context = reinterpret_cast<IslandContext *>(data);
#line 561
    XCORE_ASSERT(context);
    context->island->Step(context->dt);
}

/**
  \brief One physics update: stages 0 to 3 of the physical objects, the island steps (the visual island in a
         job while the simulation island steps here), stages 4 and 5, the conditioners, the physics output,
         the predictions and the contact spies.
*/
// 0x82D492C8
#line 568
void World::Update(float dT, Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);
    GrindData::DebugRender();
    if (mWorldAABBoxDirty)
    {
        UpdateWorldAABBox();
    }
    Update0PhysicalGatherPrimitives(updateMask);
    Update1PhysicalProcessInput(updateMask);
    Update2PhysicalSystemLogic(updateMask);
    Update3PhysicalState(updateMask);

    EA::Jobs::Job stepJob;
    bool visualIslandJobStarted = false;
    if (mVisualIsland && mVisualIslandEnabled && (updateMask & Sk8::FLAG_Visual))
    {
        visualIslandJobStarted = true;
        gContext.island = mVisualIsland.get();
        gContext.dt = dT;
        stepJob.Clear();
        stepJob.SetCode(IslandStepProxy);
        stepJob.SetData(&gContext, sizeof(gContext));
        stepJob.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
        stepJob.SetName("physicsJob");
        TheJobManager::Get().GetJobScheduler().AddJobs(&stepJob, 1);
    }

    if (updateMask & Sk8::FLAG_Simulation)
    {
        mSimulationIsland->Step(dT);
    }

    if (visualIslandJobStarted)
    {
#line 617
        PROFILE_SCOPE(WaitingForVisualIsland);
        while (!stepJob.IsDone())
        {
            TheJobManager::Get().GetJobScheduler().JoinLocalQueueForOneJob(EA::Jobs::JOB_AFFINITY_0);
        }
    }

    Update4PostEngineAdjust(updateMask);
    Update5ProcessOutput(updateMask);
    UpdateConditioners(updateMask);
    mPhysicsOutput->UpdateAll(updateMask);
    mPredictor->Update();

    if (mVisualIsland && mVisualIslandEnabled && (updateMask & Sk8::FLAG_Visual))
    {
        mVisualIsland->ResolveContactSpyList();
    }
    if (mSimulationIsland && (updateMask & Sk8::FLAG_Simulation))
    {
        mSimulationIsland->ResolveContactSpyList();
    }

    mAttribWatcher.Update();

    if (kbDrawBoundaries)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        for (BoundaryDataCollection_t::iterator boundary = mBoundaryVolumes.begin(), boundaryEnd = mBoundaryVolumes.end(); boundary != boundaryEnd; ++boundary)
        {
            overlay.DrawPhysicsVolume(rw::math::vpu::GetMatrix44Affine_Identity(), *boundary->mpVolume, xcore::tRGBA::kYellow, xcore::tRGBA(0.0f, 1.0f, 0.0f, 0.1f), 1);
        }
    }
}

/**
  \brief Resets the islands and, when the ghost system was switched, which island serves which updates.
*/
// 0x82D47FF0
#line 750
void World::Reset()
{
    mSimulationIsland->Reset();
    if (mVisualIsland)
    {
        mVisualIsland->Reset();
    }

    const bool ghostSystemEnabled = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGhostSystemEnabled();
    if (mVisualIslandEnabled != ghostSystemEnabled)
    {
        mVisualIslandEnabled = ghostSystemEnabled;
        if (ghostSystemEnabled)
        {
            mSimulationIsland->ChangeFlags(Sk8::FLAG_Simulation);
            mVisualIsland->ChangeFlags(Sk8::FLAG_Visual);
        }
        else
        {
            mSimulationIsland->ChangeFlags(Sk8::FLAG_Both);
            mVisualIsland->ChangeFlags(Sk8::FLAG_Invalid);
        }
    }
}

// 0x82D13118
#line 777
void World::ResetGame()
{
    mSimulationIsland->ResetGame();
    if (mVisualIsland)
    {
        mVisualIsland->ResetGame();
    }
}

/**
  \brief Creates the islands: with the ghost system a simulation and a visual island, else one island for
         both and an unused visual one.
*/
// 0x82D48A20
#line 790
void World::Initialize()
{
    mVisualIslandEnabled = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGhostSystemEnabled();
    if (mVisualIslandEnabled)
    {
#line 796
        XCORE_SPAM("Ghost System Enabled: Creating 2 RWP worlds\n");
        mSimulationIsland.reset(new (kMemCategory_Physics, "Island", 1) Island(*this, Sk8::FLAG_Simulation));
        mVisualIsland.reset(new (kMemCategory_Physics, "Island", 1) Island(*this, Sk8::FLAG_Visual));
    }
    else
    {
        mSimulationIsland.reset(new (kMemCategory_Physics, "Island", 1) Island(*this, Sk8::FLAG_Both));
        mVisualIsland.reset(new (kMemCategory_Physics, "Island", 1) Island(*this, Sk8::FLAG_Invalid));
    }
    GrindData::Init();
}

/**
  \brief Removes and deletes the bodies of the gameplay and boundary volumes, empties the volume lists and
         deletes the islands.
*/
// 0x82D45270
#line 822
void World::ShutDown()
{
    GrindData::ShutDown();
    for (GamePlayVolumeExtrasCollection_t::iterator extra = mGamePlayVolumeExtras.begin(), extraEnd = mGamePlayVolumeExtras.end(); extra != extraEnd; ++extra)
    {
        mSimulationIsland->RemoveBody(extra->mpSimulationIslandBody);
        delete extra->mpSimulationIslandBody;
        extra->mpSimulationIslandBody = NULL;
        if (mVisualIsland)
        {
            mVisualIsland->RemoveBody(extra->mpVisualIslandBody);
            delete extra->mpVisualIslandBody;
            extra->mpVisualIslandBody = NULL;
        }
    }
    mGamePlayVolumeExtras.clear();

    for (BoundaryDataCollection_t::iterator boundary = mBoundaryVolumes.begin(), boundaryEnd = mBoundaryVolumes.end(); boundary != boundaryEnd; ++boundary)
    {
        mSimulationIsland->RemoveBody(boundary->mpSimulationIslandBody);
        delete boundary->mpSimulationIslandBody;
        boundary->mpSimulationIslandBody = NULL;
        if (mVisualIsland)
        {
            mVisualIsland->RemoveBody(boundary->mpVisualIslandBody);
            delete boundary->mpVisualIslandBody;
            boundary->mpVisualIslandBody = NULL;
        }
    }
    mBoundaryVolumes.clear();
    mGamePlayVolumes.clear();

    mSimulationIsland.reset();
    mVisualIsland.reset();
}

// 0x82D1EBE0
#line 880
void World::UpdateWorldFromAttributes()
{
    mSimulationIsland->UpdateWorldFromAttributes();
    if (mVisualIsland)
    {
        mVisualIsland->UpdateWorldFromAttributes();
    }
}

/**
  \brief Reloads the skateboard of every entity that has one (its attributes changed).
*/
// 0x82D1EC48
#line 893
void World::ReplaceSkateboards()
{
    Sk8::EntityManager &entityManager = TheSimulation::Get().GetEntityManager();
    for (Sk8::EntityManager::iterator it = entityManager.begin(), itEnd = entityManager.end(); it != itEnd; ++it)
    {
        Sk8::ISkateboard *skateboard = NULL;
        if ((*it)->QueryInterface(&skateboard))
        {
            skateboard->Reload();
        }
    }
}

/**
  \brief Reloads the skeleton of every physical entity (its attributes changed).
*/
// 0x82D1ED50
#line 912
void World::ReplaceSkeletons()
{
    Sk8::EntityManager &entityManager = TheSimulation::Get().GetEntityManager();
    for (Sk8::EntityManager::iterator it = entityManager.begin(), itEnd = entityManager.end(); it != itEnd; ++it)
    {
        IPhysical *physical = NULL;
        if ((*it)->QueryInterface(&physical))
        {
            physical->GetSkeleton()->Reload();
        }
    }
}

#line 929
static cVarBoolRef kEnableUpdate0("Physics", "kEnableUpdate0", "kEnableUpdate0", false, NULL);

/**
  \brief Stage 0: the grind primitives near every skater (only while kEnableUpdate0 is set).
*/
// 0x82D2E5D8
#line 934
void World::Update0PhysicalGatherPrimitives(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    if (kEnableUpdate0)
    {
        GrindData::BoxTestAllSkaters(*mPhysicalCollection, updateMask);
    }
}

/**
  \brief Stage 1 of the physical objects in updateMask: process their input.
*/
// 0x82D2E680
#line 947
void World::Update1PhysicalProcessInput(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    Sk8::PhysicalCollection &physicals = *mPhysicalCollection;
    for (Sk8::PhysicalCollection::iterator it = physicals.begin(), itEnd = physicals.end(); it != itEnd; ++it)
    {
        if ((*it)->GetFlags() & updateMask)
        {
            (*it)->Update1_ProcessInput(physicals);
        }
    }
}

/**
  \brief Stage 2 of the physical objects in updateMask: their system logic.
*/
// 0x82D2E748
#line 967
void World::Update2PhysicalSystemLogic(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    Sk8::PhysicalCollection &physicals = *mPhysicalCollection;
    for (Sk8::PhysicalCollection::iterator it = physicals.begin(), itEnd = physicals.end(); it != itEnd; ++it)
    {
        if ((*it)->GetFlags() & updateMask)
        {
            (*it)->Update2_SystemLogic();
        }
    }
}

/**
  \brief Stage 3 of the physical objects in updateMask: their state.
*/
// 0x82D2E810
#line 987
void World::Update3PhysicalState(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    Sk8::PhysicalCollection &physicals = *mPhysicalCollection;
    for (Sk8::PhysicalCollection::iterator it = physicals.begin(), itEnd = physicals.end(); it != itEnd; ++it)
    {
        if ((*it)->GetFlags() & updateMask)
        {
            (*it)->Update3_State();
        }
    }
}

/**
  \brief Stage 4 of the physical objects in updateMask: adjust after the island step.
*/
// 0x82D2E8D8
#line 1007
void World::Update4PostEngineAdjust(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    Sk8::PhysicalCollection &physicals = *mPhysicalCollection;
    for (Sk8::PhysicalCollection::iterator it = physicals.begin(), itEnd = physicals.end(); it != itEnd; ++it)
    {
        if ((*it)->GetFlags() & updateMask)
        {
            (*it)->Update4_PostEngineAdjust();
        }
    }
}

/**
  \brief Stage 5 of the physical objects in updateMask: their output.
*/
// 0x82D2E9A0
#line 1026
void World::Update5ProcessOutput(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    Sk8::PhysicalCollection &physicals = *mPhysicalCollection;
    for (Sk8::PhysicalCollection::iterator it = physicals.begin(), itEnd = physicals.end(); it != itEnd; ++it)
    {
        if ((*it)->GetFlags() & updateMask)
        {
            (*it)->Update5_ProcessOutput();
        }
    }
}

/**
  \brief Runs the output conditioners of the physical objects in updateMask, with the trick patterns the
         missions activate or deactivate (simulation updates only) and each player's back-end and AI path
         recording flags.
*/
// 0x82D2EA68
#line 1045
void World::UpdateConditioners(Sk8::SimulationFlags updateMask)
{
    PROFILE_FUNCTION();
    PhysOutConditionerExternalInput externalInput;
    for (unsigned int patternIndex = 0; patternIndex < 3; ++patternIndex)
    {
        externalInput.mActivateTrickPatterns[patternIndex] = false;
        externalInput.mDeactivateTrickPatterns[patternIndex] = false;
    }
    externalInput.mIsMultiplierActive = Sk8::BE::MissionBackEndManager::IsScoreMultiplierActive();

    if (updateMask & Sk8::FLAG_Simulation)
    {
        for (unsigned int patternIndex = 0; patternIndex < 3; ++patternIndex)
        {
            const bool activate = Sk8::BE::MissionBackEndManager::PopActivateTrickPattern(patternIndex);
            const bool deactivate = Sk8::BE::MissionBackEndManager::PopDeactivateTrickPattern(patternIndex);
            externalInput.mActivateTrickPatterns[patternIndex] = activate;
            externalInput.mDeactivateTrickPatterns[patternIndex] = deactivate;
            if (activate)
            {
#line 1077
                XCORE_PRINT("Challenge", "PhysicsWorld -  external input says to activate pattern %u\n", patternIndex);
                externalInput.mTrickPatterns[patternIndex] = Sk8::BE::MissionBackEndManager::GetTrickPattern(patternIndex);
            }
            if (deactivate)
            {
#line 1084
                XCORE_PRINT("Challenge", "PhysicsWorld -  external input says to deactivate pattern %u\n", patternIndex);
            }
        }
    }

    Sk8::PhysicalCollection &physicals = *mPhysicalCollection;
    for (Sk8::PhysicalCollection::iterator it = physicals.begin(), itEnd = physicals.end(); it != itEnd; ++it)
    {
        if ((*it)->GetFlags() & updateMask)
        {
            const int playerID = (*it)->GetPlayerID();
            Sk8::BE::PlayersBackEnd *playersBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
            externalInput.mManualsAreConnectors = playersBackEnd->GetManualsAreConnectors(playerID);
            externalInput.mResetSequence = playersBackEnd->PopResetSequence(playerID);
            externalInput.mResetScoring = playersBackEnd->PopResetScoring(playerID);
            externalInput.mIsRecordingAIPath = Sk8::AIPath::ThePathManager::Get().IsRecording();
            externalInput.mResetPathRecording = Sk8::AIPath::ThePathManager::Get().PopStartRecordingRequest(playerID);
            if (externalInput.mIsRecordingAIPath)
            {
                externalInput.mIsCrouching = Sk8::AIPath::ThePathManager::Get().IsActorCrouching(playerID);
            }
            (*it)->UpdateConditioners(externalInput);
        }
    }
}

/**
  \brief Logs the gameplay volume count (at the high sync level) for network synchronization checks.
*/
// 0x82D132B8
#line 1121
void World::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysicsWorld", TableSyncToken::PUSH));
    if (log.GetSyncLevel() == SyncLog::SL_High)
    {
        DoCRC(log, mGamePlayVolumes.size());
        log.AddToken(MakeValueToken(log, "VolumeCount", mGamePlayVolumes.size()));
    }
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

/**
  \brief Watches the physics attributes: the default collection, the physics, wheel, truck and truck drive
         classes (skateboard), and the skeleton classes.
*/
// 0x82D1EE60
#line 1146
World::AttribWatcherTask::AttribWatcherTask(World &world)
    : mPhysicsWorld(world)
    , mChangedSkateboard(false)
    , mChangedSkeleton(false)
    , mChangedPhysics(false)
{
    Sk8::AttribSys &attribSys = TheAttribSys::Get();
    attribSys.AddKeyNotification(Attrib::Gen::physics::ClassKey(), this);
    attribSys.AddKeyNotification(PHYSICS_COLLECTION_DEFAULT, this);
    attribSys.AddKeyNotification(Attrib::Gen::physicswheels::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physicstrucks::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physicstrucks_drives::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physics_skeleton::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physics_skeleton_bones::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physics_skeleton_drives::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physics_skeleton_joints::ClassKey(), this);
    attribSys.AddKeyNotification(Attrib::Gen::physics_hat::ClassKey(), this);
}

// 0x82D1F078
#line 1161
World::AttribWatcherTask::~AttribWatcherTask()
{
    Sk8::AttribSys &attribSys = TheAttribSys::Get();
    attribSys.RemoveKeyNotification(Attrib::Gen::physics::ClassKey(), this);
    attribSys.RemoveKeyNotification(PHYSICS_COLLECTION_DEFAULT, this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physicswheels::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physicstrucks::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physicstrucks_drives::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physics_skeleton::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physics_skeleton_bones::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physics_skeleton_drives::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physics_skeleton_joints::ClassKey(), this);
    attribSys.RemoveKeyNotification(Attrib::Gen::physics_hat::ClassKey(), this);
}

/**
  \brief Applies the attribute changes seen since the last update.
*/
// 0x82D1F280
#line 1178
void World::AttribWatcherTask::Update()
{
    if (mChangedSkateboard)
    {
        mPhysicsWorld.ReplaceSkateboards();
        mChangedSkateboard = false;
    }
    if (mChangedPhysics)
    {
        mPhysicsWorld.UpdateWorldFromAttributes();
        mChangedPhysics = false;
    }
    if (mChangedSkeleton)
    {
        mPhysicsWorld.ReplaceSkeletons();
        mChangedSkeleton = false;
    }
}

/**
  \brief Notes which part of the physics a changed attribute key belongs to.
*/
// 0x82D091C0
#line 1201
void World::AttribWatcherTask::OnAttributeChangedNotify(unsigned __int64 key)
{
    switch (key)
    {
    case PHYSICS_COLLECTION_DEFAULT:
    case 0x46ADD2EEA90CC062ull:     // physicswheels
    case 0xAF781D7B614DAB50ull:     // physicstrucks
    case 0x6599909C97C57A89ull:     // physicstrucks_drives
        mChangedSkateboard = true;
        break;
    case 0x9F862C2EAA016CE5ull:     // physics_skeleton
    case 0xF60DFC082242B489ull:     // physics_skeleton_bones
    case 0xFDF618600D396C3Bull:     // physics_skeleton_drives
    case 0x9CEB4DCE6A213C4Eull:     // physics_skeleton_joints
    case 0x03DF76A47692EFFFull:     // physics_hat
        mChangedSkeleton = true;
        break;
    case 0x04293D0F2ADCFBB4ull:     // physics
        mChangedPhysics = true;
        break;
    default:
        break;
    }
}

/**
  \brief Allocates the batch's line query (128 volumes, 128 results).
*/
// 0x82D2EE80
#line 1233
LineTestBatch::LineTestBatch()
{
    const rw::ResourceDescriptor desc = rw::collision::VolumeLineQuery::GetResourceDescriptor(128, 128);
    mLineQueryResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Allocate(desc);
    mLineQuery = rw::collision::VolumeLineQuery::Initialize(mLineQueryResource, 128, 128);
    mIsSynced = false;
    mState = UNDEFINED;
}

// 0x82D2A7A8
#line 1248
LineTestBatch::~LineTestBatch()
{
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics).Free(mLineQueryResource);
}

/**
  \brief Starts collecting tests: forgets the previous tests and results.
*/
// 0x82D1F330
#line 1257
void LineTestBatch::BeginBatch()
{
    XCORE_ASSERT(mState == READING_RESULTS || mState == UNDEFINED);
    mState = ADDING_TO_BATCH;
    mTests.clear();
    mResults.clear();
    mResultsValid.clear();
    mResultsSurfaceID.clear();
    mSubBatchIndices[0] = 0;
    mNumSubBatches = 0;
}

/**
  \brief Closes the batch and runs its tests: against the island's octree when one is given, else against
         the world's gameplay volumes.
*/
// 0x82D3F6C0
#line 1278
void LineTestBatch::EndBatch(Island *island)
{
    XCORE_ASSERT(mState == ADDING_TO_BATCH);
    mState = WAITING_FOR_SYNC;
    const unsigned int numTests = mTests.size();
    mSubBatchIndices[mNumSubBatches + 1] = numTests;
    if (numTests != 0 && mSubBatchIndices[mNumSubBatches] != numTests)
    {
        ++mNumSubBatches;
    }

    for (unsigned int testIndex = 0; testIndex < mTests.size(); ++testIndex)
    {
#line 1343
        PROFILE_SCOPE_NAMED("Sk8::Physics::LineTestBatch::EndBatch");
        wereJobsRunning = false;
        if (island != NULL)
        {
            OctreeLineQueryBuffer buffer;
            const unsigned int numVolumes = island->OctreeLineQuery(mTests[testIndex].start, mTests[testIndex].end, mTests[testIndex].fatness, true, buffer);
            if (numVolumes == 0)
            {
                mResultsValid.push_back(false);
                mResults.push_back(rw::collision::VolumeLineSegIntersectResult());
                mResultsSurfaceID.push_back(0);
                continue;
            }
            mLineQuery->InitQuery(buffer.GetVolumes(), NULL, numVolumes, mTests[testIndex].start, mTests[testIndex].end, mTests[testIndex].fatness);
        }
        else
        {
            mWorld->LineCollisionTest(mLineQuery, mTests[testIndex].start, mTests[testIndex].end, mTests[testIndex].fatness);
        }

        const rw::collision::VolumeLineSegIntersectResult *hit = mLineQuery->GetNearestIntersection();
        if (hit != NULL)
        {
            mResultsValid.push_back(true);
            mResults.push_back(*hit);
            mResultsSurfaceID.push_back(hit->vRef.volume->GetSurface());
        }
        else
        {
            mResultsValid.push_back(false);
            mResults.push_back(rw::collision::VolumeLineSegIntersectResult());
            mResultsSurfaceID.push_back(0);
        }
    }

#line 1391
    XCORE_ASSERT(kRunLineTestsAsJobs || mTests.size()==mResults.size());
    mIsSynced = false;
}

/**
  \brief Starts a sub batch.
*/
// 0x82D093C0
#line 1492
void LineTestBatch::BeginSubBatch()
{
#line 1497
    XCORE_ASSERT(mState==ADDING_TO_BATCH);
    mState = ADDING_TO_SUBBATCH;
}

// 0x82D09430
#line 1503
void LineTestBatch::EndSubBatch()
{
    XCORE_ASSERT(mState==ADDING_TO_SUBBATCH);
    mState = ADDING_TO_BATCH;
}

/**
  \brief Adds a line test.
  \return  False when the batch is full.
*/
// 0x82D3A060
#line 1513
bool LineTestBatch::AddTest(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float fatness)
{
    XCORE_ASSERT(mState==ADDING_TO_SUBBATCH);
    XCORE_ASSERT(fatness >= 0.0f);
    if (mTests.size() + 1 >= MAX_LINE_TESTS)
    {
        return false;
    }
    mTests.push_back(LineTestEntry(start, end, fatness));
    if (mTests.size() % MAXSUBBATCHES == 0)
    {
        mSubBatchIndices[++mNumSubBatches] = mTests.size();
    }
    return true;
}

/**
  \brief The nearest hit of a test, or NULL.
*/
// 0x82D13480
#line 1538
const rw::collision::VolumeLineSegIntersectResult *LineTestBatch::GetResult(unsigned int index) const
{
    XCORE_ASSERT(mState==READING_RESULTS);
    XCORE_ASSERT(index < mResults.size());
    return mResultsValid[index] ? &mResults[index] : NULL;
}

/**
  \brief The surface ID of a test's hit, 0 without one.
*/
// 0x82D13588
#line 1555
unsigned int LineTestBatch::GetResultSurfaceID(unsigned int index) const
{
    XCORE_ASSERT(mState==READING_RESULTS);
    XCORE_ASSERT(index < mResults.size());
    return mResultsValid[index] ? mResultsSurfaceID[index] : 0;
}

/**
  \brief Waits for the batch's results (they are computed in EndBatch) and opens them for reading.
*/
// 0x82D13690
#line 1572
void LineTestBatch::Sync()
{
    XCORE_ASSERT(mState==WAITING_FOR_SYNC || mState==UNDEFINED || mState==READING_RESULTS);
    mState = READING_RESULTS;
    if (!mIsSynced)
    {
        mIsSynced = true;
        mNumSubBatches = 0;
    }
#line 1611
    XCORE_ASSERT(mTests.size()==mResults.size());
}

/**
  \brief Registers a batch with the world (at most MAXLINETESTBATCHES).
*/
// 0x82D3DC48
#line 1616
void World::RegisterLineTestBatch(LineTestBatch &batch)
{
    XCORE_ASSERT_MSG(mLineTestBatches.size() + 1 < 10, "Trying to register too many batches. Increase the hard limit MAXLINETESTBATCHES (currently=%d)", 10);
    mLineTestBatches.push_back(&batch);
    batch.SetWorld(this);
}

/**
  \brief Unregisters a batch (asserts when it was not registered).
*/
// 0x82D371D8
#line 1626
void World::UnregisterLineTestBatch(const LineTestBatch &batch)
{
    LineTestBatches_t::iterator it = eastl::find(mLineTestBatches.begin(), mLineTestBatches.end(), &batch);
    if (it == mLineTestBatches.end())
    {
#line 1636
        XCORE_ASSERT_MSG(false, "Tried to unregister a LineTestBatch that wasn't registered with the world", &batch);
    }
    else
    {
        mLineTestBatches.erase(it);
    }
}

/**
  \brief Syncs every registered batch.
*/
// 0x82D137C0
#line 1642
void World::WaitOnLineTestBatches()
{
    for (LineTestBatches_t::iterator it = mLineTestBatches.begin(); it != mLineTestBatches.end(); ++it)
    {
        (*it)->Sync();
    }
}

} // namespace Physics
} // namespace Sk8
