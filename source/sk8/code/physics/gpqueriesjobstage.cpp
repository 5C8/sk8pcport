// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics: the primitive pair query stage of the optimized collision job: contact points of each
/// assembly part with the world triangles ripped around it, turned into simulation contacts.

#include "physdata.h"
#include "optimizedcollision_shared.h"
#include "command/commanddata.h"
#include "debug/debugoverlay.h"
#include "pegasus/collisionsurfacetypes.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/separation.h"
#include "rw/collision/triangle.h"
#include "rw/core/bittable/bittable.h"
#include "rw/math/fpu/scalar.h"
#include "rw/physics/assembly.h"
#include "rw/physics/contactmethods.h"
#include "rw/physics/material.h"
#include "rw/physics/part.h"
#include "rw/physics/rigidbodymethods.h"
#include "rw/physics/world.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include <stdio.h>

// The console variables and kDrawYOffset used here are file statics of physicsisland.cpp and
// optimizedcollision_shared.cpp, which the physics_lib bulk unit compiles before this file.

namespace Sk8 {
namespace Debug { typedef SingletonHolder<DebugOverlay, DynamicMemorySingletonTypeTraits<DebugOverlay> > TheDebugOverlay; }
namespace Physics {

typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine, rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> AABBox;

enum
{
    /// Assemblies a collision job can handle (CollisionJobData::activeAssemblies).
    kMaxActiveAssemblies = 14,
    /// Contacts generated at most from one part/triangle pair.
    kMaxContactsPerTriangle = 7
};

/**
  \brief Computes the contact points of two primitives, as rw::collision::ComputeContactPoints, but
         without giving up when a triangle fix-up fails, and with debug drawing of the points.
  \param assemblyIndex               The assembly the first primitive belongs to (for the debug filter).
  \param gp1                         The first primitive (a part of the assembly).
  \param gp2                         The second primitive (a world triangle).
  \param padding                     Primitives further apart than this (plus their fatnesses) have
                                     no contacts.
  \param result                      Receives the contact points.
  \param edgeCosBendNormalThreshold  Triangle edges whose cosine is at most this bend the normal.
  \param convexityEpsilon            The tolerance of the convex triangle edge test.
  \return                            The number of contact points; 0 when a triangle fix-up
                                     rejected the contact.
*/
// 0x82D24FE8
unsigned int ComputeContactPoints(unsigned int assemblyIndex, const rw::collision::GPInstance &gp1, const rw::collision::GPInstance &gp2, const float &padding, rw::collision::GPInstance::ContactPoints &result, float edgeCosBendNormalThreshold, float convexityEpsilon)
{
    using namespace rw::math::vpu;
    using namespace rw::collision;

    Vector3 separatingDir;
    float separation = FindBestSeparatingDir(separatingDir, gp1, gp2);
    if (separation > gp1.mFatness + gp2.mFatness + padding)
    {
        return 0;
    }

    Feature gp1Feature;
    Feature gp2Feature;
    gp1.GetMaximumFeature(1, separatingDir, gp1Feature);
    gp2.GetMaximumFeature(0, -separatingDir, gp2Feature);

    rwc_FeatureIntersectionPrism fip;
    fip.normalOverride = 0;
    if (!FindFeatureIntersectionPrism(fip, gp1Feature, gp2Feature, separatingDir))
    {
        return 0;
    }

    // The contact normal: the direction between a single point pair, or the normal the feature
    // intersection chose, when it separates the primitives at least as much.
    Vector3 normal = separatingDir;
    if (fip.m_numpts == 1)
    {
        Vector3 dir = fip.m_ptsOn2[0] - fip.m_ptsOn1[0];
        VecFloat magnitude = NormalizeReturnMagnitude(dir, dir);
        if (magnitude.GetFloat() > 0.000001)
        {
            fip.normalOverride = 1;
            fip.normal = dir;
        }
    }
    if (fip.normalOverride)
    {
        VecFloat sep;
        MaskScalar need_flip = ComputeSeparation(fip.normal, gp1, gp2, sep);
        if (sep >= separation)
        {
            if (need_flip.GetBool())
            {
                normal = -fip.normal;
            }
            else
            {
                normal = fip.normal;
            }
        }
    }

    // A triangle fix-up that rejects the contact only marks it failed: the points are still drawn
    // (with the reason) before 0 is returned.
    bool failed = false;
    FixupReason reason = NO_REASON;
    float dotOut = 0.0f;
    float edgeCosOut = 0.0f;
    if (gp1.Type() == GPInstance::TRIANGLE
        && !FixUpTriangleResult(static_cast<const GPTriangle &>(gp1), normal, false, fip, edgeCosBendNormalThreshold, convexityEpsilon, &reason, &edgeCosOut, &dotOut))
    {
        failed = true;
    }
    if (gp2.Type() == GPInstance::TRIANGLE
        && !FixUpTriangleResult(static_cast<const GPTriangle &>(gp2), normal, true, fip, edgeCosBendNormalThreshold, convexityEpsilon, &reason, &edgeCosOut, &dotOut))
    {
        failed = true;
    }

    result.volumeTag1 = gp1.mVolumeTag;
    result.volumeTag2 = gp2.mVolumeTag;
    result.userTag1 = gp1.mUserTag;
    result.userTag2 = gp2.mUserTag;
    result.numPoints = fip.m_numpts;
    result.normal = -normal;

    // Move the points out to the primitives' fat surfaces.
    Vector3 offset1 = normal * VecFloat(gp1.Fatness());
    Vector3 offset2 = normal * VecFloat(gp2.Fatness());
    for (unsigned int i = 0; i < result.numPoints; ++i)
    {
        result.pointPairs[i].p1 = fip.m_ptsOn1[i] + offset1;
        result.pointPairs[i].p2 = fip.m_ptsOn2[i] - offset2;

        if (kDrawIntersections && (kDrawALLCacheOverride || assemblyIndex == (unsigned int)(int)kPreferredAssembly))
        {
            Sk8::Debug::DebugOverlay &overlay = Debug::TheDebugOverlay::Get();

            // The points: white when a fix-up rejected the contact, else red on the first primitive
            // and yellow on the second.
            if (failed)
            {
                overlay.DrawSphere(result.pointPairs[i].p1, kDrawYOffset, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
                overlay.DrawSphere(result.pointPairs[i].p2, kDrawYOffset, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
            }
            else
            {
                overlay.DrawSphere(result.pointPairs[i].p1, kDrawYOffset, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
                overlay.DrawSphere(result.pointPairs[i].p2, kDrawYOffset, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
            }

            // The line between them, coloured by the reason of a failed fix-up.
            if (failed)
            {
                if (reason == FACE_BACKFACE)
                {
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kRed, 1);
                }
                else if (reason == CONCAVE_ABOVETHRESHOLD)
                {
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kGreen, 1);
                }
                else if (reason == CONVEX_LESSTHANEDGECOS)
                {
                    char buffer[200];
                    sprintf(buffer, "ec=%0.4f d=%0.4f", edgeCosOut, dotOut);
                    overlay.DrawText3D((result.pointPairs[i].p1 + result.pointPairs[i].p2) * 0.5f, 10.0f, xcore::tRGBA::kWhite, buffer);
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kBlue, 1);
                }
                else if (reason == TRIANGLE_WITHOUT_EDGECOS_DATA)
                {
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kPurple, 1);
                }
                else if (reason == TWO_SIDED_TRIANGLE)
                {
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kOrange, 1);
                }
                else if (reason == VERTEX)
                {
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kCyan, 1);
                }
                else
                {
                    overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kYellow, 1);
                }
            }
            else
            {
                overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p2, 1, xcore::tRGBA::kWhite, 1);
            }

