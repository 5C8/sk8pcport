// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics island: the game's RenderWare physics world, its online (phantom) octree update, the
/// collision update (optimized multithreaded jobs and normal collisions), the solver jobs, contact spies,
/// world queries, the culling tables and the sync checks.
#include "physicsisland.h"

#include "optimizedcollision_shared.h"
#include "physicsinventory.h"
#include "physicsworld.h"

#include "be/be_game.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physicsdeck.h"
#include "entity/actor.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeleton.h"
#include "physics/skeleton/physicsskeletonbody.h"
#include "render/debugobjects.h"

#include "rw/collision/clusteredmesh.h"
#include "rw/collision/collision_ppq/capsulecapsulequery.h"
#include "rw/collision/collision_ppq/capsulespherequery.h"
#include "rw/collision/collision_ppq/spherespherequery.h"
#include "rw/collision/primitivepairquery.h"
#include "rw/collision/sphere.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/bittable/bittable.h"
#include "rw/physics/contactspymethods.h"
#include "rw/physics/driveframes.h"
#include "rw/physics/drivemethods.h"
#include "rw/physics/inertia.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointmethods.h"
#include "rw/physics/pairset.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "rw/physics/worldworkspace.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"

#include <stdio.h>
#include <utility>

/// The "default" attribute collection key.
#define PHYSICS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/// End of a part list linked through rw::physics::World::m_nextIndex (as rwpworld.cpp).
#define rwpENDOFLIST 0xFFFFFFFFu

/// Most skater assemblies the optimized collision pipeline handles (CollisionJobData::activeAssemblies).
#define MAX_OPTIMIZEDPIPELINE_ASSEMBLIES 14

/// Height debug drawings are lifted by, so they do not flicker against the surface they mark.
static const float kDrawYOffset = 0.00200000009f;

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Debug::Graph, DynamicMemorySingletonTypeTraits<Sk8::Debug::Graph> > TheGraph;
typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > TheJobManager;

/// The result LineCollisionTestCached hands out.
rw::collision::VolumeLineSegIntersectResult gCachedLineResult;

#line 60
static cVarBoolRef kbDebugSphereSkeletonCollisionTest("Camera_Debug", "kbDebugSphereSkeletonCollisionTest", "Draw sphere-skeleton collision", false, NULL);
static cVarBoolRef kDrawContacts("Physics_Debug", "kDrawContacts", "Draw Contacts", false, NULL);
static cVarBoolRef kVisualizeWheelPadding("Physics_Debug", "kVisualizeWheelPadding", "Visualize Wheel Padding", false, NULL);
static cVarBoolRef kDrawContactSpies("Physics_Debug", "kDrawContactSpies", "Draw Contact Spies", false, NULL);
static cVarBoolRef kDrawNormalCollisionIntersections("Physics_Debug", "kDrawNormalCollisionIntersections", "Draw Normal Collision Intersections", false, NULL);
static cVarBoolRef kDrawNumAssemblies("Physics_Debug", "kDrawNumAssemblies", "Draw Number of Assemblies", false, NULL);
static cVarBoolRef kDrawTriangleCache("Physics_Collision", "kDrawTriangleCache", "Draw Triangle Cache", false, NULL);
static cVarBoolRef kDrawNormalOverlaps("Physics_Collision", "kDrawNormalOverlaps", "Draw Normal Overlaps", false, NULL);
static cVarBoolRef kRunCollisionAgain("Physics_Collision", "kRunCollisionAgain", "Run Collision Again", false, NULL);
static cVarFloatRef kConcaveOpacity("Physics_Collision", "kConcaveOpacity", "Concave Opacity", 0.5, 0.0, 1.0, NULL);
static cVarFloatRef kConvexOpacity("Physics_Collision", "kConvexOpacity", "Convex Opacity", 0.5, 0.0, 1.0, NULL);
static cVarIntRef kPreferredAssembly("Physics_Collision", "kPreferredAssembly", "Preferred Assembly", 0, 0, 12, NULL);
static cVarBoolRef kDrawALLCacheOverride("Physics_Collision", "kDrawALLCacheOverride", "Draw ALL Triangles Override", false, NULL);
static cVarBoolRef kDrawPreupdateAssembly("Physics_Collision", "kDrawPreupdateAssembly", "Draw Preupdate Assembly", false, NULL);
static cVarBoolRef kDrawOnlineWorldUpdate("Physics_Collision", "kDrawOnlineWorldUpdate", "Draw Online World Update", false, NULL);
#line 79
static cVarBoolRef kEnableReactionForceAssert("Physics_Collision", "kEnableReactionForceAssert", "Enable Reaction Force Assert", false, NULL);
#line 86
static cVarBoolRef kMultithreadedSolver("Physics_Solver", "kMultithreadedSolver", "Multithreaded Solver", true, NULL);
#line 90
static cVarBoolRef kWriteSolverMetrics("Physics_Solver", "kWriteSolverMetrics", "Write Solver Metrics", false, NULL);
#line 102
static cVarBoolRef kOptimizationGPCollisionPipelineEnabled("Physics_Collision", "kOptimizationGPCollisionPipelineEnabled", "GP Collision Pipeline", true, NULL);
static cVarBoolRef kWriteCollisionMetrics("Physics_Collision", "kWriteCollisionMetrics", "Collision Metrics", false, NULL);
static cVarFloatRef kContactGeneratorVelocityPadding("Physics_Collision", "kContactGeneratorVelocityPadding", "Max Velocity Padding", 0.5, 0.0, 10.0, NULL);
static cVarFloatRef kEdgeCosBendNormalThreshold("Physics_Collision", "kEdgeCosBendNormalThreshold", "Edge Cos Bend Normal Threshold", 0.999f, -1.0, 1.0, NULL);
#line 110
static cVarBoolRef kOptimizeSkaterSkaterCollisions("Physics_Collision", "kOptimizeSkaterSkaterCollisions", "Optimize Skater-Skater Collisions", false, NULL);
static cVarBoolRef kRunCollisionMP("Physics_Collision", "kRunCollisionMP", "Run Collision Multithreaded", true, NULL);
#line 114
static cVarBoolRef kEnableVehiclePedestrianCollisions("AI_LivingWorld_Collision", "kEnableVehiclePedestrianCollisions", "Enable Vehicle-Pedestrian Collisions", true, NULL);
static cVarBoolRef kEnablePedestrianPedestrianCollisions("AI_LivingWorld_Collision", "kEnablePedestrianPedestrianCollisions", "Enable Pedestrian-Pedestrian Collisions", true, NULL);

#line 117
OctreeLineQueryBuffer gOctreeLineQueryBuffer;

/**
  \brief Job entry that prints a formatted line to a file (the solver/collision metrics writer).
  \param param0  The FILE * to write to.
  \param param1  The printf format.
  \param param2  First format argument.
  \param param3  Second format argument.
*/
// 0x82D0A238
#line 119
void DebugPrintBuilderDiskWriterJob(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    fprintf(reinterpret_cast<FILE *>(param0), reinterpret_cast<const char *>(param1), param2, param3);
}

/**
  \brief Creates the island's RenderWare world, culling tables and jobs, and its contact graph channel.
  \param world  The physics world that owns the island.
  \param flags  FLAG_Simulation for the simulation island, FLAG_Visual for the visual one.
*/
// 0x82D480C8
#line 128
Island::Island(World &world, Sk8::SimulationFlags flags)
    : mWorld(world)
    , mFlags(flags)
    , mRWPhysicsWorld(NULL)
    , mAttributes(PHYSICS_COLLECTION_DEFAULT, 0)
    , mNextID(1)
    , mContactHandle(Sk8::Debug::Graph::INVALID_HANDLE)
    , mRootCollisionJob(NULL)
    , mRootSolverJob(NULL)
{
    memset(mMesh, 0, sizeof(mMesh));
    memset(mpVol, 0, sizeof(mpVol));
    mCurRigidBodyState = 0;

    InitWorld();
    InitCullingTable();
    InitPrimitiveCullingTable();
    UpdateWorldFromAttributes();

    const char *channelName;
    const xcore::tRGBA *channelColour;
    if (flags & Sk8::FLAG_Simulation)
    {
        channelName = "Simulation Physics Contacts";
        channelColour = &xcore::tRGBA::kGray;
    }
    else
    {
        channelName = "Visual Physics Contacts";
        channelColour = &xcore::tRGBA::kOrange;
    }
    mContactHandle = TheGraph::Instance().CreateChannel(channelName, *channelColour);
}

/**
  \brief Shuts the island down; the members release the rest.
*/
// 0x82D444F8
#line 156
Island::~Island()
{
    Shutdown();
}

/**
  \brief Updates the RenderWare world without stepping it: bounding boxes, overlaps and the active set.

  With the ghost (online) system the island builds its octree from the collision job's active
  assemblies and pairs them only with the phantoms (FLAG_Simulation), then closes the active set over
  joints and drives; otherwise it runs the RenderWare world update step by step.
*/
// 0x82D372E8
#line 164
void Island::WorldUpdate()
{
    PROFILE_FUNCTION();
    {
#line 171
        PROFILE_SCOPE(QuerySimulationFlags);
        mRWPhysicsWorld->QuerySimulationToSetFlags();
    }

    if (static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME))->GetGhostSystemEnabled())
    {
        if (mFlags & Sk8::FLAG_Simulation)
        {
            BuildOnlineOctree();

            // Pair every active assembly with the phantoms it overlaps (the only static bodies the
            // online octree holds).
            const unsigned int numActiveAssemblies = mCollisionJobData->numActiveAssemblies;
            for (unsigned int activeIndex = 0; activeIndex < numActiveAssemblies; ++activeIndex)
            {
                rw::physics::Assembly *activeAssembly = mCollisionJobData->activeAssemblies[activeIndex];
                for (BodyList::iterator it = mStatic.begin(), itEnd = mStatic.end(); it != itEnd; ++it)
                {
                    Body *body = *it;
                    const rw::physics::Assembly *phantomAssembly = body->GetAssembly();
                    xcore::tRGBA colour = xcore::tRGBA::kWhite;
                    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *phantomBBox = mRWPhysicsWorld->GetAssemblyBBox(*phantomAssembly);

                    if (phantomAssembly->GetGroup() == GR_PHANTOM)
                    {
                        colour = xcore::tRGBA::kYellow;
                        if (mRWPhysicsWorld->m_groupCullingTable->GetBit(GR_PHANTOM, activeAssembly->GetGroup()))
                        {
                            // The phantom does not collide with this group.
                            if (kDrawOnlineWorldUpdate)
                            {
                                Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                                const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &activeBBox = mCollisionJobData->activeAssemblyBBoxes[activeIndex];
                                rw::math::vpu::Vector3 activeCentre = (activeBBox.m_max + activeBBox.m_min) * 0.5f;
                                rw::math::vpu::Vector3 phantomCentre = (phantomBBox->m_max + phantomBBox->m_min) * 0.5f;
                                overlay.DrawLine3D(activeCentre, phantomCentre, 1, xcore::tRGBA::kOrange, 1);
                            }
                            continue;
                        }

#line 222
                        XCORE_ASSERT(mRWPhysicsWorld->m_assemblyHasBBox[phantomAssembly->GetWorldIndex()]);
                        if (phantomBBox->Overlaps(mCollisionJobData->activeAssemblyBBoxes[activeIndex]) &&
                            !body->FilterPhantomCollision(GetBodyFromAssembly(activeAssembly)))
                        {
                            if (kDrawOnlineWorldUpdate)
                            {
                                Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                                colour = xcore::tRGBA::kGreen;
                                xcore::tRGBA flatColour(xcore::tRGBA::kOrange.Red(), xcore::tRGBA::kOrange.Green(), xcore::tRGBA::kOrange.Blue(), 0.3f);
                                overlay.DrawAABox(mCollisionJobData->activeAssemblyBBoxes[activeIndex], (mFlags & Sk8::FLAG_Simulation) ? xcore::tRGBA::kOrange : xcore::tRGBA::kBlack, flatColour, 2000);
                                overlay.DrawAABox(const_cast<AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &>(*phantomBBox), (mFlags & Sk8::FLAG_Simulation) ? xcore::tRGBA::kOrange : xcore::tRGBA::kBlack, flatColour, 2000);
                            }
                            BuildPartOverlaps(phantomAssembly->GetWorldIndex(), activeAssembly->GetWorldIndex());
                        }
                    }

                    if (kDrawOnlineWorldUpdate)
                    {
                        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                        const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &activeBBox = mCollisionJobData->activeAssemblyBBoxes[activeIndex];
                        rw::math::vpu::Vector3 activeCentre = (activeBBox.m_max + activeBBox.m_min) * 0.5f;
                        rw::math::vpu::Vector3 phantomCentre = (phantomBBox->m_max + phantomBBox->m_min) * 0.5f;
                        overlay.DrawLine3D(activeCentre, phantomCentre, 1, colour, 1);
                    }
                }
            }

#line 257
            PROFILE_SCOPE(ActiveSetClosure);
            ActiveSetClosure(mRWPhysicsWorld->m_maxDepth, mRWPhysicsWorld->m_maxPair, mRWPhysicsWorld->m_maxPart);
        }
        else if (mFlags & Sk8::FLAG_Visual)
        {
            BuildOnlineOctree();
#line 268
            PROFILE_SCOPE(ActiveSetClosure);
            ActiveSetClosure(mRWPhysicsWorld->m_maxDepth, mRWPhysicsWorld->m_maxPair, mRWPhysicsWorld->m_maxPart);
        }
    }
    else
    {
        {
#line 279
            PROFILE_SCOPE(RecomputeBBoxesForDirtyParts);
            mRWPhysicsWorld->RecomputeBBoxesForDirtyParts();
        }
        {
#line 284
            PROFILE_SCOPE(RecomputeBBoxesForDirtyAssemblies);
            mRWPhysicsWorld->RecomputeBBoxesForDirtyAssemblies();
        }
        {
#line 289
            PROFILE_SCOPE(RecomputeOverlapsForDirty);
            mRWPhysicsWorld->RecomputeOverlapsForDirty();
        }
        {
#line 294
            PROFILE_SCOPE(ActiveSetClosure);
            mRWPhysicsWorld->ActiveSetClosure(mRWPhysicsWorld->m_maxDepth, mRWPhysicsWorld->m_maxPair, mRWPhysicsWorld->m_maxPart);
        }
#line 299
        PROFILE_SCOPE(ActivateAndFreezeAsNeeded);
        mRWPhysicsWorld->ActivateAndFreezeAsNeeded();
    }
}

/**
  \brief Gives the contact generator every pair of overlapping parts of two different assemblies
         (the game's version of rw::physics::World::BuildPartOverlaps: no culling, no pair set).
  \param assemblyIndex0  World index of the first assembly.
  \param assemblyIndex1  World index of the second assembly.
*/
// 0x82D0A288
#line 307
void Island::BuildPartOverlaps(unsigned int assemblyIndex0, unsigned int assemblyIndex1)
{
#line 309
    XCORE_ASSERT(assemblyIndex0 != assemblyIndex1);
    const unsigned int numParts0 = mRWPhysicsWorld->m_assembly[assemblyIndex0]->GetNumParts();
    const unsigned int numParts1 = mRWPhysicsWorld->m_assembly[assemblyIndex1]->GetNumParts();

    for (unsigned int i = 0; i < numParts0; ++i)
    {
        const unsigned int partIndex0 = mRWPhysicsWorld->GetPartIndex(mRWPhysicsWorld->m_assembly[assemblyIndex0]->Part(i));
        for (unsigned int j = 0; j < numParts1; ++j)
        {
            const unsigned int partIndex1 = mRWPhysicsWorld->GetPartIndex(mRWPhysicsWorld->m_assembly[assemblyIndex1]->Part(j));
            if (mRWPhysicsWorld->m_partBBox[partIndex0].Overlaps(mRWPhysicsWorld->m_partBBox[partIndex1]))
            {
                mRWPhysicsWorld->m_contactGenerator->AddPair(&mRWPhysicsWorld->m_assembly[assemblyIndex0]->Part(i), &mRWPhysicsWorld->m_assembly[assemblyIndex1]->Part(j), 0, 0);
            }
        }
    }
}

/**
  \brief Active set closure over joints and drives only (the game's version of
         rw::physics::World::ActiveSetClosure for the online octree, whose overlap pairs
         BuildPartOverlaps already gave the contact generator).

  Marks the parts reached in each layer done, keeps a part reached after the first layer from
  freezing or puts it on the m_needThaw list, and lists the jointed and driven parts that are not
  static and not yet seen for the next layer.
  \param depthLimit      The number of layers after the active parts.
  \param pairCountLimit  Not used.
  \param bodyCountLimit  Limit on the number of parts handled after the first layer.
*/
// 0x82D0A5B8
#line 336
void Island::ActiveSetClosure(unsigned int depthLimit, unsigned int pairCountLimit, unsigned int bodyCountLimit)
{
    unsigned int partIndex, nextPartIndex;
    unsigned int currentList, nextList;
    unsigned int depth, bodyCount;
    unsigned int otherPartIndex;

    mRWPhysicsWorld->m_done.UnsetAll();
    currentList = mRWPhysicsWorld->m_active;
    bodyCount = 0;
    mRWPhysicsWorld->m_needThaw = rwpENDOFLIST;

    for (depth = 0; depth <= depthLimit && currentList != rwpENDOFLIST; ++depth)
    {
        nextList = rwpENDOFLIST;

        for (partIndex = currentList; partIndex != rwpENDOFLIST; partIndex = nextPartIndex)
        {
            if (++bodyCount > bodyCountLimit && depth > 0)
            {
                return;
            }

            mRWPhysicsWorld->m_done.Set(partIndex);
            nextPartIndex = mRWPhysicsWorld->m_nextIndex[partIndex];

            if (depth > 0)
            {
                if (mRWPhysicsWorld->m_needFreeze[partIndex])
                {
                    mRWPhysicsWorld->m_needFreeze.Unset(partIndex);
                }
                else
                {
                    mRWPhysicsWorld->AddToList(mRWPhysicsWorld->m_needThaw, partIndex);
                }
            }

            // One iterator for both loops (LinkIterator has no default constructor).
            rw::physics::PairSet::LinkIterator it = mRWPhysicsWorld->m_jointPairs->PartLinksEnd();
            for (it = mRWPhysicsWorld->m_jointPairs->PartLinksBegin(partIndex); it != mRWPhysicsWorld->m_jointPairs->PartLinksEnd(); ++it)
            {
                otherPartIndex = it.GetOtherPartIndex();
                if (!mRWPhysicsWorld->m_done[otherPartIndex] && !mRWPhysicsWorld->m_isStatic[otherPartIndex] && !mRWPhysicsWorld->m_seen[otherPartIndex])
                {
                    mRWPhysicsWorld->AddToList(nextList, otherPartIndex);
                    mRWPhysicsWorld->m_seen.Set(otherPartIndex);
                }
            }

            for (it = mRWPhysicsWorld->m_drivePairs->PartLinksBegin(partIndex); it != mRWPhysicsWorld->m_drivePairs->PartLinksEnd(); ++it)
            {
                otherPartIndex = it.GetOtherPartIndex();
                if (!mRWPhysicsWorld->m_done[otherPartIndex] && !mRWPhysicsWorld->m_isStatic[otherPartIndex] && !mRWPhysicsWorld->m_seen[otherPartIndex])
                {
                    mRWPhysicsWorld->AddToList(nextList, otherPartIndex);
                    mRWPhysicsWorld->m_seen.Set(otherPartIndex);
                }
            }
        }

        currentList = nextList;
    }
}

