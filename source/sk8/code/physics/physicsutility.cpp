// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics helpers: debug drawing, vector clamps, line tests, volume/assembly creation and joint angles.
#include "physicsutility.h"

#include "physicsbody.h"
#include "physicsworld.h"
#include "debug/debugoverlay.h"
#include "render/debugobjects.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/primitivepairquery.h"
#include "rw/collision/sphere.h"
#include "rw/collision/volumebboxquery.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/assembly.h"
#include "rw/physics/assemblydefinition.h"
#include "rw/physics/jointedpair.h"
#include "rw/physics/jointframes.h"
#include "rw/physics/jointmethods.h"
#include "rw/physics/part.h"
#include "rw/physics/partdefinition.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "physics/physicsisland.h"
#include <xboxmath.h>
namespace Sk8 {
namespace Physics {
namespace PhysicsUtility {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Prints a labelled vector on screen, white over a black shadow.
*/
// 0x82D1BCB8
void DebugDrawVector(const char *str, const rw::math::vpu::Vector3 &v, int x, int y, int time)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    overlay.DrawText2DPersistent(x, y, xcore::tRGBA::kBlack, true, time, "%s (%f, %f, %f)", str, (float)v.GetX(), (float)v.GetY(), (float)v.GetZ());
    overlay.DrawText2DPersistent(x - 1, y - 1, xcore::tRGBA::kWhite, true, time, "%s (%f, %f, %f)", str, (float)v.GetX(), (float)v.GetY(), (float)v.GetZ());
}

/**
  \brief Prints a labelled matrix on screen, one axis per row.
*/
// 0x82D1BE40
void DebugDrawMtx(const char *name, const rw::math::vpu::Matrix44Affine &temp, int x, int y)
{
    TheDebugOverlay::Get().DrawText2D(x, y, xcore::tRGBA::kBlack, true, "%s", name);
    TheDebugOverlay::Get().DrawText2D(x - 1, y - 1, xcore::tRGBA::kOrange, true, "%s", name);
    TheDebugOverlay::Get().DrawText2D(x, y + 20, xcore::tRGBA::kOrange, true, "%+.3f %+.3f %+.3f", (float)temp.XAxis().GetX(), (float)temp.XAxis().GetY(), (float)temp.XAxis().GetZ());
    TheDebugOverlay::Get().DrawText2D(x, y + 40, xcore::tRGBA::kOrange, true, "%+.3f %+.3f %+.3f", (float)temp.YAxis().GetX(), (float)temp.YAxis().GetY(), (float)temp.YAxis().GetZ());
    TheDebugOverlay::Get().DrawText2D(x, y + 60, xcore::tRGBA::kOrange, true, "%+.3f %+.3f %+.3f", (float)temp.ZAxis().GetX(), (float)temp.ZAxis().GetY(), (float)temp.ZAxis().GetZ());
    TheDebugOverlay::Get().DrawText2D(x, y + 80, xcore::tRGBA::kOrange, true, "%+.3f %+.3f %+.3f", (float)temp.WAxis().GetX(), (float)temp.WAxis().GetY(), (float)temp.WAxis().GetZ());
}

/**
  \brief Draws a labelled set of axes at a matrix's position.
  \note  The third line repeats the y axis where the z axis was meant (binary bug, kept).
*/
// 0x82D1C208
void DebugDrawGnomen(const char *name, const rw::math::vpu::Matrix44Affine &temp, xcore::tRGBA color, float scale)
{
    const rw::math::vpu::Vector3 xAxis = temp.XAxis() * scale;
    const rw::math::vpu::Vector3 yAxis = temp.YAxis() * scale;
    const rw::math::vpu::Vector3 zAxis = temp.YAxis() * scale;
    const rw::math::vpu::Vector3 pos = temp.WAxis();

    TheDebugOverlay::Get().DrawText3D(pos + rw::math::vpu::Vector3(0.0f, -0.05f, 0.0f), 200.0f, color, "%s", name);
    TheDebugOverlay::Get().DrawLine3D(pos, pos + xAxis, 1, color, 1);
    TheDebugOverlay::Get().DrawLine3D(pos, pos + yAxis, 1, color, 1);
    TheDebugOverlay::Get().DrawLine3D(pos, pos + zAxis, 1, color, 1);
}

/**
  \brief Limits the angle between a vector and a target direction.
  \param vect    The vector to clamp.
  \param target  The direction it must stay near.
  \param range   The largest angle allowed, in radians.
  \return        vect when within range; else target turned by range towards vect, scaled by vect's length.
*/
// 0x82D1C540
rw::math::vpu::Vector3 ClampVectorWithinAngleRange(const rw::math::vpu::Vector3 &vect, const rw::math::vpu::Vector3 &target, float range)
{
    const rw::math::vpu::Vector3 vectDir = Math::NormalizeSafe(vect);
    const rw::math::vpu::Vector3 targetDir = Math::NormalizeSafe(target);
    const rw::math::vpu::Vector3 axis = rw::math::vpu::Cross(vectDir, targetDir);

    const float cosAngle = rw::math::vpu::Clamp(rw::math::vpu::Dot(vectDir, targetDir), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f));
    float angle = rw::math::vpu::ACos(rw::math::vpu::VecFloat(cosAngle));
    if (angle < -rw::math::PI || angle >= rw::math::PI)
    {
        angle = Math::Angle::AngleNormalization(angle);
    }