            // The contact normal: red where the points are more than 5cm apart along it (deep
            // penetration), orange over 5mm, else green.
            if (!failed)
            {
                xcore::tRGBA normalColour;
                if (Dot(result.pointPairs[i].p2 - result.pointPairs[i].p1, result.normal) > 0.05f)
                {
                    normalColour = xcore::tRGBA::kRed;
                }
                else if (Dot(result.pointPairs[i].p2 - result.pointPairs[i].p1, result.normal) > 0.005f)
                {
                    normalColour = xcore::tRGBA::kOrange;
                }
                else
                {
                    normalColour = xcore::tRGBA::kGreen;
                }
                overlay.DrawLine3D(result.pointPairs[i].p1, result.pointPairs[i].p1 + result.normal * 0.2f, 1, normalColour, 1);
            }
        }
    }

    if (!failed)
    {
        return result.numPoints;
    }
    return 0;
}

/**
  \brief Runs the primitive pair queries of one assembly: every instanced part (that is not static)
         against every world triangle ripped for the assembly whose collision groups may collide and
         whose bounding box overlaps the part's, padded by how fast the part moves towards the
         triangle; up to kMaxContactsPerTriangle contacts of each pair go into the assembly's contact
         cache, until it is full.
  \param assemblyIndex     Index of the assembly in the job data.
  \param collisionJobData  The collision job's data.
  \param flags             The simulation flags (not used).
*/
// 0x82D25A60
void RunAssemblyGPQueriesJobStage(int assemblyIndex, CollisionJobData *collisionJobData, Sk8::SimulationFlags flags)
#line 230
{
    using namespace rw::math::vpu;
    using namespace rw::collision;

    // The asserts and prints below pass __LINE__: they sit on the binary's lines (#line where the
    // original had more lines between them).


    XCORE_ASSERT_MSG(collisionJobData != NULL, "No Collision Job Data passed!");
    XCORE_ASSERT_MSG(assemblyIndex >= 0 && assemblyIndex < kMaxActiveAssemblies, "RunAssemblyGPQueriesJobStage: Bad Assembly index passed %d. Max = %d", assemblyIndex, kMaxActiveAssemblies);

    CollisionJobAssemblyData &assemblyData = collisionJobData->assemblyData[assemblyIndex];
    TriangleCache &triangleCache = collisionJobData->triangleCache[assemblyIndex];
    const rw::BitTable *volumeCullingTable = collisionJobData->world->ContactGenerator().GetVolumeCullingTable();
    ContactCache &contactCache = collisionJobData->contactCache[assemblyIndex];



    const rw::physics::Assembly *assembly = collisionJobData->activeAssemblies[assemblyIndex];
    const rw::physics::Assembly *staticassembly = collisionJobData->staticMeshes[0];

    XCORE_ASSERT_MSG(assembly != NULL, "Bad assembly pointer! (Assembly index %d)", assemblyIndex);
    XCORE_ASSERT_MSG(staticassembly != NULL, "Bad static assembly pointer! (Static Assembly index %d)", 0);

    // Debug output of the whole stage when the assembly's spew flag is set.
    if (assemblyData.spew)
    {



        XCORE_PRINT("Physics", "PPU Collision Job\n");
    }

    contactCache.numContacts = 0;
    const unsigned int numTriangleInstances = assemblyData.numTriangleInstances;
    const unsigned int numPartInstances = assemblyData.numPartInstances;



    for (unsigned int i = 0; i < numPartInstances; ++i)
    {
        // The contact material: the larger frictions and the smaller restitution of the part's
        // material and the static mesh material.


        rw::physics::Material material = rw::physics::CombineMaterials(assemblyData.partInstanceMaterial[i], collisionJobData->meshMaterial);


        rw::physics::Part &part = assembly->Part(assemblyData.partInstanceToPartMap[i]);







        rw::physics::RigidBody *partBody = part.GetBody();
        rw::physics::RigidBody *groundBody = staticassembly->Part(0).GetBody();
        XCORE_ASSERT_MSG(partBody != NULL, "No body found in part (%d) of assembly (%d)!", assemblyData.partInstanceToPartMap[i], assemblyIndex);

        XCORE_ASSERT_MSG(groundBody != NULL, "No body found in static assembly!");

        // Padding of the part's queries (set when the part was instanced).

        float padding = assemblyData.partInstancePadding[i];

        if (partBody->GetState() == rw::physics::STATIC_BODY)
        {
            continue;
        }

        // The part's collision group (for the volume culling table), its surface ID (the high half
        // of each contact's tag) and its instanced primitive.


        unsigned short partGroup = (unsigned short)part.GetVolume()->GetGroup();
        unsigned int partSurfaceID = assemblyData.partInstanceSurfaceIDs[i];
        const GPInstance &partInstance = assemblyData.partInstances[i];
        for (unsigned int j = 0; j < numTriangleInstances; ++j)
        {
            const GPTriangle &triangle = triangleCache.triangleInstances[j];

            // The ripping stage stores the triangle's surface ID in the first (high) half of its
            // user tag; the last (low) byte is its collision group.
#if defined(SK8_PC)
            // Little-endian host: take the halves by value (the Xbox read the first short and byte 3).
            unsigned short triangleSurfaceID = (unsigned short)(triangle.mUserTag >> 16);
            unsigned char triangleGroup = (unsigned char)(triangle.mUserTag & 0xFF);
#else
            unsigned short triangleSurfaceID = *reinterpret_cast<const unsigned short *>(&triangle.mUserTag);
            unsigned char triangleGroup = reinterpret_cast<const unsigned char *>(&triangle.mUserTag)[3];
#endif
            unsigned int userTag = (partSurfaceID << 16) | triangleSurfaceID;




            // Skip triangle groups the part's group does not collide with.
            if (volumeCullingTable->GetBit(triangleGroup, partGroup) != 0)
            {
                continue;
            }

            // Bounding box test of the triangle against the part.



            Vector3 triangleMin = Min(triangle.Vertex0(), Min(triangle.Vertex1(), triangle.Vertex2()));
            Vector3 triangleMax = Max(triangle.Vertex0(), Max(triangle.Vertex1(), triangle.Vertex2()));
            if (!AABBox(triangleMin, triangleMax).Overlaps(assemblyData.partInstanceBBoxes[i]))
            {
                continue;
            }

            // Pad the query by how far the part moves towards the triangle in this step (its
            // displacement against the triangle normal, at most kContactGeneratorVelocityPadding).



            float maxVelocityPadding = kContactGeneratorVelocityPadding;


            float partpadding = rw::math::fpu::Min<float>(maxVelocityPadding, rw::math::fpu::Max<float>(0.0f, Dot(-triangle.Normal(), partBody->GetDisplacement()).GetFloat())) + padding;

            if (assemblyData.spew)
            {
#line 392
                XCORE_PRINT("Physics", "(%d,%d) ComputeContactPoints\n", i, j);
                XCORE_PRINT("Physics", "\t\tpartInstance=\n");
                XCORE_PRINT("Physics", "\t\t\tmPos=%f,%f,%f\n", (float)partInstance.mPos.GetX(), (float)partInstance.mPos.GetY(), (float)partInstance.mPos.GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFaceNormals[0]=%f,%f,%f\n", (float)partInstance.mFaceNormals[0].GetX(), (float)partInstance.mFaceNormals[0].GetY(), (float)partInstance.mFaceNormals[0].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFaceNormals[1]=%f,%f,%f\n", (float)partInstance.mFaceNormals[1].GetX(), (float)partInstance.mFaceNormals[1].GetY(), (float)partInstance.mFaceNormals[1].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFaceNormals[2]=%f,%f,%f\n", (float)partInstance.mFaceNormals[2].GetX(), (float)partInstance.mFaceNormals[2].GetY(), (float)partInstance.mFaceNormals[2].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmEdgeDirections[0]=%f,%f,%f\n", (float)partInstance.mEdgeDirections[0].GetX(), (float)partInstance.mEdgeDirections[0].GetY(), (float)partInstance.mEdgeDirections[0].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmEdgeDirections[1]=%f,%f,%f\n", (float)partInstance.mEdgeDirections[1].GetX(), (float)partInstance.mEdgeDirections[1].GetY(), (float)partInstance.mEdgeDirections[1].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmEdgeDirections[2]=%f,%f,%f\n", (float)partInstance.mEdgeDirections[2].GetX(), (float)partInstance.mEdgeDirections[2].GetY(), (float)partInstance.mEdgeDirections[2].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmDimensions=%f,%f,%f\n", (float)partInstance.mDimensions.GetX(), (float)partInstance.mDimensions.GetY(), (float)partInstance.mDimensions.GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFatness=%f\n", partInstance.mFatness);
                XCORE_PRINT("Physics", "\t\t\tmVolumeTag=%d\n", partInstance.mVolumeTag);
                XCORE_PRINT("Physics", "\t\t\tmUserTag=%d\n", partInstance.mUserTag);
                XCORE_PRINT("Physics", "\t\t\tmNumFaceNormals=%d\n", partInstance.mNumFaceNormals);
                XCORE_PRINT("Physics", "\t\t\tmNumEdgeDirections=%d\n", partInstance.mNumEdgeDirections);
                XCORE_PRINT("Physics", "\t\t\tmVolumeType=%d\n", partInstance.mVolumeType);
                XCORE_PRINT("Physics", "\t\t\tmFlags=%d\n", partInstance.mFlags);
                XCORE_PRINT("Physics", "\t\t\tmEdgeData[0]=%f\n", partInstance.mEdgeData[0]);
                XCORE_PRINT("Physics", "\t\t\tmEdgeData[1]=%f\n", partInstance.mEdgeData[1]);
                XCORE_PRINT("Physics", "\t\t\tmEdgeData[2]=%f\n", partInstance.mEdgeData[2]);
                XCORE_PRINT("Physics", "\t\ttriangleInstance=\n");
                XCORE_PRINT("Physics", "\t\t\tmPos=%f,%f,%f\n", (float)triangle.mPos.GetX(), (float)triangle.mPos.GetY(), (float)triangle.mPos.GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFaceNormals[0]=%f,%f,%f\n", (float)triangle.mFaceNormals[0].GetX(), (float)triangle.mFaceNormals[0].GetY(), (float)triangle.mFaceNormals[0].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFaceNormals[1]=%f,%f,%f\n", (float)triangle.mFaceNormals[1].GetX(), (float)triangle.mFaceNormals[1].GetY(), (float)triangle.mFaceNormals[1].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFaceNormals[2]=%f,%f,%f\n", (float)triangle.mFaceNormals[2].GetX(), (float)triangle.mFaceNormals[2].GetY(), (float)triangle.mFaceNormals[2].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmEdgeDirections[0]=%f,%f,%f\n", (float)triangle.mEdgeDirections[0].GetX(), (float)triangle.mEdgeDirections[0].GetY(), (float)triangle.mEdgeDirections[0].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmEdgeDirections[1]=%f,%f,%f\n", (float)triangle.mEdgeDirections[1].GetX(), (float)triangle.mEdgeDirections[1].GetY(), (float)triangle.mEdgeDirections[1].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmEdgeDirections[2]=%f,%f,%f\n", (float)triangle.mEdgeDirections[2].GetX(), (float)triangle.mEdgeDirections[2].GetY(), (float)triangle.mEdgeDirections[2].GetZ());
                XCORE_PRINT("Physics", "\t\t\tmDimensions=%f,%f,%f\n", (float)triangle.mDimensions.GetX(), (float)triangle.mDimensions.GetY(), (float)triangle.mDimensions.GetZ());
                XCORE_PRINT("Physics", "\t\t\tmFatness=%f\n", triangle.mFatness);
                XCORE_PRINT("Physics", "\t\t\tmVolumeTag=%d\n", triangle.mVolumeTag);
                XCORE_PRINT("Physics", "\t\t\tmUserTag=%d\n", triangle.mUserTag);
                XCORE_PRINT("Physics", "\t\t\tmNumFaceNormals=%d\n", triangle.mNumFaceNormals);
                XCORE_PRINT("Physics", "\t\t\tmNumEdgeDirections=%d\n", triangle.mNumEdgeDirections);
                XCORE_PRINT("Physics", "\t\t\tmVolumeType=%d\n", triangle.mVolumeType);
                XCORE_PRINT("Physics", "\t\t\tmFlags=%d\n", triangle.mFlags);
                XCORE_PRINT("Physics", "\t\t\tmEdgeData[0]=%f\n", triangle.mEdgeData[0]);
                XCORE_PRINT("Physics", "\t\t\tmEdgeData[1]=%f\n", triangle.mEdgeData[1]);
                XCORE_PRINT("Physics", "\t\t\tmEdgeData[2]=%f\n", triangle.mEdgeData[2]);
                XCORE_PRINT("Physics", "\t\tpartpadding=%f\n", partpadding);
            }

            // Only the skateboard's queries bend the normal at triangle edges.
            float edgeCosBendNormalThreshold = -1.0f;
            if (assemblyData.isSkateboard)
            {
                edgeCosBendNormalThreshold = kEdgeCosBendNormalThreshold;
            }
            GPInstance::ContactPoints contactPoints;
            unsigned int numContacts = ComputeContactPoints(assemblyIndex, partInstance, triangle, partpadding, contactPoints, edgeCosBendNormalThreshold, kConvexityEpsilon);
            if (numContacts == 0)
            {
                continue;
            }

            if (kbPrintContactSurfaceInfo)
            {
#line 466
                XCORE_PRINT("Physics", "Adding (%d con) between : Tri(a: %d, c: %d, p: %d)\n", numContacts, pegasus::cSurfaceID::GetAudioSurface(triangleSurfaceID), pegasus::cSurfaceID::GetSurfacePattern(triangleSurfaceID), pegasus::cSurfaceID::GetPhysicsSurface(triangleSurfaceID));
            }

            unsigned int numContactsWithTriangleToDo = (numContacts < kMaxContactsPerTriangle) ? numContacts : kMaxContactsPerTriangle;
            rw::physics::Contact *contact = &contactCache.contacts[contactCache.numContacts];
            unsigned int tricontact = 0;
            while (contactCache.numContacts < ContactCache::MAX_CONTACTS && numContactsWithTriangleToDo != 0)
            {
                if (assemblyData.spew)
                {
#line 497
                    XCORE_PRINT("Physics", "(%d,%d,%d) GenerateFromCollision\n", i, j, tricontact);



                    XCORE_PRINT("Physics", "\t\tcontactPoints.pointPairs[%d].p1=%f,%f,%f\n", tricontact, (float)contactPoints.pointPairs[tricontact].p1.GetX(), (float)contactPoints.pointPairs[tricontact].p1.GetY(), (float)contactPoints.pointPairs[tricontact].p1.GetZ());



                    XCORE_PRINT("Physics", "\t\tcontactPoints.pointPairs[%d].p2=%f,%f,%f\n", tricontact, (float)contactPoints.pointPairs[tricontact].p2.GetX(), (float)contactPoints.pointPairs[tricontact].p2.GetY(), (float)contactPoints.pointPairs[tricontact].p2.GetZ());



                    XCORE_PRINT("Physics", "\t\tcontactPoints.normal=%f,%f,%f\n", (float)contactPoints.normal.GetX(), (float)contactPoints.normal.GetY(), (float)contactPoints.normal.GetZ());
                }

                contact->GenerateFromCollision(partBody, groundBody, contactPoints.pointPairs[tricontact].p1, contactPoints.pointPairs[tricontact].p2, contactPoints.normal,
                                               material.GetStaticFriction(), material.GetDynamicFriction(), material.GetRestitution(), userTag);
                ++contact;
                --numContactsWithTriangleToDo;
                ++tricontact;
                ++contactCache.numContacts;
            }

            // The assembly's contact cache is full: no more queries.
            if (contactCache.numContacts >= ContactCache::MAX_CONTACTS)
            {
                return;
            }
        }
    }
}

} // namespace Physics
} // namespace Sk8
