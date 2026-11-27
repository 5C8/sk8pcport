// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The contact generator: the near-field collision of the pairs of parts found by the far-field,
/// which adds the resulting contacts to the simulation. Also holds the physics enums this
/// version keeps here (body states, drive, swing and twist types, spying flags) and the world
/// memory layouts.
///
/// The #line directives give the asserts the line numbers the binary passes (their places in the
/// original header).

#ifndef RW_PHYSICS_CONTACTGENERATOR_H
#define RW_PHYSICS_CONTACTGENERATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pair.h"
#include "rw/collision/volumevolumequery.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/bittable/bittable.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"

/// Alignment of the data cached per pair (vector alignment).
#define RWPPAIRCACHEDDATAALIGNMENT 16

namespace rw {
namespace collision {

struct PrimitivePairIntersectResult;
class Volume;

} // namespace collision

namespace physics {

class Material;
class PairCachedContactData;
class PairCachedFrameData;
class Part;
class RigidBody;
class Simulation;

/// Arena object type identifiers of the physics objects (serialized through rw::core::arena).
enum ArenaObjectType
{
    OBJECTTYPE_NA = 262144,
    OBJECTTYPE_PART = 262145,
    OBJECTTYPE_PARTDEFINITION = 262146,
    OBJECTTYPE_JOINTEDPAIR = 262147,
    OBJECTTYPE_JOINTLIMIT = 262148,
    OBJECTTYPE_JOINTSKELETON = 262149,
    OBJECTTYPE_ASSEMBLY = 262150,
    OBJECTTYPE_ASSEMBLYDEFINITION = 262151,
    OBJECTTYPE_FORCEENUMSIZEINT = 2147483647,
};

/// State of a rigid body in the simulation (STATE_FILTER masks the state; SPY_BODY is a flag).
enum BodyState
{
    FREE_BODY = 0,
    STATIC_BODY = 1,
    FROZEN_BODY = 2,
    ACTIVE_BODY = 4,
    STATE_FILTER = 7,
    SPY_BODY = 8,
    BS_FORCE_ENUM_SIZE = 2147483647,
};

/**
The contact generator. It runs the collision queries of the part pairs submitted by the far-field
collision (AddPair), adds the resulting contacts to the simulation and can look ahead in time for
fast-moving bodies (time of impact). Per pair it can cache contact points or part frames between
updates (CachingMode).
*/
class ContactGenerator
{
public:
    /// What is cached per pair between collision updates.
    enum CachingMode
    {
        CACHING_NONE = 0,
        CACHING_FRAMES = 1,
        CACHING_CONTACTS = 2,
        CACHING_FORCEENUMSIZEINT = 2147483647,
    };

    typedef void (*DebugLineHook)(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, rw::RGBA);
    static const float DEFAULT_MAXANGDISPPERLOOKAHEAD;
    static const float DEFAULT_MINIMUMLOOKAHEADSTEP;
    static const unsigned int DEFAULT_MAXLOOKAHEADITERATIONS = 0;
private:
    rw::collision::VolumeVolumeQuery *m_vvq;
    unsigned int m_numIntersections;
    void *m_queryMemory;
    Simulation *m_stasis;
    Pair *m_pairs;
    // The per-pair cache, of the type the caching mode selects.
    union
    {
        PairCachedContactData *m_pairCachedContactData;
        PairCachedFrameData *m_pairCachedFrameData;
    };
    unsigned int m_maxQueryStackDepth;
    unsigned int m_maxQueryResults;
    unsigned int m_maxpairs;
    unsigned int m_paircount;
    const rw::BitTable *m_volumeCullingTable;
    ContactGenerator::CachingMode m_cachingMode;
    ContactGenerator::CachingMode m_initCachingMode;
    void (*m_addDebugLineHook)(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, rw::RGBA);
    float m_maxAngDispPerLookAhead;
    float m_minimumLookAheadStep;
    unsigned int m_maxLookAheadIterations;
    float m_minPadding;
    rw::math::vpu::Vector3 classPadding[8];

    ContactGenerator();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const unsigned int maxPairs, const unsigned int maxQueryStackDepth, const unsigned int maxQueryResults, ContactGenerator::CachingMode cachingMode);

    static ContactGenerator *Initialize(const rw::Resource &resource, const unsigned int maxPairs, const unsigned int maxQueryStackDepth, const unsigned int maxQueryResults, ContactGenerator::CachingMode cachingMode);

    void SetWorkspace(const rw::Resource &resource);

    unsigned int Release();

    /**
      \brief Sets the simulation the contacts are added to.
      \param stasis  The simulation.
    */
    // 0x83440890
    void SetSimulation(Simulation *stasis)
    {
#line 469
        rwASSERT(stasis);
        m_stasis = stasis;
    }

    // 0x83439C38
    Simulation *GetSimulation()
    {
        return m_stasis;
    }