    // Within range, or (anti)parallel so there is no axis to turn about.
    if (fabsf(angle) < range || rw::math::vpu::MagnitudeSquared(axis) < rw::math::SMALL_FLOAT)
    {
        return vect;
    }

    const rw::math::vpu::Quaternion rotation = rw::math::vpu::QuaternionFromAxisRotationAngle(rw::math::vpu::Normalize(axis), rw::math::vpu::VecFloat(-range));
    return rw::math::vpu::TransformVector(target, rotation) * rw::math::vpu::Magnitude(vect);
}

/**
  \brief Shortens a vector to a maximum length.
*/
// 0x82D11CE0
#line 89
rw::math::vpu::Vector3 ClampVectorWithinMaxLength(const rw::math::vpu::Vector3 &vect, float maxLength)
{
    XCORE_ASSERT(maxLength >= 0.0f);
    const float length = rw::math::vpu::Magnitude(vect);
    if (length < rw::math::SMALL_FLOAT)
    {
        return vect;
    }
    const float clampedLength = Math::Fsel(maxLength - length, length, maxLength);
    return vect * clampedLength / length;
}

/**
  \brief Keeps vectA within range of vectB.
  \return  vectA, or the point at distance range from vectB towards vectA.
*/
// 0x82D11E88
#line 106
rw::math::vpu::Vector3 ClampVectorAWithinRangeOfVectorB(const rw::math::vpu::Vector3 &vectA, const rw::math::vpu::Vector3 &vectB, float range)
{
    XCORE_ASSERT(range >= 0.0f);
    const rw::math::vpu::Vector3 delta = vectA - vectB;
    const rw::math::vpu::VecFloat dist = rw::math::vpu::Magnitude(delta);
    if (range >= dist)
    {
        return vectA;
    }

    // Out of range: return the point on the segment from vectB to vectA at distance
    // range from vectB. dist is positive here, as it exceeds range, which is not
    // negative.
    XCORE_ASSERT(dist > 0.0f);
    return vectB + delta * rw::math::vpu::VecFloat(range / (float)dist);
}

/**
  \brief Casts a line through the world's static collision.
  \return  True on a hit; the result gets the hit (surface ID 0 when the volume is unknown).
*/
// 0x82D1C888
#line 125
bool LineWorldCollisionTest(const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, const Sk8::Physics::World &world, CollTestResult *collTestResult_outArg)
{
    XCORE_ASSERT(collTestResult_outArg);
    const rw::collision::VolumeLineSegIntersectResult *hit = world.LineCollisionTest(startPos, endPos, 0.0f);
    if (hit != NULL)
    {
        collTestResult_outArg->mHit = true;
        collTestResult_outArg->mLineParam = hit->lineParam;
        collTestResult_outArg->mNormal = hit->normal;
        collTestResult_outArg->mPosition = hit->position;
        collTestResult_outArg->mSurfaceID = 0;
        if (hit->vRef.volume != NULL)
        {
            collTestResult_outArg->mSurfaceID = hit->vRef.volume->GetSurface();
        }
        return true;
    }
    collTestResult_outArg->mHit = false;
    return false;
}

/**
  \brief Casts a line through an island's octree (no vehicles).
  \return  True on a hit; the result gets the hit (surface ID 0 when the volume is unknown).
*/
// 0x82D39EE8
#line 155
bool LineWorldCollisionTest(const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, const Sk8::Physics::Island &island, CollTestResult *collTestResult_outArg)
{
    XCORE_ASSERT(collTestResult_outArg);
    const rw::collision::VolumeLineSegIntersectResult *hit = island.LineCollisionTestOctree(startPos, endPos, 0.0f, false);
    if (hit != NULL)
    {
        collTestResult_outArg->mHit = true;
        collTestResult_outArg->mLineParam = hit->lineParam;
        collTestResult_outArg->mNormal = hit->normal;
        collTestResult_outArg->mPosition = hit->position;
        collTestResult_outArg->mSurfaceID = 0;
        if (hit->vRef.volume != NULL)
        {
            collTestResult_outArg->mSurfaceID = hit->vRef.volume->GetSurface();
        }
        return true;
    }
    collTestResult_outArg->mHit = false;
    return false;
}

// 0x82D29288
rw::physics::AssemblyDefinition *CreateAssemblyDefinition(rw::IResourceAllocator &allocator, int nbBones, int nbJoints)
{
    const rw::ResourceDescriptor desc = rw::physics::AssemblyDefinition::GetResourceDescriptor(nbBones, nbJoints, 0);
    const rw::Resource resource = allocator.Allocate(desc);
    return rw::physics::AssemblyDefinition::Initialize(resource, nbBones, nbJoints, 0);
}

// 0x82D292F8
rw::physics::Assembly *CreateAssembly(rw::IResourceAllocator &allocator, rw::physics::AssemblyDefinition *assemblyDefinition)
{
    const rw::ResourceDescriptor desc = rw::physics::Assembly::GetResourceDescriptor(*assemblyDefinition);
    const rw::Resource resource = allocator.Allocate(desc);
    return rw::physics::Assembly::Initialize(resource, *assemblyDefinition);
}

// 0x82D29380
rw::collision::BoxVolume *CreateCollisionBox(rw::IResourceAllocator &allocator, float x, float y, float z)
{
    const rw::ResourceDescriptor desc = rw::collision::BoxVolume::GetResourceDescriptor(x, y, z);
    const rw::Resource resource = allocator.Allocate(desc);
    return rw::collision::BoxVolume::Initialize(resource, x, y, z);
}

// 0x82D29428
rw::collision::BoxVolume *CreateCollisionBox(rw::IResourceAllocator &allocator, const rw::math::vpu::Vector3 &halfsize)
{
    const rw::ResourceDescriptor desc = rw::collision::BoxVolume::GetResourceDescriptor(halfsize);
    const rw::Resource resource = allocator.Allocate(desc);
    return rw::collision::BoxVolume::Initialize(resource, halfsize);
}

// 0x82D294A8
rw::collision::SphereVolume *CreateCollisionSphere(rw::IResourceAllocator &allocator, float radius)
{
    const rw::ResourceDescriptor desc = rw::collision::SphereVolume::GetResourceDescriptor(radius);
    const rw::Resource resource = allocator.Allocate(desc);
    return rw::collision::SphereVolume::Initialize(resource, radius);
}

// 0x82D29528
rw::collision::CapsuleVolume *CreateCollisionCapsule(rw::IResourceAllocator &allocator, float radius, float length)
{
    const rw::ResourceDescriptor desc = rw::collision::CapsuleVolume::GetResourceDescriptor(radius, length);
    const rw::Resource resource = allocator.Allocate(desc);
    return rw::collision::CapsuleVolume::Initialize(resource, radius, length);
}

/**
  \brief Draws the world triangles of one collision group near the debug point (a 1000 m sphere is the query).
  \note  The sphere comes from the default allocator and is never freed (debug code).
*/
// 0x82D2E228
void DrawGroupId(const unsigned int gID)
{
    rw::collision::SphereVolume *sphere = CreateCollisionSphere(rw::ResourceAllocatorRegistry::GetDefaultAllocator(), 1000.0f);
    Sk8::Render::Debug::Mesh *mesh = CreateMeshFromVolume(sphere, gID);
    if (mesh != NULL)
    {
        mesh->DebugDraw();
    }
}

/**
  \brief Builds a debug mesh of the triangles of one collision group that a volume overlaps and that lie within
         5 m of a fixed debug point.
  \return  The mesh, or NULL when there is no such triangle (the query is then not freed: binary leak, kept).
*/
// 0x82D295C0
#line 240
Sk8::Render::Debug::Mesh *CreateMeshFromVolume(const rw::collision::Volume *vol, const unsigned int gID)
{
    XCORE_ASSERT(vol);

    // A hard-coded spot in the world someone was debugging.
    const rw::math::vpu::Vector3 debugPoint(11.962f, -3.673f, -6.929f);
    const rw::math::vpu::Vector3 debugExtent(0.1f, 0.1f, 0.1f);
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> debugBox(debugPoint - debugExtent, debugPoint + debugExtent);

    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> volumeBox;
    vol->GetBBox(NULL, 0, volumeBox);

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    rw::collision::VolumeBBoxQuery *query = rw::collision::VolumeBBoxQuery::Initialize(allocator.Allocate(rw::collision::VolumeBBoxQuery::GetResourceDescriptor(1, 85000)), 1, 85000);
    rw::collision::VolRef *results = query->GetOverlapResultsBuffer();

    // First pass: count the triangles.
    unsigned int triangleCount = 0;
    query->InitQuery(&vol, NULL, 1, volumeBox);
    if (query->Finished())
    {
        return NULL;
    }
    do
    {
        const unsigned int numOverlaps = query->GetOverlaps();
        for (unsigned int i = 0; i < numOverlaps; ++i)
        {
            if (results[i].volume->GetType() == rw::collision::VOLUMETYPETRIANGLE && results[i].volume->GetGroup() == gID
                && debugBox.Distance(results[i].bBox) <= 5.0f)
            {
                ++triangleCount;
            }
        }
    }
    while (!query->Finished());

    if (triangleCount == 0)
    {
        return NULL;
    }

    // Second pass: add them to the mesh.
    Sk8::Render::Debug::Mesh *mesh = new (kMemCategory_Debug, "Render::Debug::Mesh", 1) Sk8::Render::Debug::Mesh(3 * triangleCount, triangleCount);
    unsigned int vertexIndex = 0;
    query->InitQuery(&vol, NULL, 1, volumeBox);
    while (!query->Finished())
    {
        const unsigned int numOverlaps = query->GetOverlaps();
        for (unsigned int i = 0; i < numOverlaps; ++i)
        {
            if (results[i].volume->GetType() == rw::collision::VOLUMETYPETRIANGLE && results[i].volume->GetGroup() == gID
                && debugBox.Distance(results[i].bBox) <= 5.0f)
            {
                // A triangle volume keeps its vertices in the first three rows of its transform.
                const rw::math::vpu::Matrix44Affine &vertices = *results[i].volume->GetRelativeTransform();
                mesh->AddVertex(vertices.XAxis());
                mesh->AddVertex(vertices.YAxis());
                mesh->AddVertex(vertices.ZAxis());
                mesh->AddTriangle(vertexIndex, vertexIndex + 1, vertexIndex + 2);
                vertexIndex += 3;
            }
        }
    }

    allocator.Free(rw::Resource(query));
    return mesh;
}

/**
  \brief Builds a debug mesh of the triangles a volume overlaps (at most 10000).
  \return  The mesh, or NULL when it overlaps no triangle.
*/
// 0x82D29AC0
#line 330
Sk8::Render::Debug::Mesh *CreateMeshFromVolume(const rw::collision::Volume *vol)
{
    XCORE_ASSERT(vol);

    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bBox;
    vol->GetBBox(NULL, 0, bBox);

    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    rw::collision::VolumeBBoxQuery *query = rw::collision::VolumeBBoxQuery::Initialize(allocator.Allocate(rw::collision::VolumeBBoxQuery::GetResourceDescriptor(1, 1000)), 1, 1000);
    rw::collision::VolRef *results = query->GetOverlapResultsBuffer();

    // First pass: count the triangles.
    unsigned int triangleCount = 0;
    query->InitQuery(&vol, NULL, 1, bBox);
    while (!query->Finished())
    {
        const unsigned int numOverlaps = query->GetOverlaps();
        for (unsigned int i = 0; i < numOverlaps; ++i)
        {
            if (results[i].volume->GetType() == rw::collision::VOLUMETYPETRIANGLE)
            {
                ++triangleCount;
            }
        }
    }

    if (triangleCount == 0)
    {
        allocator.Free(rw::Resource(query));
        return NULL;
    }
    if (triangleCount > 10000)
    {
        triangleCount = 10000;
    }

    // Second pass: add them to the mesh.
    Sk8::Render::Debug::Mesh *mesh = new (kMemCategory_Debug, "Render::Debug::Mesh", 1) Sk8::Render::Debug::Mesh(3 * triangleCount, triangleCount);
    unsigned int vertexIndex = 0;
    unsigned int trianglesAdded = 0;
    query->InitQuery(&vol, NULL, 1, bBox);
    while (!query->Finished())
    {
        const unsigned int numOverlaps = query->GetOverlaps();
        for (unsigned int i = 0; i < numOverlaps; ++i)
        {
            if (trianglesAdded < triangleCount && results[i].volume->GetType() == rw::collision::VOLUMETYPETRIANGLE)
            {
                const rw::math::vpu::Matrix44Affine &vertices = *results[i].volume->GetRelativeTransform();
                mesh->AddVertex(vertices.XAxis());
                mesh->AddVertex(vertices.YAxis());
                mesh->AddVertex(vertices.ZAxis());
                mesh->AddTriangle(vertexIndex, vertexIndex + 1, vertexIndex + 2);
                vertexIndex += 3;
                ++trianglesAdded;
            }
        }
    }

    allocator.Free(rw::Resource(query));
    return mesh;
}

/**
  \brief Divides a part's inertia tensor by factor (debug tuning).
*/
// 0x82D29F20
void DebugMultiplyInertiaTensor(rw::physics::PartDefinition &partDef, float factor)
{
    partDef.Inertia().SetInverseInertia(partDef.Inertia().GetInverseInertia() / factor);
}

/**
  \brief Replaces a part's inverse inertia by its mean divided by factor (a sphere-like tensor; debug tuning).
*/
// 0x82D29FC0
void DebugMultiplyInertiaTensor2(rw::physics::PartDefinition &partDef, float factor)
{
    const rw::math::vpu::Vector3 inertiaTensor = partDef.Inertia().GetInverseInertia();
    const float mean = (float)(inertiaTensor.GetX() + inertiaTensor.GetY() + inertiaTensor.GetZ()) / (factor * 3.0f);
    partDef.Inertia().SetInverseInertia(rw::math::vpu::Vector3(mean, mean, mean));
}

/**
  \brief Draws a triangle contact: the triangle (edges coloured by convexity), its normal, the primitive it
         touches and the contact points.
  \param ppir  The intersection; one of its volumes must be a triangle.
  \param pair  The parts; the one that is not the triangle gives the primitive's transform.
  \param life  Frames the drawing lasts.
*/
// 0x82D1C978
void DebugDrawContacts(rw::collision::PrimitivePairIntersectResult &ppir, rw::physics::Pair &pair, int life)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    const rw::collision::SphereVolume *sphere = NULL;
    const rw::collision::BoxVolume *box = NULL;
    const rw::collision::CapsuleVolume *capsule = NULL;

