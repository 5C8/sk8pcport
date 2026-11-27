// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics: the shared stages of the optimized collision job: instance each assembly's parts, rip the world
/// triangles around them, run the primitive queries (gpqueriesjobstage.cpp), hand the contacts to the simulation.

#include "optimizedcollision_shared.h"

#include "physdata.h"
#include "clusteredmeshqueryinstancingtask.h"
#include "net/netfourcc.h"
#include "net/NetUtil.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/clusteredmesh.h"
#include "rw/collision/mappedarray.h"
#include "rw/collision/volume.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vector3_type_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/simulation.h"
#include "rw/physics/world.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
namespace Sk8 {
namespace Physics {
static cVarBoolRef kbPrintContactSurfaceInfo("Physics_Collision", "kbPrintContactSurfaceInfo", "Print Contact Surface Info", false, NULL);

// Contact generation padding of the parts (wheels, and every part while the assembly is in the air, get the wheel padding).
static cVarFloatRef kContactGeneratorPadding("Physics_Collision", "kContactGeneratorPadding", "Contact Generator Padding", 0.05f, 0.0, 0.2f, NULL);
static cVarFloatRef kContactGeneratorWheelPadding("Physics_Collision", "kContactGeneratorWheelPadding", "Contact Generator Wheel Padding", 0.08f, 0.0, 0.2f, NULL);
static cVarFloatRef kAssemblyBBoxDownwardPadding("Physics_Collision", "kAssemblyBBoxDownwardPadding", "Assembly Downward padding", 1.0, 0.0, 10.0, NULL);
static cVarFloatRef kPartBBoxDownwardPadding("Physics_Collision", "kPartBBoxDownwardPadding", "Part Downward padding", 0.03f, 0.0, 0.3f, NULL);
static cVarFloatRef kConvexityEpsilon("Physics_Collision", "kConvexityEpsilon", "Convexity Epsilon", 0.01f, 0.0, 0.05f, NULL);

// Debug drawing of the contact points (gpqueriesjobstage.cpp).
static cVarBoolRef kDrawIntersections("Physics_Collision", "kDrawIntersections", "Draw Intersections", false, NULL);

typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine, rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> AABBox;

/**
  \brief Intersects a line segment with a triangle.
  \param s         The start of the segment.
  \param r         The segment, from its start to its end.
  \param triangle  The triangle.
  \param result    Receives the point where the segment's line crosses the triangle's plane.
  \param lambda    Receives the parameter of that point along the segment (0 at s, 1 at s + r).
  \return          Whether the segment crosses the triangle (front to back).
*/
// 0x82D0D610
#line 44
bool LineSegmentTriangleIntersectionTest(const rw::math::vpu::Vector3 &s, const rw::math::vpu::Vector3 &r, const rw::collision::GPTriangle &triangle, rw::math::vpu::Vector3 &result, rw::math::vpu::VecFloat &lambda)
{
    using namespace rw::math::vpu;

    const Vector3 edge1 = triangle.Vertex1() - triangle.Vertex0();
    const Vector3 edge2 = triangle.Vertex2() - triangle.Vertex0();
    const Vector3 normal = Cross(edge1, edge2);
    const Vector3 startOffset = s - triangle.Vertex0();

    // Plane crossing, then the barycentric coordinates of the crossing point.
    const VecFloat denominator = -Dot(r, normal);
    lambda = Dot(startOffset, normal) / denominator;
    result = s + r * lambda;

    const Vector3 startCrossDir = Cross(startOffset, r);
    const VecFloat barycentric1 = -Dot(edge1, startCrossDir) / denominator;
    const VecFloat barycentric2 = Dot(edge2, startCrossDir) / denominator;

    const MaskScalar facing = CompLessThan(denominator, VecFloat(rw::math::fpu::EPSILON) * Magnitude(normal));
    const MaskScalar onSegment = And(CompGreaterThan(lambda, GetVecFloat_Zero()), CompLessThan(lambda, GetVecFloat_One()));
    const MaskScalar inTriangle = And(CompLessThan(barycentric2 + barycentric1, GetVecFloat_One()),
                                      And(CompGreaterEqual(barycentric2, GetVecFloat_Zero()), CompGreaterEqual(barycentric1, GetVecFloat_Zero())));
    return And(And(facing, onSegment), inTriangle).GetBool();
}

// Separating axis tests of the box/triangle overlap test (Akenine-Moller's triBoxOverlap), on the
// cross products of the triangle edges with the box axes: the triangle's extent on the axis
// (projections p of two vertices; the third projects onto one of them) against the box's (rad).
#define AXISTEST_X01(a, b, fa, fb)                                    \
    p0 = a * v0.Y() - b * v0.Z();                                     \
    p2 = a * v2.Y() - b * v2.Z();                                     \
    minValue = Select(CompLessThan(p0, p2), p0, p2);                  \
    maxValue = Select(CompLessThan(p0, p2), p2, p0);                  \
    rad = fa * boxHalfSize.Y() + fb * boxHalfSize.Z();                \
    if (minValue > rad || maxValue < -rad) return false;

#define AXISTEST_X2(a, b, fa, fb)                                     \
    p0 = a * v0.Y() - b * v0.Z();                                     \
    p1 = a * v1.Y() - b * v1.Z();                                     \
    minValue = Select(CompLessThan(p0, p1), p0, p1);                  \
    maxValue = Select(CompLessThan(p0, p1), p1, p0);                  \
    rad = fa * boxHalfSize.Y() + fb * boxHalfSize.Z();                \
    if (minValue > rad || maxValue < -rad) return false;

#define AXISTEST_Y02(a, b, fa, fb)                                    \
    p0 = b * v0.Z() - a * v0.X();                                     \
    p2 = b * v2.Z() - a * v2.X();                                     \
    minValue = Select(CompLessThan(p0, p2), p0, p2);                  \
    maxValue = Select(CompLessThan(p0, p2), p2, p0);                  \
    rad = fa * boxHalfSize.X() + fb * boxHalfSize.Z();                \
    if (minValue > rad || maxValue < -rad) return false;

#define AXISTEST_Y1(a, b, fa, fb)                                     \
    p0 = b * v0.Z() - a * v0.X();                                     \
    p1 = b * v1.Z() - a * v1.X();                                     \
    minValue = Select(CompLessThan(p0, p1), p0, p1);                  \
    maxValue = Select(CompLessThan(p0, p1), p1, p0);                  \
    rad = fa * boxHalfSize.X() + fb * boxHalfSize.Z();                \
    if (minValue > rad || maxValue < -rad) return false;

#define AXISTEST_Z12(a, b, fa, fb)                                    \
    p1 = a * v1.X() - b * v1.Y();                                     \
    p2 = a * v2.X() - b * v2.Y();                                     \
    minValue = Select(CompLessThan(p2, p1), p2, p1);                  \
    maxValue = Select(CompLessThan(p2, p1), p1, p2);                  \
    rad = fa * boxHalfSize.X() + fb * boxHalfSize.Y();                \
    if (minValue > rad || maxValue < -rad) return false;

#define AXISTEST_Z0(a, b, fa, fb)                                     \
    p0 = a * v0.X() - b * v0.Y();                                     \
    p1 = a * v1.X() - b * v1.Y();                                     \
    minValue = Select(CompLessThan(p0, p1), p0, p1);                  \
    maxValue = Select(CompLessThan(p0, p1), p1, p0);                  \
    rad = fa * boxHalfSize.X() + fb * boxHalfSize.Y();                \
    if (minValue > rad || maxValue < -rad) return false;

/**
  \brief Tests whether a box and a triangle overlap (Akenine-Moller's separating axis test: the
         nine edge/axis cross products, the box axes, then the triangle's plane).
  \param box       The box.
  \param triangle  The triangle.
  \return          Whether they overlap.
*/
// 0x82D15640
#line 76
bool AABoxTriangleOverlapTestOpt(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &box, const rw::collision::GPTriangle &triangle)
{
    using namespace rw::math::vpu;

    const Vector3 boxCenter = (box.m_min + box.m_max) * GetVecFloat_Half();
    const Vector3 boxHalfSize = (box.m_max - box.m_min) * GetVecFloat_Half();

    // The triangle relative to the box centre, and its edges.
    const Vector3 v0 = triangle.Vertex0() - boxCenter;
    const Vector3 v1 = triangle.Vertex1() - boxCenter;
    const Vector3 v2 = triangle.Vertex2() - boxCenter;
    const Vector3 e0 = v1 - v0;
    const Vector3 e1 = v2 - v1;
    const Vector3 e2 = v0 - v2;

    VecFloat p0;
    VecFloat p1;
    VecFloat p2;
    VecFloat minValue;
    VecFloat maxValue;
    VecFloat rad;

    Vector3 absEdge = Abs(e0);
    AXISTEST_X01(e0.Z(), e0.Y(), absEdge.Z(), absEdge.Y());
    AXISTEST_Y02(e0.Z(), e0.X(), absEdge.Z(), absEdge.X());
    AXISTEST_Z12(e0.Y(), e0.X(), absEdge.Y(), absEdge.X());

    absEdge = Abs(e1);
    AXISTEST_X01(e1.Z(), e1.Y(), absEdge.Z(), absEdge.Y());
    AXISTEST_Y02(e1.Z(), e1.X(), absEdge.Z(), absEdge.X());
    AXISTEST_Z0(e1.Y(), e1.X(), absEdge.Y(), absEdge.X());

    absEdge = Abs(e2);
    AXISTEST_X2(e2.Z(), e2.Y(), absEdge.Z(), absEdge.Y());
    AXISTEST_Y1(e2.Z(), e2.X(), absEdge.Z(), absEdge.X());
    AXISTEST_Z12(e2.Y(), e2.X(), absEdge.Y(), absEdge.X());

    // The box axes: the triangle's bounds against the box's.
    const Vector3 triangleMin = Min(v0, Min(v1, v2));
    const Vector3 triangleMax = Max(v0, Max(v1, v2));
    if (CompAnyTrue(Or(CompGreaterThan(triangleMin, boxHalfSize), CompLessThan(triangleMax, -boxHalfSize))).GetBool())
    {
        return false;
    }

    // The triangle's plane: the box corners nearest to and farthest along the normal must lie on
    // either side of it.
    const Vector3 normal = Cross(e0, e1);
    const VecFloat planeDistance = -Dot(normal, v0);
    const Mask3 positiveNormal = CompGreaterThan(normal, GetVector3_Zero());
    const Vector3 nearCorner = Select(positiveNormal, -boxHalfSize, boxHalfSize);
    const Vector3 farCorner = Select(positiveNormal, boxHalfSize, -boxHalfSize);
    return And(CompGreaterEqual(Dot(normal, farCorner) + planeDistance, GetVecFloat_Zero()),
               Not(CompGreaterThan(Dot(normal, nearCorner) + planeDistance, GetVecFloat_Zero()))).GetBool();
}

#undef AXISTEST_X01
#undef AXISTEST_X2
#undef AXISTEST_Y02
#undef AXISTEST_Y1
#undef AXISTEST_Z12
#undef AXISTEST_Z0

/**
  \brief Computes the bounding box of a part's volume for this step: the volume's box, grown for
         the rotation the body can make, extended down by kPartBBoxDownwardPadding and swept along
         the body's linear displacement.
  \param volume            The volume.
  \param transform         The transform of the volume's parent frame.
  \param body              The part's rigid body.
  \param collisionJobData  The collision job (not used).
  \return                  The bounding box.
*/
// 0x82D15EA0
#line 228
AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> CalculatePartBBox(const rw::collision::Volume *volume, const rw::math::vpu::Matrix44Affine &transform, const rw::physics::RigidBody *body, CollisionJobData *collisionJobData)
{
    using namespace rw::math::vpu;

    AABBox newBBox1;
#line 238
    XCORE_ASSERT(volume->GetBBox(&transform,true,newBBox1));

    // Grow the box by the largest difference of its extents times the angle the body turns in
    // this step (its angular displacement plus the part of the accumulated torque along it, in
    // radians, at most 1).
    const VecFloat extentX = newBBox1.m_max.X() - newBBox1.m_min.X();
    const VecFloat extentY = newBBox1.m_max.Y() - newBBox1.m_min.Y();
    const VecFloat extentZ = newBBox1.m_max.Z() - newBBox1.m_min.Z();
    const VecFloat extentDifference = Max(Abs(extentX - extentY), Max(Abs(extentY - extentZ), Abs(extentZ - extentX)));

    const Vector3 omega = body->GetAngularDisplacement();
    const Vector3 torque = body->GetTorqueDisplacement();
    const Vector3 angularDisplacement = omega + torque * Clamp(Dot(omega, torque), GetVecFloat_Zero(), GetVecFloat_One());
    const VecFloat rotationPadding = extentDifference * Min(Magnitude(angularDisplacement), GetVecFloat_One());
    newBBox1.m_min -= rotationPadding;
    newBBox1.m_max += rotationPadding;

    newBBox1.m_min.SetY(newBBox1.m_min.Y() - kPartBBoxDownwardPadding);

    // Sweep the box along the linear displacement (plus the part of the accumulated force along it).
    const Vector3 displacement = body->GetDisplacement();
    const Vector3 force = body->GetForceDisplacement();
    const Vector3 linearDisplacement = displacement + force * Clamp(Dot(displacement, force), GetVecFloat_Zero(), GetVecFloat_One());
    AABBox newBBox2(Min(newBBox1.m_min, newBBox1.m_min + linearDisplacement), Max(newBBox1.m_max, newBBox1.m_max + linearDisplacement));

    // A NaN in the box fails the comparison with itself.
#line 265
    XCORE_ASSERT_MSG(newBBox2.m_max.X() == newBBox2.m_max.X(), "Bounding box is corrupted");
    return newBBox2;
}

/**
  \brief Computes the bounding box of all the part instances of an assembly, scaled by 1.2 about
         its centre.
  \param assemblyIndex     The assembly's index in the collision job.
  \param collisionJobData  The collision job.
  \return                  The bounding box.
*/
// 0x82D16148
#line 273
AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> CalculatePartBBoxUnion(unsigned int assemblyIndex, CollisionJobData *collisionJobData)
{
    using namespace rw::math::vpu;

    const CollisionJobAssemblyData &assemblyData = collisionJobData->assemblyData[assemblyIndex];

    AABBox bbox = assemblyData.partInstanceBBoxes[0];
    const unsigned int numPartInstances = assemblyData.numPartInstances;
    for (unsigned int instanceIndex = 1; instanceIndex < numPartInstances; ++instanceIndex)
    {
        bbox.Union(assemblyData.partInstanceBBoxes[instanceIndex]);
    }

    const Vector3 center = (bbox.m_max + bbox.m_min) * GetVecFloat_Half();
    const Vector3 halfDiagonal = (bbox.m_max - center) * VecFloat(1.2f);
    bbox.m_min = center - halfDiagonal;
    bbox.m_max = center + halfDiagonal;

    // A NaN in the box fails the comparison with itself.
#line 299
    XCORE_ASSERT_MSG(bbox.m_max == bbox.m_max, "Bounding box is corrupted: assemblyIndex=%d", assemblyIndex);
    return bbox;
}

/**
  \brief Job stage that copies the contacts the collision jobs cached for every active assembly
         into the simulation, until the simulation runs out of contacts.
  \param collisionJobData  The collision job.
*/
// 0x82D34598
#line 308
void AddContactsToSimulationJobStage(CollisionJobData *collisionJobData)
{
    PROFILE_FUNCTION();

    rw::physics::Simulation &simulation = collisionJobData->world->Simulation();
    const unsigned int numActiveAssemblies = collisionJobData->numActiveAssemblies;
    for (unsigned int assemblyIndex = 0; assemblyIndex < numActiveAssemblies; ++assemblyIndex)
    {
        const ContactCache &contactCache = collisionJobData->contactCache[assemblyIndex];
        const unsigned int numContacts = contactCache.numContacts;
        for (unsigned int contactIndex = 0; contactIndex < numContacts; ++contactIndex)
        {
            rw::physics::Contact *contact = simulation.GetFreeContactBatch(1);
            if (contact != NULL)
            {
                *contact = contactCache.contacts[contactIndex];
            }
            else
            {
                // The rest of the contacts are lost for this step.
#line 330
                XCORE_PRINT("Physics", "Simulation is out of contacts!");
                return;
            }
        }
    }
}

/**
  \brief The collision job of one assembly: instances its parts, rips the world triangles around
         them and runs the primitive queries that fill its contact cache.
  \param param0  The assembly's index in the collision job.
  \param param1  The collision job (a CollisionJobData pointer).
  \param param2  The simulation flags (a Sk8::SimulationFlags).
  \param param3  Not used.
*/
// 0x82D38390
#line 340
void CollisionAssemblyJob(unsigned int param0, unsigned int param1, unsigned int param2, unsigned int param3)
{
    InstanceAssemblyPartsJobStage(param0, (CollisionJobData *)param1, (Sk8::SimulationFlags)param2);
    RipAssemblyTrianglesJobStage(param0, (CollisionJobData *)param1, (Sk8::SimulationFlags)param2);
    RunAssemblyGPQueriesJobStage(param0, (CollisionJobData *)param1, (Sk8::SimulationFlags)param2);
}

// This stage was built without optimization (its code keeps every local on the stack).
#pragma optimize("", off)

/**
  \brief Job stage that rips the world triangles that overlap an assembly's bounding box out of
         the static meshes (clustered meshes and mapped arrays of triangles) into the assembly's
         triangle cache. When the cache would overflow, logs the assembly's position and stops.
  \param assemblyIndex     The assembly's index in the collision job.
  \param collisionJobData  The collision job.
  \param flags             The simulation flags (not used).
*/
// 0x82D247F8
#line 380
void RipAssemblyTrianglesJobStage(int assemblyIndex, CollisionJobData *collisionJobData, Sk8::SimulationFlags flags)
{
    CollisionJobAssemblyData *assemblyData = &collisionJobData->assemblyData[assemblyIndex];
    TriangleCache *triangleCache = &collisionJobData->triangleCache[assemblyIndex];
    assemblyData->numTriangleInstances = 0;

    const AABBox *assemblyBBox = &collisionJobData->activeAssemblyBBoxes[assemblyIndex];
    rw::math::vpu::Matrix44Affine transformMatrix = rw::math::vpu::GetMatrix44Affine_Identity();

    unsigned int numStaticMeshes = collisionJobData->numStaticMeshes;
    for (unsigned int i = 0; i < numStaticMeshes; ++i)
    {
        if (assemblyBBox->Overlaps(*collisionJobData->world->GetAssemblyBBox(*collisionJobData->staticMeshes[i])))
        {
            const rw::collision::Volume *groundVolume = collisionJobData->staticMeshes[i]->Part(0).GetVolume();
            rw::collision::VolumeType voltype = groundVolume->GetType();
#line 408
            XCORE_ASSERT_MSG(voltype == rw::collision::VOLUMETYPEAGGREGATE, "Volume type is not an aggregate! Is %d should be %d\n", voltype, rw::collision::VOLUMETYPEAGGREGATE);

            const rw::collision::AggregateVolume *aggvol = static_cast<const rw::collision::AggregateVolume *>(groundVolume);
            const rw::collision::Aggregate *agg = aggvol->GetAggregate();
            rw::collision::ObjectType objtype = agg->GetType();
            if (objtype == rw::collision::RWCOBJECTTYPE_CLUSTEREDMESH)
            {
                const rw::collision::ClusteredMesh *groundMesh = static_cast<const rw::collision::ClusteredMesh *>(agg);
                ClusteredMeshBBoxQueryIterator overlaps(groundMesh, *assemblyBBox);
                while (overlaps.QueryRange())
                {
                    for (unsigned int j = 0; j < overlaps.UnitsLeftInRange(); ++j)
                    {
                        // A unit holds up to two triangles more than one (a quad).
                        if (assemblyData->numTriangleInstances + 2 >= TriangleCache::MAX_TRIANGLE_INSTANCES)
                        {
#line 426
                            XCORE_SPAM("Too many triangles ripped, (MAX_TRIANGLE_INSTANCES too low) %d", assemblyData->numTriangleInstances);
                            rw::math::vpu::Vector3 pos = (assemblyBBox->m_min + assemblyBBox->m_max) * 0.5f;
                            int x = static_cast<int>(static_cast<float>(pos.GetX()));
                            int z = static_cast<int>(static_cast<float>(pos.GetZ()));
                            Sk8::Net::LogEventF("PHYS", "BTRI", "%d.%d", x, z);
                            return;
                        }

                        rw::collision::GPTriangle tempInstancesBuffer[3];
                        unsigned int numNonRejectedPrimitivesInUnit = 0;
                        unsigned int numPrimitivesInUnit;
                        unsigned int unitSize = groundMesh->UnitGetOverlappingGPInstances(overlaps.GetClusterIndex(), overlaps.GetDataOffset(), *assemblyBBox, &transformMatrix, tempInstancesBuffer, numPrimitivesInUnit);

                        // Keep the triangles that really overlap the box.
                        for (unsigned int k = 0; k < numPrimitivesInUnit; ++k)
                        {
                            if (AABoxTriangleOverlapTestOpt(*assemblyBBox, tempInstancesBuffer[k]))
                            {
                                triangleCache->triangleInstances[assemblyData->numTriangleInstances + numNonRejectedPrimitivesInUnit] = tempInstancesBuffer[k];
                                ++numNonRejectedPrimitivesInUnit;
                            }
                        }

                        assemblyData->numTriangleInstances += numNonRejectedPrimitivesInUnit;
                        overlaps.NextUnit(unitSize);
                    }
                }
            }
            else if (objtype == rw::collision::RWCOBJECTTYPE_SIMPLEMAPPEDARRAY)
            {
                const rw::collision::MappedArray *mappedArray = static_cast<const rw::collision::MappedArray *>(agg);
                for (unsigned int j = 0; j < mappedArray->GetVolumeCount(); ++j)
                {
                    const rw::collision::Volume *subVol = mappedArray->GetVolume(static_cast<unsigned short>(j));
                    if (subVol->GetType() == rw::collision::VOLUMETYPETRIANGLE)
                    {
                        if (assemblyData->numTriangleInstances + 1 >= TriangleCache::MAX_TRIANGLE_INSTANCES)
                        {
#line 473
                            XCORE_SPAM("Too many triangles ripped, (MAX_TRIANGLE_INSTANCES too low) %d", assemblyData->numTriangleInstances);
                            rw::math::vpu::Vector3 pos = (assemblyBBox->m_min + assemblyBBox->m_max) * 0.5f;
                            int x = static_cast<int>(static_cast<float>(pos.GetX()));
                            int z = static_cast<int>(static_cast<float>(pos.GetZ()));
                            Sk8::Net::LogEventF("PHYS", "BTRI", "%d.%d", x, z);
                            return;
                        }

                        rw::collision::GPTriangle triangle;
#line 484
                        XCORE_ASSERT(subVol->CreateGPInstance(triangle, &transformMatrix ));

                        // The surface ID goes in the high half of the user tag.
                        triangle.mUserTag = (subVol->GetSurface() << 16) | (triangle.mUserTag & 0xFFFF);
                        if (AABoxTriangleOverlapTestOpt(*assemblyBBox, triangle))
                        {
                            triangleCache->triangleInstances[assemblyData->numTriangleInstances++] = triangle;
                        }
                    }
                }
            }
            else
            {
#line 496
                XCORE_ASSERT_MSG(false, "Unknown Static Collision Mesh!\n");
            }
        }
    }
}

#pragma optimize("", on)

/**
  \brief Job stage that instances the enabled volumes of an assembly's parts (the sub-volumes of an
         aggregate one by one) for the primitive queries: their primitive instance, material, part
         index, bounding box, surface ID and contact padding, the bounding box of each part, and the
         assembly's bounding box (all part boxes, extended down by kAssemblyBBoxDownwardPadding).
  \param assemblyIndex     The assembly's index in the collision job.
  \param collisionJobData  The collision job.
  \param flags             The simulation flags (not used).
*/
// 0x82D346E8
#line 697
void InstanceAssemblyPartsJobStage(int assemblyIndex, CollisionJobData *collisionJobData, Sk8::SimulationFlags flags)
{
    PROFILE_FUNCTION();

    CollisionJobAssemblyData &assemblyData = collisionJobData->assemblyData[assemblyIndex];
    rw::physics::Assembly *assembly = collisionJobData->activeAssemblies[assemblyIndex];
    assemblyData.numPartInstances = 0;

    const unsigned int numParts = assembly->GetNumParts();
    for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
    {
        rw::physics::Part &part = assembly->Part(partIndex);
        const rw::collision::Volume *volume = part.GetVolume();
        if (volume->GetType() != rw::collision::VOLUMETYPEAGGREGATE)
        {
            if (volume->IsEnabled())
            {
                rw::math::vpu::Matrix44Affine tm = part.GetTransform();

                const unsigned int instanceIndex = assemblyData.numPartInstances;
                volume->CreateGPInstance(assemblyData.partInstances[instanceIndex], &tm);
                assemblyData.partInstanceMaterial[instanceIndex] = part.Material();
                assemblyData.partInstanceToPartMap[instanceIndex] = partIndex;
                assemblyData.partInstanceBBoxes[instanceIndex] = CalculatePartBBox(volume, tm, part.GetBody(), collisionJobData);
                assemblyData.partInstanceSurfaceIDs[instanceIndex] = volume->GetSurface();
                assemblyData.partInstancePadding[instanceIndex] = kContactGeneratorPadding;
                if (volume->GetGroup() == PRIMCOLL_SKATEBOARD_WHEELS || !assemblyData.isOnGround)
                {
                    assemblyData.partInstancePadding[instanceIndex] = kContactGeneratorWheelPadding;
                }

                collisionJobData->partBBoxes[assemblyIndex][partIndex] = assemblyData.partInstanceBBoxes[instanceIndex];
                ++assemblyData.numPartInstances;
            }
        }
        else
        {
            // Every enabled sub-volume of the aggregate is an instance of its own; the part's box
            // is the union of their boxes.
            const rw::collision::MappedArray *subVolumes = static_cast<const rw::collision::MappedArray *>(static_cast<const rw::collision::AggregateVolume *>(volume)->GetAggregate());
            for (unsigned int subVolumeIndex = 0; subVolumeIndex < subVolumes->GetVolumeCount(); ++subVolumeIndex)
            {
                const rw::collision::Volume *subVolume = subVolumes->GetVolume(static_cast<unsigned short>(subVolumeIndex));
                if (subVolume->IsEnabled())
                {
                    rw::math::vpu::Matrix44Affine tm = *volume->GetRelativeTransform() * part.GetTransform();

                    const unsigned int instanceIndex = assemblyData.numPartInstances;
                    subVolume->CreateGPInstance(assemblyData.partInstances[instanceIndex], &tm);
                    assemblyData.partInstanceMaterial[instanceIndex] = part.Material();
                    assemblyData.partInstanceToPartMap[instanceIndex] = partIndex;
                    assemblyData.partInstanceBBoxes[instanceIndex] = CalculatePartBBox(subVolume, tm, part.GetBody(), collisionJobData);
                    // The surface ID is the aggregate's.
                    assemblyData.partInstanceSurfaceIDs[instanceIndex] = volume->GetSurface();
                    assemblyData.partInstancePadding[instanceIndex] = kContactGeneratorPadding;
                    if (subVolume->GetGroup() == PRIMCOLL_SKATEBOARD_WHEELS || !assemblyData.isOnGround)
                    {
                        assemblyData.partInstancePadding[instanceIndex] = kContactGeneratorWheelPadding;
                    }

                    AABBox &partBBox = collisionJobData->partBBoxes[assemblyIndex][partIndex];
                    if (subVolumeIndex != 0)
                    {
                        partBBox.Union(assemblyData.partInstanceBBoxes[instanceIndex]);
                    }
                    else
                    {
                        partBBox = assemblyData.partInstanceBBoxes[instanceIndex];
                    }
                    ++assemblyData.numPartInstances;
                }
            }
        }
    }

    AABBox &assemblyBBox = collisionJobData->activeAssemblyBBoxes[assemblyIndex];
    assemblyBBox = CalculatePartBBoxUnion(assemblyIndex, collisionJobData);
    assemblyBBox.m_min -= rw::math::vpu::Vector3(0.0f, kAssemblyBBoxDownwardPadding, 0.0f);
}

} // namespace Physics
} // namespace Sk8