    /**
      \brief Removes all pairs. The volume-volume query is initialized again in its own memory,
      which empties its buffers.
    */
    // 0x82D12C50
    void ResetPairStack()
    {
        m_vvq = rw::collision::VolumeVolumeQuery::Initialize(rw::Resource(m_vvq), m_maxQueryStackDepth, m_maxQueryResults);
        m_paircount = 0;
    }

    // 0x82D07D40
    unsigned int GetPairCount() const
    {
        return m_paircount;
    }

    /**
      \brief Adds a pair of parts to collide in the next collision update.
      \param pa         The first part.
      \param pb         The second part.
      \param pairIndex  Index of the pair in the caller's pair management (selects its cache entry).
      \param pairFlags  PairFlags of the pair.
      \return           1 if the pair was added, 0 if the pair buffer is full.
    */
    // 0x82D07D50
    unsigned int AddPair(Part *pa, Part *pb, unsigned int pairIndex, unsigned int pairFlags)
    {
#line 546
        rwASSERT(pa);
        rwASSERT(pb);
        if (m_paircount == m_maxpairs)
        {
            return 0;
        }
        rw::physics::Pair &pair = m_pairs[m_paircount++];
        pair.SetParts(pa, pb);
        pair.SetIndex(pairIndex);
        pair.SetFlags(pairFlags);
        return 1;
    }

    const rw::physics::Pair &Pair(unsigned int) const;

    /**
      \brief Gets a pair added since the last reset.
      \param index  Index of the pair, below GetPairCount().
    */
    // 0x82D07EE0
    rw::physics::Pair &Pair(unsigned int index)
    {
#line 706
        rwASSERT(index < m_paircount);
        return m_pairs[index];
    }

    void CollisionQuery(const RigidBody *bodya, const RigidBody *bodyb, const rw::collision::Volume *voluma, const rw::collision::Volume *volumb, const rw::math::vpu::Matrix44Affine &partFrameA, const rw::math::vpu::Matrix44Affine &partFrameB, unsigned int pairIndex, unsigned int pairFlags);

    void CollisionQuery(const rw::physics::Pair *pair);

    void PairAggregatesCollisionQuery(const rw::physics::Pair *pair);

    float EstimateTimeOfImpact(rw::collision::PrimitivePairIntersectResult *ppir, const RigidBody *body1, const RigidBody *body2, const rw::math::vpu::Vector3 &com1, const rw::math::vpu::Vector3 &com2);

    static rw::math::vpu::Matrix44Affine IntegrateBodyTransform(const RigidBody *body, float deltatime);

    void RewindIntersection(rw::collision::PrimitivePairIntersectResult *ppir, float deltatime, const RigidBody *body1, const RigidBody *body2);

    unsigned int AddContactsToSimulation(rw::physics::Pair *pair, unsigned int tag);

    unsigned int AddIntersectionToSimulation(rw::collision::PrimitivePairIntersectResult *ppir, const RigidBody *body1, const RigidBody *body2, const Material &mat, unsigned int tag);

    unsigned int CollisionUpdate();

    // 0x82D07EA0
    void SetVolumeCullingTable(const rw::BitTable *bitTable)
    {
        m_volumeCullingTable = bitTable;
    }

    void SetCachingMode(const ContactGenerator::CachingMode);

    // 0x82D07EB0
    const rw::BitTable *GetVolumeCullingTable() const
    {
        return m_volumeCullingTable;
    }

    // 0x82D07EC0
    unsigned int GetNumIntersections() const
    {
        return m_numIntersections;
    }

    const rw::collision::PrimitivePairIntersectResult *GetIntersectionResultsBuffer() const;

    // 0x82D07ED0
    rw::collision::PrimitivePairIntersectResult *GetIntersectionResultsBuffer()
    {
        return m_vvq->m_intersectionBuffer;
    }

    float GetMaxAngularDisplacementPerLookAhead() const;

    void SetMaxAngularDisplacementPerLookAhead(float);

    float GetMinimumLookAheadStep() const;

    void SetMinimumLookAheadStep(float);

    unsigned int GetMaxLookAheadIterations() const;

    // 0x82D07F98
    void SetMaxLookAheadIterations(unsigned int iterations)
    {
        m_maxLookAheadIterations = iterations;
    }

    // 0x82D07FA8
    float GetMinPadding() const
    {
        return m_minPadding;
    }

    // 0x82D07FB8
    void SetMinPadding(float minpadding)
    {
        m_minPadding = minpadding;
    }

    float ComputePaddingForPart(const Part &part);

    static float ComputePadding(const RigidBody *bodya, const RigidBody *bodyb, const rw::collision::Volume *voluma, const rw::collision::Volume *volumb, float minpadding);