    const rw::collision::TriangleVolume *triangle;
    const rw::physics::Part *otherPart;
    if (ppir.v1->GetType() == rw::collision::VOLUMETYPETRIANGLE)
    {
        otherPart = pair.GetPartB();
        triangle = static_cast<const rw::collision::TriangleVolume *>(ppir.v1);
    }
    else
    {
        triangle = static_cast<const rw::collision::TriangleVolume *>(ppir.v2);
        if (triangle->GetType() != rw::collision::VOLUMETYPETRIANGLE)
        {
            return;
        }
        otherPart = pair.GetPartA();
    }
    const rw::math::vpu::Matrix44Affine bodyTransform = otherPart->GetBody()->GetTransform();

    if (ppir.v1->GetType() == rw::collision::VOLUMETYPESPHERE)
    {
        sphere = static_cast<const rw::collision::SphereVolume *>(ppir.v1);
    }
    else if (ppir.v2->GetType() == rw::collision::VOLUMETYPESPHERE)
    {
        sphere = static_cast<const rw::collision::SphereVolume *>(ppir.v2);
    }
    else if (ppir.v1->GetType() == rw::collision::VOLUMETYPEBOX)
    {
        box = static_cast<const rw::collision::BoxVolume *>(ppir.v1);
    }
    else if (ppir.v2->GetType() == rw::collision::VOLUMETYPEBOX)
    {
        box = static_cast<const rw::collision::BoxVolume *>(ppir.v2);
    }
    else if (ppir.v1->GetType() == rw::collision::VOLUMETYPECAPSULE)
    {
        capsule = static_cast<const rw::collision::CapsuleVolume *>(ppir.v1);
    }
    else if (ppir.v2->GetType() == rw::collision::VOLUMETYPECAPSULE)
    {
        capsule = static_cast<const rw::collision::CapsuleVolume *>(ppir.v2);
    }
    else
    {
        return;
    }