/**
  \brief Builds the octree of the online (ghost) world: the boxes of the collision job's active
         assemblies and their parts, and the phantoms' boxes from their parts' volumes.
*/
// 0x82D2FC70
#line 425
void Island::BuildOnlineOctree()
{
    PROFILE_FUNCTION();
    {
#line 435
        PROFILE_SCOPE(Clear_All);
        mRWPhysicsWorld->m_contactGenerator->ResetPairStack();
    }

    const unsigned int numActiveAssemblies = mCollisionJobData->numActiveAssemblies;
    for (unsigned int activeIndex = 0; activeIndex < numActiveAssemblies; ++activeIndex)
    {
        rw::physics::Assembly *assembly = mCollisionJobData->activeAssemblies[activeIndex];
        if (kDrawOnlineWorldUpdate)
        {
            TheDebugOverlay::Get().DrawAABox(mCollisionJobData->activeAssemblyBBoxes[activeIndex], (mFlags & Sk8::FLAG_Simulation) ? xcore::tRGBA::kBlue : xcore::tRGBA::kCyan, xcore::tRGBA::kTransparent, 1);
        }

        {
#line 454
            PROFILE_SCOPE(Adding_Assembly_Bounding_Boxes);
            const unsigned int worldIndex = assembly->GetWorldIndex();
            if (mRWPhysicsWorld->m_assemblyHasBBox[worldIndex])
            {
                mRWPhysicsWorld->m_assemblyHasBBox.Set(worldIndex);
                mRWPhysicsWorld->m_octree->Update(worldIndex, mCollisionJobData->activeAssemblyBBoxes[activeIndex]);
            }
            else
            {
                mRWPhysicsWorld->m_assemblyHasBBox.Set(worldIndex);
                mRWPhysicsWorld->m_octree->Insert(worldIndex, mCollisionJobData->activeAssemblyBBoxes[activeIndex]);
            }
        }

        {
#line 471
            PROFILE_SCOPE(Adding_Part_Bounding_Boxes);
            for (unsigned int partNum = 0; partNum < assembly->GetNumParts(); ++partNum)
            {
                const unsigned int partIndex = mRWPhysicsWorld->GetPartIndex(assembly->Part(partNum));
                mRWPhysicsWorld->m_partBBox[partIndex] = mCollisionJobData->partBBoxes[activeIndex][partNum];
                mRWPhysicsWorld->m_hasBBox.Set(partIndex);
            }
        }
    }

#line 488
    PROFILE_SCOPE(Adding_Phantom_To_Octree);
    for (BodyList::iterator it = mStatic.begin(), itEnd = mStatic.end(); it != itEnd; ++it)
    {
        rw::physics::Assembly *assembly = (*it)->GetAssembly();
        if (assembly->GetGroup() == GR_PHANTOM)
        {
            // The phantom's box is the union of its parts' volume boxes.
            const unsigned int numParts = assembly->GetNumParts();
            AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> phantomBBox;
            rw::math::vpu::Matrix44Affine tm = assembly->Part(0).GetTransform();
            const unsigned int firstPartIndex = mRWPhysicsWorld->GetPartIndex(assembly->Part(0));
            assembly->Part(0).Volume().GetBBox(&tm, 1, phantomBBox);
            mRWPhysicsWorld->m_partBBox[firstPartIndex] = phantomBBox;
            mRWPhysicsWorld->m_hasBBox.Set(firstPartIndex);

            for (unsigned int partNum = 1; partNum < numParts; ++partNum)
            {
                AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
                tm = assembly->Part(partNum).GetTransform();
                assembly->Part(partNum).Volume().GetBBox(&tm, 1, bbox);
                phantomBBox.Union(bbox);
                const unsigned int partIndex = mRWPhysicsWorld->GetPartIndex(assembly->Part(partNum));
                mRWPhysicsWorld->m_partBBox[partIndex] = bbox;
                mRWPhysicsWorld->m_hasBBox.Set(partIndex);
            }

            TheDebugOverlay::Get().DrawAABox(phantomBBox, (mFlags & Sk8::FLAG_Simulation) ? xcore::tRGBA::kRed : xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, 1);

            const unsigned int worldIndex = assembly->GetWorldIndex();
            if (mRWPhysicsWorld->m_assemblyHasBBox[worldIndex])
            {
                mRWPhysicsWorld->m_assemblyHasBBox.Set(worldIndex);
                mRWPhysicsWorld->m_octree->Update(worldIndex, phantomBBox);
            }
            else
            {
                mRWPhysicsWorld->m_assemblyHasBBox.Set(worldIndex);
                mRWPhysicsWorld->m_octree->Insert(worldIndex, phantomBBox);
            }
        }
    }
}

/**
  \brief Recomputes the overlaps of every dirty assembly that has a bounding box (with the island's
         BuildAssemblyOverlaps), then clears the dirty flags of all parts.
*/
// 0x82D37B78
#line 542
void Island::RecomputeOverlapsForDirty()
{
    rw::BitArray::Iterator it;
    for (it = mRWPhysicsWorld->m_assemblyDirty.Begin(); it.FindOne(mRWPhysicsWorld->m_assemblyDirty.End()); ++it)
    {
        const unsigned int assemblyIndex = mRWPhysicsWorld->m_assemblyDirty.GetIndex(it);
        if (mRWPhysicsWorld->m_assemblyHasBBox[assemblyIndex])
        {
            BuildAssemblyOverlaps(assemblyIndex, *mRWPhysicsWorld->m_octree->GetEntryBBox(assemblyIndex));
        }
    }

    mRWPhysicsWorld->m_dirty.UnsetAll();
}