    void SetAddDebugLineHook(void (*)(const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, rw::RGBA));

private:
    /**
      \brief Draws a debug line through the debug line hook, if one is set.
    */
    // 0x83439C10
    void AddDebugLine(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, rw::RGBA clr)
    {
        if (m_addDebugLineHook != NULL)
        {
            m_addDebugLineHook(p1, p2, clr);
        }
    }

    void AddDebugFrame(const rw::math::vpu::Matrix44Affine &, rw::RGBA, float);
};

/// How a drive is solved: off, as a damped spring (soft) or as a damped position constraint (hard).
enum DriveType
{
    NO_DRIVE = 0,
    SOFT_DRIVE = 1,
    HARD_DRIVE = 2,
    DRIVE_FORCE_ENUM_SIZE = 2147483647,
};

/// The space a vector given to a rigid body (impulse, displacement) is expressed in.
enum InputSpace
{
    WORLD_SPACE = 0,
    BODY_SPACE = 1,
    IS_FORCE_ENUM_SIZE = 2147483647,
};

/// Contacts cached per pair between collision updates (CACHING_CONTACTS): the contact points on
/// both bodies and the separating normal.
class PairCachedContactData
{
public:
    rw::math::vpu::Vector3 pointsOnA[16];
    rw::math::vpu::Vector3 pointsOnB[16];
    rw::math::vpu::Vector4 separatingNormal;
    const RigidBody *bodyA;
    const RigidBody *bodyB;
    unsigned int numPoints;
    unsigned int valid;

    // 0x8343C958
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(PairCachedContactData), RWPPAIRCACHEDDATAALIGNMENT);
    }
};

/// Part frames cached per pair between collision updates (CACHING_FRAMES), with the separating
/// normal.
class PairCachedFrameData
{
public:
    rw::math::vpu::Matrix44Affine frameA;
    rw::math::vpu::Matrix44Affine frameB;
    rw::math::vpu::Vector4 separatingNormal;
    const RigidBody *bodyA;
    const RigidBody *bodyB;
    unsigned int numPoints;
    unsigned int valid;

    // 0x8343C990
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        // The binary asks for the size of PairCachedContactData (0x220), not of this class (0xA0);
        // ContactGenerator::Initialize lays out the frame cache with this descriptor.
        return rw::ResourceDescriptor(sizeof(PairCachedContactData), RWPPAIRCACHEDDATAALIGNMENT);
    }
};

/// Flags of a Pair (PAIR_NEW: not submitted to the contact generator before).
enum PairFlags
{
    PAIR_NEW = 1,
    PAIR_FORCEENUMSIZEINT = 2147483647,
};

/// The constraints a simulation reports for its spy bodies.
enum SpyingFlag
{
    SPY_NOTHING = 0,
    SPY_JOINTS = 1,
    SPY_DRIVES = 2,
    SPY_CONTACTS = 4,
    SPY_FORCE_ENUM_SIZE = 2147483647,
};

/// Joint swing behaviours: locked, bounded by a cone, a hinge with an angle limit, an axle (hinge
/// without limit) or free.
enum SwingType
{
    SWING_LOCKED = 0,
    SWING_CONE = 1,
    SWING_HINGE = 2,
    SWING_AXLE = 3,
    SWING_FREE = 4,
    SWING_FORCE_ENUM_SIZE = 2147483647,
};

/// Joint twist behaviours: locked, limited to an arc, or free.
enum TwistType
{
    TWIST_LOCKED = 0,
    TWIST_ARC = 1,
    TWIST_FREE = 2,
    TWIST_FORCE_ENUM_SIZE = 2147483647,
};

/// Sizes and alignments of the blocks of a world's memory (octree, contact generator, simulation).
struct WorldMemoryLayout
{
    unsigned int octreeAlign;
    unsigned int octreeSize;
    unsigned int cgAlign;
    unsigned int cgSize;
    unsigned int simulationAlign;
    unsigned int simulationSize;
    unsigned int total;
};

/// Sizes and alignments of the blocks of a world's workspace memory (simulation and contact
/// generator workspaces).
struct WorldWorkspaceMemoryLayout
{
    unsigned int simulationWorkspaceAlign;
    unsigned int simulationWorkspaceSize;
    unsigned int contactGeneratorWorkspaceAlign;
    unsigned int contactGeneratorWorkspaceSize;
    unsigned int total;
};

/// Scratch memory of a ContactGenerator. The class has no data of its own: GetResourceDescriptor
/// sizes the memory block and Initialize places the workspace at its start.
class ContactGeneratorWorkspace
{
    ContactGeneratorWorkspace();

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const unsigned int maxPairs, const unsigned int maxQueryStackDepth, const unsigned int maxQueryResults);

    static ContactGeneratorWorkspace *Initialize(const rw::Resource &resource, const unsigned int maxPairs, const unsigned int maxQueryStackDepth, const unsigned int maxQueryResults);

    unsigned int Release();
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_CONTACTGENERATOR_H