    // The triangle, lifted a little so it is not hidden by the world geometry.
    rw::math::vpu::Vector3 p0 = triangle->GetRelativeTransform()->XAxis();
    rw::math::vpu::Vector3 p1 = triangle->GetRelativeTransform()->YAxis();
    rw::math::vpu::Vector3 p2 = triangle->GetRelativeTransform()->ZAxis();
    p0.SetY(p0.GetY() + rw::math::vpu::VecFloat(0.002f));
    p1.SetY(p1.GetY() + rw::math::vpu::VecFloat(0.002f));
    p2.SetY(p2.GetY() + rw::math::vpu::VecFloat(0.002f));
    const unsigned int flags = triangle->GetFlags();
    overlay.DrawLine3D(p2, p0, 3, xcore::tRGBA::kWhite, life);
    overlay.DrawLine3D(p1, p2, 3, xcore::tRGBA::kWhite, life);
    overlay.DrawLine3D(p0, p1, 3, xcore::tRGBA::kWhite, life);

    // Its normal at each vertex, and the face direction from its centre.
    rw::math::vpu::Vector3 normal;
    triangle->GetNormal(normal, NULL);
    const rw::math::vpu::Vector3 normalLine = normal * rw::math::vpu::VecFloat(0.1f);
    overlay.DrawLine3D(p0, p0 + normalLine, 3, xcore::tRGBA::kBlue, life);
    overlay.DrawLine3D(p1, p1 + normalLine, 3, xcore::tRGBA::kBlue, life);
    overlay.DrawLine3D(p2, p2 + normalLine, 3, xcore::tRGBA::kBlue, life);
    const rw::math::vpu::Vector3 faceDir = rw::math::vpu::Cross(p1 - p0, p2 - p0);
    const rw::math::vpu::Vector3 centre = (p0 + p1 + p2) / rw::math::vpu::VecFloat(3.0f);
    overlay.DrawLine3D(centre, (p0 + p1 + p2) / rw::math::vpu::VecFloat(3.0f) + faceDir * rw::math::vpu::VecFloat(0.2f), 3, xcore::tRGBA::kBlue, life);

