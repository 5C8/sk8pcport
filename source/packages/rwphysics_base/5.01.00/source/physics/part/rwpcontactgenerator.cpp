// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The contact generator: collision queries of the part pairs submitted for a collision update
/// (with optional per-pair caching of contacts or part frames, and a look-ahead in time for fast
/// moving bodies), and the transfer of the resulting contact points to the simulation.
///
/// The #line directives put the assertions and messages on the lines of the original source (they
/// pass __LINE__).

// The rwmath constants come first: the binary emits them before the header data of rwcore.
#include "rw/math/fpu/constants.h"
#include "rw/physics/contactgenerator.h"
#include "rw/collision/primitivepairquery.h"
#include "rw/core/bittable/bittable.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "rw/physics/material.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/contactmethods.h"

using namespace rw::math::vpu;

/// size rounded up to a multiple of align (a power of 2).
#define rwpSIZEALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))

namespace rw {
namespace physics {

const float ContactGenerator::DEFAULT_MAXANGDISPPERLOOKAHEAD = 0.2f;
const float ContactGenerator::DEFAULT_MINIMUMLOOKAHEADSTEP = 0.02f;

/**
  \brief Gets the resource requirements of a contact generator workspace: the volume-volume query
         and the pair stack.
  \param maxPairs            The maximum number of pairs per collision update.
  \param maxQueryStackDepth  The stack depth of the volume-volume query.
  \param maxQueryResults     The size of the result buffers of the volume-volume query.
  \return                    The resource descriptor.
*/
// 0x8343C9C8
rw::ResourceDescriptor ContactGeneratorWorkspace::GetResourceDescriptor(const unsigned int maxPairs, const unsigned int maxQueryStackDepth, const unsigned int maxQueryResults)
{
    rw::ResourceDescriptor PAResDesc = Pair::GetResourceDescriptor();
    rw::ResourceDescriptor VVResDesc = rw::collision::VolumeVolumeQuery::GetResourceDescriptor(maxQueryStackDepth, maxQueryResults);
#line 37
    rwASSERT(VVResDesc.GetAlignment() >= PAResDesc.GetAlignment());

    // The size of a contact generator is counted in as well, although SetWorkspace lays out only
    // the query and the pairs in this memory.
    unsigned int size = rwpSIZEALIGN(sizeof(ContactGenerator), VVResDesc.GetAlignment());
    size += PAResDesc.GetSize() * maxPairs;
    size += VVResDesc.GetSize();
    return rw::ResourceDescriptor(size, VVResDesc.GetAlignment());
}

/**
  \brief Initializes a contact generator workspace in the given memory.
  \param resource  Memory of the size and alignment GetResourceDescriptor gives.
  \return          The workspace.
*/
// 0x8343BC88
ContactGeneratorWorkspace *ContactGeneratorWorkspace::Initialize(const rw::Resource &resource, const unsigned int /*maxPairs*/, const unsigned int /*maxQueryStackDepth*/, const unsigned int /*maxQueryResults*/)
{
#line 55
    rwASSERT(resource);
    return static_cast<ContactGeneratorWorkspace *>(resource.GetMemoryResource());
}

/**
  \brief Gets the resource requirements of a contact generator: the generator and, when contacts
         or frames are cached, one cache entry per pair.
  \param maxPairs     The maximum number of pairs per collision update.
  \param cachingMode  What is cached per pair.
  \return             The resource descriptor.
*/
// 0x8343CA90
rw::ResourceDescriptor ContactGenerator::GetResourceDescriptor(const unsigned int maxPairs, const unsigned int /*maxQueryStackDepth*/, const unsigned int /*maxQueryResults*/, ContactGenerator::CachingMode cachingMode)
{
    unsigned int size = 0;
    unsigned int alignment = 1;

    if (cachingMode == CACHING_CONTACTS)
    {
        // One cache entry per pair after the generator.
        rw::ResourceDescriptor CCPairDataResDesc = PairCachedContactData::GetResourceDescriptor();
        alignment = CCPairDataResDesc.GetAlignment();
        size = rwpSIZEALIGN(sizeof(ContactGenerator), alignment) + CCPairDataResDesc.GetSize() * maxPairs;
    }
    else if (cachingMode == CACHING_FRAMES)
    {
        rw::ResourceDescriptor CCPairDataResDesc = PairCachedFrameData::GetResourceDescriptor();
        alignment = CCPairDataResDesc.GetAlignment();
        size = rwpSIZEALIGN(sizeof(ContactGenerator), alignment) + CCPairDataResDesc.GetSize() * maxPairs;
    }
    else if (cachingMode == CACHING_NONE)
    {
        alignment = 16;
        size = sizeof(ContactGenerator);
    }

    return rw::ResourceDescriptor(size, alignment);
}

/**
  \brief Initializes a contact generator in the given memory; SetWorkspace and SetSimulation must
         be called before the first collision update.
  \param resource            Memory of the size and alignment GetResourceDescriptor gives.
  \param maxPairs            The maximum number of pairs per collision update.
  \param maxQueryStackDepth  The stack depth of the volume-volume query.
  \param maxQueryResults     The size of the result buffers of the volume-volume query.
  \param cachingMode         What is cached per pair.
  \return                    The contact generator.
*/
// 0x8343CB28
ContactGenerator *ContactGenerator::Initialize(const rw::Resource &resource, const unsigned int maxPairs, const unsigned int maxQueryStackDepth, const unsigned int maxQueryResults, ContactGenerator::CachingMode cachingMode)
{
#line 130
    rwASSERT(resource);
    rw::ResourceDescriptor resDesc(sizeof(ContactGenerator), 16);
    ContactGenerator *cg = static_cast<ContactGenerator *>(resource.GetMemoryResource());

    // The pair cache follows the generator; every entry starts invalid.
    if (cachingMode == CACHING_CONTACTS)
    {
        resDesc = PairCachedContactData::GetResourceDescriptor();
        cg->m_pairCachedContactData = reinterpret_cast<PairCachedContactData *>(reinterpret_cast<char *>(cg) + rwpSIZEALIGN(sizeof(ContactGenerator), resDesc.GetAlignment()));
        for (unsigned int i = 0; i < maxPairs; ++i)
        {
            cg->m_pairCachedContactData[i].valid = 0;
        }
    }
    else if (cachingMode == CACHING_FRAMES)
    {
        resDesc = PairCachedFrameData::GetResourceDescriptor();
        cg->m_pairCachedFrameData = reinterpret_cast<PairCachedFrameData *>(reinterpret_cast<char *>(cg) + rwpSIZEALIGN(sizeof(ContactGenerator), resDesc.GetAlignment()));
        for (unsigned int i = 0; i < maxPairs; ++i)
        {
            cg->m_pairCachedFrameData[i].valid = 0;
        }
    }
    else if (cachingMode == CACHING_NONE)
    {
        cg->m_pairCachedContactData = NULL;
    }

    cg->m_paircount = 0;
    cg->m_volumeCullingTable = NULL;
    cg->m_cachingMode = cachingMode;
    cg->m_initCachingMode = cachingMode;
    cg->m_addDebugLineHook = NULL;
    cg->m_maxAngDispPerLookAhead = DEFAULT_MAXANGDISPPERLOOKAHEAD;
    cg->m_maxpairs = maxPairs;
    cg->m_maxQueryStackDepth = maxQueryStackDepth;
    cg->m_maxQueryResults = maxQueryResults;
    cg->m_maxLookAheadIterations = DEFAULT_MAXLOOKAHEADITERATIONS;
    cg->m_minimumLookAheadStep = DEFAULT_MINIMUMLOOKAHEADSTEP;
    return cg;
}

/**
  \brief Sets the workspace memory: the volume-volume query, then the pair stack.
  \param resource  Memory of the size and alignment ContactGeneratorWorkspace::GetResourceDescriptor
                   gives.
*/
// 0x8343BD30
void ContactGenerator::SetWorkspace(const rw::Resource &resource)
{
    rw::ResourceDescriptor VVResDesc = rw::collision::VolumeVolumeQuery::GetResourceDescriptor(m_maxQueryStackDepth, m_maxQueryResults);
    void *mem = resource.GetMemoryResource();
    rw::physics::Pair *pairs = reinterpret_cast<rw::physics::Pair *>(reinterpret_cast<char *>(mem) + VVResDesc.GetSize());
    m_queryMemory = mem;
    m_vvq = rw::collision::VolumeVolumeQuery::Initialize(rw::Resource(mem), m_maxQueryStackDepth, m_maxQueryResults);
    m_pairs = pairs;
}

/**
  \brief Releases the contact generator (its memory belongs to the caller).
  \return  1.
*/
// 0x83439C40
unsigned int ContactGenerator::Release()
{
    return 1;
}

/**
  \brief Determines whether a matrix is the identity, using a very strict condition.
  \note This assumes orthonormality.
*/
// 0x8343CCF0
unsigned int IsIdentity(const Matrix44Affine &m)
{
    return static_cast<unsigned int>(
        rw::math::fpu::Abs(float(m.GetX().GetX()) - 1.0f) < rw::math::fpu::EPSILON &&
        rw::math::fpu::Abs(float(m.GetY().GetY()) - 1.0f) < rw::math::fpu::EPSILON &&
        static_cast<float>(MagnitudeSquared(m.GetW())) < rw::math::fpu::MINIMUM_RECIPROCAL);
}

/**
  \brief Whether a body is active (moving) in the simulation.
  \param body  The body, or NULL.
  \return      1 for an active body, 0 for none or one that is not active.
*/
// 0x83439C48
inline unsigned int IsBodyMoving(const RigidBody *body)
{
    return static_cast<unsigned int>(body != NULL && (body->GetState() & STATE_FILTER) == ACTIVE_BODY);
}

/**
  \brief The linear displacement of a body over this step: its displacement plus the displacement
         accumulated from the forces and impulses of the step.
*/
// 0x83439C70
inline Vector3 GetBodyNewDisplacement(const RigidBody *body)
{
    return body->GetDisplacement() + body->GetForceDisplacement();
}

/**
  \brief The angular displacement of a body over this step: its angular displacement plus the one
         accumulated from the torques and impulses of the step.
*/
// 0x83439C90
inline Vector3 GetBodyNewAngularDisplacement(const RigidBody *body)
{
    return body->GetAngularDisplacement() + body->GetTorqueDisplacement();
}

/**
  \brief The padding with which two volumes of two bodies are collided (rw::physics::ComputePadding
         as a float).
  \param bodya       The first body, or NULL.
  \param bodyb       The second body, or NULL.
  \param voluma      The volume of the first body.
  \param volumb      The volume of the second body.
  \param minpadding  The smallest padding.
  \return            The padding.
*/
// 0x8343CD78
float ContactGenerator::ComputePadding(const RigidBody *bodya, const RigidBody *bodyb, const rw::collision::Volume *voluma, const rw::collision::Volume *volumb, float minpadding)
{
    return rw::physics::ComputePadding(bodya, bodyb, voluma, volumb, minpadding);
}

/**
  \brief The padding of a part's bounding box (rw::physics::ComputePaddingForPart with this
         generator's smallest padding).
*/
// 0x8343CDC8
float ContactGenerator::ComputePaddingForPart(const Part &part)
{
    return rw::physics::ComputePaddingForPart(part, m_minPadding);
}

/**
  \brief Collides two volumes and leaves the result in the intersection buffer
         (m_numIntersections). Primitive volumes give one primitive pair intersection, found
         again from the pair's cache when it is valid; aggregate volumes go through the
         volume-volume query.
  \param bodya       The body of the first volume, or NULL.
  \param bodyb       The body of the second volume, or NULL.
  \param voluma      The first volume.
  \param volumb      The second volume.
  \param partFrameA  The transform of the first volume.
  \param partFrameB  The transform of the second volume.
  \param pairIndex   The index of the pair in the pair cache.
  \param pairFlags   The pair flags (PAIR_NEW).
*/
// 0x8343CE00
void ContactGenerator::CollisionQuery(const RigidBody *bodya, const RigidBody *bodyb, const rw::collision::Volume *voluma, const rw::collision::Volume *volumb, const Matrix44Affine &partFrameA, const Matrix44Affine &partFrameB, unsigned int pairIndex, unsigned int pairFlags)
{
    Matrix44Affine tmA = partFrameA;
    Matrix44Affine tmB = partFrameB;

    PairCachedContactData &contactCache = m_pairCachedContactData[pairIndex];
    PairCachedFrameData &frameCache = m_pairCachedFrameData[pairIndex];

    // useCache: the cache entry is valid for these bodies and both are cool, so it is used;
    // fillCache: there is no valid entry and both bodies are cool, so this query fills it.
    unsigned int useCache = 0;
    unsigned int fillCache = 0;
    if (m_cachingMode != CACHING_NONE)
    {
        const unsigned int valid = (m_cachingMode == CACHING_CONTACTS) ? contactCache.valid : frameCache.valid;
        if (valid)
        {
            // A new pair, or an entry of other bodies, cannot be used.
            unsigned int samePair = 1;
            if (pairFlags & PAIR_NEW)
            {
                samePair = 0;
            }
            if (m_cachingMode == CACHING_CONTACTS)
            {
                if (bodya != contactCache.bodyA || bodyb != contactCache.bodyB)
                {
                    samePair = 0;
                }
            }
            else
            {
                if (bodya != frameCache.bodyA || bodyb != frameCache.bodyB)
                {
                    samePair = 0;
                }
            }

            if (bodya->GetCoolDown() && bodyb->GetCoolDown() && samePair)
            {
                useCache = 1;
            }
            else if (m_cachingMode == CACHING_CONTACTS)
            {
                contactCache.valid = 0;
            }
            else
            {
                frameCache.valid = 0;
            }
        }
        else if (bodya->GetCoolDown() > 0 && bodyb->GetCoolDown() > 0)
        {
            fillCache = 1;
        }
    }

    rw::collision::PrimitivePairIntersectResult *ppir = m_vvq->GetIntersectionResultsBuffer();
    const float padding = rw::physics::ComputePadding(bodya, bodyb, voluma, volumb, GetMinPadding());

    if (voluma->GetType() != rw::collision::VOLUMETYPEAGGREGATE && volumb->GetType() != rw::collision::VOLUMETYPEAGGREGATE)
    {
        if (m_volumeCullingTable != NULL && m_volumeCullingTable->GetBit(voluma->GetGroup(), volumb->GetGroup()))
        {
            m_numIntersections = 0;
            return;
        }

        if (useCache && m_cachingMode == CACHING_CONTACTS)
        {
            // The cached contact points are in the part spaces: move them to the current frames.
            Matrix44Affine frameA = partFrameA;
            Matrix44Affine frameB = partFrameB;
            ppir->numPoints = contactCache.numPoints;
            ppir->normal = Vector3(contactCache.separatingNormal.mV);
            for (unsigned int i = 0; i < ppir->numPoints; ++i)
            {
                ppir->pointsOn1[i] = TransformPoint(contactCache.pointsOnA[i], frameA);
                AddDebugLine(ppir->pointsOn1[i], frameA.wAxis, rw::RGBA(0, 255, 127));
                ppir->pointsOn2[i] = TransformPoint(contactCache.pointsOnB[i], frameB);
                AddDebugLine(ppir->pointsOn2[i], frameB.wAxis, rw::RGBA(255, 0, 127));
            }
        }
        else
        {
            unsigned int intersect;
            if (useCache)
            {
                // Collide the volumes in the cached frames, starting from the cached separating
                // direction; with fewer than 3 points the cache is dropped and they are collided
                // in the current frames.
                tmA = frameCache.frameA;
                tmB = frameCache.frameB;
                intersect = rw::collision::PrimitivePairIntersect(*ppir, voluma, &tmA, volumb, &tmB, padding, &frameCache.separatingNormal);
                if (ppir->numPoints < 3)
                {
                    // (The binary clears the entry through the contact cache, whatever the mode.)
                    contactCache.valid = 0;
                    useCache = 0;
                    tmA = partFrameA;
                    tmB = partFrameB;
                    intersect = rw::collision::PrimitivePairIntersect(*ppir, voluma, &tmA, volumb, &tmB, padding, NULL);
                }
            }
            else
            {
                intersect = rw::collision::PrimitivePairIntersect(*ppir, voluma, &tmA, volumb, &tmB, padding, NULL);
            }

            if (!intersect)
            {
                m_numIntersections = 0;
                return;
            }
        }

        if (fillCache && ppir->numPoints > 2)
        {
            if (m_cachingMode == CACHING_CONTACTS)
            {
                // Cache the contact points in the part spaces.
                Matrix44Affine invA = InverseOfMatrixWithOrthonormal3x3(tmA);
                Matrix44Affine invB = InverseOfMatrixWithOrthonormal3x3(tmB);
                contactCache.separatingNormal = ppir->sepDir;
                contactCache.separatingNormal.SetW(ppir->sepDist);
                contactCache.numPoints = ppir->numPoints;
                for (unsigned int i = 0; i < ppir->numPoints; ++i)
                {
                    contactCache.pointsOnA[i] = TransformPoint(ppir->pointsOn1[i], invA);
                    contactCache.pointsOnB[i] = TransformPoint(ppir->pointsOn2[i], invB);
                }
                contactCache.bodyA = bodya;
                contactCache.bodyB = bodyb;
                contactCache.valid = 1;
            }
            else
            {
                frameCache.frameA = tmA;
                frameCache.frameB = tmB;
                frameCache.separatingNormal = ppir->sepDir;
                frameCache.separatingNormal.SetW(ppir->sepDist);
                frameCache.bodyA = bodya;
                frameCache.bodyB = bodyb;
                frameCache.valid = 1;
            }
        }

        if (useCache && m_cachingMode == CACHING_FRAMES)
        {
            // The points were found in the cached frames: move them to the current ones.
            Matrix44Affine frameA = partFrameA;
            Matrix44Affine frameB = partFrameB;
            Matrix44Affine invA = InverseOfMatrixWithOrthonormal3x3(tmA);
            Matrix44Affine invB = InverseOfMatrixWithOrthonormal3x3(tmB);
            for (unsigned int i = 0; i < ppir->numPoints; ++i)
            {
                Vector3 cachedPoint1 = ppir->pointsOn1[i];
                ppir->pointsOn1[i] = TransformPoint(TransformPoint(cachedPoint1, invA), frameA);
                AddDebugLine(ppir->pointsOn1[i], cachedPoint1, rw::RGBA(0, 127, 127));
                AddDebugLine(ppir->pointsOn1[i], frameA.wAxis, rw::RGBA(0, 255, 255));

                Vector3 cachedPoint2 = ppir->pointsOn2[i];
                ppir->pointsOn2[i] = TransformPoint(TransformPoint(cachedPoint2, invB), frameB);
                AddDebugLine(ppir->pointsOn2[i], cachedPoint2, rw::RGBA(127, 0, 127));
                AddDebugLine(ppir->pointsOn2[i], frameB.wAxis, rw::RGBA(255, 0, 255));
            }
        }

        m_numIntersections = 1;
        return;
    }

    // An aggregate: the volume-volume query collides volumb with the primitives of voluma.
    const rw::collision::Volume *inputVol = voluma;
    const Matrix44Affine *inputMat = &tmA;
    const Matrix44Affine *queryMtx = IsIdentity(tmB) ? NULL : &tmB;
    const Matrix44Affine **inputMats = IsIdentity(tmA) ? NULL : &inputMat;
    m_vvq->InitQuery(&inputVol, inputMats, 1, volumb, queryMtx, m_volumeCullingTable, padding);
    m_numIntersections = m_vvq->GetPrimitiveIntersections();
}

/**
  \brief Collides the volumes of the two parts of a pair in their current transforms.
  \param pair  The pair.
*/
// 0x8343D8E8
void ContactGenerator::CollisionQuery(const rw::physics::Pair *pair)
{
    const Part *partA = pair->GetPartA();
    const Part *partB = pair->GetPartB();
    CollisionQuery(partA->GetBody(), partB->GetBody(), partA->GetVolume(), partB->GetVolume(), partA->GetTransform(), partB->GetTransform(), pair->GetIndex(), pair->GetFlags());
}

/**
  \brief Adds the points of one primitive pair intersection to the simulation as contacts.
  \param ppir   The intersection.
  \param body1  The body of the first volume.
  \param body2  The body of the second volume.
  \param mat    The combined material of the two parts.
  \param tag    The contact tag.
  \return       1, or 0 when the contact stack of the simulation is full.
*/
// 0x83439CB0
unsigned int ContactGenerator::AddIntersectionToSimulation(rw::collision::PrimitivePairIntersectResult *ppir, const RigidBody *body1, const RigidBody *body2, const Material &mat, unsigned int tag)
{
    for (unsigned int i = 0; i < ppir->numPoints; ++i)
    {
        Contact *contact = m_stasis->GetFreeContact();
        if (contact == NULL)
        {
            return 0;
        }
        contact->GenerateFromCollision(const_cast<RigidBody *>(body2), const_cast<RigidBody *>(body1), ppir->pointsOn2[i], ppir->pointsOn1[i], ppir->normal, mat.GetStaticFriction(), mat.GetDynamicFriction(), mat.GetRestitution(), tag);
    }
    return 1;
}

/**
  \brief Adds the intersections of the last collision query of a pair to the simulation as
         contacts.
  \param pair  The pair.
  \param tag   The contact tag.
  \return      1, or 0 when the contact stack of the simulation filled up first.
*/
// 0x8343A128
unsigned int ContactGenerator::AddContactsToSimulation(rw::physics::Pair *pair, unsigned int tag)
{
    const Part *partA = pair->GetPartA();
    const Part *partB = pair->GetPartB();
    const RigidBody *bodyA = partA->GetBody();
    const RigidBody *bodyB = partB->GetBody();
    const Material mat = CombineMaterials(partA->Material(), partB->Material());

    unsigned int i = 0;
    rw::collision::PrimitivePairIntersectResult *ppir = GetIntersectionResultsBuffer();
    for (; i < m_numIntersections; ++i, ++ppir)
    {
        if (!AddIntersectionToSimulation(ppir, bodyA, bodyB, mat, tag))
        {
#line 799
            rwMESSAGE(("Simulation contact buffer full."));
            break;
        }
    }
    return i == m_numIntersections;
}

/**
  \brief Estimates when the contact points of an intersection meet, from the displacements of the
         bodies over this step.
  \param ppir   The intersection.
  \param body1  The body of the first volume.
  \param body2  The body of the second volume.
  \param com1   The centre of mass of the first body.
  \param com2   The centre of mass of the second body.
  \return       The earliest time of impact, as a fraction of the step (2 when no point closes).
*/
// 0x8343A208
float ContactGenerator::EstimateTimeOfImpact(rw::collision::PrimitivePairIntersectResult *ppir, const RigidBody *body1, const RigidBody *body2, const Vector3 &com1, const Vector3 &com2)
{
    float minTimeOfImpact = 2.0f;
    unsigned int first = 1;
    for (unsigned int i = 0; i < ppir->numPoints; ++i)
    {
        // The displacement of the point on body 1 relative to the point on body 2.
        Vector3 relDisp(0.0f, 0.0f, 0.0f);
        if (IsBodyMoving(body1))
        {
            relDisp = GetBodyNewDisplacement(body1) + Cross(GetBodyNewAngularDisplacement(body1), ppir->pointsOn1[i] - com1);
        }
        if (IsBodyMoving(body2))
        {
            relDisp -= GetBodyNewDisplacement(body2) + Cross(GetBodyNewAngularDisplacement(body2), ppir->pointsOn2[i] - com2);
        }

        const float closing = Dot(relDisp, ppir->normal);
        if (closing > 0.001f)
        {
            const VecFloat timeOfImpact((ppir->distances[i] * closing) / float(MagnitudeSquared(relDisp)));
            if (first || float(timeOfImpact) < minTimeOfImpact)
            {
                minTimeOfImpact = timeOfImpact;
                first = 0;
            }
        }
    }
    return minTimeOfImpact;
}

/**
  \brief The transform of a body integrated over part of this step from its new linear and
         angular displacements.
  \param body       The body, or NULL.
  \param deltatime  The fraction of the step.
  \return           The integrated transform; the current one for a body that is not active.
*/
// 0x8343D968
Matrix44Affine ContactGenerator::IntegrateBodyTransform(const RigidBody *body, float deltatime)
{
    if (!IsBodyMoving(body))
    {
        return body->GetTransform();
    }

    const Quaternion q = body->GetQuaternion();
    const Vector3 pos = body->GetPosition() + GetBodyNewDisplacement(body) * deltatime;

    // q + (0.5 * dt * w) q, w taken into the body frame, then normalized.
    const Vector3 halfAngle = GetBodyNewAngularDisplacement(body) * (deltatime * 0.5f);
    VectorIntrinsic signMask;
    RW_MATH_VPU_GetSignMaskXYZ(signMask);
    const Quaternion conjugate(RW_MATH_VPU_Xor_R(q.mV, signMask));
    const Vector3 halfAngleBody = TransformVector(halfAngle, conjugate);
    Quaternion dq(halfAngleBody.GetX(), halfAngleBody.GetY(), halfAngleBody.GetZ(), 0.0f);
    Quaternion newQ = Add(q, q * dq);
    newQ *= InvSqrt(MagnitudeSquared(newQ));
    return Matrix44Affine(newQ, pos);
}

/**
  \brief Moves the points of an intersection back by the displacements of their bodies over part
         of this step (undoing a look-ahead).
  \param ppir       The intersection.
  \param deltatime  The fraction of the step.
  \param body1      The body of the first volume.
  \param body2      The body of the second volume.
*/
// 0x8343A3F8
void ContactGenerator::RewindIntersection(rw::collision::PrimitivePairIntersectResult *ppir, float deltatime, const RigidBody *body1, const RigidBody *body2)
{
    if (IsBodyMoving(body1))
    {
        const Vector3 disp = GetBodyNewDisplacement(body1) * deltatime;
        for (unsigned int i = 0; i < ppir->numPoints; ++i)
        {
            ppir->pointsOn1[i] -= disp;
        }
    }
    if (IsBodyMoving(body2))
    {
        const Vector3 disp = GetBodyNewDisplacement(body2) * deltatime;
        for (unsigned int i = 0; i < ppir->numPoints; ++i)
        {
            ppir->pointsOn2[i] -= disp;
        }
    }
}

/**
  \brief The part transform from a body transform.
  \param bodytm      The body transform.
  \param invbodyLTM  The inverse body LTM of the part, or NULL.
  \return            invbodyLTM * bodytm, or bodytm without an inverse body LTM.
*/
// 0x8343A500
Matrix44Affine GetPartTM(const Matrix44Affine &bodytm, const Matrix44Affine *invbodyLTM)
{
    return invbodyLTM ? *invbodyLTM * bodytm : bodytm;
}

/**
  \brief Collides the two parts of a pair, then, when one of the bodies is moving fast and the
         parts do not touch yet, looks ahead in time: the bodies are integrated by the estimated
         time of impact (limited by the angular displacement) and collided again, up to
         m_maxLookAheadIterations times; the points found are moved back to the current time.
  \param pair  The pair.
*/
// 0x8343DBA0
void ContactGenerator::PairAggregatesCollisionQuery(const rw::physics::Pair *pair)
{
    CollisionQuery(pair);
    if (m_maxLookAheadIterations == 0 || m_numIntersections == 0)
    {
        return;
    }

    const RigidBody *bodyA = pair->GetPartA()->GetBody();
    const RigidBody *bodyB = pair->GetPartB()->GetBody();
    if (bodyA->GetCoolDown() > 0 && bodyB->GetCoolDown() > 0)
    {
        return;
    }

    const float maxAngDispSq = rw::math::fpu::Max(m_maxAngDispPerLookAhead * m_maxAngDispPerLookAhead, rw::math::fpu::MIN_FLOAT);
    Matrix44Affine tmA = bodyA->GetTransform();
    Matrix44Affine tmB = bodyB->GetTransform();
    const unsigned int rotatingA = IsBodyMoving(bodyA) && MagnitudeSquared(GetBodyNewAngularDisplacement(bodyA)) > maxAngDispSq;
    const unsigned int rotatingB = IsBodyMoving(bodyB) && MagnitudeSquared(GetBodyNewAngularDisplacement(bodyB)) > maxAngDispSq;

    unsigned int iteration = 0;
    rw::collision::PrimitivePairIntersectResult *results = GetIntersectionResultsBuffer();
    float time = 0.0f;
    for (;;)
    {
        // The earliest time of impact, and the largest angular displacement of a contact normal.
        float maxAngDisp = 0.0f;
        float step = 2.0f;
        rw::collision::PrimitivePairIntersectResult *ppir = results;
        for (unsigned int i = 0; i < m_numIntersections; ++i, ++ppir)
        {
            step = rw::math::fpu::Min(step, EstimateTimeOfImpact(ppir, bodyA, bodyB, tmA.wAxis, tmB.wAxis));
            if (rotatingA)
            {
                maxAngDisp = rw::math::fpu::Max(maxAngDisp, float(MagnitudeSquared(Cross(GetBodyNewAngularDisplacement(bodyA), ppir->normal))));
            }
            if (rotatingB)
            {
                maxAngDisp = rw::math::fpu::Max(maxAngDisp, float(MagnitudeSquared(Cross(GetBodyNewAngularDisplacement(bodyB), ppir->normal))));
            }
        }

        if (iteration >= m_maxLookAheadIterations || step < m_minimumLookAheadStep)
        {
            break;
        }
        if (maxAngDisp > maxAngDispSq)
        {
            // Limit the step by the angular displacement, but not below an even share of the
            // remaining time over the remaining iterations.
            const float angularStep = InvSqrt(VecFloat(maxAngDisp)) * m_maxAngDispPerLookAhead;
            const float evenStep = (1.01f - time) / float(m_maxLookAheadIterations - iteration);
            step = rw::math::fpu::Min(step, rw::math::fpu::Max(evenStep, angularStep));
        }
        if (time > 1.5f)
        {
            break;
        }
        time = rw::math::fpu::Min(step + time, 1.51f);

        tmA = IntegrateBodyTransform(bodyA, time);
        tmB = IntegrateBodyTransform(bodyB, time);
        const Part *partA = pair->GetPartA();
        const Part *partB = pair->GetPartB();
        CollisionQuery(bodyA, bodyB, partA->GetVolume(), partB->GetVolume(), GetPartTM(tmA, partA->GetInverseBodyLTM()), GetPartTM(tmB, partB->GetInverseBodyLTM()), pair->GetIndex(), pair->GetFlags());
        ++iteration;
    }

    if (iteration != 0 && m_numIntersections != 0)
    {
        // The points were found at the look-ahead time: move them back to now.
        unsigned int i = 0;
        rw::collision::PrimitivePairIntersectResult *ppir = results;
        do
        {
            RewindIntersection(ppir, time, bodyA, bodyB);
            ++i;
            ++ppir;
        } while (i < m_numIntersections);
    }
}

/**
  \brief Runs the collision queries of all pairs added since the last reset and adds their
         contacts to the simulation (whose contact stack is emptied first).
  \return  Whether there were pairs.
*/
// 0x8343E0B0
unsigned int ContactGenerator::CollisionUpdate()
{
    m_stasis->ResetContactStack();

    unsigned int remaining = m_paircount;
    rw::physics::Pair *pair = m_pairs;
    while (remaining != 0)
    {
        --remaining;
        PairAggregatesCollisionQuery(pair);
        if (!AddContactsToSimulation(pair, 0))
        {
#line 1251
            rwMESSAGE(("Contact buffer full: %d/%d pairs processed.", m_paircount - remaining, m_paircount));
            break;
        }
        ++pair;
    }
    return m_paircount > 0;
}

} // namespace physics
} // namespace rw