/**
  \brief Builds the part overlaps of an assembly with the assemblies its box overlaps in the octree
         (those after it, or not dirty), leaving out pairs of a skater assembly and a default-group
         assembly.
  \param assemblyIndex  World index of the assembly.
  \param bbox           Its bounding box.
  \return               Number of overlap pairs generated.
*/
// 0x82D30790
#line 563
unsigned int Island::BuildAssemblyOverlaps(unsigned int assemblyIndex, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
{
    unsigned int numOverlap = 0;

    mRWPhysicsWorld->m_assemblyFound.UnsetAll();
    rw::collision::Octree::BBoxQuery query(mRWPhysicsWorld->m_octree, bbox);

    const unsigned int group = mRWPhysicsWorld->m_assembly[assemblyIndex]->GetGroup();
    const bool isSkater = group == GR_SKATEBOARD || group == GR_SKELETON || group == GR_SKELETON_RAGDOLL ||
                          group == GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY || group == GR_SKELETON_COLLIDE_WITH_WORLD_ONLY;
    const bool isDefault = group == GR_DEFAULT;

#line 585
    PROFILE_SCOPE(OctreeLookup);
    unsigned int otherIndex;
    while (query.GetNext(otherIndex))
    {
        if (otherIndex >= assemblyIndex || !mRWPhysicsWorld->m_assemblyDirty[otherIndex])
        {
            const unsigned int otherGroup = mRWPhysicsWorld->m_assembly[otherIndex]->GetGroup();
            // Shipped bug, kept: the last two tests read this assembly's group, not the other's.
            const bool otherIsSkater = otherGroup == GR_SKATEBOARD || otherGroup == GR_SKELETON || otherGroup == GR_SKELETON_RAGDOLL ||
                                       group == GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY || group == GR_SKELETON_COLLIDE_WITH_WORLD_ONLY;
            if ((!isSkater || otherGroup != GR_DEFAULT) && (!otherIsSkater || !isDefault))
            {
                mRWPhysicsWorld->m_assemblyFound.Set(otherIndex);
            }
        }
    }

#line 611
    PROFILE_SCOPE(BuildPartOverlaps_Loop);
    rw::BitArray::Iterator it;
    for (it = mRWPhysicsWorld->m_assemblyFound.Begin(); it.FindOne(mRWPhysicsWorld->m_assemblyFound.End()); ++it)
    {
        numOverlap += mRWPhysicsWorld->BuildPartOverlaps(assemblyIndex, mRWPhysicsWorld->m_assemblyFound.GetIndex(it));
    }

    return numOverlap;
}

/**
  \brief Steps the island: the solver parameters from the attributes, then per sub-step the collision
         update (optimized pipeline, or world and collision update), the network contacts and the
         solver; then the debug drawings and the contact spy list.
  \param dT  The frame time, split into PhysicsUpdateFrequency sub-steps.
*/
// 0x82D48C40
#line 626
void Island::Step(float dT)
{
    _TakeSolverStateSnapShot();
    _VerifySolverIntegrity();
#line 635
    PROFILE_FUNCTION();

    mRWPhysicsWorld->Simulation().SetMaxIteration(mAttributes.RWMaxIterations());
    rw::collision::SetTriangleEdgeCullingTolerance(mAttributes.TriangleEdgeCullingTolerance());
    const unsigned int numSubSteps = mAttributes.PhysicsUpdateFrequency();
    mRWPhysicsWorld->Simulation().SetTimeStep(dT / static_cast<float>(numSubSteps));
    mRWPhysicsWorld->ContactGenerator().SetMaxLookAheadIterations(mAttributes.MaxLookAheadIterations());
    mRWPhysicsWorld->ContactGenerator().SetMinPadding(mAttributes.SimulationPadding());

    for (unsigned int subStep = 0; subStep < numSubSteps; ++subStep)
    {
        _VerifySolverIntegrity();
        _VerifySolverInputs1_DrivesAndJoints();
        if (kMultithreadedSolver)
        {
            RunMultithreadedSolver1_DrivesAndJoints();
        }

        {
#line 661
            PROFILE_SCOPE(Collision);
            if (kOptimizationGPCollisionPipelineEnabled)
            {
                OptimizedCollisionUpdateMP(kRunCollisionMP);
            }
            else
            {
#line 673
                PROFILE_SCOPE(Step);
                {
#line 675
                    PROFILE_SCOPE(World);
                    WorldUpdate();
                }
                _VerifySolverIntegrity();
                CollisionUpdate();
            }

            _VerifySolverIntegrity();
            if (!mNetworkContacts.empty())
            {
                AddNetworkContacts();
            }
            _VerifySolverIntegrity();
        }

        mContactHandle.Submit(static_cast<float>(mRWPhysicsWorld->Simulation().GetContactCount()));

        {
#line 712
            PROFILE_SCOPE(Simulation);
            _VerifySolverIntegrity();
            _VerifySolverInputs2_Contacts();
            if (kMultithreadedSolver)
            {
                RunMultithreadedSolver2_ContactsAndSolver();
            }
            else
            {
                mRWPhysicsWorld->Simulation().SimulationUpdate();
            }
            _VerifySolverIntegrity();
        }
    }

    if (kDrawContactSpies)
    {
        // Each spied contact: its tm's x axis (red) and normal impulse (white) from its position.
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        for (unsigned int spyIndex = 0; spyIndex < mRWPhysicsWorld->Simulation().GetContactSpyCount(); ++spyIndex)
        {
            const rw::physics::ContactSpy *spy = mRWPhysicsWorld->Simulation().GetContactSpy(spyIndex);
            rw::math::vpu::Matrix44Affine tm = spy->GetFrame();
            overlay.DrawArrow(tm.wAxis, tm.wAxis + tm.xAxis, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
            overlay.DrawArrow(tm.wAxis, tm.wAxis + spy->GetNormalStress(), xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
        }
    }

    if (kDrawNumAssemblies)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2D(500, 500, xcore::tRGBA::kRed, true, "Number of Assemblies: %d", mRWPhysicsWorld->GetAssemblyCount());
    }

    CreateContactSpyList();
}

/**
  \brief Rebuilds the world octree for new world bounds.
  \param bounds  The new bounds.
*/
// 0x82D30AB0
#line 868
void Island::RebuildWorldBBox(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bounds)
{
    PROFILE_FUNCTION();
    mRWPhysicsWorld->RecomputeOctree(bounds);
}

/**
  \brief Changes the island's simulation flags and rebuilds the group culling table for them.
  \param flags  The new flags.
*/
// 0x82D47DD0
#line 876
void Island::ChangeFlags(Sk8::SimulationFlags flags)
{
    mFlags = flags;
    InitCullingTable();
}

/**
  \brief Re-instances the collision parts of an actor's skeleton in the collision job's cache (an
         island running both simulation and visuals only).
  \param actor  The actor.
*/
// 0x82D37CD8
#line 884
void Island::ReinstanceCollisionParts(const Sk8::Actor *actor)
{
    if (mFlags == Sk8::FLAG_Both && actor != NULL)
    {
        const IPhysical *physical = NULL;
        if (actor->QueryInterface(&physical))
        {
            const Skeleton *skeleton = physical->GetSkeleton();
            unsigned int index = 0;
            if (FindAssemblyInCollisionCache(skeleton->GetSkeletonBody()->GetAssembly(), index))
            {
                InstanceAssemblyPartsJobStage(index, mCollisionJobData, mFlags);
            }
        }
    }
}

/**
  \brief Tests a sphere against the collision parts of an actor's skeleton as the collision job
         instanced them (spheres scaled by 1.4, capsules by 1.5), stopping at the first hit.
  \param actor         The actor.
  \param sphereCentre  Centre of the sphere.
  \param sphereRadius  Radius of the sphere.
  \return              Whether the sphere touches a part.
*/
// 0x82D2AED0
#line 908
bool Island::SphereSkeletonCollisionTest(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &sphereCentre, const float sphereRadius) const
{
    bool collided = false;

    const IPhysical *physical = NULL;
    if (actor->QueryInterface(&physical))
    {
        unsigned int index = 0;
        if (FindAssemblyInCollisionCache(physical->GetSkeleton()->GetSkeletonBody()->GetAssembly(), index))
        {
            const CollisionJobAssemblyData &assemblyData = mCollisionJobData->assemblyData[index];
            const unsigned int numPartInstances = assemblyData.numPartInstances;
            for (unsigned int i = 0; i < numPartInstances && !collided; ++i)
            {
                const rw::collision::GPInstance &partInstance = assemblyData.partInstances[i];
                if (partInstance.Type() == rw::collision::GPInstance::SPHERE)
                {
                    const rw::collision::GPSphere &sphere = static_cast<const rw::collision::GPSphere &>(partInstance);
                    const float partRadius = sphere.Fatness() * 1.4f;
                    collided |= collision_ppq::SphereSphereOverlap_Branchless(sphere.Center(), rw::math::vpu::VecFloat(partRadius), sphereCentre, rw::math::vpu::VecFloat(sphereRadius), rw::math::vpu::GetVecFloat_Zero());
                    if (kbDebugSphereSkeletonCollisionTest)
                    {
                        TheDebugOverlay::Get().DrawSphere(sphere.Center(), partRadius, collided ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
                    }
                }
                else if (partInstance.Type() == rw::collision::GPInstance::CAPSULE)
                {
                    const rw::collision::GPCapsule &capsule = static_cast<const rw::collision::GPCapsule &>(partInstance);
                    const float partRadius = capsule.Fatness() * 1.5f;
                    collided |= collision_ppq::CapsuleSphereOverlap_Branchless(capsule.Center(), capsule.Axis(), capsule.HalfHeight(), rw::math::vpu::VecFloat(partRadius), sphereCentre, rw::math::vpu::VecFloat(sphereRadius), rw::math::vpu::GetVecFloat_Zero());
                    if (kbDebugSphereSkeletonCollisionTest)
                    {
                        TheDebugOverlay::Get().DrawCapsule(capsule.Center() + capsule.Axis() * capsule.HalfHeight(), capsule.Center() - capsule.Axis() * capsule.HalfHeight(), partRadius,
                                                           collided ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
                    }
                }
            }
        }
    }

    if (kbDebugSphereSkeletonCollisionTest)
    {
        TheDebugOverlay::Get().DrawSphere(sphereCentre, sphereRadius, collided ? xcore::tRGBA::kOrange : xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
    }

    return collided;
}

/**
  \brief Tests a sphere against an actor's skateboard deck, taken as a capsule along the board's x
         axis (half height DeckMidLength, radius half the DeckWidth of the default deck).
  \param actor         The actor (its position and transform are the board's).
  \param sphereCentre  Centre of the sphere.
  \param sphereRadius  Radius of the sphere.
  \return              Whether the sphere touches the deck.
*/
// 0x82D1F458
#line 996
bool Island::SphereSkateboardCollisionTest(const Sk8::Actor *actor, const rw::math::vpu::Vector3 &sphereCentre, const float sphereRadius) const
{
    const rw::math::vpu::Vector3 boardPos = actor->GetPosition();
    const rw::math::vpu::Vector3 boardAxis = rw::math::vpu::Normalize(actor->GetTransform().xAxis);
    const Attrib::Gen::physicsdeck &deck = *SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> >::Get().physicsdeck_default;
    return collision_ppq::CapsuleSphereOverlap_Branchless(boardPos, boardAxis, rw::math::vpu::VecFloat(deck.DeckMidLength()), rw::math::vpu::VecFloat(deck.DeckWidth() * 0.5f),
                                                          sphereCentre, rw::math::vpu::VecFloat(sphereRadius), rw::math::vpu::GetVecFloat_Zero());
}

#line 1013
static cVarBoolRef kDoLineQueryLengthTest("Physics_ATEST", "kDoLineQueryLengthTest", "Do Line Query Length Test", true, NULL);

/**
  \brief Collects the enabled part volumes (and their transforms) of the default-group assemblies
         (and the vehicles, when asked) whose octree boxes a line touches.
  \param pt1              Start of the line.
  \param pt2              End of the line.
  \param fatness          Radius of the fat line.
  \param includeVehicles  Also take GR_LW_VEHICLE_SKATER assemblies.
  \param buffer           Receives the volumes and transforms.
  \return                 Number of volumes collected (0 for a zero-length line when
                          kDoLineQueryLengthTest is set).
*/
// 0x82D30B38
#line 1015
unsigned int Island::OctreeLineQuery(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness, bool includeVehicles, OctreeLineQueryBuffer &buffer) const
{
    PROFILE_FUNCTION();

    if (kDoLineQueryLengthTest)
    {
        if (rw::math::vpu::IsSimilar(pt1, pt2, rw::math::vpu::VecFloat(rw::math::fpu::SMALL_FLOAT)))
        {
            return 0;
        }
    }
    else
    {
#line 1029
        XCORE_ASSERT_MSG(!rw::math::vpu::IsSimilar(pt1, pt2, rw::math::vpu::VecFloat(rw::math::fpu::SMALL_FLOAT)), "Line query is of zero length.");
    }

    rw::collision::Octree::LineQuery query(mRWPhysicsWorld->m_octree, pt1, pt2, fatness);
    rw::BitArray &found = mRWPhysicsWorld->m_assemblyFound;
    unsigned int numVolumes = 0;
    unsigned int assemblyIndex = 0;
    const int vehicleGrp = includeVehicles ? GR_LW_VEHICLE_SKATER : GR_DEFAULT;

    found.UnsetAll();
    while (query.GetNext(assemblyIndex))
    {
        found.Set(assemblyIndex);
    }

    rw::BitArray::Iterator it;
    for (it = found.Begin(); it.FindOne(found.End()); ++it)
    {
        const rw::physics::Assembly *assembly = mRWPhysicsWorld->m_assembly[found.GetIndex(it)];
        if (assembly->GetGroup() == GR_DEFAULT || assembly->GetGroup() == vehicleGrp)
        {
            for (unsigned int partNum = 0; partNum < assembly->GetNumParts(); ++partNum)
            {
                const rw::physics::Part &part = assembly->Part(partNum);
                const rw::collision::Volume *volume = &part.Volume();
                if (volume->IsEnabled())
                {
                    if (numVolumes >= OctreeLineQueryBuffer::GetCapacity())
                    {
#line 1072
                        XCORE_ASSERT_MSG(false, "Ran out of volume test buffer while doing line test");
                        return numVolumes;
                    }
                    buffer.GetVolumes()[numVolumes] = volume;
                    buffer.GetTransforms()[numVolumes] = part.GetTransform();
                    ++numVolumes;
                }
            }
        }
    }

    return numVolumes;
}

/**
  \brief Collects into gOctreeLineQueryBuffer the enabled part volumes (and their transforms) of the
         default-group assemblies (and the vehicles, when asked) whose octree boxes overlap a box.
  \param bbox             The box.
  \param includeVehicles  Also take GR_LW_VEHICLE_SKATER assemblies.
  \return                 Number of volumes collected.
*/
// 0x82D0AC50
#line 1088
unsigned int Island::OctreeBBoxQuery(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, bool includeVehicles) const
{
    rw::collision::Octree::BBoxQuery query(mRWPhysicsWorld->m_octree, bbox);
    unsigned int numVolumes = 0;
    rw::BitArray &found = mRWPhysicsWorld->m_assemblyFound;
    unsigned int assemblyIndex = 0;
    const int vehicleGrp = includeVehicles ? GR_LW_VEHICLE_SKATER : GR_DEFAULT;

    found.UnsetAll();
    while (query.GetNext(assemblyIndex))
    {
        found.Set(assemblyIndex);
    }

    rw::BitArray::Iterator it;
    for (it = found.Begin(); it.FindOne(found.End()); ++it)
    {
        assemblyIndex = found.GetIndex(it);
        const rw::physics::Assembly *assembly = mRWPhysicsWorld->m_assembly[assemblyIndex];
        if (assembly->GetGroup() == GR_DEFAULT || assembly->GetGroup() == vehicleGrp)
        {
            for (unsigned int partNum = 0; partNum < assembly->GetNumParts(); ++partNum)
            {
                const rw::physics::Part &part = assembly->Part(partNum);
                const rw::collision::Volume *volume = &part.Volume();
                if (volume->IsEnabled())
                {
                    if (numVolumes >= OctreeLineQueryBuffer::GetCapacity())
                    {
#line 1132
                        XCORE_ASSERT_MSG(false, "Ran out of volume test buffer while doing line test");
                        return numVolumes;
                    }
                    gOctreeLineQueryBuffer.GetVolumes()[numVolumes] = volume;
                    gOctreeLineQueryBuffer.GetTransforms()[numVolumes] = part.GetTransform();
                    ++numVolumes;
                }
            }
        }
    }

    return numVolumes;
}

/**
  \brief Nearest intersection of a fat line with the octree volumes, through gOctreeLineQueryBuffer and
         the world's line query.
*/
// 0x82D37DA0
#line 1148
rw::collision::VolumeLineSegIntersectResult *Island::LineCollisionTestOctree(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness, bool includeVehicles) const
{
    return LineCollisionTestOctree(pt1, pt2, fatness, includeVehicles, gOctreeLineQueryBuffer, mWorld.GetLineQuery());
}

/**
  \brief Nearest intersection of a fat line with the octree volumes.
  \param pt1              Start of the line.
  \param pt2              End of the line.
  \param fatness          Radius of the fat line.
  \param includeVehicles  Also test the vehicles.
  \param buffer           Scratch buffer for the volumes found.
  \param lineQuery        The line query to run.
  \return                 The nearest intersection, or NULL.
*/
// 0x82D31050
#line 1155
rw::collision::VolumeLineSegIntersectResult *Island::LineCollisionTestOctree(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness, bool includeVehicles, OctreeLineQueryBuffer &buffer, rw::collision::VolumeLineQuery *lineQuery) const
{
    PROFILE_FUNCTION();
    const unsigned int numVolumes = OctreeLineQuery(pt1, pt2, fatness, includeVehicles, buffer);
    if (numVolumes == 0)
    {
        return NULL;
    }

    lineQuery->InitQuery(buffer.GetVolumes(), buffer.GetTransformsPtrArray(), numVolumes, pt1, pt2, fatness);
    return lineQuery->GetNearestIntersection();
}

/**
  \brief All intersections of a thin line with the octree volumes.
  \param pt1              Start of the line.
  \param pt2              End of the line.
  \param resultsBuf       Receives the intersections.
  \param maxResults       Size of resultsBuf.
  \param includeVehicles  Also test the vehicles.
  \return                 Number of intersections written.
*/
// 0x82D311B8
#line 1172
unsigned int Island::LineCollisionTestOctreeComprehensive(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, rw::collision::VolumeLineSegIntersectResult *resultsBuf, unsigned int maxResults, bool includeVehicles) const
{
    PROFILE_FUNCTION();
    const unsigned int numVolumes = OctreeLineQuery(pt1, pt2, 0.0f, includeVehicles, gOctreeLineQueryBuffer);
    if (numVolumes == 0)
    {
        return 0;
    }

    unsigned int numResults = 0;
    mWorld.GetLineQuery()->InitQuery(gOctreeLineQueryBuffer.GetVolumes(), gOctreeLineQueryBuffer.GetTransformsPtrArray(), numVolumes, pt1, pt2, 0.0f);
    while (!mWorld.GetLineQuery()->Finished())
    {
        const unsigned int numIntersections = mWorld.GetLineQuery()->GetAllIntersections();
        const rw::collision::VolumeLineSegIntersectResult *intersections = mWorld.GetLineQuery()->GetIntersectionResultsBuffer();
        for (unsigned int i = 0; i < numIntersections; ++i)
        {
            if (numResults >= maxResults)
            {
                return numResults;
            }
            resultsBuf[numResults++] = intersections[i];
        }
    }

    return numResults;
}

/**
  \brief Collects the octree volumes a box overlaps (up to the results' capacity) into a vector.
  \param bboxtoworldresults  Receives the volumes, at its front.
  \param bbox                The box.
  \param includeVehicles     Also take the vehicles.
*/
// 0x82D3FF30
#line 1207
void Island::BBoxWorldTestOctree(eastl::vector<rw::collision::Volume const *,eastl::allocator> &bboxtoworldresults, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, bool includeVehicles) const
{
    PROFILE_FUNCTION();
    unsigned int numVolumes = OctreeBBoxQuery(bbox, includeVehicles);
    if (numVolumes != 0)
    {
        if (bboxtoworldresults.capacity() < numVolumes)
        {
            numVolumes = bboxtoworldresults.capacity();
        }
        bboxtoworldresults.insert(bboxtoworldresults.begin(), gOctreeLineQueryBuffer.GetVolumes(), gOctreeLineQueryBuffer.GetVolumes() + numVolumes);
    }
}

/**
  \brief Nearest intersection of a line with the world's gameplay volumes.
*/
// 0x82D13D60
#line 1221
rw::collision::VolumeLineSegIntersectResult *Island::LineCollisionTest(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness) const
{
    return mWorld.LineCollisionTest(pt1, pt2, fatness);
}

/**
  \brief All intersections of a thin line with the world's gameplay volumes.
*/
// 0x82D13D70
#line 1228
unsigned int Island::LineCollisionTestComprehensive(const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, rw::collision::VolumeLineSegIntersectResult *pVolumeBuffer, unsigned int maxBufferMembers) const
{
    return mWorld.LineCollisionTestComprehensive(pt1, pt2, pVolumeBuffer, maxBufferMembers, 0.0f);
}

/**
  \brief The world's ground normal under a landing position.
*/
// 0x82D1F930
#line 1235
rw::math::vpu::Vector3 Island::GetGroundNormal(const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &landingVel, float radius) const
{
    return mWorld.GetGroundNormal(pos, landingVel, radius);
}

/**
  \brief Whether a box touches the world's gameplay volumes.
*/
// 0x82D13D88
#line 1242
bool Island::BBoxWorldTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox) const
{
    return mWorld.BBoxWorldTest(bbox);
}

/**
  \brief Gives the simulation the gravity and freezing energy of the physics attributes.
*/
// 0x82D13D98
#line 1249
void Island::UpdateWorldFromAttributes()
{
    const rw::math::vpu::Vector3 gravity = mAttributes.WorldGravity();
    mRWPhysicsWorld->Simulation().SetGravity(gravity);
    mRWPhysicsWorld->Simulation().SetFreezingEnergy(mAttributes.FreezingEnergy());
}

/**
  \brief Builds the world, the culling tables and the simulation settings again.
*/
// 0x82D47DE0
#line 1261
void Island::Initialize()
{
    mCurRigidBodyState = 0;
    InitWorld();
    InitCullingTable();
    InitPrimitiveCullingTable();
    UpdateWorldFromAttributes();
}

#line 1279
static cVarIntRef kPhysicsSimIslandMaxAssemblies("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxAssemblies", "Max Assemblies", 250, 0, 500, NULL);
static cVarIntRef kPhysicsSimIslandMaxParts("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxParts", "Max Parts", 500, 0, 2000, NULL);
static cVarIntRef kPhysicsSimIslandMaxPairs("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxPairs", "Max Pairs", 4000, 0, 10000, NULL);
static cVarIntRef kPhysicsSimIslandMaxNormalContacts("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxNormalContacts", "Max Normal Contacts", 500, 0, 2000, NULL);
static cVarIntRef kPhysicsSimIslandMaxJoints("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxJoints", "Max Joints", 300, 0, 2000, NULL);
static cVarIntRef kPhysicsSimIslandMaxDrives("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxDrives", "Max Drives", 500, 0, 2000, NULL);
static cVarIntRef kPhysicsSimIslandMaxRigidBodies("Physics_Limits_SimIsland", "kPhysicsSimIslandMaxRigidBodies", "Max Rigid Bodies", 500, 0, 2000, NULL);
#line 1288
static cVarIntRef kPhysicsVizIslandMaxAssemblies("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxAssemblies", "Max Assemblies", 200, 0, 500, NULL);
static cVarIntRef kPhysicsVizIslandMaxParts("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxParts", "Max Parts", 500, 0, 2000, NULL);
static cVarIntRef kPhysicsVizIslandMaxPairs("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxPairs", "Max Pairs", 4000, 0, 10000, NULL);
static cVarIntRef kPhysicsVizIslandMaxNormalContacts("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxNormalContacts", "Max Normal Contacts", 300, 0, 2000, NULL);
static cVarIntRef kPhysicsVizIslandMaxJoints("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxJoints", "Max Joints", 40, 0, 2000, NULL);
static cVarIntRef kPhysicsVizIslandMaxDrives("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxDrives", "Max Drives", 60, 0, 2000, NULL);
static cVarIntRef kPhysicsVizIslandMaxRigidBodies("Physics_Limits_VizIsland", "kPhysicsVizIslandMaxRigidBodies", "Max Rigid Bodies", 500, 0, 2000, NULL);

/**
  \brief Creates the RenderWare world and its workspace with the limits of the island's kind
         (simulation or visual), the dummy static body, and the collision job data.
*/
// 0x82D3FFF8
#line 1296
void Island::InitWorld()
{
    // The contact stack also holds the contacts of the optimized collision update.
    unsigned int maxContacts;
    unsigned int maxAssemblies, maxParts, maxPairs, maxJoints, maxDrives, maxRigidBodies;
    if (mFlags & Sk8::FLAG_Simulation)
    {
        mMaxNormalContacts = kPhysicsSimIslandMaxNormalContacts;
        maxContacts = mMaxNormalContacts + 960;
        maxAssemblies = kPhysicsSimIslandMaxAssemblies;
        maxParts = kPhysicsSimIslandMaxParts;
        maxPairs = kPhysicsSimIslandMaxPairs;
        maxJoints = kPhysicsSimIslandMaxJoints;
        maxDrives = kPhysicsSimIslandMaxDrives;
        maxRigidBodies = kPhysicsSimIslandMaxRigidBodies;
    }
    else
    {
        mMaxNormalContacts = kPhysicsVizIslandMaxNormalContacts;
        maxContacts = mMaxNormalContacts + 160;
        maxAssemblies = kPhysicsVizIslandMaxAssemblies;
        maxParts = kPhysicsVizIslandMaxParts;
        maxPairs = kPhysicsVizIslandMaxPairs;
        maxJoints = kPhysicsVizIslandMaxJoints;
        maxDrives = kPhysicsVizIslandMaxDrives;
        maxRigidBodies = kPhysicsVizIslandMaxRigidBodies;
    }

    mAssemblyToBodyMap.resize(maxAssemblies);

    xcore::Allocator &coreAllocator = TheXAllocator::Get().GetCoreAllocator(kMemCategory_Physics);
    rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);

    const rw::math::vpu::Vector3 extent(10000.0f, 10000.0f, 10000.0f);
    rw::physics::WorldParameters wparam(maxAssemblies, maxParts, maxPairs, maxContacts, maxJoints, 1.0f);
    wparam.extent.m_max = extent;
    wparam.maxDrive = maxDrives;
    wparam.maxRigidBody = maxRigidBodies;
    wparam.contactCachingMode = rw::physics::ContactGenerator::CACHING_NONE;
    wparam.maxQueryStackDepth = 256;
    wparam.maxQueryResults = 1024;
    wparam.extent.m_min = -extent;

    rw::ResourceDescriptor desc6 = rw::physics::World::GetResourceDescriptor(wparam);
    rw::Resource resource3 = resourceAllocator.Allocate(desc6);
    mRWPhysicsWorld = rw::physics::World::Initialize(resource3, wparam);
    rw::ResourceDescriptor desc7 = rw::physics::WorldWorkspace::GetResourceDescriptor(wparam);
    rw::Resource resource4 = resourceAllocator.Allocate(desc7);
    mRWPhysicsWorld->SetWorkspace(rw::physics::WorldWorkspace::Initialize(resource4, wparam));
    mRWPhysicsWorld->Simulation().SetFreezingEnergy(0.00000001f);

    // A disabled sphere for the dummy static body (the rigs attach to it).
    rw::collision::SphereVolume *dummyVolume = rw::collision::SphereVolume::Initialize(resourceAllocator.Allocate(rw::collision::SphereVolume::GetResourceDescriptor(1.0f)), 1.0f);
    dummyVolume->SetEnabled(false);
    mDummyRigBody = PhysicsUtility::CreateStaticBody(dummyVolume, "Dummy");
    mDummyRigBody->PersistOnReset();
    AddBody(mDummyRigBody, rw::physics::STATIC_BODY);

    // MEM_PERM | 0x100, 256-byte aligned (CollisionJobData's arrays are 128-aligned).
    mCollisionJobData = static_cast<CollisionJobData *>(coreAllocator.Alloc(sizeof(CollisionJobData), "mCollisionJobData2", 257, 256, 0));
    mCollisionJobData->world = mRWPhysicsWorld;
    mRWPhysicsWorld->Simulation().SetSpyingMode(rw::physics::SPY_CONTACTS);
}

/**
  \brief Sets the culling bits of a pair of groups both ways.
*/
// 0x82D0B190
#line 1393
static void SetBits(rw::BitTable *bitTable, int i, int j)
{
    bitTable->SetBit(i, j);
    bitTable->SetBit(j, i);
}

/**
  \brief Clears the culling bits of a pair of groups both ways.
*/
// 0x82D0B1D8
#line 1398
static void ClearBits(rw::BitTable *bitTable, int i, int j)
{
    bitTable->ClearBit(i, j);
    bitTable->ClearBit(j, i);
}

/**
  \brief Gets the group culling table of the island's flags from the inventory, building it the first
         time: a set bit culls the pair of collision groups (CollisionGroup).
*/
// 0x82D45608
#line 1407
void Island::InitCullingTable()
{
    char cullingName[256];
    rw::core::stdc::Snprintf(cullingName, sizeof(cullingName), "culling%d", mFlags);
    Util::FastString<60> key(cullingName);

    if (!TheSimulation::Get().GetInventory().FindResource(key, mCullingTable))
    {
        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
        rw::ResourceDescriptor desc8 = rw::BitTable::GetResourceDescriptor(NB_COLLISION_GROUPS, NB_COLLISION_GROUPS);
        rw::Resource resource5 = allocator.Allocate(desc8);
        rw::BitTable *cullingTable = rw::BitTable::Initialize(resource5, NB_COLLISION_GROUPS, NB_COLLISION_GROUPS);

        for (int i = 0; i < NB_COLLISION_GROUPS; ++i)
        {
            for (int j = 0; j < NB_COLLISION_GROUPS; ++j)
            {
                // The world-only groups collide with nothing...
                if (i == GR_SKELETON_COLLIDE_WITH_WORLD_ONLY || i == GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY)
                {
                    SetBits(cullingTable, i, j);
                }
                // ...nor does GR_NO_COLLISION, nor the living world groups...
                if (j == GR_NO_COLLISION || i == GR_NO_COLLISION)
                {
                    cullingTable->SetBit(i, j);
                }
                if (j >= GR_LW_VEHICLE_WORLD || i >= GR_LW_VEHICLE_WORLD)
                {
                    cullingTable->SetBit(i, j);
                }
            }
        }

        // ...but the world (default group).
        ClearBits(cullingTable, GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY, GR_DEFAULT);
        ClearBits(cullingTable, GR_SKELETON_COLLIDE_WITH_WORLD_ONLY, GR_DEFAULT);

        // The camera collides with neither itself nor the skater.
        cullingTable->SetBit(GR_CAMERA, GR_CAMERA);
        SetBits(cullingTable, GR_CAMERA, GR_SKATEBOARD);
        SetBits(cullingTable, GR_CAMERA, GR_SKELETON_RAGDOLL);
        SetBits(cullingTable, GR_CAMERA, GR_SKELETON);
        SetBits(cullingTable, GR_SKATEBOARD, GR_SKELETON);

        // Vehicles hit the skater...
        ClearBits(cullingTable, GR_LW_VEHICLE_SKATER, GR_SKATEBOARD);
        ClearBits(cullingTable, GR_LW_VEHICLE_SKATER, GR_SKELETON_RAGDOLL);
        ClearBits(cullingTable, GR_LW_VEHICLE_SKATER, GR_SKELETON);

        // ...pedestrians the world, the vehicles (when enabled), the skater and one another (when enabled).
        ClearBits(cullingTable, GR_LW_PED_WORLD, GR_DEFAULT);
        if (kEnableVehiclePedestrianCollisions)
        {
            ClearBits(cullingTable, GR_LW_PED_WORLD, GR_LW_VEHICLE_WORLD);
        }
        ClearBits(cullingTable, GR_LW_PED_SKATER, GR_SKATEBOARD);
        ClearBits(cullingTable, GR_LW_PED_SKATER, GR_SKELETON_RAGDOLL);
        ClearBits(cullingTable, GR_LW_PED_SKATER, GR_SKELETON);
        if (kEnablePedestrianPedestrianCollisions)
        {
            cullingTable->ClearBit(GR_LW_PED_SKATER, GR_LW_PED_SKATER);
        }

        // Skaters collide with one another only on an island that runs both simulation and visuals.
        if (mFlags != Sk8::FLAG_Both)
        {
            cullingTable->SetBit(GR_SKATEBOARD, GR_SKATEBOARD);
            cullingTable->SetBit(GR_SKELETON, GR_SKELETON);
            cullingTable->SetBit(GR_SKELETON_RAGDOLL, GR_SKELETON_RAGDOLL);
            SetBits(cullingTable, GR_SKELETON_RAGDOLL, GR_SKELETON);
            SetBits(cullingTable, GR_SKATEBOARD, GR_SKELETON_RAGDOLL);
            SetBits(cullingTable, GR_SKATEBOARD, GR_SKELETON);
        }

        // Phantoms collide only through the online octree (BuildPartOverlaps).
        cullingTable->SetBit(GR_PHANTOM, GR_PHANTOM);
        SetBits(cullingTable, GR_PHANTOM, GR_CAMERA);
        SetBits(cullingTable, GR_PHANTOM, GR_DEFAULT);

        mCullingTable = TheSimulation::Get().GetInventory().AddResource(cullingTable, key);
    }

    mRWPhysicsWorld->SetGroupCullingTable(mCullingTable.Get());
}

/**
  \brief A pair of primitive collision groups to cull.
  \param cullA  The first group.
  \param cullB  The second group.
*/
// 0x82D0B220
#line 1537
PrimitiveCullingInfo::PrimitiveCullingInfo(PrimitiveCollisionGroup cullA, PrimitiveCollisionGroup cullB)
    : CullA(cullA)
    , CullB(cullB)
{
}

/**
  \brief Gets the primitive culling table (PrimitiveCollisionGroup pairs that do not collide) from the
         inventory, building it the first time, and gives it to the contact generator.
*/
// 0x82D46B98
#line 1550
void Island::InitPrimitiveCullingTable()
{
    Util::FastString<60> key("PrimitiveCullingTable");

    if (!TheSimulation::Get().GetInventory().FindResource(key, mPrimCullingTable))
    {
        xcore::xfixed_vector<PrimitiveCullingInfo, 36, 34, 0, false> CullingList;
        CullingList.push_back(PrimitiveCullingInfo(PRIMCOLL_NOTWORLD, PRIMCOLL_WORLD));
        CullingList.push_back(PrimitiveCullingInfo(PRIMCOLL_NOTWORLD, PRIMCOLL_SKATEBOARD_WHEELS));
        CullingList.push_back(PrimitiveCullingInfo(PRIMCOLL_NOTWORLD, PRIMCOLL_TEMPORARY_PIPELINE_INVALID_SURFACE));
        CullingList.push_back(PrimitiveCullingInfo(PRIMCOLL_WORLDONLY, PRIMCOLL_WORLDONLY));
        CullingList.push_back(PrimitiveCullingInfo(PRIMCOLL_NOTWORLD, PRIMCOLL_WORLDONLY));

        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
        rw::ResourceDescriptor desc = rw::BitTable::GetResourceDescriptor(NUM_PRIMCOLL_GROUPS, NUM_PRIMCOLL_GROUPS);
        rw::Resource resource = allocator.Allocate(desc);
        rw::BitTable *cullingTable = rw::BitTable::Initialize(resource, NUM_PRIMCOLL_GROUPS, NUM_PRIMCOLL_GROUPS);
        for (xcore::xfixed_vector<PrimitiveCullingInfo, 36, 34, 0, false>::iterator it = CullingList.begin(); it != CullingList.end(); ++it)
        {
            cullingTable->SetBit(it->CullA, it->CullB);
            cullingTable->SetBit(it->CullB, it->CullA);
        }

        mPrimCullingTable = TheSimulation::Get().GetInventory().AddResource(cullingTable, key);
    }

    mRWPhysicsWorld->ContactGenerator().SetVolumeCullingTable(mPrimCullingTable.Get());
}

/**
  \brief Removes and deletes the dummy body, resets the island (it must be empty then), releases the
         culling tables and shuts the world down.
*/
// 0x82D43870
#line 1586
void Island::Shutdown()
{
    mDummyRigBody->RemoveFromIsland();
    delete mDummyRigBody;
    mDummyRigBody = NULL;

    Reset();
#line 1596
    XCORE_ASSERT(mDynamic.empty());
    XCORE_ASSERT(mStatic.empty());

    ShutdownPrimitiveCullingTable();
    ShutdownCullingTable();
    ShutdownWorld();
}

/**
  \brief Lets go of the primitive culling table.
*/
// 0x82D2B808
#line 1606
void Island::ShutdownPrimitiveCullingTable()
{
    mPrimCullingTable.Reset();
}

/**
  \brief Lets go of the group culling table.
*/
// 0x82D2B880
#line 1613
void Island::ShutdownCullingTable()
{
    mCullingTable.Reset();
}

/**
  \brief Releases and frees the RenderWare world and the collision job data.
*/
// 0x82D1F978
#line 1620
void Island::ShutdownWorld()
{
    mRWPhysicsWorld->Release();
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    allocator.Free(rw::Resource(mRWPhysicsWorld));
    mRWPhysicsWorld = NULL;
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_Physics).Free(mCollisionJobData, 0);
    mCollisionJobData = NULL;
    mAssemblyToBodyMap.clear();
}

/**
  \brief Spies a rigid body's contacts for a game body: its contact spies go to that body's contact
         list (CreateContactSpyList) under the tag.
  \param rigidBody  The rigid body.
  \param body       The game body it belongs to.
  \param tag        Tag of the contacts.
*/
// 0x82D43A20
#line 1643
void Island::RegisterSpyTarget(rw::physics::RigidBody *rigidBody, Body *body, unsigned int tag)
{
    rigidBody->SetSpy(1);
    mRigidBodyTargets[rigidBody] = RigidBodyInfo(body, tag);
}

/**
  \brief Stops spying a rigid body's contacts.
  \param rigidBody  The rigid body.
*/
// 0x82D2B8F8
#line 1651
void Island::RemoveSpyTarget(rw::physics::RigidBody *rigidBody)
{
#line 1655
    XCORE_ASSERT(rigidBody);
    rigidBody->SetSpy(0);
    RigidBodyTargets::iterator iter = mRigidBodyTargets.find(rigidBody);
    if (iter != mRigidBodyTargets.end())
    {
        mRigidBodyTargets.erase(iter);
    }
}

/**
  \brief The contacts of a game body found by the last step (created empty for a new body).
  \param body  The game body.
  \return      Its contact list.
*/
// 0x82D48420
#line 1668
eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &Island::GetCollisions(Body *body)
{
    return mRigidBodyContacts[body];
}

/**
  \brief Rebuilds the contact lists of the spied bodies from the simulation's contact spies: each
         contact goes to the list of each side registered with RegisterSpyTarget (at most 16 per
         body), with the normal and relative velocity seen from that side.
*/
// 0x82D48458
#line 1675
void Island::CreateContactSpyList()
{
    PROFILE_FUNCTION();

    for (RigidBodyContacts::iterator it = mRigidBodyContacts.begin(); it != mRigidBodyContacts.end(); ++it)
    {
        it->second.clear();
    }

    rw::physics::Simulation &simulation = mRWPhysicsWorld->Simulation();
    const unsigned int numSpies = simulation.GetContactSpyCount();
    for (unsigned int spyIndex = 0; spyIndex < numSpies; ++spyIndex)
    {
        rw::physics::ContactSpy *spy = simulation.GetContactSpy(spyIndex);
        rw::physics::RigidBody *rigidBodyA = spy->GetBodyA(&simulation);
        rw::physics::RigidBody *rigidBodyB = spy->GetBodyB(&simulation);
        RigidBodyTargets::iterator itA = mRigidBodyTargets.find(rigidBodyA);
        RigidBodyTargets::iterator itB = mRigidBodyTargets.find(rigidBodyB);

        // A contact between two parts of one body, or of two bodies of one entity, is self colliding.
        Body *pBodyA = NULL;
        Body *pBodyB = NULL;
        Sk8::Entity *ownerA = NULL;
        Sk8::Entity *ownerB = NULL;
        bool sameBody = false;
        if (itA != mRigidBodyTargets.end())
        {
            if (itB != mRigidBodyTargets.end())
            {
                sameBody = itA->second.body == itB->second.body;
            }
            pBodyA = itA->second.body;
            ownerA = pBodyA->GetOwnerEntity();
        }
        if (itB != mRigidBodyTargets.end())
        {
            pBodyB = itB->second.body;
            ownerB = pBodyB->GetOwnerEntity();
        }
        const bool selfColliding = sameBody || ownerA == ownerB;

        // The tag holds the surface of body A in its low half, of body B in its high half.
        if (itA != mRigidBodyTargets.end())
        {
            eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &contacts = mRigidBodyContacts[pBodyA];
            if (contacts.size() < 16)
            {
                contacts.push_back(ContactInfo(spy, itA->second.tag, spy->GetTag() & 0xFFFF, pBodyA, pBodyB,
                                               rigidBodyA->GetVelocity() - rigidBodyB->GetVelocity(), 1.0f, selfColliding, true));
            }
        }
        if (itB != mRigidBodyTargets.end())
        {
            eastl::fixed_vector<ContactInfo,16,1,eastl::allocator> &contacts = mRigidBodyContacts[pBodyB];
            if (contacts.size() < 16)
            {
                contacts.push_back(ContactInfo(spy, itB->second.tag, spy->GetTag() >> 16, pBodyB, pBodyA,
                                               rigidBodyB->GetVelocity() - rigidBodyA->GetVelocity(), -1.0f, selfColliding, false));
            }
        }
    }
}

/**
  \brief Hands every body with contacts its contact list (Body::GetContacts).
*/
// 0x82D1FAA8
#line 1773
void Island::ResolveContactSpyList()
{
    for (RigidBodyContacts::iterator it = mRigidBodyContacts.begin(); it != mRigidBodyContacts.end(); ++it)
    {
        if (!it->second.empty())
        {
            it->first->GetContacts(it->second);
        }
    }
}

/**
  \brief Index of the part of an assembly that a rigid body belongs to.
  \param rb    The rigid body.
  \param asm1  The assembly.
  \return      The part index, or 0xFFFFFFFF if no part has the body.
*/
// 0x82D0B230
#line 1789
unsigned int GetPartIndex(const rw::physics::RigidBody *rb, const rw::physics::Assembly *asm1)
{
    for (unsigned int partIndex = 0; partIndex < asm1->GetNumParts(); ++partIndex)
    {
        if (asm1->Part(partIndex).GetBody() == rb)
        {
            return partIndex;
        }
    }
    return 0xFFFFFFFF;
}

// Adds a value to the log's checksum and logs it under a name (the value is evaluated twice).
#define ISLAND_SYNC_VALUE(log, name, value) \
    DoCRC(log, value); \
    (log).AddToken(MakeValueToken(log, name, value))

/**
  \brief Logs, for each body in mSyncLogMap, the contact generator's pairs that involve its assembly
         (bodies, parts and flags), leaving out the phantom pairs.
*/
// 0x82D3A230
#line 1802
void Island::SyncCheckContactPairs()
{
    rw::physics::ContactGenerator &contactGenerator = mRWPhysicsWorld->ContactGenerator();
    const unsigned int numPairs = contactGenerator.GetPairCount();
    for (SyncLogMap::iterator it = mSyncLogMap.begin(); it != mSyncLogMap.end(); ++it)
    {
        const Body *body = it->first;
        Sk8::SyncLog &actual = *it->second;
        actual.Clear();

        unsigned int contactPairs = 0;
        for (unsigned int pairIndex = 0; pairIndex < numPairs; ++pairIndex)
        {
            const rw::physics::Pair &pair = contactGenerator.Pair(pairIndex);
            const rw::physics::RigidBody *rigidBodyA = pair.GetPartA()->GetBody();
            const rw::physics::RigidBody *rigidBodyB = pair.GetPartB()->GetBody();
            const rw::physics::Assembly *assemblyA = mRWPhysicsWorld->GetAssemblyFromBody(rigidBodyA);
            const rw::physics::Assembly *assemblyB = mRWPhysicsWorld->GetAssemblyFromBody(rigidBodyB);

            // Pairs of a phantom with anything but a GR_PHANTOM_COLLIDE assembly are not synchronized.
            const bool phantomA = assemblyA->GetGroup() == GR_PHANTOM && assemblyB->GetGroup() != GR_PHANTOM_COLLIDE;
            if (!phantomA && (assemblyB->GetGroup() != GR_PHANTOM || assemblyA->GetGroup() == GR_PHANTOM_COLLIDE))
            {
                if (assemblyA == body->GetAssembly() || assemblyB == body->GetAssembly())
                {
                    ++contactPairs;
                    Body *bodyA = GetBodyFromAssembly(assemblyA);
                    Body *bodyB = GetBodyFromAssembly(assemblyB);
                    actual.AddToken(MakeTableToken(actual, "Contact Pair", TableSyncToken::PUSH));
                    ISLAND_SYNC_VALUE(actual, "BodyA Name", bodyA->GetName());
                    ISLAND_SYNC_VALUE(actual, "BodyB Name", bodyB->GetName());
                    ISLAND_SYNC_VALUE(actual, "Part A", GetPartIndex(rigidBodyA, assemblyA));
                    ISLAND_SYNC_VALUE(actual, "Part B", GetPartIndex(rigidBodyB, assemblyB));
                    ISLAND_SYNC_VALUE(actual, "Flags", pair.GetFlags());
                    actual.AddToken(MakeTableToken(actual, NULL, TableSyncToken::POP));
                }
            }
        }

        ISLAND_SYNC_VALUE(actual, "Contact Pair Count", contactPairs);
    }
}

/**
  \brief Logs, for each body in mSyncLogMap, the simulation's contacts that involve its assembly
         (tag, bodies, parts, positions, displacement, friction and restitution).
*/
// 0x82D3AB00
#line 1864
void Island::SyncCheckContacts()
{
    rw::physics::Simulation &sim = mRWPhysicsWorld->Simulation();
    const unsigned int numContacts = sim.GetContactCount();
    for (SyncLogMap::iterator it = mSyncLogMap.begin(); it != mSyncLogMap.end(); ++it)
    {
        const Body *body = it->first;
        Sk8::SyncLog &actual = *it->second;

        unsigned int contacts = 0;
        for (unsigned int contactIndex = 0; contactIndex < numContacts; ++contactIndex)
        {
            const rw::physics::Contact *contact = sim.GetContact(contactIndex);
            const rw::physics::RigidBody *rigidBodyA = contact->GetBodyA(&sim);
            const rw::physics::RigidBody *rigidBodyB = contact->GetBodyB(&sim);
            const rw::physics::Assembly *assemblyA = mRWPhysicsWorld->GetAssemblyFromBody(rigidBodyA);
            const rw::physics::Assembly *assemblyB = mRWPhysicsWorld->GetAssemblyFromBody(rigidBodyB);
            if (assemblyA == body->GetAssembly() || assemblyB == body->GetAssembly())
            {
                ++contacts;
                Body *bodyA = GetBodyFromAssembly(assemblyA);
                Body *bodyB = GetBodyFromAssembly(assemblyB);
#line 1891
                XCORE_ASSERT(bodyA && bodyB);
                actual.AddToken(MakeTableToken(actual, "Contact", TableSyncToken::PUSH));
                // The tag is logged but not checksummed.
                actual.AddToken(MakeValueToken(actual, "Tag", contact->GetTag()));
                ISLAND_SYNC_VALUE(actual, "BodyA Name", bodyA->GetName());
                ISLAND_SYNC_VALUE(actual, "BodyB Name", bodyB->GetName());
                ISLAND_SYNC_VALUE(actual, "Part A", GetPartIndex(rigidBodyA, assemblyA));
                ISLAND_SYNC_VALUE(actual, "Part B", GetPartIndex(rigidBodyB, assemblyB));
                ISLAND_SYNC_VALUE(actual, "PositionOnA", contact->GetPositionOnA());
                ISLAND_SYNC_VALUE(actual, "PositionOnB", contact->GetPositionOnB());
                ISLAND_SYNC_VALUE(actual, "Displacement", contact->GetDisplacement());
                ISLAND_SYNC_VALUE(actual, "DynamicFriction", contact->GetDynamicFriction());
                ISLAND_SYNC_VALUE(actual, "Restitution", contact->GetRestitution());
                actual.AddToken(MakeTableToken(actual, NULL, TableSyncToken::POP));
            }
        }

        ISLAND_SYNC_VALUE(actual, "Contact Count", contacts);
    }
}

/**
  \brief Logs the collision job's cached data of an assembly: its part instances (boxes, padding)
         and ripped triangles.
  \param log       The sync log.
  \param assembly  The assembly.
*/
// 0x82D2B9A0
#line 1921
void Island::SyncCheckCache(Sk8::SyncLog &log, const rw::physics::Assembly *assembly) const
{
    log.AddToken(MakeTableToken(log, "CollisionCache", TableSyncToken::PUSH));

    const CollisionJobAssemblyData *cachedData = NULL;
    const TriangleCache *triangleCache = NULL;
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *bbox = NULL;
    if (FindCachedDataForAssembly(assembly, cachedData, triangleCache, bbox))
    {
        ISLAND_SYNC_VALUE(log, "CollisionJobAssemblyData::numPartInstances", cachedData->numPartInstances);
        ISLAND_SYNC_VALUE(log, "CollisionJobAssemblyData::numTriangleInstances", cachedData->numTriangleInstances);
        ISLAND_SYNC_VALUE(log, "CollisionJobAssemblyData::isOnGround", cachedData->isOnGround);
        ISLAND_SYNC_VALUE(log, "CollisionJobAssemblyData::isSkateboard", cachedData->isSkateboard);
        ISLAND_SYNC_VALUE(log, "AABBox::m_min", bbox->m_min);
        ISLAND_SYNC_VALUE(log, "AABBox::m_max", bbox->m_max);

        for (unsigned int i = 0; i < cachedData->numPartInstances; ++i)
        {
            ISLAND_SYNC_VALUE(log, "PartIndex", i);
            ISLAND_SYNC_VALUE(log, "AABBox::m_min", cachedData->partInstanceBBoxes[i].m_min);
            ISLAND_SYNC_VALUE(log, "AABBox::m_max", cachedData->partInstanceBBoxes[i].m_max);
            ISLAND_SYNC_VALUE(log, "Padding", cachedData->partInstancePadding[i]);
        }

        for (unsigned int i = 0; i < cachedData->numTriangleInstances; ++i)
        {
            ISLAND_SYNC_VALUE(log, "TriIndex", i);
            ISLAND_SYNC_VALUE(log, "Tri::Vertex0", triangleCache->triangleInstances[i].Vertex0());
            ISLAND_SYNC_VALUE(log, "Tri::Vertex1", triangleCache->triangleInstances[i].Vertex1());
            ISLAND_SYNC_VALUE(log, "Tri::Vertex2", triangleCache->triangleInstances[i].Vertex2());
            ISLAND_SYNC_VALUE(log, "Tri::Normal", triangleCache->triangleInstances[i].Normal());
        }
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef ISLAND_SYNC_VALUE

/**
  \brief Body sync check hook (empty in this build).
*/
// 0x82D0B2B0
#line 1964
void Island::SyncCheckBody(const Body *)
{
}

/**
  \brief Appends a body's island sync data to a log (empty in this build).
*/
// 0x82D0B2B8
#line 1973
void Island::AppendSyncLog(const Body *, Sk8::SyncLog &) const
{
}

/**
  \brief Prints the vertices of every group 1 unit of a clustered mesh (debugging).
  \param cm  The clustered mesh.
*/
// 0x82D2C538
#line 1989
void Island::DisplayClusteredMeshIds(rw::collision::ClusteredMesh *cm)
{
    for (unsigned int clusterIndex = 0; clusterIndex < cm->GetNumCluster(); ++clusterIndex)
    {
        for (rw::collision::ClusteredMeshUnit unit(cm, clusterIndex); !unit.AtEnd(); unit.Next())
        {
            if (unit.GetGroupId() == 1)
            {
                for (unsigned int vertexIndex = 0; vertexIndex < unit.GetVertexCount(); ++vertexIndex)
                {
                    XCORE_PRINT("Physics", "triangle %d: (%f, %f, %f)\n", vertexIndex, static_cast<float>(unit.GetVertex(vertexIndex).GetX()), static_cast<float>(unit.GetVertex(vertexIndex).GetY()), static_cast<float>(unit.GetVertex(vertexIndex).GetZ()));
                }
            }
        }
    }
}

/**
  \brief Builds the debug mesh of the triangles with a group id for each part of an assembly (each
         one replaces the previous one in mMesh[0]).
  \param assembly  The assembly.
  \param gID       The group id.
*/
// 0x82D2C7A8
#line 2015
void Island::DisplayClusteredMeshIdsInAssembly(rw::physics::Assembly *assembly, unsigned int gID)
{
    for (unsigned int partIndex = 0; partIndex < assembly->GetNumParts(); ++partIndex)
    {
        mMesh[0] = PhysicsUtility::CreateMeshFromVolume(&assembly->Part(partIndex).Volume(), gID);
    }
}

/**
  \brief Builds the debug meshes of the triangles with a group id in the static bodies.
  \param gID  The group id.
*/
// 0x82D2C898
#line 2026
void Island::DisplayTrianglesIds(unsigned int gID)
{
    for (BodyList::iterator it = mStatic.begin(); it != mStatic.end(); ++it)
    {
        rw::physics::Assembly *assembly = (*it)->GetAssembly();
        if (assembly != NULL)
        {
            DisplayClusteredMeshIdsInAssembly(assembly, gID);
        }
    }
}

/**
  \brief Keeps debug meshes (up to 10) of the octree volumes near a position and draws them: the
         meshes of volumes no longer near are deleted, and a new near volume takes a free slot.
  \param vPos     The position.
  \param fRadius  Half size of the box around it.
*/
// 0x82D40500
#line 2039
void Island::DisplayNearestVolumeToPosition(const rw::math::vpu::Vector4 vPos, const float fRadius)
{
    tBBoxToWorldOctTreeResults sBBoxResults(10);
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox(
        rw::math::vpu::Vector3(vPos.GetX() - fRadius, vPos.GetY() - fRadius, vPos.GetZ() - fRadius),
        rw::math::vpu::Vector3(vPos.GetX() + fRadius, vPos.GetY() + fRadius, vPos.GetZ() + fRadius));
    BBoxWorldTestOctree(sBBoxResults, bbox, false);

    // Drop the meshes of the volumes no longer found.
    for (unsigned int slot = 0; slot < 10; ++slot)
    {
        if (mpVol[slot] != NULL)
        {
            bool found = false;
            for (unsigned int i = 0; i < sBBoxResults.size(); ++i)
            {
                if (sBBoxResults[i] != NULL && mpVol[slot] == sBBoxResults[i])
                {
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                mpVol[slot] = NULL;
                delete mMesh[slot];
                mMesh[slot] = NULL;
            }
        }
    }

    // Give each new volume a free slot. Shipped bug, kept: the slot search checks and takes the
    // result at the slot's index, not the new volume. A mesh of exactly 10 triangles is not kept.
    for (unsigned int i = 0; i < sBBoxResults.size(); ++i)
    {
        if (sBBoxResults[i] == NULL)
        {
            continue;
        }

        bool found = false;
        for (unsigned int slot = 0; slot < 10; ++slot)
        {
            if (mpVol[slot] == sBBoxResults[i])
            {
                found = true;
                break;
            }
        }
        if (found)
        {
            continue;
        }

        for (unsigned int slot = 0; slot < 10; ++slot)
        {
            if (mpVol[slot] == NULL && sBBoxResults[slot] != NULL)
            {
                mMesh[slot] = PhysicsUtility::CreateMeshFromVolume(sBBoxResults[slot]);
                if (mMesh[slot]->GetNumTriangles() != 10)
                {
                    mpVol[slot] = const_cast<rw::collision::Volume *>(sBBoxResults[slot]);
                    break;
                }
                delete mMesh[slot];
                mMesh[slot] = NULL;
            }
        }
    }

    // Meshes past 16-bit indices are not drawn.
    for (unsigned int slot = 0; slot < 10; ++slot)
    {
        if (mMesh[slot] != NULL && mMesh[slot]->GetNumTriangles() * 3 < 0x10000)
        {
            mMesh[slot]->Draw();
        }
    }
}

/**
  \brief Puts a body's assembly into the world and lists the body as static (ID 0) or dynamic (the
         next ID).
  \param obj        The body.
  \param bodyState  STATIC_BODY, or the state of a dynamic body.
*/
// 0x82D3E5C0
#line 2128
void Island::AddBody(Body *obj, rw::physics::BodyState bodyState)
{
    PROFILE_FUNCTION();
    rw::physics::Assembly *assembly = obj->GetAssembly();
    if (assembly)
    {
        mRWPhysicsWorld->InsertAssembly(*obj->GetAssembly(), bodyState);
        obj->SetIsland(this);
        mAssemblyToBodyMap[assembly->GetWorldIndex()] = obj;
    }

    if (bodyState == rw::physics::STATIC_BODY)
    {
        obj->SetID(0);
        mStatic.push_back(obj);
    }
    else
    {
        obj->SetID(mNextID++);
        mDynamic.push_back(obj);
    }
}

/**
  \brief Takes a body of this island out of the world and the body lists.
  \param obj  The body.
*/
// 0x82D40A40
#line 2159
void Island::RemoveBody(Body *obj)
{
#line 2161
    XCORE_ASSERT(obj->GetIsland() == this);
    CleanUpBody(obj);
    mStatic.remove(obj);
    mDynamic.remove(obj);
    obj->SetIsland(NULL);
}

/**
  \brief Takes a body's assembly out of the world: its spy targets and contacts, its slot among the
         collision job's active assemblies and its entry in the assembly to body map.
  \param obj  The body.
*/
// 0x82D3E6A0
#line 2175
void Island::CleanUpBody(Body *obj)
{
    rw::physics::Assembly *assembly = obj->GetAssembly();
    if (assembly != NULL)
    {
        const unsigned int numParts = assembly->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
        {
            RemoveSpyTarget(assembly->Part(partIndex).GetBody());
        }
        mRigidBodyContacts.erase(obj);

        rw::physics::Assembly **activeEnd = mCollisionJobData->activeAssemblies + mCollisionJobData->numActiveAssemblies;
        rw::physics::Assembly **active = eastl::find(mCollisionJobData->activeAssemblies, activeEnd, assembly);
        if (active != activeEnd)
        {
            *active = NULL;
        }

        mAssemblyToBodyMap[obj->GetAssembly()->GetWorldIndex()] = NULL;
        mRWPhysicsWorld->RemoveAssembly(*obj->GetAssembly());
        obj->SetIsland(NULL);
    }
}

/**
  \brief Removes the dynamic bodies that do not persist on reset.
*/
// 0x82D3E940
#line 2217
void Island::Reset()
{
    for (BodyList::iterator it = mDynamic.begin(); it != mDynamic.end();)
    {
        Body &body = **it;
        if (body.IsRemovableOnReset())
        {
            CleanUpBody(&body);
            delete &body;
            it = mDynamic.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Restarts the dynamic body IDs.
*/
// 0x82D0B358
#line 2237
void Island::ResetGame()
{
    mNextID = 1;
}

#line 2246
static cVarBoolRef kDoHackFlipBadPairs("Physics_Contacts", "kDoHackFlipBadPairs", "Flip Bad Pairs", true, NULL);

/**
  \brief The normal (unoptimized) collision update: runs the collision query of every pair the
         contact generator has and adds the contacts to the simulation; a phantom's intersections
         go to its body (Body::OnPhantomCollision) instead.
*/
// 0x82D1FB40
#line 2250
void Island::CollisionUpdate()
{
    rw::physics::ContactGenerator &contactGenerator = mRWPhysicsWorld->ContactGenerator();
    mRWPhysicsWorld->Simulation().ResetContactStack();

    const unsigned int pairCount = contactGenerator.GetPairCount();
    const bool flipBadPairs = kDoHackFlipBadPairs;
    for (unsigned int pairIndex = 0; pairIndex < pairCount; ++pairIndex)
    {
        rw::physics::Pair &pair = contactGenerator.Pair(pairIndex);

        // Static bodies go second.
        if (flipBadPairs && pair.GetPartB()->GetBody()->GetState() == rw::physics::STATIC_BODY)
        {
            pair.SetParts(pair.GetPartB(), pair.GetPartA());
        }

        const rw::physics::Assembly *asm1 = mRWPhysicsWorld->GetAssemblyFromPart(pair.GetPartA());
        const rw::physics::Assembly *asm2 = mRWPhysicsWorld->GetAssemblyFromPart(pair.GetPartB());
#line 2282
        XCORE_ASSERT(asm1 && asm2);
        Body *body1 = GetBodyFromAssembly(asm1);
        Body *body2 = GetBodyFromAssembly(asm2);
#line 2287
        XCORE_ASSERT(body1 && body2);

        const bool phantom1 = asm1->GetGroup() == GR_PHANTOM && asm2->GetGroup() != GR_PHANTOM_COLLIDE;
        const bool phantom2 = asm2->GetGroup() == GR_PHANTOM && asm1->GetGroup() != GR_PHANTOM_COLLIDE;
        if ((!phantom1 || !body1->FilterPhantomCollision(body2)) && (!phantom2 || !body2->FilterPhantomCollision(body1)))
        {
            contactGenerator.PairAggregatesCollisionQuery(&pair);
            const unsigned int numIntersections = contactGenerator.GetNumIntersections();
            rw::collision::PrimitivePairIntersectResult *intersections = contactGenerator.GetIntersectionResultsBuffer();
            if (numIntersections != 0)
            {
                if (phantom1)
                {
                    Body::CollisionInfo info;
                    info.body = body2;
                    info.theirBody = pair.GetPartB()->GetBody();
                    info.ourBody = pair.GetPartA()->GetBody();
                    info.hitCount = numIntersections;
                    info.hits = intersections;
                    body1->OnPhantomCollision(info);
                }
                else if (phantom2)
                {
                    Body::CollisionInfo info;
                    info.body = body1;
                    info.theirBody = pair.GetPartA()->GetBody();
                    info.ourBody = pair.GetPartB()->GetBody();
                    info.hitCount = numIntersections;
                    info.hits = intersections;
                    body2->OnPhantomCollision(info);
                }
                else
                {
                    if (kDrawContacts)
                    {
                        PhysicsUtility::DebugDrawContacts(*contactGenerator.GetIntersectionResultsBuffer(), pair, 1);
                    }
                    if (!AddContactsToSimulation(contactGenerator, intersections, numIntersections, &pair))
                    {
#line 2347
                        XCORE_PRINT("Physics", "Contact buffer full");
                        return;
                    }
                }
            }
        }
    }
}

/**
  \brief Adds the contacts the network reported (AddNetworkContact) to the simulation, each between
         the dummy static body and the reported body, then forgets them.
*/
// 0x82D1FFE0
#line 2356
void Island::AddNetworkContacts()
{
#line 2358
    XCORE_ASSERT(!mNetworkContacts.empty());
    rw::physics::RigidBody *dummy = mDummyRigBody->GetAssembly()->Part(0).GetBody();
    const rw::physics::Material *dummyMat = mDummyRigBody->GetAssembly()->Part(0).GetMaterial();
    rw::physics::Simulation *sim = &mRWPhysicsWorld->Simulation();

    for (NetworkContactList::iterator it = mNetworkContacts.begin(), itend = mNetworkContacts.end(); it != itend; ++it)
    {
        rw::physics::Contact *contact = sim->GetFreeContact();
        if (contact != NULL)
        {
            const rw::physics::Material mat = rw::physics::CombineMaterials(*dummyMat, *mRWPhysicsWorld->GetPartFromBody(it->bodyB)->GetMaterial());
            const rw::math::vpu::Vector3 pos = rw::math::vpu::TransformPoint(it->pt, it->bodyB->GetTransform());
            contact->GenerateFromCollision(dummy, it->bodyB, pos, pos, it->normal, mat.GetStaticFriction(), mat.GetDynamicFriction(), mat.GetRestitution(), 0);
        }
        else
        {
#line 2381
            XCORE_ASSERT_MSG(false, "*** Ran out of physics contacts. Game likey to go out of sync! ***\n");
        }
    }

    mNetworkContacts.clear();
}

/**
  \brief Queues a contact the network reported, added to the simulation by the next step.
  \param rbB     The body touched.
  \param pt      The contact point, in the body's space.
  \param normal  The contact normal.
*/
// 0x82D3EA10
#line 2390
void Island::AddNetworkContact(rw::physics::RigidBody *rbB, const rw::math::vpu::Vector3 &pt, const rw::math::vpu::Vector3 &normal)
{
    mNetworkContacts.resize(mNetworkContacts.size() + 1);
    NetworkContact &contact = mNetworkContacts.back();
    contact.bodyB = rbB;
    contact.pt = pt;
    contact.normal = normal;
}

/**
  \brief Adds a pair's intersections to the simulation as contacts with the pair's combined material;
         the tag holds the surface of the first volume of the first intersection in its low half,
         of the second in its high half.
  \param cGen       The contact generator.
  \param ppir       The intersections.
  \param ppirCount  Their number.
  \param pair       The pair.
  \return           false when the contact stack is full.
*/
// 0x82D0B368
#line 2405
bool Island::AddContactsToSimulation(rw::physics::ContactGenerator &cGen, rw::collision::PrimitivePairIntersectResult *ppir, unsigned int ppirCount, rw::physics::Pair *pair)
{
    const rw::physics::RigidBody *bodyB = pair->GetPartB()->GetBody();
    const rw::physics::RigidBody *bodyA = pair->GetPartA()->GetBody();
    const rw::physics::Material mat = rw::physics::CombineMaterials(pair->GetPartA()->Material(), pair->GetPartB()->Material());
    const unsigned int tag = (ppir->v2->GetSurface() << 16) | (ppir->v1->GetSurface() & 0xFFFF);
    for (unsigned int i = 0; i < ppirCount; ++i, ++ppir)
    {
        if (!cGen.AddIntersectionToSimulation(ppir, bodyA, bodyB, mat, tag))
        {
            return false;
        }
    }
    return true;
}

/**
  \brief Finds an assembly among the collision job's active assemblies.
  \param assembly  The assembly.
  \param index     Receives its index there.
  \return          Whether it is active.
*/
// 0x82D206C0
#line 2435
bool Island::FindAssemblyInCollisionCache(const rw::physics::Assembly *assembly, unsigned int &index) const
{
    rw::physics::Assembly **activeBegin = mCollisionJobData->activeAssemblies;
    rw::physics::Assembly **activeEnd = activeBegin + mCollisionJobData->numActiveAssemblies;
    rw::physics::Assembly **active = eastl::find(activeBegin, activeEnd, assembly);
    if (active == activeEnd)
    {
        return false;
    }
    index = active - activeBegin;
    return true;
}

/**
  \brief Finds the collision job's cached data of an assembly: its assembly data, triangle cache and
         bounding box (all NULL when it is not active).
  \return  Whether the assembly is active.
*/
// 0x82D20738
#line 2454
bool Island::FindCachedDataForAssembly(const rw::physics::Assembly *assembly, const CollisionJobAssemblyData *&data, const TriangleCache *&triangleCache, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *&bbox) const
{
    rw::physics::Assembly **activeBegin = mCollisionJobData->activeAssemblies;
    rw::physics::Assembly **activeEnd = activeBegin + mCollisionJobData->numActiveAssemblies;
    rw::physics::Assembly **active = eastl::find(activeBegin, activeEnd, assembly);
    if (active == activeEnd)
    {
        data = NULL;
        triangleCache = NULL;
        bbox = NULL;
        return false;
    }

    const unsigned int index = active - activeBegin;
    data = &mCollisionJobData->assemblyData[index];
    bbox = &mCollisionJobData->activeAssemblyBBoxes[index];
    triangleCache = &mCollisionJobData->triangleCache[index];
    return true;
}

/**
  \brief Takes an assembly out of the collision job's active assemblies (its slot becomes NULL).
*/
// 0x82D13ED8
#line 2479
void Island::RemoveCachedDataForAssembly(const rw::physics::Assembly *assembly)
{
    rw::physics::Assembly **activeEnd = mCollisionJobData->activeAssemblies + mCollisionJobData->numActiveAssemblies;
    rw::physics::Assembly **active = eastl::find(mCollisionJobData->activeAssemblies, activeEnd, assembly);
    if (active != activeEnd)
    {
        *active = NULL;
    }
}

/**
  \brief Draws an assembly's bounding box in its group's colours.
  \param rwWorld   The world.
  \param assembly  The assembly.
*/
// 0x82D20828
#line 2495
static void DebugDrawAssemblyBBox(rw::physics::World *rwWorld, const rw::physics::Assembly *assembly)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    xcore::tRGBA wireColour;
    xcore::tRGBA flatColour = xcore::tRGBA::kTransparent;
    switch (assembly->GetGroup())
    {
    case GR_DEFAULT:
        wireColour = xcore::tRGBA::kBlue;
        break;
    case GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY:
    case GR_SKELETON_COLLIDE_WITH_WORLD_ONLY:
        wireColour = xcore::tRGBA::kWhite;
        flatColour = xcore::tRGBA(1.0f, 1.0f, 0.5f, 0.1f);
        break;
    case GR_SKATEBOARD:
        wireColour = xcore::tRGBA::kPurple;
        flatColour = xcore::tRGBA(0.8f, 0.4f, 0.9f, 0.1f);
        break;
    case GR_SKELETON:
        wireColour = xcore::tRGBA::kRed;
        flatColour = xcore::tRGBA(0.9f, 0.8f, 0.8f, 0.1f);
        break;
    case GR_LW_VEHICLE_SKATER:
        wireColour = xcore::tRGBA::kGreen;
        flatColour = xcore::tRGBA(0.3f, 0.9f, 0.5f, 0.1f);
        break;
    case GR_LW_PED_SKATER:
        wireColour = xcore::tRGBA::kOrange;
        flatColour = xcore::tRGBA(0.9f, 0.5f, 0.5f, 0.1f);
        break;
    default:
        wireColour = xcore::tRGBA::kGray;
        break;
    }
    overlay.DrawAABox(const_cast<AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &>(*rwWorld->GetAssemblyBBox(*assembly)), wireColour, flatColour, 1);
}

/**
  \brief Whether a collision group is one of the skater's (skateboard or skeleton).
*/
static inline bool IsSkaterGroup(unsigned int group)
{
    return group == GR_SKATEBOARD || group == GR_SKELETON || group == GR_SKELETON_RAGDOLL ||
           group == GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY || group == GR_SKELETON_COLLIDE_WITH_WORLD_ONLY;
}

/**
  \brief The normal collisions of the optimized update: every contact generator pair the collision
         jobs do not handle (not a skater part against the static world, nor two skaters when
         kOptimizeSkaterSkaterCollisions is set) and the volume culling table lets through. Two
         capsules are tested directly; phantom pairs go to the phantom body; the rest become
         contacts, up to mMaxNormalContacts.
*/
// 0x82D314D0
#line 2554
void Island::HandleNormalCollisions()
{
    PROFILE_FUNCTION();
    const rw::BitTable *volumeCullingTable = mRWPhysicsWorld->ContactGenerator().GetVolumeCullingTable();
    rw::physics::ContactGenerator &cGen = mRWPhysicsWorld->ContactGenerator();
    unsigned int numContactsAdded = 0;

    const unsigned int paircount = cGen.GetPairCount();
    for (unsigned int i = 0; i < paircount; ++i)
    {
        rw::physics::Pair &pair = cGen.Pair(i);
        rw::physics::Part *partA = pair.GetPartA();
        rw::physics::Part *partB = pair.GetPartB();
        const rw::physics::Assembly *assemblyA = mRWPhysicsWorld->GetAssemblyFromPart(partA);
        const rw::physics::Assembly *assemblyB = mRWPhysicsWorld->GetAssemblyFromPart(partB);
        const unsigned int groupA = assemblyA->GetGroup();
        const rw::physics::RigidBody *rigidBodyB = partB->GetBody();
        const unsigned int groupB = assemblyB->GetGroup();

        // A skater part against the static world is the collision jobs' work.
        const bool skaterA = IsSkaterGroup(groupA);
        const bool staticWorldB = (rigidBodyB->GetState() & rw::physics::STATIC_BODY) && groupB == GR_DEFAULT;
        if (skaterA && staticWorldB)
        {
            continue;
        }
        const rw::physics::RigidBody *rigidBodyA = partA->GetBody();
        const bool skaterB = IsSkaterGroup(groupB);
        const bool staticWorldA = (rigidBodyA->GetState() & rw::physics::STATIC_BODY) && groupA == GR_DEFAULT;
        if ((skaterB && staticWorldA) || (kOptimizeSkaterSkaterCollisions && skaterA && skaterB))
        {
            continue;
        }

        Body *body1 = GetBodyFromAssembly(assemblyA);
        Body *body2 = GetBodyFromAssembly(assemblyB);
#line 2618
        XCORE_ASSERT(body1 && body2);
        const bool phantom1 = groupA == GR_PHANTOM && groupB != GR_PHANTOM_COLLIDE;
        const bool phantom2 = groupB == GR_PHANTOM && groupA != GR_PHANTOM_COLLIDE;

        if (volumeCullingTable->GetBit(partA->GetVolume()->GetGroup(), partB->GetVolume()->GetGroup()))
        {
            continue;
        }

        if (kDrawNormalOverlaps)
        {
            DebugDrawAssemblyBBox(mRWPhysicsWorld, assemblyA);
            DebugDrawAssemblyBBox(mRWPhysicsWorld, assemblyB);
        }

        unsigned int numIntersections;
        rw::collision::PrimitivePairIntersectResult *intersections;
        rw::collision::PrimitivePairIntersectResult ppirCapsuleCapsule;
        if (partA->Volume().GetType() == rw::collision::VOLUMETYPECAPSULE && partB->Volume().GetType() == rw::collision::VOLUMETYPECAPSULE)
        {
            // Two capsules: their closest points, without the general collision query.
            const rw::collision::Volume *volumeA = &partA->Volume();
            const rw::collision::Volume *volumeB = &partB->Volume();
            rw::math::vpu::Matrix44Affine transformA = partA->GetTransform();
            rw::math::vpu::Matrix44Affine transformB = partB->GetTransform();
            rw::collision::GPInstance instanceA;
            rw::collision::GPInstance instanceB;
            volumeA->CreateGPInstance(instanceA, &transformA);
            volumeB->CreateGPInstance(instanceB, &transformB);
            const rw::math::vpu::VecFloat padding = rw::physics::ComputePadding(partA->GetBody(), partB->GetBody(), volumeA, volumeB, cGen.GetMinPadding());

            ppirCapsuleCapsule.v1 = volumeA;
            ppirCapsuleCapsule.v2 = volumeB;
            rw::math::vpu::VecFloat distance;
            rw::math::vpu::MaskScalar usePoint0;
            rw::math::vpu::MaskScalar usePoint1;
            const rw::collision::GPCapsule &capsuleA = static_cast<const rw::collision::GPCapsule &>(instanceA);
            const rw::collision::GPCapsule &capsuleB = static_cast<const rw::collision::GPCapsule &>(instanceB);
            collision_ppq::CapsuleCapsuleQuery_Branchless(capsuleA.Center(), capsuleA.Axis(), capsuleA.HalfHeight(), rw::math::vpu::VecFloat(capsuleA.Fatness()),
                                                          capsuleB.Center(), capsuleB.Axis(), capsuleB.HalfHeight(), rw::math::vpu::VecFloat(capsuleB.Fatness()),
                                                          padding, rw::math::vpu::VecFloat(0.000001f), ppirCapsuleCapsule.normal, distance,
                                                          ppirCapsuleCapsule.pointsOn1[0], ppirCapsuleCapsule.pointsOn1[1], ppirCapsuleCapsule.pointsOn2[0], ppirCapsuleCapsule.pointsOn2[1],
                                                          usePoint0, usePoint1);
            ppirCapsuleCapsule.distance = distance.GetFloat();

            intersections = &ppirCapsuleCapsule;
            if (usePoint0.GetBool() && usePoint1.GetBool())
            {
                numIntersections = 1;
                ppirCapsuleCapsule.numPoints = 2;
            }
            else if (usePoint0.GetBool() || usePoint1.GetBool())
            {
                numIntersections = 1;
                ppirCapsuleCapsule.numPoints = 1;
            }
            else
            {
                ppirCapsuleCapsule.numPoints = 0;
                numIntersections = 0;
            }
        }
        else
        {
            cGen.PairAggregatesCollisionQuery(&pair);
            numIntersections = cGen.GetNumIntersections();
            intersections = cGen.GetIntersectionResultsBuffer();
        }

        if (numIntersections == 0)
        {
            continue;
        }

        if (phantom1)
        {
            Body::CollisionInfo info;
            info.body = body2;
            info.theirBody = rigidBodyB;
            info.ourBody = rigidBodyA;
            info.hitCount = numIntersections;
            info.hits = intersections;
            body1->OnPhantomCollision(info);
        }
        else if (phantom2)
        {
            Body::CollisionInfo info;
            info.body = body1;
            info.theirBody = rigidBodyA;
            info.ourBody = rigidBodyB;
            info.hitCount = numIntersections;
            info.hits = intersections;
            body2->OnPhantomCollision(info);
        }
        else if (numContactsAdded < mMaxNormalContacts)
        {
            if (kDrawNormalCollisionIntersections)
            {
                // Each point pair (red on the first volume, yellow on the second) and the normal,
                // red when the points are apart along it, orange when nearly touching, green
                // when overlapping.
                xcore::tRGBA normalColour;
                for (unsigned int point = 0; point < intersections->numPoints; ++point)
                {
                    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
                    overlay.DrawSphere(intersections->pointsOn1[point], 0.002f, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
                    overlay.DrawSphere(intersections->pointsOn2[point], 0.002f, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
                    overlay.DrawLine3D(intersections->pointsOn1[point], intersections->pointsOn2[point], 1, xcore::tRGBA::kWhite, 1);
                    if (rw::math::vpu::Dot(intersections->pointsOn2[point] - intersections->pointsOn1[point], intersections->normal) > 0.05f)
                    {
                        normalColour = xcore::tRGBA::kRed;
                    }
                    else if (rw::math::vpu::Dot(intersections->pointsOn2[point] - intersections->pointsOn1[point], intersections->normal) > 0.005f)
                    {
                        normalColour = xcore::tRGBA::kOrange;
                    }
                    else
                    {
                        normalColour = xcore::tRGBA::kGreen;
                    }
                    overlay.DrawLine3D(intersections->pointsOn1[point], intersections->pointsOn1[point] + intersections->normal * 0.2f, 1, normalColour, 1);

                    if (intersections->v1->GetType() == rw::collision::VOLUMETYPETRIANGLE)
                    {
                        // The triangle and its edges, blue where convex and red where concave.
                        rw::math::vpu::Matrix44Affine tm = rw::math::vpu::GetMatrix44Affine_Identity();
                        rw::collision::GPInstance instance;
                        intersections->v1->CreateGPInstance(instance, &tm);
                        const rw::collision::GPTriangle &triangle = static_cast<const rw::collision::GPTriangle &>(instance);
                        xcore::tRGBA concaveColour(1.0f, 0.0f, 0.0f, 0.5f);
                        xcore::tRGBA convexColour(0.0f, 0.0f, 1.0f, 0.5f);
                        overlay.DrawTriangle(triangle.Vertex0(), triangle.Vertex1(), triangle.Vertex2(), 0.0f, xcore::tRGBA(0.0f, 1.0f, 1.0f, 0.2f), xcore::tRGBA::kTransparent, 1);
                        const unsigned int flags = triangle.Flags();
                        overlay.DrawLine3D(triangle.Vertex0(), triangle.Vertex1(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE0CONVEX) ? convexColour : concaveColour, 1);
                        overlay.DrawLine3D(triangle.Vertex1(), triangle.Vertex2(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE1CONVEX) ? convexColour : concaveColour, 1);
                        overlay.DrawLine3D(triangle.Vertex2(), triangle.Vertex0(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE2CONVEX) ? convexColour : concaveColour, 1);
                    }
                    if (intersections->v2->GetType() == rw::collision::VOLUMETYPETRIANGLE)
                    {
                        // The triangle and its edges, blue where convex and red where concave.
                        rw::math::vpu::Matrix44Affine tm = rw::math::vpu::GetMatrix44Affine_Identity();
                        rw::collision::GPInstance instance;
                        intersections->v2->CreateGPInstance(instance, &tm);
                        const rw::collision::GPTriangle &triangle = static_cast<const rw::collision::GPTriangle &>(instance);
                        xcore::tRGBA concaveColour(1.0f, 0.0f, 0.0f, 0.5f);
                        xcore::tRGBA convexColour(0.0f, 0.0f, 1.0f, 0.5f);
                        overlay.DrawTriangle(triangle.Vertex0(), triangle.Vertex1(), triangle.Vertex2(), 0.0f, xcore::tRGBA(0.0f, 1.0f, 1.0f, 0.2f), xcore::tRGBA::kTransparent, 1);
                        const unsigned int flags = triangle.Flags();
                        overlay.DrawLine3D(triangle.Vertex0(), triangle.Vertex1(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE0CONVEX) ? convexColour : concaveColour, 1);
                        overlay.DrawLine3D(triangle.Vertex1(), triangle.Vertex2(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE1CONVEX) ? convexColour : concaveColour, 1);
                        overlay.DrawLine3D(triangle.Vertex2(), triangle.Vertex0(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE2CONVEX) ? convexColour : concaveColour, 1);
                    }
                }
            }

            if (AddContactsToSimulation(cGen, intersections, numIntersections, &pair))
            {
                ++numContactsAdded;
            }
            else
            {
#line 2852
                XCORE_PRINT("Physics", "Contact buffer full");
            }
        }
        else
        {
#line 2857
            XCORE_PRINT("Physics", "Simulation Full of Normal Contacts! (Max = %d Got = %d)\n", mMaxNormalContacts, numContactsAdded);
        }
    }
}

/**
  \brief Whether a point lies in a box (min and max included), component by component.
*/
// 0x82D13F38
#line 2865
bool CrappyPointInBoxTest(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const rw::math::vpu::Vector3 &pt)
{
    if (static_cast<float>(pt.GetX()) < static_cast<float>(bbox.m_min.GetX()) || static_cast<float>(pt.GetX()) > static_cast<float>(bbox.m_max.GetX()))
    {
        return false;
    }
    if (static_cast<float>(pt.GetY()) < static_cast<float>(bbox.m_min.GetY()) || static_cast<float>(pt.GetY()) > static_cast<float>(bbox.m_max.GetY()))
    {
        return false;
    }
    if (static_cast<float>(pt.GetZ()) < static_cast<float>(bbox.m_min.GetZ()) || static_cast<float>(pt.GetZ()) > static_cast<float>(bbox.m_max.GetZ()))
    {
        return false;
    }
    return true;
}

/**
  \brief Line test against the triangles the collision job ripped around an assembly, when the line
         starts in the assembly's box; the octree is tested when no triangle is hit and the line
         ends outside the box (or the assembly is not cached).
  \param assembly  The assembly.
  \param pt1       Start of the line.
  \param pt2       End of the line.
  \param fatness   Radius of the fat line (0 for a thin line).
  \return          The nearest intersection (gCachedLineResult or the octree query's), or NULL.
*/
// 0x82D37DC0
#line 2876
rw::collision::VolumeLineSegIntersectResult *Island::LineCollisionTestCached(const rw::physics::Assembly *assembly, const rw::math::vpu::Vector3 &pt1, const rw::math::vpu::Vector3 &pt2, float fatness) const
{
    PROFILE_FUNCTION();
    const CollisionJobAssemblyData *cachedData = NULL;
    const TriangleCache *triangleCache = NULL;
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *bbox = NULL;
    rw::core::stdc::MemClear(&gCachedLineResult, sizeof(gCachedLineResult));

    if (FindCachedDataForAssembly(assembly, cachedData, triangleCache, bbox) && CrappyPointInBoxTest(*bbox, pt1))
    {
        rw::collision::VolumeLineSegIntersectResult *nearest = NULL;
        gCachedLineResult.lineParam = rw::math::fpu::MAX_FLOAT;
        if (fatness == 0.0f)
        {
            for (unsigned int i = 0; i < cachedData->numTriangleInstances; ++i)
            {
                const rw::collision::GPTriangle &triangle = triangleCache->triangleInstances[i];
                rw::collision::VolumeLineSegIntersectResult result;
                if (rw::collision::ThinTriangleLineSegIntersect(result, pt1, pt2 - pt1, triangle.Vertex0(), triangle.Vertex1(), triangle.Vertex2()) &&
                    result.lineParam < gCachedLineResult.lineParam)
                {
                    nearest = &gCachedLineResult;
                    gCachedLineResult.position = result.position;
                    gCachedLineResult.lineParam = result.lineParam;
                    gCachedLineResult.volParam = result.volParam;
                    gCachedLineResult.normal = triangle.Normal();
                }
            }
        }
        else
        {
            for (unsigned int i = 0; i < cachedData->numTriangleInstances; ++i)
            {
                const rw::collision::GPTriangle &triangle = triangleCache->triangleInstances[i];
                rw::collision::VolumeLineSegIntersectResult result;
                if (rw::collision::TriangleLineSegIntersect(result, pt1, pt2 - pt1, triangle.Vertex0(), triangle.Vertex1(), triangle.Vertex2(), fatness) &&
                    result.lineParam < gCachedLineResult.lineParam)
                {
                    nearest = &gCachedLineResult;
                    gCachedLineResult.position = result.position;
                    gCachedLineResult.lineParam = result.lineParam;
                    gCachedLineResult.volParam = result.volParam;
                    gCachedLineResult.normal = triangle.Normal();
                }
            }
        }

        // A line that stays in the box and hits no ripped triangle hits nothing.
        if (nearest != NULL || CrappyPointInBoxTest(*bbox, pt2))
        {
            return nearest;
        }
    }

    return LineCollisionTestOctree(pt1, pt2, fatness, false, gOctreeLineQueryBuffer, mWorld.GetLineQuery());
}

/**
  \brief The optimized collision update: the collision jobs (instance, rip triangles, primitive
         queries) of the active skater assemblies against the static meshes, run as jobs (runMP)
         while the world update and the normal collisions run here, or inline; then their
         contacts go to the simulation, and the debug drawings of the cached data.
  \param runMP  Run the collision jobs on the job scheduler.
*/
// 0x82D3B718
#line 2942
void Island::OptimizedCollisionUpdateMP(bool runMP)
{
    PROFILE_FUNCTION();
    mRWPhysicsWorld->Simulation().ResetContactStack();
    FilterAssembliesJobStage(mCollisionJobData);
    const bool haveStaticMeshes = mCollisionJobData->numStaticMeshes != 0;

    if (runMP)
    {
        unsigned int numActiveAssemblies = 0;
        if (mCollisionJobData->numStaticMeshes != 0)
        {
            EA::Jobs::JobScheduler &jobScheduler = TheJobManager::Get().GetJobScheduler();
            numActiveAssemblies = mCollisionJobData->numActiveAssemblies;
            mRootCollisionJob.Clear();
            mRootCollisionJob.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
            mRootCollisionJob.SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);

#line 2970
            PROFILE_SCOPE(Building_Dependancies);
            for (unsigned int assemblyIndex = 0; assemblyIndex < numActiveAssemblies; ++assemblyIndex)
            {
                EA::Jobs::Job &job = mCollision_Jobs[assemblyIndex];
                job.SetCode(CollisionAssemblyJob);
                job.SetParam(0, assemblyIndex);
                job.SetParam(1, reinterpret_cast<unsigned int>(mCollisionJobData));
                job.SetParam(2, mFlags);
                job.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
                job.SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);
                mRootCollisionJob.DependsOn(&job, EA::Jobs::Event::EVENT_WHEN_JOB_END);
            }

#line 2985
            PROFILE_SCOPE(AddTree);
            jobScheduler.AddTree(mRootCollisionJob);
        }

#line 2992
        PROFILE_SCOPE(Step);
        {
#line 2995
            PROFILE_SCOPE(World);
            WorldUpdate();
        }
        _VerifySolverIntegrity();
        HandleNormalCollisions();

        if (haveStaticMeshes)
        {
#line 3011
            PROFILE_SCOPE(WaitingForJobsToFinish);
            EA::Jobs::JobScheduler &jobScheduler = TheJobManager::Get().GetJobScheduler();
            while (!mRootCollisionJob.IsDone())
            {
                jobScheduler.JoinLocalQueueForOneJob(EA::Jobs::JOB_AFFINITY_0);
            }
            for (unsigned int assemblyIndex = 0; assemblyIndex < numActiveAssemblies; ++assemblyIndex)
            {
                mCollision_Jobs[assemblyIndex].Clear();
            }
        }
    }
    else
    {
        if (mCollisionJobData->numStaticMeshes != 0)
        {
            for (unsigned int assemblyIndex = 0; assemblyIndex < mCollisionJobData->numActiveAssemblies; ++assemblyIndex)
            {
                InstanceAssemblyPartsJobStage(assemblyIndex, mCollisionJobData, mFlags);
                RipAssemblyTrianglesJobStage(assemblyIndex, mCollisionJobData, mFlags);
                RunAssemblyGPQueriesJobStage(assemblyIndex, mCollisionJobData, mFlags);
            }
        }

#line 3159
        PROFILE_SCOPE(Step);
        {
#line 3162
            PROFILE_SCOPE(World);
            WorldUpdate();
        }
        _VerifySolverIntegrity();
        HandleNormalCollisions();
    }

    if (haveStaticMeshes)
    {
        AddContactsToSimulationJobStage(mCollisionJobData);
    }

    if ((mFlags & Sk8::FLAG_Simulation) && (kDrawContacts || kDrawTriangleCache))
    {
        Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Always);
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        for (unsigned int index = 0; index < mCollisionJobData->numActiveAssemblies; ++index)
        {
            if (!kDrawALLCacheOverride && index != static_cast<unsigned int>(kPreferredAssembly))
            {
                continue;
            }

            const TriangleCache &triangleCache = mCollisionJobData->triangleCache[index];
            const CollisionJobAssemblyData &assemblyData = mCollisionJobData->assemblyData[index];
            const ContactCache &contactCache = mCollisionJobData->contactCache[index];

            if (kDrawContacts)
            {
                for (unsigned int contactIndex = 0; contactIndex < contactCache.numContacts; ++contactIndex)
                {
                    overlay.DrawSphere(contactCache.contacts[contactIndex].GetPositionOnA(), 0.01f, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
                }
            }

            if (kDrawPreupdateAssembly)
            {
                const unsigned int worldIndex = mCollisionJobData->activeAssemblies[index]->GetWorldIndex();
                if (assemblyData.isSkateboard)
                {
                    static_cast<SkateboardBody *>(mAssemblyToBodyMap[worldIndex])->DebugDraw();
                }
                else
                {
                    static_cast<SkeletonBody *>(mAssemblyToBodyMap[worldIndex])->DebugDraw();
                }
            }

            if (kDrawTriangleCache)
            {
                // The ripped triangles and their edges, blue where convex and red where concave.
                xcore::tRGBA concaveColour(1.0f, 0.0f, 0.0f, 0.5f);
                xcore::tRGBA convexColour(0.0f, 0.0f, 1.0f, 0.5f);
                const xcore::tRGBA triangleColour(0.0f, 1.0f, 1.0f, 0.2f);
                for (unsigned int triIndex = 0; triIndex < assemblyData.numTriangleInstances; ++triIndex)
                {
                    const rw::collision::GPTriangle &triangle = triangleCache.triangleInstances[triIndex];
                    const unsigned int flags = triangle.Flags();
                    overlay.DrawTriangle(triangle.Vertex0(), triangle.Vertex1(), triangle.Vertex2(), 0.0f, triangleColour, xcore::tRGBA::kTransparent, 1);
                    overlay.DrawLine3D(triangle.Vertex0(), triangle.Vertex1(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE0CONVEX) ? convexColour : concaveColour, 1);
                    overlay.DrawLine3D(triangle.Vertex1(), triangle.Vertex2(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE1CONVEX) ? convexColour : concaveColour, 1);
                    overlay.DrawLine3D(triangle.Vertex2(), triangle.Vertex0(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE2CONVEX) ? convexColour : concaveColour, 1);
                }
            }

            if (kVisualizeWheelPadding && assemblyData.isSkateboard)
            {
                // The wheel spheres: their box, their padded radius (black, with up to 0.5 of the
                // part's displacement) and their unpadded one (white).
                for (unsigned int partNum = 0; partNum < assemblyData.numPartInstances; ++partNum)
                {
                    const rw::collision::GPInstance &partInstance = assemblyData.partInstances[partNum];
                    if (partInstance.Type() == rw::collision::GPInstance::SPHERE)
                    {
                        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> box(assemblyData.partInstanceBBoxes[partNum].m_min, assemblyData.partInstanceBBoxes[partNum].m_max);
                        overlay.DrawAABox(box, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
                        const float padding = assemblyData.partInstancePadding[partNum];
                        const rw::physics::RigidBody *rigidBody = mCollisionJobData->activeAssemblies[index]->Part(assemblyData.partInstanceToPartMap[partNum]).GetBody();
                        const float speed = rw::math::vpu::Magnitude(rigidBody->GetDisplacement());
                        overlay.DrawSphere(partInstance.Pos(), rw::math::Min(0.5f, rw::math::Max(0.0f, speed)) + padding + partInstance.Fatness(), xcore::tRGBA::kBlack, xcore::tRGBA::kTransparent, 1);
                        overlay.DrawSphere(partInstance.Pos(), padding + partInstance.Fatness(), xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
                    }
                }

                if (kDrawTriangleCache)
                {
                    for (unsigned int triIndex = 0; triIndex < assemblyData.numTriangleInstances; ++triIndex)
                    {
                        const rw::collision::GPTriangle &triangle = triangleCache.triangleInstances[triIndex];
                        const unsigned int flags = triangle.Flags();
                        xcore::tRGBA concaveColour(1.0f, 0.0f, 0.0f, kConcaveOpacity);
                        xcore::tRGBA convexColour(0.0f, 0.0f, 1.0f, kConvexOpacity);
                        overlay.DrawLine3D(triangle.Vertex0(), triangle.Vertex1(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE0CONVEX) ? convexColour : concaveColour, 1);
                        overlay.DrawLine3D(triangle.Vertex1(), triangle.Vertex2(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE1CONVEX) ? convexColour : concaveColour, 1);
                        overlay.DrawLine3D(triangle.Vertex2(), triangle.Vertex0(), 1, (flags & rw::collision::GPInstance::FLAG_TRIANGLEEDGE2CONVEX) ? convexColour : concaveColour, 1);
                    }
                }
            }
        }
    }
}

/**
  \brief Solver job: builds the contact batches of the simulation (param0).
*/
// 0x82D0B460
#line 3409
void ContactBatchBuildJob(unsigned int param0, unsigned int, unsigned int, unsigned int)
{
    reinterpret_cast<rw::physics::Simulation *>(param0)->ContactBatchBuild();
}

/**
  \brief Solver job: builds the joint batches of the simulation (param0).
*/
// 0x82D0B468
#line 3415
void JointBatchBuildJob(unsigned int param0, unsigned int, unsigned int, unsigned int)
{
    reinterpret_cast<rw::physics::Simulation *>(param0)->JointBatchBuild();
}

/**
  \brief Solver job: builds the drive batches of the simulation (param0).
*/
// 0x82D0B470
#line 3421
void DriveBatchBuildJob(unsigned int param0, unsigned int, unsigned int, unsigned int)
{
    reinterpret_cast<rw::physics::Simulation *>(param0)->DriveBatchBuild();
}

/**
  \brief Solver job: the solver iterations and the integration of the simulation (param0).
*/
// 0x82D0B478
#line 3427
void IterationsJob(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    rw::physics::Simulation *simulation = reinterpret_cast<rw::physics::Simulation *>(param0);
    simulation->Horus_Pipeline();
    simulation->BatchIntegrator();
}

/**
  \brief Solver job: the contact spies of the simulation (param0).
*/
// 0x82D0B4C0
#line 3436
void SpyContactJacobiansJob(unsigned int param0, unsigned int, unsigned int, unsigned int)
{
    reinterpret_cast<rw::physics::Simulation *>(param0)->SpyContactJacobians();
}

/**
  \brief Starts the joint and drive batch builds of the multithreaded solver as jobs.
*/
// 0x82D20B60
#line 3446
void Island::RunMultithreadedSolver1_DrivesAndJoints()
{
    rw::physics::Simulation *simulation = &mRWPhysicsWorld->Simulation();
#line 3450
    XCORE_ASSERT_MSG(simulation->GetSpyingMode() == rw::physics::SPY_CONTACTS, "Multithreaded 360 solver was done on the assumption that only contact spies would arise. You must add joint/drive spy jobs.");
    if (simulation->GetActiveBodyCount() != 0)
    {
        EA::Jobs::JobScheduler &jobScheduler = TheJobManager::Get().GetJobScheduler();

        EA::Jobs::Job &jointJob = mSolver_Jobs[JOINT_COMPILER];
        jointJob.SetCode(JointBatchBuildJob);
        jointJob.SetParam(0, reinterpret_cast<unsigned int>(simulation));
        jointJob.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
        jointJob.SetName("Joints Compiler");
        jointJob.SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);

        EA::Jobs::Job &driveJob = mSolver_Jobs[DRIVE_COMPILER];
        driveJob.SetCode(DriveBatchBuildJob);
        driveJob.SetParam(0, reinterpret_cast<unsigned int>(simulation));
        driveJob.SetAffinity(EA::Jobs::JOB_AFFINITY_0);
        driveJob.SetName("Drives Compiler");
        driveJob.SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);

        jobScheduler.Add(driveJob);
        jobScheduler.Add(jointJob);
    }
}

/**
  \brief The rest of the multithreaded solver: contact batches, waiting for the joint and drive jobs,
         the iterations (with the kEnableReactionForceAssert checks of the spied bodies' reaction
         forces), integration and contact spies.
*/
// 0x82D14050
#line 3520
void Island::RunMultithreadedSolver2_ContactsAndSolver()
{
    rw::physics::Simulation *simulation = &mRWPhysicsWorld->Simulation();
#line 3525
    XCORE_ASSERT_MSG(simulation->GetSpyingMode() == rw::physics::SPY_CONTACTS, "Multithreaded 360 solver was done on the assumption that only contact spies would arise. You must add joint/drive spy jobs.");
    if (simulation->GetActiveBodyCount() == 0)
    {
        return;
    }

    simulation->ContactBatchBuild();
    mSolver_Jobs[JOINT_COMPILER].WaitOn(NULL, NULL, -1);
    mSolver_Jobs[DRIVE_COMPILER].WaitOn(NULL, NULL, -1);
    simulation->Horus_Pipeline();

    if (kEnableReactionForceAssert)
    {
        // The reaction forces of a spied active body: linear and angular, displacement and velocity.
        bool failed = false;
        const rw::physics::RigidBody *bodyArray = simulation->GetBodyArray();
        for (unsigned int i = 0; i < simulation->GetActiveBodyCount() && !failed; ++i)
        {
            if (bodyArray[i].GetState() == (rw::physics::SPY_BODY | rw::physics::ACTIVE_BODY))
            {
                const rw::math::vpu::Vector3 *reactionForces = reinterpret_cast<const rw::math::vpu::Vector3 *>(bodyArray[i].GetReactionForcesId());
                const rw::math::vpu::Vector3 plin = reactionForces[0];
                const rw::math::vpu::Vector3 vlin = reactionForces[1];
                const rw::math::vpu::Vector3 pang = reactionForces[2];
                const rw::math::vpu::Vector3 vang = reactionForces[3];
                if (static_cast<float>(plin.GetX()) > 10.0f || static_cast<float>(plin.GetY()) > 10.0f || static_cast<float>(plin.GetZ()) > 10.0f ||
                    static_cast<float>(vlin.GetX()) > 10.0f || static_cast<float>(vlin.GetY()) > 10.0f || static_cast<float>(vlin.GetZ()) > 10.0f ||
                    static_cast<float>(pang.GetX()) > 50.0f || static_cast<float>(pang.GetY()) > 50.0f || static_cast<float>(pang.GetZ()) > 50.0f ||
                    static_cast<float>(vang.GetX()) > 50.0f || static_cast<float>(vang.GetY()) > 50.0f || static_cast<float>(vang.GetZ()) > 50.0f ||
                    rw::math::vpu::IsAnyNaN(plin) || rw::math::vpu::IsAnyNaN(vlin) || rw::math::vpu::IsAnyNaN(pang) || rw::math::vpu::IsAnyNaN(vang))
                {
                    failed = true;
#line 3580
                    XCORE_PRINT("Physics", "TEST 1 i=%d plin=(%f,%f,%f) vlin=(%f,%f,%f) pang=(%f,%f,%f) vang=(%f,%f,%f)\n", i, static_cast<float>(plin.GetX()), static_cast<float>(plin.GetY()), static_cast<float>(plin.GetZ()), static_cast<float>(vlin.GetX()), static_cast<float>(vlin.GetY()), static_cast<float>(vlin.GetZ()), static_cast<float>(pang.GetX()), static_cast<float>(pang.GetY()), static_cast<float>(pang.GetZ()), static_cast<float>(vang.GetX()), static_cast<float>(vang.GetY()), static_cast<float>(vang.GetZ()));
                }

                // An upward push on a body that hardly moves up.
                if (static_cast<float>(bodyArray[i].GetDisplacement().GetY()) < 0.083333336f && static_cast<float>(plin.GetY()) > 0.41666666f)
                {
#line 3600
                    XCORE_PRINT("Physics", "TEST 2 i=%d plin=(%f,%f,%f) vlin=(%f,%f,%f) pang=(%f,%f,%f) vang=(%f,%f,%f)\n", i, static_cast<float>(plin.GetX()), static_cast<float>(plin.GetY()), static_cast<float>(plin.GetZ()), static_cast<float>(vlin.GetX()), static_cast<float>(vlin.GetY()), static_cast<float>(vlin.GetZ()), static_cast<float>(pang.GetX()), static_cast<float>(pang.GetY()), static_cast<float>(pang.GetZ()), static_cast<float>(vang.GetX()), static_cast<float>(vang.GetY()), static_cast<float>(vang.GetZ()));
                    if (mRWPhysicsWorld->GetAssemblyFromBody(&bodyArray[i])->GetNumParts() == 7)
                    {
                        failed = true;
                    }
                }
            }
        }
        if (failed)
        {
            DebugBreak();
        }
    }

    simulation->BatchIntegrator();
    simulation->SpyContactJacobians();
    for (int job = 0; job < NUM_SOLVERJOBS; ++job)
    {
        mSolver_Jobs[job].Clear();
    }
}

/**
  \brief Collects the collision job's inputs: the active skater assemblies (dynamic bodies of the
         skateboard and skeleton groups) and the static meshes (default-group static bodies whose
         first part is an aggregate), with the material of the first static mesh.
  \param collisionJobData  The collision job data.
*/
// 0x82D32DB0
#line 3775
void Island::FilterAssembliesJobStage(CollisionJobData *collisionJobData)
{
    PROFILE_FUNCTION();
    unsigned int numactiveassemblies = 0;
    unsigned int numstaticmeshes = 0;
    collisionJobData->numActiveAssemblies = 0;
    collisionJobData->numStaticMeshes = 0;

    for (BodyList::iterator it = mDynamic.begin(); it != mDynamic.end(); ++it)
    {
        Body *body = *it;
        bool isSkateboard = false;
        rw::physics::Assembly *assembly = body->GetAssembly();
        switch (assembly->GetGroup())
        {
        case GR_SKATEBOARD_COLLIDE_WITH_WORLD_ONLY:
        case GR_SKATEBOARD:
            isSkateboard = true;
            // fall through
        case GR_SKELETON_COLLIDE_WITH_WORLD_ONLY:
        case GR_SKELETON:
        case GR_SKELETON_RAGDOLL:
            collisionJobData->activeAssemblies[numactiveassemblies] = assembly;
            collisionJobData->assemblyData[numactiveassemblies].isOnGround = body->IsOnGround();
            collisionJobData->assemblyData[numactiveassemblies].isSkateboard = isSkateboard;
            ++numactiveassemblies;
#line 3816
            XCORE_ASSERT(numactiveassemblies <= MAX_OPTIMIZEDPIPELINE_ASSEMBLIES);
            break;
        default:
            break;
        }
    }
    collisionJobData->numActiveAssemblies = numactiveassemblies;

    for (BodyList::iterator it = mStatic.begin(); it != mStatic.end(); ++it)
    {
        const rw::physics::Assembly *assembly = (*it)->GetAssembly();
        if (assembly->GetGroup() == GR_DEFAULT && assembly->Part(0).Volume().GetType() == rw::collision::VOLUMETYPEAGGREGATE)
        {
            collisionJobData->staticMeshes[numstaticmeshes] = assembly;
            ++numstaticmeshes;
#line 3841
            XCORE_ASSERT(numstaticmeshes <= CollisionJobData::MAX_STATIC_MESHES);
        }
    }
    collisionJobData->numStaticMeshes = numstaticmeshes;

    if (numstaticmeshes != 0)
    {
        collisionJobData->meshMaterial = collisionJobData->staticMeshes[0]->Part(0).Material();
    }
}

#line 3856
static cVarFloatRef kMaxValidForceDisplacement("Physics_Debug", "kMaxValidForceDisplacement", "Max Valid Force Displacement", 10.0, 0.0, 100.0, NULL);
static cVarFloatRef kMaxValidTorqueDisplacement("Physics_Debug", "kMaxValidTorqueDisplacement", "Max Valid Torque Displacement", 10.0, 0.0, 100.0, NULL);
static cVarFloatRef kMaxValidVelocity("Physics_Debug", "kMaxValidVelocity", "Max Valid Velocity", 100.0, 0.0, 1000.0, NULL);
static cVarFloatRef kMaxValidDisplacement("Physics_Debug", "kMaxValidDisplacement", "Max Valid Displacement", 20.0, 0.0, 100.0, NULL);
#line 3863
static cVarBoolRef kbEnableSolverIntegrityTests("Physics_Debug", "kbEnableSolverIntegrityTests", "Enable Solver Integrity Tests", false, NULL);

/**
  \brief Records the solver state of every part of the dynamic bodies in the next of the
         MaxRigidBodyStateHistory snapshot buffers (debugging).
*/
// 0x82D3C728
#line 3866
void Island::_TakeSolverStateSnapShot()
{
    tRigidBodyStateContainer &states = mRigidBodyStates[mCurRigidBodyState];
    if (++mCurRigidBodyState >= MaxRigidBodyStateHistory)
    {
        mCurRigidBodyState = 0;
    }

    int assemblyIndex = 0;
    states.clear();
    for (BodyList::iterator it = mDynamic.begin(); it != mDynamic.end(); ++it, ++assemblyIndex)
    {
        const rw::physics::Assembly *assembly = (*it)->GetAssembly();
        const unsigned int numParts = assembly->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
        {
            const rw::physics::RigidBody *rigidBody = assembly->Part(partIndex).GetBody();
            RigidBodyStateInfo rbsi;
            rbsi._InverseMass = rigidBody->GetInverseMass();
            rbsi._WorldSpaceInverseInertia = rigidBody->GetWorldSpaceInverseInertia();
            rbsi._Position = rigidBody->GetPosition();
            rbsi._Displacement = rigidBody->GetDisplacement();
            rbsi._Velocity = rigidBody->GetVelocity();
            rbsi._AngularDisplacement = rigidBody->GetAngularDisplacement();
            rbsi._AngularVelocity = rigidBody->GetAngularVelocity();
            rbsi._Quaternion = rigidBody->GetQuaternion();
            rbsi._Orientation = rigidBody->GetOrientation();
            rbsi._QuatPos = rigidBody->GetQuatPos();
            rbsi._Transform = rigidBody->GetTransform();
            rbsi._ForceDisplacement = rigidBody->GetForceDisplacement();
            rbsi._TorqueDisplacement = rigidBody->GetTorqueDisplacement();
            rbsi._KineticEnergy = rigidBody->GetKineticEnergy();
            rbsi._CoolDown = rigidBody->GetCoolDown();
            rbsi._Tag = rigidBody->GetTag();
            rbsi._State = rigidBody->GetState();
            rbsi.mAssemblyIndex = assemblyIndex;
            rbsi.mPartIndex = partIndex;
            states.push_back(rbsi);
        }
    }
}

/**
  \brief Checks the frames of the active drives and joints for NaNs (kbEnableSolverIntegrityTests).
*/
// 0x82D14610
#line 3916
void Island::_VerifySolverInputs1_DrivesAndJoints() const
{
    using namespace rw::math::vpu;

    if (!kbEnableSolverIntegrityTests)
    {
        return;
    }

    const rw::physics::Simulation *simulation = &mRWPhysicsWorld->Simulation();
    if (simulation->GetActiveDriveCount() != 0)
    {
        const rw::physics::Drive *drive = simulation->GetActiveDriveAnchor()->GetRight();
        do
        {
            const rw::physics::DriveFrames *frames = drive->GetFrames();
#line 3939
            XCORE_ASSERT(!IsAnyNaN( frames->GetChildPosition()));
            XCORE_ASSERT(!IsAnyNaN( frames->GetParentPosition()));
            XCORE_ASSERT(IsValid(frames->GetChildOrientation()));
            XCORE_ASSERT(IsValid(frames->GetParentOrientation()));
            drive = drive->GetRight();
        }
        while (drive != simulation->GetActiveDriveAnchor());
    }

    if (simulation->GetActiveJointCount() != 0)
    {
        const rw::physics::Joint *joint = simulation->GetActiveJointAnchor()->GetRight();
        do
        {
            const rw::physics::JointFrames *frames = joint->GetFrames();
#line 3960
            XCORE_ASSERT(!IsAnyNaN( frames->GetChildPosition()));
            XCORE_ASSERT(!IsAnyNaN( frames->GetParentPosition()));
            XCORE_ASSERT(IsValid(frames->GetChildAngularFrame()));
            XCORE_ASSERT(IsValid(frames->GetParentAngularFrame()));
            XCORE_ASSERT(IsValid(frames->GetParentLinearFrame()));
            joint = joint->GetRight();
        }
        while (joint != simulation->GetActiveJointAnchor());
    }
}

/**
  \brief Checks the contacts of the simulation for NaNs (kbEnableSolverIntegrityTests).
*/
// 0x82D0B4D0
#line 3975
void Island::_VerifySolverInputs2_Contacts() const
{
    using namespace rw::math::vpu;

    if (!kbEnableSolverIntegrityTests)
    {
        return;
    }

    const rw::physics::Simulation *simulation = &mRWPhysicsWorld->Simulation();
    const unsigned int numContacts = simulation->GetContactCount();
    for (unsigned int contactIndex = 0; contactIndex < numContacts; ++contactIndex)
    {
        const rw::physics::Contact *contact = simulation->GetContact(contactIndex);
#line 3995
        XCORE_ASSERT(!IsAnyNaN( contact->GetPositionOnA()));
        XCORE_ASSERT(!IsAnyNaN( contact->GetPositionOnB()));
        XCORE_ASSERT(!IsAnyNaN( contact->GetDisplacement()));
        XCORE_ASSERT(!IsAnyNaN( contact->GetFrame().GetX()));
        XCORE_ASSERT(!IsAnyNaN( contact->GetFrame().GetY()));
        XCORE_ASSERT(!IsAnyNaN( contact->GetFrame().GetZ()));
    }
}

/**
  \brief Checks the solver state of every part of the dynamic bodies for NaNs and values out of range
         (kbEnableSolverIntegrityTests).
*/
// 0x82D20D10
#line 4006
void Island::_VerifySolverIntegrity() const
{
    using namespace rw::math::vpu;

    if (!kbEnableSolverIntegrityTests)
    {
        return;
    }

    int assemblyIndex = 0;
    for (BodyList::const_iterator it = mDynamic.begin(); it != mDynamic.end(); ++it, ++assemblyIndex)
    {
        const rw::physics::Assembly *assembly = (*it)->GetAssembly();
        const unsigned int numparts = assembly->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < numparts; ++partIndex)
        {
            const rw::physics::RigidBody *rigidBody = assembly->Part(partIndex).GetBody();

            const Matrix33 mtxWorldSpaceInverseInertia = rigidBody->GetWorldSpaceInverseInertia();
#line 4029
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxWorldSpaceInverseInertia.GetX()), "mtxWorldSpaceInverseInertia Asm(%d) Part (%d) X Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxWorldSpaceInverseInertia.GetY()), "mtxWorldSpaceInverseInertia Asm(%d) Part (%d) Y Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxWorldSpaceInverseInertia.GetZ()), "mtxWorldSpaceInverseInertia Asm(%d) Part (%d) Z Is Nan\n", assemblyIndex, partIndex);

            const Vector3 vecPosition = rigidBody->GetPosition();
#line 4034
            XCORE_ASSERT_MSG(!IsAnyNaN(vecPosition), "vecPosition Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(Abs(vecPosition.GetX()) < 5000.0f, "vecPosition Asm(%d) Part (%d) X is too far away\n", assemblyIndex, partIndex, static_cast<float>(vecPosition.GetX()));
            XCORE_ASSERT_MSG(Abs(vecPosition.GetY()) < 5000.0f, "vecPosition Asm(%d) Part (%d) Y is too far away\n", assemblyIndex, partIndex, static_cast<float>(vecPosition.GetY()));
            XCORE_ASSERT_MSG(Abs(vecPosition.GetZ()) < 5000.0f, "vecPosition Asm(%d) Part (%d) Z is too far away\n", assemblyIndex, partIndex, static_cast<float>(vecPosition.GetZ()));

            const Vector3 vecDisplacement = rigidBody->GetDisplacement();
#line 4040
            XCORE_ASSERT_MSG(!IsAnyNaN(vecDisplacement), "vecDisplacement Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(Magnitude(vecDisplacement) < kMaxValidDisplacement, "vecDisplacement Asm(%d) Part (%d) Is Too Large (%0.5f)\n", assemblyIndex, partIndex, static_cast<float>(Magnitude(vecDisplacement)));

            const Vector3 vecVelocity = rigidBody->GetVelocity();
#line 4044
            XCORE_ASSERT_MSG(!IsAnyNaN(vecVelocity), "vecVelocity Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(Magnitude(vecVelocity) < kMaxValidVelocity * 10.0f, "vecVelocity Asm(%d) Part (%d) Is Too Large (%0.5f)\n", assemblyIndex, partIndex, static_cast<float>(Magnitude(vecVelocity)));

#line 4048
            XCORE_ASSERT_MSG(!IsAnyNaN(rigidBody->GetAngularDisplacement()), "vecAngularDisplacement Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
#line 4051
            XCORE_ASSERT_MSG(!IsAnyNaN(rigidBody->GetAngularVelocity()), "vecAngularVelocity Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
#line 4054
            XCORE_ASSERT_MSG(!IsAnyNaN(rigidBody->GetQuaternion()), "quatQuaternion Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);

            const Matrix33 mtxOrientation = rigidBody->GetOrientation();
#line 4057
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxOrientation.GetX()), "mtxOrientation Asm(%d) Part (%d) X Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxOrientation.GetY()), "mtxOrientation Asm(%d) Part (%d) Y Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxOrientation.GetZ()), "mtxOrientation Asm(%d) Part (%d) Z Is Nan\n", assemblyIndex, partIndex);

            const Matrix44Affine mtxTransform = rigidBody->GetTransform();
#line 4062
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxTransform.GetX()), "mtxTransform Asm(%d) Part (%d) X Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxTransform.GetY()), "mtxTransform Asm(%d) Part (%d) Y Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxTransform.GetZ()), "mtxTransform Asm(%d) Part (%d) Z Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(!IsAnyNaN(mtxTransform.GetW()), "mtxTransform Asm(%d) Part (%d) W Is Nan\n", assemblyIndex, partIndex);

            const Vector3 vecForceDisplacement = rigidBody->GetForceDisplacement();
#line 4068
            XCORE_ASSERT_MSG(!IsAnyNaN(vecForceDisplacement), "vecForceDisplacement Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(Magnitude(vecForceDisplacement) < kMaxValidForceDisplacement * 100.0f, "vecForceDisplacement Asm(%d) Part (%d) Is Too Large\n", assemblyIndex, partIndex, static_cast<float>(Magnitude(vecForceDisplacement)));

            const Vector3 vecTorqueDisplacement = rigidBody->GetTorqueDisplacement();
#line 4072
            XCORE_ASSERT_MSG(!IsAnyNaN(vecTorqueDisplacement), "vecTorqueDisplacement Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
            XCORE_ASSERT_MSG(Magnitude(vecTorqueDisplacement) < kMaxValidTorqueDisplacement * 100.0f, "vecTorqueDisplacement Asm(%d) Part (%d) Is Too Large\n", assemblyIndex, partIndex, static_cast<float>(Magnitude(vecTorqueDisplacement)));

#line 4077
            XCORE_ASSERT_MSG(!IsAnyNaN(rigidBody->GetInertia()->GetInverseInertia()), "vecInverseInertia Asm(%d) Part (%d) Is Nan\n", assemblyIndex, partIndex);
        }
    }
}

/**
  \brief Draws the contact spies of a simulation: each contact's frame x axis (blue) and normal
         impulse as text.
  \param simulation  The simulation.
*/
// 0x82D21C70
#line 4085
void DrawContactSpies(rw::physics::Simulation *simulation)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    overlay.BeginBlock(simulation);
    const unsigned int numSpies = simulation->GetContactSpyCount();
    for (unsigned int spyIndex = 0; spyIndex < numSpies; ++spyIndex)
    {
        const rw::physics::ContactSpy *spy = simulation->GetContactSpy(spyIndex);
        rw::math::vpu::Matrix44Affine tm = spy->GetFrame();
        overlay.DrawArrow(tm.wAxis, tm.wAxis + tm.xAxis, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 1);
        char text[112];
        sprintf(text, "%f,%f,%f", static_cast<float>(spy->GetNormalStress().GetX()), static_cast<float>(spy->GetNormalStress().GetY()), static_cast<float>(spy->GetNormalStress().GetZ()));
        overlay.DrawText3D(tm.wAxis, 200.0f, xcore::tRGBA::kWhite, text);
    }
    overlay.EndBlock(simulation);
}

/**
  \brief Empty volume slots with identity transforms, each transform pointer at its own transform.
*/
// 0x82D0B6D8
#line 4165
OctreeLineQueryBuffer::OctreeLineQueryBuffer()
{
    for (unsigned int i = 0; i < kMaxVolumeResults; ++i)
    {
        mVolumes[i] = NULL;
        mTransforms[i] = rw::math::vpu::GetMatrix44Affine_Identity();
        mTransformsPtr[i] = &mTransforms[i];
    }
}

} // namespace Physics
} // namespace Sk8