    // Edges: green when flat, red when convex, orange when concave.
    overlay.DrawLine3D(p0, p1, 3, triangle->GetEdgeCos(0) < 0.99999f ? ((flags & rw::collision::VOLUMEFLAG_TRIANGLEEDGE0CONVEX) ? xcore::tRGBA::kRed : xcore::tRGBA::kOrange) : xcore::tRGBA::kGreen, life);
    overlay.DrawLine3D(p1, p2, 3, triangle->GetEdgeCos(1) < 0.99999f ? ((flags & rw::collision::VOLUMEFLAG_TRIANGLEEDGE1CONVEX) ? xcore::tRGBA::kRed : xcore::tRGBA::kOrange) : xcore::tRGBA::kGreen, life);
    overlay.DrawLine3D(p2, p0, 3, triangle->GetEdgeCos(2) < 0.99999f ? ((flags & rw::collision::VOLUMEFLAG_TRIANGLEEDGE2CONVEX) ? xcore::tRGBA::kRed : xcore::tRGBA::kOrange) : xcore::tRGBA::kGreen, life);

    if (sphere != NULL)
    {
        overlay.DrawSphere(bodyTransform.WAxis(), sphere->GetRadius(), xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent, life);
    }
    if (box != NULL)
    {
        rw::math::vpu::Vector3 boxDimensions;
        box->GetDimensions(boxDimensions);
        overlay.DrawBox(bodyTransform, boxDimensions, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, life);
    }
    if (capsule != NULL)
    {
        overlay.DrawCapsule(bodyTransform, capsule->GetRadius(), capsule->GetHalfHeight() * 2.0f, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, life);
    }

