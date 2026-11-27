// (c) Electronic Arts. All Rights Reserved.
/// \file
/// World: the container of the assemblies inserted for simulation, with its memory layout, the
/// bounding boxes and octree of the parts and assemblies, the overlap/joint/drive pair sets and the
/// world update (pair generation by active set closure, activation and freezing).
///
/// Written as the reference (rwphysics_world 6.01.09 worldv6init.cpp, worldv6data.cpp,
/// worldv6step.cpp) where this version matches. This version keeps a ContactGenerator and a
/// Simulation of its own, no scheduler, custom pairs or body cool-down arrays. The #line directives
/// put the assertions on the lines of the original source (they pass __LINE__).

#include "rw/collision/aabbox.h"

#include "rw/collision/volume.h"
#include "rw/core/bittable/bittable.h"
#include "rw/physics/assembly.h"
#include "rw/physics/drivenpair.h"
#include "rw/physics/jointedpair.h"
#include "rw/physics/pairset.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "rw/physics/worldworkspace.h"

namespace rw {
namespace physics {

typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> AABBox;

/// Alignment of the memory of a World (the least common multiple of the alignments of its parts).
#define rwp_WORLDALIGN 128

/// Largest number of parts a world can hold.
#define rwpMAXPARTS (65535)

/// End of a part list linked through World::m_nextIndex (see World::AddToList).
#define rwpENDOFLIST 0xFFFFFFFFu

/// Default depth limit of the active set closure (World::m_maxDepth).
#define rwpDEFAULTMAXDEPTH 100

/// Takes count objects of type from mem at byte offset i (the next free byte), as a type pointer,
/// and advances i past them.
#define rwp_SUBALLOC(mem, i, type, count) reinterpret_cast<type *> \
    (reinterpret_cast<char *>(mem) + (i)); (i) += (count) * sizeof(type)

/// size rounded up to a multiple of align (a power of 2; unlike rw::SizeAlign, no test for 0 or 1).
#define rwpSIZEALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))

/**
  \brief Initializes the world parameters to default values (members may be changed afterwards).
  \param max_assembly  Maximum number of assemblies.
  \param max_part      Maximum number of parts (also the maximum number of rigid bodies).
  \param max_pair      Maximum number of overlap pairs at one time during a world step.
  \param max_contact   Maximum number of contact points at one time during a world step.
  \param max_joint     Maximum number of joints.
  \param len_scale     The diameter of a typical object; the world extent is 1000 times that.
*/
// 0x83441C38
WorldParameters::WorldParameters(unsigned int max_assembly, unsigned int max_part, unsigned int max_pair, unsigned int max_contact, unsigned int max_joint, float len_scale)
{
#line 102
    rwASSERTM(len_scale > 0.0f, ("Length scale must be positive."));
    rwASSERTM(max_part >= max_assembly, ("Each assembly must have at least one part."));
#line 105
    rwASSERTM(max_part <= rwpMAXPARTS, ("Max part cannot be more than %d.", rwpMAXPARTS));

    float extentRadius = len_scale * 1000.0f;

    lengthScale = len_scale;
    maxAssembly = max_assembly;
    maxPart = max_part;
    maxPair = max_pair;
    maxRigidBody = max_part;
    maxJoint = max_joint;
    maxContact = max_contact;
    maxDrive = 0;
    contactCachingMode = ContactGenerator::CACHING_NONE;
    maxQueryStackDepth = 128;
    maxQueryResults = 128;

    extent.m_min.Set(-extentRadius, -extentRadius, -extentRadius);
    extent.m_max.Set(extentRadius, extentRadius, extentRadius);
}

/**
  \brief Lays out the memory of a world: the World itself, a bounding box per part, the octree,
         the simulation, the contact generator, the joint, overlap and drive pair sets, then (at
         the world alignment) the world's arrays and bit arrays.

  This factors out the logic GetResourceDescriptor and Initialize share.
  \param wp  The world parameters.
  \return    The sizes and alignments of the octree, simulation and contact generator, and the
             total size.
*/
// 0x83443CA8
static WorldMemoryLayout GetWorldMemoryLayout(const WorldParameters &wp)
{
    WorldMemoryLayout layout;

    rw::ResourceDescriptor OctResDesc = rw::collision::Octree::GetResourceDescriptor(wp.maxAssembly, AABBox());
    rw::ResourceDescriptor SimResDesc = rw::physics::Simulation::GetResourceDescriptor(wp.maxRigidBody, wp.maxJoint, wp.maxDrive);
    rw::ResourceDescriptor CGResDesc = rw::physics::ContactGenerator::GetResourceDescriptor(wp.maxPair, wp.maxQueryStackDepth, wp.maxQueryResults, wp.contactCachingMode);

    layout.octreeAlign = OctResDesc.GetAlignment();
    layout.octreeSize = OctResDesc.GetSize();
    layout.simulationAlign = SimResDesc.GetAlignment();
    layout.simulationSize = SimResDesc.GetSize();
    layout.cgAlign = CGResDesc.GetAlignment();
    layout.cgSize = CGResDesc.GetSize();

    //  World, then a bbox for each part
    layout.total = rwpSIZEALIGN(sizeof(World), rwp_WORLDALIGN);
    layout.total += sizeof(AABBox) * wp.maxPart;

    //  Octree, simulation and contact generator
    layout.total = rwpSIZEALIGN(layout.total, layout.octreeAlign);
    layout.total += layout.octreeSize;
    layout.total = rwpSIZEALIGN(layout.total, layout.simulationAlign);
    layout.total += layout.simulationSize;
    layout.total = rwpSIZEALIGN(layout.total, layout.cgAlign);
    layout.total += layout.cgSize;

    //  Pair sets
    rw::ResourceDescriptor jointPairsResDesc = PairSet::GetResourceDescriptor(wp.maxPart, wp.maxJoint);
    rw::ResourceDescriptor overlapPairsResDesc = PairSet::GetResourceDescriptor(wp.maxPart, wp.maxPair);
    rw::ResourceDescriptor drivePairsResDesc = PairSet::GetResourceDescriptor(wp.maxPart, wp.maxDrive);
    layout.total = rwpSIZEALIGN(layout.total, jointPairsResDesc.GetAlignment());
    layout.total += jointPairsResDesc.GetSize();
    layout.total = rwpSIZEALIGN(layout.total, overlapPairsResDesc.GetAlignment());
    layout.total += overlapPairsResDesc.GetSize();
    layout.total = rwpSIZEALIGN(layout.total, drivePairsResDesc.GetAlignment());
    layout.total += drivePairsResDesc.GetSize();

    //  World arrays
    layout.total = rwpSIZEALIGN(layout.total, rwp_WORLDALIGN);
    layout.total += sizeof(Assembly *) * wp.maxAssembly;       // m_assembly
    layout.total += sizeof(Part *) * wp.maxPart;               // m_part
    layout.total += sizeof(unsigned int) * wp.maxPart;         // m_partToAssemblyIndex
    layout.total += sizeof(unsigned int) * wp.maxPart;         // m_nextIndex

    //  Bit arrays for assemblies (4) and parts (7)
    layout.total += 4 * sizeof(unsigned int) * ((wp.maxAssembly + 31) >> 5);
    layout.total += 7 * sizeof(unsigned int) * ((wp.maxPart + 31) >> 5);

    return layout;
}

/**
  \brief Gets the resource requirements of a world.
  \param wp  The world initialization parameters.
  \return    The size and alignment of the memory needed to initialize the world.
*/
// 0x83443EA8
rw::ResourceDescriptor World::GetResourceDescriptor(const WorldParameters &wp)
{
    WorldMemoryLayout layout = GetWorldMemoryLayout(wp);
    return rw::ResourceDescriptor(layout.total, rwp_WORLDALIGN);
}

/**
  \brief Initializes a new world in the given memory, laid out as GetResourceDescriptor sized it:
         the world, its part bounding boxes, octree, simulation, contact generator and pair sets.
         The workspace is set separately (SetWorkspace).
  \param resource  Memory of the size and alignment GetResourceDescriptor gives.
  \param wp        The world initialization parameters.
  \return          The world, with no assemblies.
*/
// 0x83443F10
World *World::Initialize(const rw::Resource &resource, const WorldParameters &wp)
{
    WorldMemoryLayout layout = GetWorldMemoryLayout(wp);
    void *mem = resource.GetMemoryResource();
#line 264
    rwASSERTALIGN(mem, rwp_WORLDALIGN);

    World *world = static_cast<World *>(mem);

    world->m_lengthScale = wp.lengthScale;
    world->m_persistencePadding = wp.lengthScale * 0.05f;
    world->m_maxDepth = rwpDEFAULTMAXDEPTH;
    world->m_groupCullingTable = NULL;
    world->m_needThaw = rwpENDOFLIST;
    world->m_active = rwpENDOFLIST;
    world->m_maxPart = wp.maxPart;
    world->m_maxPair = wp.maxPair;
    world->m_maxJoint = wp.maxJoint;
    world->m_maxDrive = wp.maxDrive;
    world->m_maxAssembly = wp.maxAssembly;

    //  Bbox for each part
    unsigned int memused = rwpSIZEALIGN(sizeof(World), rwp_WORLDALIGN);
    world->m_partBBox = rwp_SUBALLOC(mem, memused, AABBox, wp.maxPart);

    //  Octree
    memused = rwpSIZEALIGN(memused, layout.octreeAlign);
    void *octreeMem = reinterpret_cast<char *>(mem) + memused;
    memused += layout.octreeSize;
    world->m_octree = rw::collision::Octree::Initialize(rw::Resource(octreeMem), wp.maxAssembly, wp.extent);

    //  Simulation
    memused = rwpSIZEALIGN(memused, layout.simulationAlign);
    void *simulationMem = reinterpret_cast<char *>(mem) + memused;
    memused += layout.simulationSize;
    world->m_simulation = rw::physics::Simulation::Initialize(rw::Resource(simulationMem), wp.maxRigidBody, wp.maxJoint, wp.maxDrive);

    //  Contact generator
    memused = rwpSIZEALIGN(memused, layout.cgAlign);
    void *contactGeneratorMem = reinterpret_cast<char *>(mem) + memused;
    memused += layout.cgSize;
    world->m_contactGenerator = rw::physics::ContactGenerator::Initialize(rw::Resource(contactGeneratorMem), wp.maxPair, wp.maxQueryStackDepth, wp.maxQueryResults, wp.contactCachingMode);
    world->m_contactGenerator->SetSimulation(world->m_simulation);
    world->m_contactGenerator->SetMinPadding(world->m_lengthScale * 0.01f);

    //  Pair sets
    rw::ResourceDescriptor jointPairsResDesc = PairSet::GetResourceDescriptor(wp.maxPart, wp.maxJoint);
    memused = rwpSIZEALIGN(memused, jointPairsResDesc.GetAlignment());
    void *jointPairsMem = reinterpret_cast<char *>(mem) + memused;
    memused += jointPairsResDesc.GetSize();
    world->m_jointPairs = PairSet::Initialize(rw::Resource(jointPairsMem), wp.maxPart, wp.maxJoint);

    rw::ResourceDescriptor overlapPairsResDesc = PairSet::GetResourceDescriptor(wp.maxPart, wp.maxPair);
    memused = rwpSIZEALIGN(memused, overlapPairsResDesc.GetAlignment());
    void *overlapPairsMem = reinterpret_cast<char *>(mem) + memused;
    memused += overlapPairsResDesc.GetSize();
    world->m_overlapPairs = PairSet::Initialize(rw::Resource(overlapPairsMem), wp.maxPart, wp.maxPair);

    rw::ResourceDescriptor drivePairsResDesc = PairSet::GetResourceDescriptor(wp.maxPart, wp.maxDrive);
    memused = rwpSIZEALIGN(memused, drivePairsResDesc.GetAlignment());
    void *drivePairsMem = reinterpret_cast<char *>(mem) + memused;
    memused += drivePairsResDesc.GetSize();
    world->m_drivePairs = PairSet::Initialize(rw::Resource(drivePairsMem), wp.maxPart, wp.maxDrive);

    //  World arrays
    memused = rwpSIZEALIGN(memused, rwp_WORLDALIGN);
    world->m_assembly = rwp_SUBALLOC(mem, memused, Assembly *, wp.maxAssembly);
    world->m_part = rwp_SUBALLOC(mem, memused, Part *, wp.maxPart);
    world->m_partToAssemblyIndex = rwp_SUBALLOC(mem, memused, unsigned int, wp.maxPart);
    world->m_nextIndex = rwp_SUBALLOC(mem, memused, unsigned int, wp.maxPart);

    //  Bit arrays for assemblies and parts, each one after the other in one block
    unsigned int assemblyWords = (wp.maxAssembly + 31) >> 5;
    unsigned int *bits = rwp_SUBALLOC(mem, memused, unsigned int, 4 * assemblyWords);
    world->m_assemblyAlloc.Initialize(bits, wp.maxAssembly);
    bits += assemblyWords;
    world->m_assemblyHasBBox.Initialize(bits, wp.maxAssembly);
    bits += assemblyWords;
    world->m_assemblyDirty.Initialize(bits, wp.maxAssembly);
    bits += assemblyWords;
    world->m_assemblyFound.Initialize(bits, wp.maxAssembly);

    unsigned int partWords = (wp.maxPart + 31) >> 5;
    bits = rwp_SUBALLOC(mem, memused, unsigned int, 7 * partWords);
    world->m_alloc.Initialize(bits, wp.maxPart);
    bits += partWords;
    world->m_hasBBox.Initialize(bits, wp.maxPart);
    bits += partWords;
    world->m_isStatic.Initialize(bits, wp.maxPart);
    bits += partWords;
    world->m_dirty.Initialize(bits, wp.maxPart);
    bits += partWords;
    world->m_needFreeze.Initialize(bits, wp.maxPart);
    bits += partWords;
    world->m_done.Initialize(bits, wp.maxPart);
    bits += partWords;
    world->m_seen.Initialize(bits, wp.maxPart);

#line 366
    rwASSERTM(memused==layout.total, ("Total size calculated in World::GetResourceDescriptor (%d bytes) does not match size used in World::Initialize (%d bytes).", layout.total, memused));

    world->m_overlapPairs->ClearAll();
    world->m_jointPairs->ClearAll();
    world->m_drivePairs->ClearAll();

    world->m_assemblyAlloc.UnsetAll();
    world->m_alloc.UnsetAll();
    world->m_dirty.UnsetAll();

    world->m_assemblyCount = 0;
    world->m_partCount = 0;
    world->m_jointCount = 0;
    world->m_driveCount = 0;

    return world;
}

/**
  \brief Releases the world: releases the contact generator and forgets the simulation and the
         assembly and part arrays (the memory belongs to the caller).
  \return  1.
*/
// 0x83440C28
unsigned int World::Release()
{
    if (m_contactGenerator)
    {
        m_contactGenerator->Release();
    }

    m_simulation = NULL;
    m_contactGenerator = NULL;
    m_assembly = NULL;
    m_part = NULL;
    return 1;
}

/**
  \brief Sets the workspace (the transient memory of the simulation and the contact generator).
  \param worldWorkspace  A workspace initialized for the same world parameters, or NULL to remove
                         the simulation's workspace.
*/
// 0x83441E08
void World::SetWorkspace(WorldWorkspace *worldWorkspace)
{
    m_worldWorkspace = worldWorkspace;

    if (worldWorkspace)
    {
        m_simulation->SetWorkspace(worldWorkspace->m_simulationWorkspace, worldWorkspace->m_maxJoint, worldWorkspace->m_maxDrive, worldWorkspace->m_maxContact);
        m_contactGenerator->SetWorkspace(rw::Resource(worldWorkspace->m_contactGeneratorWorkspace));
    }
    else
    {
        m_simulation->SetWorkspace(NULL, 0, 0, 0);
    }
}

/**
  \brief Tests whether an assembly is registered with this world.
  \param assembly  The assembly.
  \return          1 if the assembly is correctly registered with the world, 0 otherwise.
*/
// 0x83440C78
unsigned int World::ContainsAssembly(const Assembly &assembly) const
{
    unsigned int i;
#if defined(SK8_PC)
    // `&assembly != NULL` is folded to true by clang (a reference cannot be bound to *NULL in
    // well-defined C++); the console compiler tested it (a caller passing *NULL got 0). The address
    // passes through an empty asm, which clang cannot see through, to keep the test.
    const Assembly *pAssembly = &assembly;
    __asm__("" : "+r"(pAssembly));
    return (pAssembly != NULL && (i = pAssembly->GetWorldIndex()) < m_maxAssembly &&
            m_assembly[i] == pAssembly && m_assemblyAlloc[i]);
#else
    return (&assembly != NULL && (i = assembly.GetWorldIndex()) < m_maxAssembly &&
            m_assembly[i] == &assembly && m_assemblyAlloc[i]);
#endif
}

/**
  \brief Links an overlap pair for every two overlapping parts of two assemblies (or every two
         parts of one assembly) of which at least one is dirty.

  Within one assembly the assembly's culling table excludes pairs of parts; between two assemblies
  the world's group culling table can exclude the whole assembly pair.
  \param assemblyIndex0  Index of an assembly.
  \param assemblyIndex1  Index of an assembly (may be assemblyIndex0).
  \return                Number of overlap pairs added.
*/
// 0x83440CE0
unsigned int World::BuildPartOverlaps(unsigned int assemblyIndex0, unsigned int assemblyIndex1)
{
    unsigned int i, j, numPairsAdded = 0, numPairsLost = 0;
    unsigned int numParts0, numParts1;
    unsigned int partIndex0, partIndex1;
    const rw::BitTable *cullingTable;

    numParts0 = m_assembly[assemblyIndex0]->GetNumParts();
    numParts1 = m_assembly[assemblyIndex1]->GetNumParts();

    if (assemblyIndex0 == assemblyIndex1)
    {
        // Self collision: use the intra assembly culling table and don't duplicate pairs.
        cullingTable = m_assembly[assemblyIndex0]->GetCullingTable();
        for (i = 1; i < numParts0; ++i)
        {
            partIndex0 = GetPartIndex(m_assembly[assemblyIndex0]->Part(i));
            if (m_hasBBox[partIndex0])
            {
                for (j = 0; j < i; ++j)
                {
                    partIndex1 = GetPartIndex(m_assembly[assemblyIndex1]->Part(j));
                    if ((m_dirty[partIndex0] || m_dirty[partIndex1]) &&
                        !(cullingTable && cullingTable->GetBit(i, j)) &&
                        m_hasBBox[partIndex1] &&
                        m_partBBox[partIndex0].Overlaps(m_partBBox[partIndex1]))
                    {
                        if (m_overlapPairs->LinkParts(partIndex0, partIndex1, PAIR_NEW) != static_cast<unsigned int>(PairSet::NULL_PAIR))
                        {
                            ++numPairsAdded;
                        }
                        else
                        {
                            ++numPairsLost;
                        }
                    }
                }
            }
        }
    }
    else
    {
        // Test the inter-assembly culling table
        if (m_groupCullingTable)
        {
            i = static_cast<unsigned int>(m_assembly[assemblyIndex0]->GetGroup());
            j = static_cast<unsigned int>(m_assembly[assemblyIndex1]->GetGroup());
            if (m_groupCullingTable->GetBit(i, j))
            {
                return 0;                   // RETURN -- assembly pair culled
            }
        }

        // All pairs between two different assemblies
        for (i = 0; i < numParts0; ++i)
        {
            partIndex0 = GetPartIndex(m_assembly[assemblyIndex0]->Part(i));
            if (m_hasBBox[partIndex0])
            {
                for (j = 0; j < numParts1; ++j)
                {
                    partIndex1 = GetPartIndex(m_assembly[assemblyIndex1]->Part(j));
                    if ((m_dirty[partIndex0] || m_dirty[partIndex1]) &&
                        m_hasBBox[partIndex1] &&
                        m_partBBox[partIndex0].Overlaps(m_partBBox[partIndex1]))
                    {
                        if (m_overlapPairs->LinkParts(partIndex0, partIndex1, PAIR_NEW) != static_cast<unsigned int>(PairSet::NULL_PAIR))
                        {
                            ++numPairsAdded;
                        }
                        else
                        {
                            ++numPairsLost;
                        }
                    }
                }
            }
        }
    }

    // Report pairs lost for want of pair memory, once per 20 more lost than reported before.
    static unsigned int maxLost = 0;
    static unsigned int totalLost = 0;

    if (numPairsAdded > 0)
    {
        if (totalLost > maxLost)
        {
            maxLost = totalLost + 20;
#line 612
            rwMESSAGE(("Some overlap pairs are ignored.  MaxPair is %d, but needs to be at least %d.", m_maxPair, m_maxPair + maxLost));
        }
        totalLost = 0;
    }
    totalLost += numPairsLost;

    return numPairsAdded;
}

/**
  \brief Removes all overlap, joint and drive pairs of the parts of an assembly.
  \param assemblyIndex  Index of the assembly.
*/
// 0x83441108
void World::RemoveAssemblyOverlapsAndJoints(unsigned int assemblyIndex)
{
    unsigned int numpart, partIndex, i, numJointsRemoved = 0, numDrivesRemoved = 0;

    numpart = m_assembly[assemblyIndex]->GetNumParts();

    for (i = 0; i < numpart; ++i)
    {
        partIndex = GetPartIndex(m_assembly[assemblyIndex]->Part(i));
        m_overlapPairs->UnlinkPart(partIndex);
        numJointsRemoved += m_jointPairs->UnlinkPart(partIndex);
        numDrivesRemoved += m_drivePairs->UnlinkPart(partIndex);
    }

    m_jointCount -= numJointsRemoved;
    m_driveCount -= numDrivesRemoved;
}

/**
  \brief Generates the overlap pairs between an assembly and the assemblies the octree finds in a
         bounding box (and within the assembly itself if it is in the octree).

  A found assembly with a lower index that is dirty is skipped: its own call makes those pairs.
  \param assemblyIndex  Index of the assembly.
  \param bbox           The bounding box of the assembly.
  \return               Number of overlap pairs generated.
*/
// 0x834411B8
unsigned int World::BuildAssemblyOverlaps(unsigned int assemblyIndex, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
{
    unsigned int numOverlap = 0;

    m_assemblyFound.UnsetAll();
    unsigned int otherIndex;
    rw::collision::Octree::BBoxQuery query(m_octree, bbox);

    while (query.GetNext(otherIndex))
    {
        if (otherIndex >= assemblyIndex || !m_assemblyDirty[otherIndex])
        {
            m_assemblyFound.Set(otherIndex);
        }
    }

    rw::BitArray::Iterator it;
    for (it = m_assemblyFound.Begin(); it.FindOne(m_assemblyFound.End()); ++it)
    {
        numOverlap += BuildPartOverlaps(assemblyIndex, m_assemblyFound.GetIndex(it));
    }

    return numOverlap;
}

/**
  \brief Recomputes the bounding box of a part and sets its hasBBox flag.

  A movable part's box is padded (by the contact generator's padding for the part, then by the
  persistence padding), and is kept as it was while it still contains the new unpadded-by-
  persistence box.
  \param part       The part.
  \param partIndex  A valid part index.
  \return           1 if the bounding box (or its existence) changed, 0 otherwise.
*/
// 0x83441EA8
unsigned int World::ComputeBBoxForPart(const Part &part, unsigned int partIndex)
{
    rw::math::vpu::Matrix44Affine transform = part.GetTransform();
    AABBox newBBox;

    if (part.GetVolume()->GetBBox(&transform, 0, newBBox))
    {
        if (!m_isStatic[partIndex])
        {
            rw::math::vpu::VecFloat padding = m_contactGenerator->ComputePaddingForPart(part);

            // Pad bbox
            newBBox.m_min -= rw::math::vpu::Vector3(padding, padding, padding);
            newBBox.m_max += rw::math::vpu::Vector3(padding, padding, padding);

            // Persistence check
            if (m_hasBBox[partIndex] && m_partBBox[partIndex].Contains(newBBox))
            {
                // No need to update
                return 0;
            }

            m_partBBox[partIndex] = newBBox;
            m_partBBox[partIndex].m_min -= rw::math::vpu::Vector3(m_persistencePadding, m_persistencePadding, m_persistencePadding);
            m_partBBox[partIndex].m_max += rw::math::vpu::Vector3(m_persistencePadding, m_persistencePadding, m_persistencePadding);
        }
        else
        {
            m_partBBox[partIndex] = newBBox;
        }

        m_hasBBox.Set(partIndex);
        return 1;
    }
    else if (m_hasBBox[partIndex])
    {
        // Previously had a bbox, now it doesn't: return 1 so that the overlaps are updated.
        m_hasBBox.Unset(partIndex);
        return 1;
    }

    // Nothing updated
    return 0;
}

/**
  \brief Computes the bounding box of an assembly, the union of its parts' boxes (which must
         already be computed), and sets or clears its hasBBox flag.
  \param assemblyIndex  Index of the assembly.
  \param assemblyBBox   Receives the bounding box.
  \return               0 if no part of the assembly has a bounding box.
*/
// 0x834420E0
unsigned int World::ComputeBBoxForAssembly(unsigned int assemblyIndex, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &assemblyBBox)
{
    unsigned int foundbbox = 0;
    unsigned int i, partIndex, numpart;

    numpart = m_assembly[assemblyIndex]->GetNumParts();

    for (i = 0; i < numpart; ++i)
    {
        partIndex = GetPartIndex(m_assembly[assemblyIndex]->Part(i));

        if (m_hasBBox[partIndex])
        {
            if (!foundbbox)
            {
                foundbbox = 1;
                assemblyBBox = m_partBBox[partIndex];
            }
            else
            {
                assemblyBBox = Union(assemblyBBox, m_partBBox[partIndex]);
            }
        }
    }

    if (foundbbox)
    {
        m_assemblyHasBBox.Set(assemblyIndex);
    }
    else
    {
        m_assemblyHasBBox.Unset(assemblyIndex);
    }

    return foundbbox;
}

/**
  \brief Computes the bounding box of an assembly and inserts, updates or removes it in the octree
         (an assembly none of whose parts has a box is not in the octree).
  \param assemblyIndex  Index of the assembly.
*/
// 0x834421F8
void World::ComputeBBoxForAssemblyAndUpdateInOctree(unsigned int assemblyIndex)
{
    AABBox bbox;

    if (m_assemblyHasBBox[assemblyIndex])
    {
        if (ComputeBBoxForAssembly(assemblyIndex, bbox))
        {
            m_octree->Update(assemblyIndex, bbox);
        }
        else
        {
            m_octree->Remove(assemblyIndex);
        }
    }
    else if (ComputeBBoxForAssembly(assemblyIndex, bbox))
    {
        m_octree->Insert(assemblyIndex, bbox);
    }
}

/**
  \brief Finds the first zero bit of a bit array (a free slot, as in m_alloc).
  \param bits  The bit array.
  \return      Index of the first zero, or the size of the array if there is none.
*/
// 0x83441310
static unsigned int rwp_FirstZero(rw::BitArray &bits)
{
    rw::BitArray::Iterator it = bits.Begin();
    it.FindZero(bits.End());
    return bits.GetIndex(it);
}

/**
  \brief Inserts an assembly: adds it to the simulation, allocates world indices for it and its
         parts, computes their bounding boxes, puts the assembly in the octree and links the
         pairs of its internal joints and drives.
  \param assembly   An assembly not yet added to a simulation.
  \param bodyState  State of the new bodies, STATIC_BODY or ACTIVE_BODY.
*/
// 0x83442298
void World::InsertAssembly(Assembly &assembly, BodyState bodyState)
{
#line 914
    rwASSERTM(!ContainsAssembly(assembly), ("Assembly is already in the world."));

    unsigned int assemblyIndex;
    unsigned int i, partIndex, numpart;

    numpart = assembly.GetNumParts();
#line 921
    rwASSERTM(bodyState == STATIC_BODY || bodyState == ACTIVE_BODY, ("bodyState must be either ACTIVE_BODY or STATIC_BODY."));
    rwASSERTM(numpart > 0, ("Assembly must have at least one part."));
    rwASSERTM(assembly.Part(0).GetBody()==0, ("Assembly is already added to simulation."));

    assemblyIndex = rwp_FirstZero(m_assemblyAlloc);
#line 927
    rwASSERTM(assemblyIndex < m_maxAssembly, ("Insufficient assembly memory."));

    //  Finish registration of the assembly
    assembly.SetWorldIndex(assemblyIndex);
    assembly.AddToSimulation(m_simulation, bodyState);
    m_assemblyAlloc.Set(assemblyIndex);
    m_assemblyHasBBox.Unset(assemblyIndex);
    m_assembly[assemblyIndex] = &assembly;
    m_assemblyCount++;

    //  Mark all parts allocated
    for (i = 0; i < numpart; ++i)
    {
        partIndex = rwp_FirstZero(m_alloc);
#line 943
        rwASSERTM(partIndex < m_maxPart, ("Insufficient part memory."));
        m_alloc.Set(partIndex);
        m_partCount++;
        m_part[partIndex] = &assembly.Part(i);
        m_part[partIndex]->SetWorldIndex(partIndex);
        m_dirty.Set(partIndex);
        m_hasBBox.Unset(partIndex);

        // The body's tag is the world index of its part (see GetPartFromBody).
        assembly.Part(i).GetBody()->SetTag(partIndex);
        m_partToAssemblyIndex[partIndex] = assemblyIndex;
        if (assembly.Part(i).GetBody()->GetState() == STATIC_BODY)
        {
            m_isStatic.Set(partIndex);
        }
        else
        {
            m_isStatic.Unset(partIndex);
        }
        ComputeBBoxForPart(assembly.Part(i), partIndex);
    }

    ComputeBBoxForAssemblyAndUpdateInOctree(assemblyIndex);

    //  Create links for all assembly internal joints.
#line 972
    rwASSERT((m_jointCount + assembly.GetNumJoints()) <= m_maxJoint);
    for (i = 0; i < assembly.GetNumJoints(); ++i)
    {
        m_jointPairs->LinkParts(GetPartIndex(*assembly.JointedPair(i).GetParent()),
                                GetPartIndex(*assembly.JointedPair(i).GetChild()), 0);
        m_jointCount++;
    }

    //  Create links for all assembly internal drives.
#line 983
    rwASSERT((m_driveCount + assembly.GetNumDrives()) <= m_maxDrive);
    for (i = 0; i < assembly.GetNumDrives(); ++i)
    {
        m_drivePairs->LinkParts(GetPartIndex(*assembly.DrivenPair(i).GetParent()),
                                GetPartIndex(*assembly.DrivenPair(i).GetChild()), 0);
        m_driveCount++;
    }
}

/**
  \brief Removes an assembly from the world and from the simulation.
  \warning Joints and drives inserted with InsertJoint/InsertDrive that are attached to its parts
           must be removed first.
  \param assembly  The assembly to remove.
*/
// 0x83444550
void World::RemoveAssembly(Assembly &assembly)
{
#line 1013
    rwASSERTM(ContainsAssembly(assembly), ("Assembly is not in the world."));

    unsigned int assemblyIndex, i, numpart;

    numpart = assembly.GetNumParts();
    assemblyIndex = assembly.GetWorldIndex();

    // Clear dirty flags, just in case
    SetAssemblyDirty(assembly, 0);
    RemoveAssemblyOverlapsAndJoints(assemblyIndex);
    m_assembly[assemblyIndex]->RemoveFromSimulation(m_simulation);

    if (m_assemblyHasBBox[assemblyIndex])
    {
        m_octree->Remove(assemblyIndex);
    }

    for (i = 0; i < numpart; ++i)
    {
        m_alloc.Unset(GetPartIndex(m_assembly[assemblyIndex]->Part(i)));
    }

    m_assemblyAlloc.Unset(assemblyIndex);
    m_assemblyCount--;
    m_partCount -= numpart;
}

/**
  \brief Gets the stored bounding box of an assembly (from the octree).
  \param assembly  An assembly in the world.
  \return          The bounding box, or NULL if the assembly has none.
*/
// 0x83441388
const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *World::GetAssemblyBBox(const Assembly &assembly) const
{
#line 1076
    rwASSERTM(ContainsAssembly(assembly), ("Assembly is not in the world."));
    if (m_assemblyHasBBox[assembly.GetWorldIndex()])
    {
        return m_octree->GetEntryBBox(assembly.GetWorldIndex());
    }

    return NULL;
}

/**
  \brief Changes a part to or from static: its body is added to the simulation again in the new
         state.
  \param partIndex   The index of the part in the world.
  \param staticFlag  New value of the static flag.
*/
// 0x83442960
void World::ChangePartStatic(unsigned int partIndex, unsigned int staticFlag)
{
    if (staticFlag)
    {
        if (m_isStatic[partIndex])
        {
            return;                         // RETURN - part already is static
        }
        m_isStatic.Set(partIndex);
    }
    else
    {
        if (!m_isStatic[partIndex])
        {
            return;                         // RETURN - part already is not static
        }
        m_isStatic.Unset(partIndex);
    }

    m_part[partIndex]->RemoveFromSimulation(m_simulation);
    m_part[partIndex]->AddToSimulation(m_simulation, staticFlag ? STATIC_BODY : ACTIVE_BODY);
    m_part[partIndex]->GetBody()->SetTag(partIndex);
}

/**
  \brief Sets the static flag of every part of an assembly.
  \param assembly    An assembly in the world.
  \param staticFlag  New value of the static flag.
*/
// 0x83442A08
void World::SetAssemblyStatic(const Assembly &assembly, unsigned int staticFlag)
{
#line 1142
    rwASSERTM(ContainsAssembly(assembly), ("Assembly is not in the world."));

    unsigned int i, numpart;
    numpart = assembly.GetNumParts();
    for (i = 0; i < numpart; ++i)
    {
        ChangePartStatic(GetPartIndex(assembly.Part(i)), staticFlag);
    }
}

/**
  \brief Sets the static flag of one part.
  \param part        A part in the world.
  \param staticFlag  New value of the static flag.
*/
// 0x83442AF8
void World::SetPartStatic(const Part &part, unsigned int staticFlag)
{
    ChangePartStatic(GetPartIndex(part), staticFlag);
}

/**
  \brief Marks every part of an assembly dirty (moved, or its culling changed), so that its
         bounding box and overlaps are updated in the next world step; does not change the
         active/frozen state.
  \param assembly   An assembly in the world.
  \param dirtyFlag  New value of the dirty flag.
*/
// 0x83442B40
void World::SetAssemblyDirty(const Assembly &assembly, unsigned int dirtyFlag)
{
#line 1191
    rwASSERTM(ContainsAssembly(assembly), ("Assembly is not in the world."));

    unsigned int i, numpart;
    numpart = assembly.GetNumParts();
    for (i = 0; i < numpart; ++i)
    {
        SetPartDirty(assembly.Part(i), dirtyFlag);
    }
}

/**
  \brief Marks a part dirty (its transform or culling changed outside of physics), so that its
         bounding box and overlaps are updated in the next world step; a dirty part also loses its
         bounding box until then.
  \param part       A part in the world.
  \param dirtyFlag  New value of the dirty flag.
*/
// 0x83441478
void World::SetPartDirty(const Part &part, unsigned int dirtyFlag)
{
    if (dirtyFlag)
    {
        m_dirty.Set(GetPartIndex(part));
        m_hasBBox.Unset(GetPartIndex(part));
    }
    else
    {
        m_dirty.Unset(GetPartIndex(part));
    }
}

/**
  \brief Inserts an "external" joint (not part of an assembly definition) between any two parts.
  \param joint  A joint not yet added to a simulation.
*/
// 0x83442C68
void World::InsertJoint(JointedPair &joint)
{
#line 1258
    rwASSERT(m_jointCount < m_maxJoint);
    joint.AddToSimulation(m_simulation);
    m_jointPairs->LinkParts(GetPartIndex(*joint.GetParent()), GetPartIndex(*joint.GetChild()), 0);
    m_jointCount++;
}

/**
  \brief Removes a joint inserted with InsertJoint.
  \param joint  The joint.
*/
// 0x834414F0
void World::RemoveJoint(JointedPair &joint)
{
    m_jointPairs->UnlinkParts(GetPartIndex(*joint.GetParent()), GetPartIndex(*joint.GetChild()));
    joint.RemoveFromSimulation(m_simulation);
    m_jointCount--;
}

/**
  \brief Inserts an "external" drive (not in an assembly definition) between any two parts; the
         assemblies of the parts must be in the world.
  \param drive  A driven pair not yet inserted.
*/
// 0x83441550
void World::InsertDrive(DrivenPair &drive)
{
#line 1308
    rwASSERT(m_driveCount < m_maxDrive);
    rwASSERT(!drive.GetDrive());    // drive must not already have been inserted
    drive.AddToSimulation(m_simulation);
    m_drivePairs->LinkParts(GetPartIndex(*drive.GetParent()), GetPartIndex(*drive.GetChild()), 0);
    m_driveCount++;
}

/**
  \brief Removes a drive inserted with InsertDrive.
  \param drive  The driven pair.
*/
// 0x83441650
void World::RemoveDrive(DrivenPair &drive)
{
    m_drivePairs->UnlinkParts(GetPartIndex(*drive.GetParent()), GetPartIndex(*drive.GetChild()));
    drive.RemoveFromSimulation(m_simulation);
    m_driveCount--;
}

/**
  \brief Gets the stored bounding box of a part.
  \param part  A part in the world.
  \return      The bounding box, or NULL if the part has none.
*/
// 0x834416B0
const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> *World::GetPartBBox(const Part &part) const
{
    if (m_hasBBox[GetPartIndex(part)])
    {
        return &m_partBBox[GetPartIndex(part)];
    }
    return NULL;
}

/**
  \brief Gets the first or next assembly, to iterate over the assemblies of the world
         (get the next one before removing the current one).
  \param assembly  The last assembly returned, or NULL to get the first.
  \return          The first or next assembly, or NULL if there are no more.
*/
// 0x83441720
Assembly *World::NextAssembly(const Assembly *assembly) const
{
    rw::BitArray::ConstIterator it;
    if (assembly == NULL)
    {
        it = m_assemblyAlloc.Begin();
    }
    else
    {
#line 1409
        rwASSERTM(ContainsAssembly(*assembly), ("Assembly is not in the world."));
        it = m_assemblyAlloc.GetIterator(assembly->GetWorldIndex());
        ++it;
    }

    if (it.FindOne(m_assemblyAlloc.End()))
    {
        return m_assembly[m_assemblyAlloc.GetIndex(it)];
    }
    return NULL;
}

/// The simulation of the world.
// 0x83441868
Simulation &World::Simulation() const
{
    return *m_simulation;
}

/// The contact generator of the world.
// 0x83441870
ContactGenerator &World::ContactGenerator() const
{
    return *m_contactGenerator;
}

/**
  \brief Builds the starting set of active parts from the simulation's active bodies: each is
         marked dirty, and put on the active list (and seen) unless its body has cooled down
         enough to be frozen, in which case it is marked "need freeze" (frozen at the end of the
         update unless something active touches it). First step of WorldUpdate.
*/
// 0x83441878
void World::QuerySimulationToSetFlags()
{
    m_needFreeze.UnsetAll();
    m_active = rwpENDOFLIST;
    m_seen.UnsetAll();

    const RigidBody *anchor = m_simulation->GetActiveBodyAnchor();
    unsigned int maxCoolDown = m_simulation->GetCoolDown();

    for (const RigidBody *body = anchor->GetRight(); body != anchor; body = body->GetRight())
    {
        unsigned int partIndex = body->GetTag();
#line 1507
        rwASSERTM(partIndex < m_maxPart && m_alloc[partIndex], ("Body tag %d is not a valid part index.", partIndex));
        m_dirty.Set(partIndex);

        if (body->GetCoolDown() >= maxCoolDown)
        {
            m_needFreeze.Set(partIndex);
        }
        else
        {
            AddToList(m_active, partIndex);
            m_seen.Set(partIndex);
        }
    }
}

/**
  \brief Recomputes the bounding box of each dirty part; each part whose box changed loses its
         overlap pairs and marks its assembly dirty, the others are no longer dirty (still inside
         their persistent box).
*/
// 0x83442D20
void World::RecomputeBBoxesForDirtyParts()
{
    unsigned int partIndex;
    rw::BitArray::Iterator it;

    m_assemblyDirty.UnsetAll();

    for (it = m_dirty.Begin(); it.FindOne(m_dirty.End()); ++it)
    {
        partIndex = m_dirty.GetIndex(it);
#line 1549
        rwASSERTM(m_alloc[partIndex], ("Part id %d dirty flag is set, but id is not allocated.", partIndex));

        if (ComputeBBoxForPart(*m_part[partIndex], partIndex))
        {
            m_overlapPairs->UnlinkPart(partIndex);
            m_assemblyDirty.Set(m_partToAssemblyIndex[partIndex]);
        }
        else
        {
            // Part not considered dirty as it's still inside its persistent bbox
            m_dirty.Unset(partIndex);
        }
    }
}

/**
  \brief Recomputes the bounding box of each dirty assembly (the union of its parts' boxes) and
         updates it in the octree.
*/
// 0x83442EB8
void World::RecomputeBBoxesForDirtyAssemblies()
{
    rw::BitArray::Iterator it;

    for (it = m_assemblyDirty.Begin(); it.FindOne(m_assemblyDirty.End()); ++it)
    {
        ComputeBBoxForAssemblyAndUpdateInOctree(m_assemblyDirty.GetIndex(it));
    }
}

/**
  \brief Recomputes the overlap pairs of every dirty assembly that has a bounding box, then clears
         the dirty flags of all parts.
*/
// 0x834419D8
void World::RecomputeOverlapsForDirty()
{
    unsigned int assemblyIndex;
    rw::BitArray::Iterator it;

    for (it = m_assemblyDirty.Begin(); it.FindOne(m_assemblyDirty.End()); ++it)
    {
        assemblyIndex = m_assemblyDirty.GetIndex(it);
        if (m_assemblyHasBBox[assemblyIndex])
        {
            BuildAssemblyOverlaps(assemblyIndex, *m_octree->GetEntryBBox(assemblyIndex));
        }
    }

    // Can now mark parts as non-dirty
    m_dirty.UnsetAll();
}

/**
  \brief Active set closure: gives the contact generator every overlap pair of an active part,
         then of the parts paired (overlap, joint or drive) with those, and so on, one layer at a
         time, until no more are found or a limit is reached.

  When all pairs of a part are generated it is marked "done", so that no pair is generated twice.
  A part that is not static and not yet "seen" goes on the list of the next layer. A part reached
  in a later layer is kept from freezing if it was to freeze, or put on the m_needThaw list to be
  activated (ActivateAndFreezeAsNeeded). On input m_active lists the active parts that are not
  cool and m_seen has them; the cool ones are in m_needFreeze. m_active, the next layer list and
  m_needThaw all link through m_nextIndex, so they must be disjoint.
  \param depthLimit      The depth limit: 0 generates pairs only between active parts and other
                         parts, 1 also activates any part overlapping an active part, and so on.
  \param pairCountLimit  Limit on the number of pairs generated.
  \param bodyCountLimit  Limit on the number of parts handled after the first layer.
*/
// 0x83442F88
void World::ActiveSetClosure(unsigned int depthLimit, unsigned int pairCountLimit, unsigned int bodyCountLimit)
{
    unsigned int partIndex, nextPartIndex;
    unsigned int currentList, nextList;
    unsigned int depth, numPairsAdded, bodyCount;
    unsigned int otherPartIndex;

    m_done.UnsetAll();
    currentList = m_active;
    numPairsAdded = 0;
    bodyCount = 0;
    m_needThaw = rwpENDOFLIST;
    m_contactGenerator->ResetPairStack();

    for (depth = 0; depth <= depthLimit && currentList != rwpENDOFLIST; ++depth)
    {
        nextList = rwpENDOFLIST;

        for (partIndex = currentList; partIndex != rwpENDOFLIST; partIndex = nextPartIndex)
        {
            if (++bodyCount > bodyCountLimit && depth > 0)
            {
                // RETURN -- body count limit
                return;
            }

            m_done.Set(partIndex);
            nextPartIndex = m_nextIndex[partIndex];

            //  When depth==0, we are handling the active parts.  When depth > 0, we are handling
            //  the parts that are not active, but are hit by an active part (indirectly if depth > 1).
            if (depth > 0)
            {
                if (m_needFreeze[partIndex])
                {
                    m_needFreeze.Unset(partIndex);
                }
                else
                {
                    AddToList(m_needThaw, partIndex);
                }
            }

            //  Do closure on overlap pairs, add each pair to the contactGen, and add all new parts
            //  to the nextList.
            // One iterator for the three loops (LinkIterator has no default constructor).
            PairSet::LinkIterator it = m_overlapPairs->PartLinksEnd();
            for (it = m_overlapPairs->PartLinksBegin(partIndex); it != m_overlapPairs->PartLinksEnd(); ++it)
            {
                otherPartIndex = it.GetOtherPartIndex();
                if (!m_done[otherPartIndex])
                {
                    if (++numPairsAdded > pairCountLimit)
                    {
                        return;
                    }

                    unsigned int pairIndex = it.GetPairIndex();
                    unsigned int maxPartIndex = (partIndex > otherPartIndex) ? partIndex : otherPartIndex;
                    unsigned int minPartIndex = (partIndex < otherPartIndex) ? partIndex : otherPartIndex;
                    if (!m_contactGenerator->AddPair(m_part[minPartIndex], m_part[maxPartIndex], pairIndex, m_overlapPairs->GetPairFlags(pairIndex)))
                    {
                        // RETURN -- No room for any more pairs
                        return;
                    }
                    m_overlapPairs->SetPairFlags(pairIndex, 0);    // clear the PAIR_NEW flag

                    if (!m_isStatic[otherPartIndex] && !m_seen[otherPartIndex])
                    {
                        AddToList(nextList, otherPartIndex);
                        m_seen.Set(otherPartIndex);
                    }
                }
            }

            //  Do closure on jointed pairs, and add all new parts to the nextList.
            for (it = m_jointPairs->PartLinksBegin(partIndex); it != m_jointPairs->PartLinksEnd(); ++it)
            {
                otherPartIndex = it.GetOtherPartIndex();
                if (!m_done[otherPartIndex])
                {
                    if (!m_isStatic[otherPartIndex] && !m_seen[otherPartIndex])
                    {
                        AddToList(nextList, otherPartIndex);
                        m_seen.Set(otherPartIndex);
                    }
                }
            }

            //  Do closure on driven pairs, and add all new parts to the nextList.
            for (it = m_drivePairs->PartLinksBegin(partIndex); it != m_drivePairs->PartLinksEnd(); ++it)
            {
                otherPartIndex = it.GetOtherPartIndex();
                if (!m_done[otherPartIndex])
                {
                    if (!m_isStatic[otherPartIndex] && !m_seen[otherPartIndex])
                    {
                        AddToList(nextList, otherPartIndex);
                        m_seen.Set(otherPartIndex);
                    }
                }
            }
        }

        currentList = nextList;
    }
}

/**
  \brief Activates the parts on the m_needThaw list and freezes the parts still marked "need
         freeze". Last step of WorldUpdate.
*/
// 0x83441AE0
void World::ActivateAndFreezeAsNeeded()
{
    unsigned int partIndex;

    for (partIndex = m_needThaw; partIndex != rwpENDOFLIST; partIndex = m_nextIndex[partIndex])
    {
        RigidBody *body = m_part[partIndex]->GetBody();
#line 1824
        rwASSERT(body);
        body->GetSimulation()->ActivateRigidBody(body);
    }

    rw::BitArray::Iterator it;
    for (it = m_needFreeze.Begin(); it.FindOne(m_needFreeze.End()); ++it)
    {
        m_part[m_needFreeze.GetIndex(it)]->Freeze();
    }
}

/**
  \brief Updates the world without stepping the simulation: sets the active set from the
         simulation, updates the bounding boxes, the octree and the overlap pairs of everything
         dirty, gives the contact generator its pairs by active set closure, and activates and
         freezes parts as needed.
*/
// 0x83443760
void World::WorldUpdate()
{
    QuerySimulationToSetFlags();
    RecomputeBBoxesForDirtyParts();
    RecomputeBBoxesForDirtyAssemblies();
    RecomputeOverlapsForDirty();
    ActiveSetClosure(m_maxDepth, m_maxPair, m_maxPart);
    ActivateAndFreezeAsNeeded();
}

/**
  \brief Steps the world: the world update (as WorldUpdate), then the collision update of the
         contact generator and the simulation update.
*/
// 0x834437C0
void World::Step()
{
#line 1903
    rwASSERTM(m_simulation && m_contactGenerator, ("World solver is not set."));
    QuerySimulationToSetFlags();
    RecomputeBBoxesForDirtyParts();
    RecomputeBBoxesForDirtyAssemblies();
    RecomputeOverlapsForDirty();
    ActiveSetClosure(m_maxDepth, m_maxPair, m_maxPart);
    ActivateAndFreezeAsNeeded();
    m_contactGenerator->CollisionUpdate();
    m_simulation->SimulationUpdate();
}

} // namespace physics
} // namespace rw