    for (unsigned int i = 0; i < ppir.numPoints; ++i)
    {
        overlay.DrawLine3D(ppir.pointsOn1[i], ppir.pointsOn1[i] + ppir.normal, 3, xcore::tRGBA::kYellow, 1);
    }
}

/**
  \brief Initializes a capsule between two points.
  \param resource  Memory for the capsule.
  \param p1        One end of the capsule's axis.
  \param p2        The other end.
  \param radius    The capsule's radius.
  \return          The capsule, centred between the points with its z axis along them.
*/
// 0x82D1D2B0
rw::collision::CapsuleVolume *InitializeCapsule(rw::Resource resource, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const float radius)
{
    const rw::math::vpu::Vector3 halfAxis = (p2 - p1) / 2.0f;
    const rw::math::vpu::Vector3 centre = p1 + halfAxis;
    const float halfHeight = rw::math::vpu::Magnitude(halfAxis);
    rw::collision::CapsuleVolume *capsule = rw::collision::CapsuleVolume::Initialize(resource, radius, halfHeight);

    const float recipHalfHeight = 1.0f / halfHeight;
    const float dirX = recipHalfHeight * halfAxis.GetX();
    const float dirY = recipHalfHeight * halfAxis.GetY();
    const float dirZ = recipHalfHeight * halfAxis.GetZ();

    // An orthonormal frame with z along the axis (left as identity when the axis is vertical in z).
    rw::math::vpu::Matrix44Affine *capsuleTM = capsule->GetRelativeTransform();
    const float lengthXY = sqrtf(dirY * dirY + dirX * dirX);
    if (lengthXY > rw::math::SMALL_FLOAT)
    {
        const float recipLengthXY = 1.0f / lengthXY;
        capsuleTM->XAxis() = rw::math::vpu::Vector3(-(recipLengthXY * dirY), recipLengthXY * dirX, 0.0f);
        capsuleTM->YAxis() = rw::math::vpu::Vector3(-(recipLengthXY * dirZ * dirX), -(recipLengthXY * dirZ * dirY), lengthXY);
        capsuleTM->ZAxis() = rw::math::vpu::Vector3(dirX, dirY, dirZ);
    }
    capsuleTM->WAxis() = rw::math::vpu::Vector3((float)centre.GetX(), (float)centre.GetY(), (float)centre.GetZ());
    return capsule;
}

/**
  \brief Draws the two frames of a joint: the parent's joint frame and the child's.
*/
// 0x82D1D5F0
void DrawJoint(rw::physics::Assembly *assembly, int index, float size)
{
    if (index < (int)assembly->GetNumJoints())
    {
        rw::physics::JointedPair &jointedPair = assembly->JointedPair(index);
        const rw::math::vpu::Matrix44Affine parentTM = jointedPair.GetParent()->GetTransform();
        const rw::math::vpu::Matrix44Affine childTM = jointedPair.GetChild()->GetTransform();
        const rw::physics::JointFrames *frames = jointedPair.GetJoint()->GetFrames();
        const rw::math::vpu::Matrix44Affine parentFrame = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(frames->GetParentAngularFrame(), frames->GetParentPosition());
        const rw::math::vpu::Matrix44Affine childFrame = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(frames->GetChildAngularFrame(), frames->GetChildPosition());
        TheDebugOverlay::Get().DrawAxes(parentFrame * parentTM, size, 1);
        TheDebugOverlay::Get().DrawAxes(childFrame * childTM, size, 1);
    }
}

/**
  \brief Swing and twist of a joint for given (animation) transforms of its parts: the angles between the x axes
         and between the y axes of the parent's and the child's joint frames.
*/
// 0x82D12068
#line 740
void GetAnimSwingTwist(rw::physics::Assembly *assembly, int index, const rw::math::vpu::Matrix44Affine &parentMtx, const rw::math::vpu::Matrix44Affine &childMtx, float &swing, float &twist)
{
    XCORE_ASSERT(index < (int)assembly->GetNumJoints());
    const rw::physics::JointFrames *frames = assembly->JointedPair(index).GetJoint()->GetFrames();
    const rw::math::vpu::Matrix44Affine parentFrame = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(frames->GetParentAngularFrame(), frames->GetParentPosition()) * parentMtx;
    const rw::math::vpu::Matrix44Affine childFrame = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(frames->GetChildAngularFrame(), frames->GetChildPosition()) * childMtx;
    swing = Math::AngleBetweenVectors(parentFrame.XAxis(), childFrame.XAxis());
    twist = Math::AngleBetweenVectors(parentFrame.YAxis(), childFrame.YAxis());
}

/**
  \brief Swing and twist of a joint as simulated (see GetAnimSwingTwist).
*/
// 0x82D12348
#line 767
void GetPhysSwingTwist(rw::physics::Assembly *assembly, int index, float &swing, float &twist)
{
    XCORE_ASSERT(index < (int)assembly->GetNumJoints());
    rw::physics::JointedPair &jointedPair = assembly->JointedPair(index);
    const rw::math::vpu::Matrix44Affine parentTM = jointedPair.GetParent()->GetTransform();
    const rw::math::vpu::Matrix44Affine childTM = jointedPair.GetChild()->GetTransform();
    const rw::physics::JointFrames *frames = jointedPair.GetJoint()->GetFrames();
    const rw::math::vpu::Matrix44Affine parentFrame = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(frames->GetParentAngularFrame(), frames->GetParentPosition()) * parentTM;
    const rw::math::vpu::Matrix44Affine childFrame = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(frames->GetChildAngularFrame(), frames->GetChildPosition()) * childTM;
    swing = Math::AngleBetweenVectors(parentFrame.XAxis(), childFrame.XAxis());
    twist = Math::AngleBetweenVectors(parentFrame.YAxis(), childFrame.YAxis());
}

/**
  \brief Creates a frictionless, unbouncy one-part body around a volume it does not own.
*/
// 0x82D36CE8
Sk8::Physics::Body *CreateStaticBody(const rw::collision::Volume *volume, const char *name)
{
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    Body *body = new (kMemCategory_Physics, "Body", 1) Body(name);

    rw::physics::AssemblyDefinition *assemblyDefinition = CreateAssemblyDefinition(allocator, 1, 0);
    assemblyDefinition->PartDef(0).SetVolume(const_cast<rw::collision::Volume *>(volume));
    assemblyDefinition->PartDef(0).Material().SetFriction(0.0f, 0.0f);
    assemblyDefinition->PartDef(0).Material().SetRestitution(0.0f);
    body->SetAssemblyDefinition(assemblyDefinition);
    body->DontDeleteVolume();

    rw::physics::Assembly *assembly = CreateAssembly(allocator, assemblyDefinition);
    body->SetAssembly(assembly);
    assembly->SetGroup(0);
    return body;
}

// 0x82D125D0
void PhysicsDebugObject::SetTriangle(rw::math::vpu::Vector3 p1, rw::math::vpu::Vector3 p2, rw::math::vpu::Vector3 p3, float radius)
{
    mP1 = p1;
    mP2 = p2;
    mP3 = p3;
    mType = TRIANGLE;
    mRadius = radius;
}

// 0x82D2A070
void PhysicsDebugObject::Draw(rw::math::vpu::Matrix44Affine transform)
{
    Draw(transform, mCol);
}

/**
  \brief Draws the shape at its offset from a transform (white wire, color fill; a triangle is not offset).
*/
// 0x82D1D798
void PhysicsDebugObject::Draw(rw::math::vpu::Matrix44Affine transform, xcore::tRGBA color)
{
    switch (mType)
    {
    case BOX:
        TheDebugOverlay::Get().DrawBox(mOffset * transform, mSize, xcore::tRGBA::kWhite, color, 1);
        break;
    case CAPSULE:
        TheDebugOverlay::Get().DrawCapsule(mOffset * transform, mRadius, mHalfLength * 2.0f, xcore::tRGBA::kWhite, color, 1);
        break;
    case SPHERE:
        TheDebugOverlay::Get().DrawSphere(mOffset * transform, mRadius, xcore::tRGBA::kWhite, color, 1);
        break;
    case TRIANGLE:
        TheDebugOverlay::Get().DrawTriangle(rw::math::vpu::TransformPoint(mP1, transform), rw::math::vpu::TransformPoint(mP2, transform), rw::math::vpu::TransformPoint(mP3, transform), mRadius, xcore::tRGBA::kWhite, color, 1);
        break;
    case CYLINDER:
        TheDebugOverlay::Get().DrawCylinder(mOffset * transform, mRadius, mHalfLength * 2.0f, xcore::tRGBA::kWhite, color, 1);
        break;
    default:
        break;
    }
}

} // namespace PhysicsUtility
} // namespace Physics
} // namespace Sk8
