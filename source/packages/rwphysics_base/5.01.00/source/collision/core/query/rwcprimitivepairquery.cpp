// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The primitive pair query: intersection of two primitives (GPInstance) or volumes, alone or in
/// batches: the best separating direction (through a table of functions by volume types), the
/// maximum features along it, their contact points and normal, and the triangle fix-up that keeps
/// or rejects a contact with a triangle by its sidedness, edge cosines and convexity flags.
///
/// RenderWare Physics 5.01. The batch and contact functions follow the later rwcollision_volumes
/// 6.14 rwcprimitivepairquery.cpp where this version matches; the triangle fix-up has no reference
/// source. Each function's opening brace is on its line in the original source.

#include "rw/collision/cylinderquery.h"
#include "rw/collision/featureintersection.h"
#include "rw/collision/primitivepairquery.h"
#include "rw/collision/separation.h"
#include "rw/collision/triangle.h"
#include "rw/collision/volumedata.h"
#include "rw/core/debug/debug.h"

/// The cosine below which the angle between a contact normal and a triangle's face normal makes
/// the contact an edge or vertex contact (SetTriangleFaceNormalTolerance).
static float rwc_TriangleFaceNormalTolerance = 0.999849975f;

/// The cosine above which a contact normal near a triangle edge or vertex without edge cosine data
/// is accepted (SetTriangleEdgeCullingTolerance).
static float rwc_TriangleEdgeCullingTolerance = 0.999849975f;

/// A best separating direction function: finds the direction of largest separation of two
/// primitives and returns the separation along it.
typedef rw::math::vpu::VecFloat (*FindBestSepDirFunc)(rw::math::vpu::Vector3 &bestSepDir,
                                                     const rw::collision::GPInstance &gp1,
                                                     const rw::collision::GPInstance &gp2);

/// The best separating direction functions by the volume types of the two primitives
/// (GPInstance::VolumeType: unused, sphere, capsule, triangle, box, cylinder).
static FindBestSepDirFunc findBestSepDirFuncs[rw::collision::GPInstance::NUMINTERNALTYPES][rw::collision::GPInstance::NUMINTERNALTYPES] =
{
    { rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirVolCyl },
    { rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirectionSphSph, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirVolCyl },
    { rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirVolCyl },
    { rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirectionTriBox, rw::collision::FindBestSeparatingDirVolCyl },
    { rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirection, rw::collision::FindBestSeparatingDirectionBoxTri, rw::collision::FindBestSeparatingDirectionBoxBox, rw::collision::FindBestSeparatingDirVolCyl },
    { rw::collision::FindBestSeparatingDirCylVol, rw::collision::FindBestSeparatingDirCylVol, rw::collision::FindBestSeparatingDirCylVol, rw::collision::FindBestSeparatingDirCylVol, rw::collision::FindBestSeparatingDirCylVol, rw::collision::FindBestSeparatingDirCylVol }
};

namespace rw {
namespace collision {

using namespace rw::math::vpu;























































































/**
  \brief Sets the cosine above which a contact normal near a triangle edge or vertex without edge
         cosine data is accepted.
  \param newTolerance  The new tolerance.
  \return              The previous tolerance.
*/
// 0x834169F8
float SetTriangleEdgeCullingTolerance(float newTolerance)
{
    float oldTolerance = rwc_TriangleEdgeCullingTolerance;
    rwc_TriangleEdgeCullingTolerance = newTolerance;
    return oldTolerance;
}






/**
  \brief Sets the cosine below which the angle between a contact normal and a triangle's face
         normal makes the contact an edge or vertex contact.
  \param newTolerance  The new tolerance.
  \return              The previous tolerance.
*/
// 0x83416A10
float SetTriangleFaceNormalTolerance(float newTolerance)
{
    float oldTolerance = rwc_TriangleFaceNormalTolerance;
    rwc_TriangleFaceNormalTolerance = newTolerance;
    return oldTolerance;
}


/**
  \brief Whether the contact normal lies on the face side of an edge's plane (the plane through
         the edge and the triangle normal).
  \param edge         The edge direction.
  \param triNorm      The triangle normal.
  \param contactNorm  The contact normal.
  \return             true when Dot(contactNorm, edge x triNorm) is negative.
*/
// 0x83416A28
static bool EdgeCosTestPart1(const Vector3 &edge, const Vector3 &triNorm, const Vector3 &contactNorm)
{
    return Dot(contactNorm, Cross(edge, triNorm)) < VecFloat(0.0f);
}


/**
  \brief Whether the contact normal, projected onto the plane perpendicular to the edge, is
         within the edge cosine of the triangle normal.
  \param edge         The edge direction (unit length).
  \param triNorm      The triangle normal.
  \param contactNorm  The contact normal.
  \param edgeCos      The cosine of the edge's bend angle.
  \return             true when the projected normal is within the edge cosine.
*/
// 0x83416A78
static bool EdgeCosTestPart2(const Vector3 &edge, const Vector3 &triNorm, const Vector3 &contactNorm,
                             const VecFloat &edgeCos)
{
    Vector3 projected = Normalize(contactNorm - edge * Dot(contactNorm, edge));
    return Dot(projected, triNorm) >= edgeCos;
}




/**
  \brief The edge test of a one-sided triangle vertex contact: the contact normal is on the face
         side of the edge, or the edge is convex and the normal is within its edge cosine.
  \param edge         The edge direction.
  \param triNorm      The triangle normal.
  \param contactNorm  The contact normal.
  \param edgeCos      The cosine of the edge's bend angle.
  \param convexFlag   The edge's convexity flag (nonzero for a convex edge).
  \return             true when the contact passes the edge test.
*/
// 0x83416AE8
static bool EdgeCosTest(const Vector3 &edge, const Vector3 &triNorm, const Vector3 &contactNorm, const VecFloat &edgeCos,
                        unsigned int convexFlag)
{
    return EdgeCosTestPart1(edge, triNorm, contactNorm)
        || (convexFlag && EdgeCosTestPart2(edge, triNorm, contactNorm, edgeCos));
}

/**
  \brief The edge test of a two-sided triangle vertex contact: the contact normal is on the face
         side of the edge, or it is within the edge cosine of the triangle normal (of the reversed
         normal for a concave edge).
  \param edge         The edge direction.
  \param triNorm      The triangle normal.
  \param contactNorm  The contact normal.
  \param edgeCos      The cosine of the edge's bend angle.
  \param convexFlag   The edge's convexity flag (nonzero for a convex edge).
  \return             true when the contact passes the edge test.
*/
// 0x83416BD0
static bool EdgeCosTestFull(const Vector3 &edge, const Vector3 &triNorm, const Vector3 &contactNorm,
                            const VecFloat &edgeCos, unsigned int convexFlag)
{
    if (EdgeCosTestPart1(edge, triNorm, contactNorm))
    {
        return true;
    }
    if (convexFlag)
    {
        return EdgeCosTestPart2(edge, triNorm, contactNorm, edgeCos);
    }
    else
    {
        return EdgeCosTestPart2(edge, -triNorm, contactNorm, edgeCos);
    }
}











/**
  \brief The triangle feature (face, edge or vertex) a direction in the triangle's plane points
         at, from its dot products with the edge directions.
  \param triangle   The triangle.
  \param normalDir  The direction (the contact normal's component in the triangle's plane,
                    normalized).
  \return           The TriangleFeatureType.
*/
// 0x83416D20
static unsigned int ComputeTriangleFeatureTypeFromNormal(const GPTriangle &triangle, const Vector3 &normalDir)
{
    VecFloat dot0 = Dot(normalDir, triangle.EdgeDirection(0));
    VecFloat dot1 = Dot(normalDir, triangle.EdgeDirection(1));
    VecFloat dot2 = Dot(normalDir, triangle.EdgeDirection(2));
    VecFloat threshold = krGPFeatureSimplificationThreshold;
    VecFloat negThreshold = -threshold;

    // Along one edge and against the next: the vertex between them.
    if (dot0 > threshold && dot1 < negThreshold)
    {
        return TFT_VERT2;
    }
    if (dot1 > threshold && dot2 < negThreshold)
    {
        return TFT_VERT1;
    }
    if (dot2 > threshold && dot0 < negThreshold)
    {
        return TFT_VERT0;
    }

    // Otherwise the edge the direction points across.
    if (dot0 > -dot2 && -dot1 >= dot0)
    {
        return TFT_EDGE2;
    }
    if (dot1 > -dot0 && -dot2 >= dot1)
    {
        return TFT_EDGE1;
    }
    if (dot2 > -dot1 && -dot0 >= dot2)
    {
        return TFT_EDGE0;
    }
    return TFT_FACE;
}

/**
  \brief Fixes up a contact on an edge of a one-sided triangle: a convex edge accepts the contact
         when the normal is within its edge cosine; a concave edge bent beyond the threshold
         replaces the contact normal by the triangle normal and moves the contact points onto it.
  \param edgeIsConvex                The edge's convexity flag.
  \param dot                         Dot(contact normal, triangle normal).
  \param edgeCos                     The cosine of the edge's bend angle.
  \param resNormal                   The contact normal; replaced by the triangle normal (reversed
                                     when rev) when the normal is bent.
  \param rev                         Whether the triangle is the second primitive of the pair.
  \param contactNorm                 The contact normal, pointing away from the triangle.
  \param triNorm                     The triangle normal.
  \param fip                         The contact points; moved onto the bent normal.
  \param edgeCosBendNormalThreshold  Edges whose cosine is at most this bend the normal.
  \param convexityEpsilon            The tolerance of the convex edge test.
  \return                            Nonzero to keep the contact.
*/
// 0x83416EB8
static unsigned int FixUpOneSidedTriangleEdge(unsigned int edgeIsConvex, const VecFloat &dot, const VecFloat &edgeCos,
                                              Vector3 &resNormal, bool rev, const Vector3 &contactNorm,
                                              const Vector3 &triNorm, rwc_FeatureIntersectionPrism &fip,
                                              float edgeCosBendNormalThreshold, float convexityEpsilon)
{
    if (edgeIsConvex)
    {
        return dot + convexityEpsilon >= edgeCos;
    }

    if (edgeCosBendNormalThreshold >= edgeCos && edgeCos > 0.001f)
    {
        // The normal leans further toward the face than the sine of the edge angle: use the face normal.
        if (Dot(triNorm, contactNorm) > Sqrt(GetVecFloat_One() - edgeCos * edgeCos))
        {
            int i;
            if (rev)
            {
                resNormal = -triNorm;
                for (i = 0; i < fip.m_numpts; ++i)
                {
                    fip.m_ptsOn2[i] = fip.m_ptsOn1[i] + triNorm * Dot(fip.m_ptsOn2[i] - fip.m_ptsOn1[i], triNorm);
                }
            }
            else
            {
                resNormal = triNorm;
                for (i = 0; i < fip.m_numpts; ++i)
                {
                    fip.m_ptsOn1[i] = fip.m_ptsOn2[i] + triNorm * Dot(fip.m_ptsOn1[i] - fip.m_ptsOn2[i], triNorm);
                }
            }
            return TRUE;
        }
    }
    return FALSE;
}

/**
  \brief Decides whether a contact with a triangle is kept, from the triangle's sidedness, its
         edge cosines and convexity flags and the feature the contact normal points at; bends the
         normal at concave edges of one-sided triangles.
  \param triangle                    The triangle.
  \param resNormal                   The contact normal (pointing from the first primitive to the
                                     second); may be replaced.
  \param rev                         Whether the triangle is the second primitive of the pair.
  \param fip                         The contact points.
  \param edgeCosBendNormalThreshold  Edges whose cosine is at most this bend the normal.
  \param convexityEpsilon            The tolerance of the convex edge test.
  \param reason                      Receives why the contact was kept or rejected (may be NULL).
  \param edgeCosOut                  Receives the edge cosine of a convex edge (with reason).
  \param dotOut                      Receives Dot(contact normal, triangle normal) (with reason).
  \return                            Nonzero to keep the contact.
*/
// 0x834170C0
unsigned int FixUpTriangleResult(const GPTriangle &triangle, Vector3 &resNormal, bool rev, rwc_FeatureIntersectionPrism &fip,
                                 float edgeCosBendNormalThreshold, float convexityEpsilon, FixupReason *reason,
                                 float *edgeCosOut, float *dotOut)
{
    // The contact normal pointing away from the triangle.
    Vector3 contactNormal = rev ? -resNormal : resNormal;
    unsigned int flags = triangle.Flags();
    Vector3 triNorm = triangle.Normal();
    VecFloat dot = Dot(contactNormal, triNorm);

#line 384
    rwASSERT(triangle.Type() == GPInstance::TRIANGLE);

    unsigned int featureType = TFT_FACE;
    if (Abs(dot) < rwc_TriangleFaceNormalTolerance)
    {
        featureType = ComputeTriangleFeatureTypeFromNormal(triangle, Normalize(contactNormal - triNorm * dot));
    }

    if (flags & GPInstance::FLAG_TRIANGLEUSEEDGECOS)
    {
        Vector3 edgeCos = triangle.EdgeCosines();
        if (flags & GPInstance::FLAG_TRIANGLEONESIDED)
        {
            switch (featureType)
            {
            case TFT_FACE:
                if (reason)
                {
                    *reason = FACE_BACKFACE;
                }
                return dot > 0.0f;
            case TFT_EDGE0:
                if (reason)
                {
                    if (flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX)
                    {
                        *reason = CONVEX_LESSTHANEDGECOS;
                        *edgeCosOut = edgeCos.GetX();
                        *dotOut = dot;
                    }
                    if (edgeCos.GetComponent(0) > edgeCosBendNormalThreshold)
                    {
                        *reason = CONCAVE_ABOVETHRESHOLD;
                    }
                }
                return FixUpOneSidedTriangleEdge(flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX, dot, edgeCos.GetComponent(0),
                                                 resNormal, rev, contactNormal, triNorm, fip,
                                                 edgeCosBendNormalThreshold, convexityEpsilon);
            case TFT_EDGE1:
                if (reason)
                {
                    if (flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX)
                    {
                        *reason = CONVEX_LESSTHANEDGECOS;
                        *edgeCosOut = edgeCos.GetY();
                        *dotOut = dot;
                    }
                    if (edgeCos.GetComponent(1) > edgeCosBendNormalThreshold)
                    {
                        *reason = CONCAVE_ABOVETHRESHOLD;
                    }
                }
                return FixUpOneSidedTriangleEdge(flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX, dot, edgeCos.GetComponent(1),
                                                 resNormal, rev, contactNormal, triNorm, fip,
                                                 edgeCosBendNormalThreshold, convexityEpsilon);
            case TFT_VERT1:
                if (reason)
                {
                    *reason = VERTEX;
                }
                if (flags & GPInstance::FLAG_TRIANGLEVERT1DISABLE)
                {
                    return FALSE;
                }
                return EdgeCosTest(-triangle.EdgeDirection(2), triNorm, contactNormal, edgeCos.GetComponent(0),
                                   flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX)
                    && EdgeCosTest(-triangle.EdgeDirection(1), triNorm, contactNormal, edgeCos.GetComponent(1),
                                   flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX);
            case TFT_EDGE2:
                if (reason)
                {
                    if (flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX)
                    {
                        *reason = CONVEX_LESSTHANEDGECOS;
                        *edgeCosOut = edgeCos.GetZ();
                        *dotOut = dot;
                    }
                    if (edgeCos.GetComponent(2) > edgeCosBendNormalThreshold)
                    {
                        *reason = CONCAVE_ABOVETHRESHOLD;
                    }
                }
                return FixUpOneSidedTriangleEdge(flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX, dot, edgeCos.GetComponent(2),
                                                 resNormal, rev, contactNormal, triNorm, fip,
                                                 edgeCosBendNormalThreshold, convexityEpsilon);
            case TFT_VERT0:
                if (reason)
                {
                    *reason = VERTEX;
                }
                if (flags & GPInstance::FLAG_TRIANGLEVERT0DISABLE)
                {
                    return FALSE;
                }
                return EdgeCosTest(-triangle.EdgeDirection(0), triNorm, contactNormal, edgeCos.GetComponent(2),
                                   flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX)
                    && EdgeCosTest(-triangle.EdgeDirection(2), triNorm, contactNormal, edgeCos.GetComponent(0),
                                   flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX);
            case TFT_VERT2:
                if (reason)
                {
                    *reason = VERTEX;
                }
                if (flags & GPInstance::FLAG_TRIANGLEVERT2DISABLE)
                {
                    return FALSE;
                }
                return EdgeCosTest(-triangle.EdgeDirection(1), triNorm, contactNormal, edgeCos.GetComponent(1),
                                   flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX)
                    && EdgeCosTest(-triangle.EdgeDirection(0), triNorm, contactNormal, edgeCos.GetComponent(2),
                                   flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX);
            }
        }
        else
        {
            if (reason)
            {
                *reason = TWO_SIDED_TRIANGLE;
            }
            switch (featureType)
            {
            case TFT_FACE:
                return TRUE;
            case TFT_EDGE0:
                return (flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX ? dot : -dot) >= edgeCos.GetComponent(0);
            case TFT_EDGE1:
                return (flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX ? dot : -dot) >= edgeCos.GetComponent(1);
            case TFT_VERT1:
                if (flags & GPInstance::FLAG_TRIANGLEVERT1DISABLE)
                {
                    return FALSE;
                }
                return EdgeCosTestFull(-triangle.EdgeDirection(2), triNorm, contactNormal, edgeCos.GetComponent(0),
                                       flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX)
                    && EdgeCosTestFull(-triangle.EdgeDirection(1), triNorm, contactNormal, edgeCos.GetComponent(1),
                                       flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX);
            case TFT_EDGE2:
                return (flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX ? dot : -dot) >= edgeCos.GetComponent(2);
            case TFT_VERT0:
                if (flags & GPInstance::FLAG_TRIANGLEVERT0DISABLE)
                {
                    return FALSE;
                }
                return EdgeCosTestFull(-triangle.EdgeDirection(0), triNorm, contactNormal, edgeCos.GetComponent(2),
                                       flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX)
                    && EdgeCosTestFull(-triangle.EdgeDirection(2), triNorm, contactNormal, edgeCos.GetComponent(0),
                                       flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX);
            case TFT_VERT2:
                if (flags & GPInstance::FLAG_TRIANGLEVERT2DISABLE)
                {
                    return FALSE;
                }
                return EdgeCosTestFull(-triangle.EdgeDirection(1), triNorm, contactNormal, edgeCos.GetComponent(1),
                                       flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX)
                    && EdgeCosTestFull(-triangle.EdgeDirection(0), triNorm, contactNormal, edgeCos.GetComponent(2),
                                       flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX);
            }
        }
    }
    else
    {
        // No edge cosines: accept face contacts, and edge or vertex contacts whose normal is close to
        // the face normal; otherwise by the convexity and disable flags.
        if (reason)
        {
            *reason = TRIANGLE_WITHOUT_EDGECOS_DATA;
        }
        if (flags & GPInstance::FLAG_TRIANGLEONESIDED)
        {
            if (featureType == TFT_FACE)
            {
                return dot > 0.0f;
            }
            if (dot > rwc_TriangleEdgeCullingTolerance)
            {
                return TRUE;
            }
            if (dot < 0.0f)
            {
                return FALSE;
            }
        }
        else
        {
            if (featureType == TFT_FACE)
            {
                return TRUE;
            }
            if (Abs(dot) > rwc_TriangleEdgeCullingTolerance)
            {
                return TRUE;
            }
        }
    }

    switch (featureType)
    {
    case TFT_EDGE0:
        return flags & GPInstance::FLAG_TRIANGLEEDGE0CONVEX;
    case TFT_EDGE1:
        return flags & GPInstance::FLAG_TRIANGLEEDGE1CONVEX;
    case TFT_VERT1:
        return !(flags & GPInstance::FLAG_TRIANGLEVERT1DISABLE);
    case TFT_EDGE2:
        return flags & GPInstance::FLAG_TRIANGLEEDGE2CONVEX;
    case TFT_VERT0:
        return !(flags & GPInstance::FLAG_TRIANGLEVERT0DISABLE);
    case TFT_VERT2:
        return !(flags & GPInstance::FLAG_TRIANGLEVERT2DISABLE);
    default:
#line 646
        rwASSERT(0);
        return TRUE;
    }
}

/**
  \brief Sets the best separating direction functions (the table's static initializer, done
         again at run time).
*/
// 0x83417DF8
void FixupSepDirMethods()
{
    findBestSepDirFuncs[0][0] = FindBestSeparatingDirection;
    findBestSepDirFuncs[0][1] = FindBestSeparatingDirection;
    findBestSepDirFuncs[0][2] = FindBestSeparatingDirection;
    findBestSepDirFuncs[0][3] = FindBestSeparatingDirection;
    findBestSepDirFuncs[0][4] = FindBestSeparatingDirection;
    findBestSepDirFuncs[0][5] = FindBestSeparatingDirVolCyl;
    findBestSepDirFuncs[1][0] = FindBestSeparatingDirection;
    findBestSepDirFuncs[1][1] = FindBestSeparatingDirectionSphSph;
    findBestSepDirFuncs[1][2] = FindBestSeparatingDirection;
    findBestSepDirFuncs[1][3] = FindBestSeparatingDirection;
    findBestSepDirFuncs[1][4] = FindBestSeparatingDirection;
    findBestSepDirFuncs[1][5] = FindBestSeparatingDirVolCyl;
    findBestSepDirFuncs[2][0] = FindBestSeparatingDirection;
    findBestSepDirFuncs[2][1] = FindBestSeparatingDirection;
    findBestSepDirFuncs[2][2] = FindBestSeparatingDirection;
    findBestSepDirFuncs[2][3] = FindBestSeparatingDirection;
    findBestSepDirFuncs[2][4] = FindBestSeparatingDirection;
    findBestSepDirFuncs[2][5] = FindBestSeparatingDirVolCyl;
    findBestSepDirFuncs[3][0] = FindBestSeparatingDirection;
    findBestSepDirFuncs[3][1] = FindBestSeparatingDirection;
    findBestSepDirFuncs[3][2] = FindBestSeparatingDirection;
    findBestSepDirFuncs[3][3] = FindBestSeparatingDirection;
    findBestSepDirFuncs[3][4] = FindBestSeparatingDirectionTriBox;
    findBestSepDirFuncs[3][5] = FindBestSeparatingDirVolCyl;
    findBestSepDirFuncs[4][0] = FindBestSeparatingDirection;
    findBestSepDirFuncs[4][1] = FindBestSeparatingDirection;
    findBestSepDirFuncs[4][2] = FindBestSeparatingDirection;
    findBestSepDirFuncs[4][3] = FindBestSeparatingDirectionBoxTri;
    findBestSepDirFuncs[4][4] = FindBestSeparatingDirectionBoxBox;
    findBestSepDirFuncs[4][5] = FindBestSeparatingDirVolCyl;
    findBestSepDirFuncs[5][0] = FindBestSeparatingDirCylVol;
    findBestSepDirFuncs[5][1] = FindBestSeparatingDirCylVol;
    findBestSepDirFuncs[5][2] = FindBestSeparatingDirCylVol;
    findBestSepDirFuncs[5][3] = FindBestSeparatingDirCylVol;
    findBestSepDirFuncs[5][4] = FindBestSeparatingDirCylVol;
    findBestSepDirFuncs[5][5] = FindBestSeparatingDirCylVol;
}













/**
  \brief Finds the best separating direction of two primitives through the function for their
         volume types.
  \param bestSepDir  Receives the direction.
  \param gp1         The first primitive.
  \param gp2         The second primitive.
  \return            The separation along the direction.
*/
// 0x83418010
float FindBestSeparatingDir(Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2)
{
    return findBestSepDirFuncs[gp1.Type()][gp2.Type()](bestSepDir, gp1, gp2);
}






















/**
  \brief Intersects one primitive with an array of primitives: the separating direction and
         features of each pair, then the contact points of each pair that is close enough.
  \param resBuf         The results; the first num entries also hold the pairs' separating
                        directions and features while the pairs are tested.
  \param resBufMaxSize  The size of resBuf.
  \param inst1          The single primitive.
  \param insts2         The other primitives.
  \param num            The number of other primitives (clamped to resBufMaxSize).
  \param padding        Pairs further apart than this (plus the fatnesses) are not tested.
  \return               The number of intersections in resBuf.
*/
// 0x83418FC0
int GPInstanceBatchIntersect1xN(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, const GPInstance &inst1,
                                const GPInstance *insts2, int num, float padding)
{
    int numIntersections = 0;
    int i;

    if (num > resBufMaxSize)
    {


        rwMESSAGE(("GPInstanceBatchIntersect1xN: Only enough room for %d results in result buffer, incoming instances is %d...clamping...intersections will be lost.",
            resBufMaxSize, num));
        num = resBufMaxSize;
    }

    // The separating direction of each pair.
    for (i = 0; i < num; ++i)
    {
        resBuf[i].distance = findBestSepDirFuncs[inst1.Type()][insts2[i].Type()](resBuf[i].sepDir, inst1, insts2[i]);
    }

    // The maximum features of each pair close enough to touch.
    for (i = 0; i < num; ++i)
    {
        if (resBuf[i].distance > insts2[i].Fatness() + inst1.Fatness() + padding)
        {
            resBuf[i].vNindex = -1;
            resBuf[i].numPoints = 0;
        }
        else
        {
            resBuf[i].vNindex = i;
            inst1.GetMaximumFeature(1, resBuf[i].sepDir, resBuf[i].f1);
            insts2[i].GetMaximumFeature(0, -resBuf[i].sepDir, resBuf[i].f2);
        }
    }

    // The contact points of each pair.
    for (i = 0; i < num; ++i)
    {
        rwc_FeatureIntersectionPrism fip;
        fip.normalOverride = 0;
        if (resBuf[i].vNindex >= 0
            && FindFeatureIntersectionPrism(fip, resBuf[i].f1, resBuf[i].f2, resBuf[i].sepDir)
            && numIntersections < resBufMaxSize)
        {
            PrimitivePairIntersectResult &res = resBuf[numIntersections];
            int j;

            res.numPoints = fip.m_numpts;
            for (j = 0; j < fip.m_numpts; ++j)
            {
                res.pointsOn1[j] = fip.m_ptsOn1[j];
                res.pointsOn2[j] = fip.m_ptsOn2[j];
            }

            if (res.numPoints == 1)
            {
                // A single point pair: the normal is the direction between the points, unless they
                // coincide or it separates the primitives less than the separating direction.
                res.normal = res.pointsOn2[0] - res.pointsOn1[0];
                if (MagnitudeSquared(res.normal).GetFloat() > rw::math::EPSILON)
                {
                    res.normal = Normalize(res.normal);
                    VecFloat sep;
                    MaskScalar flip = ComputeSeparation(res.normal, inst1, insts2[i], sep);
                    if (resBuf[i].distance > sep)
                    {
                        res.normal = resBuf[i].sepDir;
                    }
                    else if (flip.GetBool())
                    {
                        res.normal = -res.normal;
                    }
                }
                else
                {
                    res.normal = resBuf[i].sepDir;
                }
                res.pointOn1 = res.pointsOn1[0] + res.normal * VecFloat(inst1.Fatness());
                res.pointOn2 = res.pointsOn2[0] - res.normal * VecFloat(insts2[i].Fatness());
            }
            else
            {
                // The centres of the contact points.
                res.pointOn1 = Vector3(0.0f, 0.0f, 0.0f);
                res.pointOn2 = Vector3(0.0f, 0.0f, 0.0f);
                for (unsigned int k = 0; k < res.numPoints; ++k)
                {
                    res.pointOn1 += res.pointsOn1[k];
                    res.pointOn2 += res.pointsOn2[k];
                }
                res.pointOn1 *= VecFloat(1.0f / (float)res.numPoints);
                res.pointOn2 *= VecFloat(1.0f / (float)res.numPoints);

                if (fip.normalOverride)
                {
                    res.normal = fip.normal;
                    VecFloat sep;
                    MaskScalar flip = ComputeSeparation(res.normal, inst1, insts2[i], sep);
                    if (resBuf[i].distance > sep)
                    {
                        res.normal = resBuf[i].sepDir;
                    }
                    else if (flip.GetBool())
                    {
                        res.normal = -res.normal;
                    }
                }
                else
                {
                    res.normal = resBuf[i].sepDir;
                }
                res.pointOn1 += res.normal * VecFloat(inst1.Fatness());
                res.pointOn2 -= res.normal * VecFloat(insts2[i].Fatness());
            }

            // Move the points out to the primitives' fat surfaces.
            for (unsigned int k = 0; k < res.numPoints; ++k)
            {
                res.pointsOn1[k] += res.normal * VecFloat(inst1.Fatness());
                res.pointsOn2[k] -= res.normal * VecFloat(insts2[i].Fatness());
                res.distances[k] = Dot(res.pointsOn2[k] - res.pointsOn1[k], res.normal);
            }
            res.distance = Dot(res.pointOn2 - res.pointOn1, res.normal);

            if (inst1.Type() == GPInstance::TRIANGLE
                && !FixUpTriangleResult(static_cast<const GPTriangle &>(inst1), res.normal, false, fip, 1.0f, 0.0f, NULL, NULL, NULL))
            {
                res.numPoints = 0;
            }
            if (insts2[i].Type() == GPInstance::TRIANGLE
                && !FixUpTriangleResult(static_cast<const GPTriangle &>(insts2[i]), res.normal, true, fip, 1.0f, 0.0f, NULL, NULL, NULL))
            {
                res.numPoints = 0;
            }

            if (res.numPoints)
            {
                res.v1 = reinterpret_cast<const Volume *>(inst1.mVolumeTag);
                res.tag1 = inst1.mUserTag;
                res.v2 = reinterpret_cast<const Volume *>(insts2[i].mVolumeTag);
                res.tag2 = insts2[i].mUserTag;
                res.sepDir = resBuf[i].sepDir;
                res.f1 = resBuf[i].f1;
                res.f2 = resBuf[i].f2;
                ++numIntersections;
            }
        }
    }

    return numIntersections;
}

























































/**
  \brief Intersects an array of primitives with one primitive: the separating direction and
         features of each pair, then the contact points of each pair that is close enough.
  \param resBuf         The results; the first num entries also hold the pairs' separating
                        directions and features while the pairs are tested.
  \param resBufMaxSize  The size of resBuf.
  \param insts1         The primitives.
  \param num            The number of primitives (clamped to resBufMaxSize).
  \param inst2          The single primitive.
  \param padding        Pairs further apart than this (plus the fatnesses) are not tested.
  \return               The number of intersections in resBuf.
*/
// 0x83418710
int GPInstanceBatchIntersectNx1(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, const GPInstance *insts1,
                                int num, const GPInstance &inst2, float padding)
{
    int numIntersections = 0;
    int i;

    if (num > resBufMaxSize)
    {


        rwMESSAGE(("GPInstanceBatchIntersectNx1: Only enough room for %d results in result buffer, incoming instances is %d...clamping...intersections will be lost.",
            resBufMaxSize, num));
        num = resBufMaxSize;
    }

    // The separating direction of each pair.
    for (i = 0; i < num; ++i)
    {
        resBuf[i].distance = findBestSepDirFuncs[insts1[i].Type()][inst2.Type()](resBuf[i].sepDir, insts1[i], inst2);
    }

    // The maximum features of each pair close enough to touch.
    for (i = 0; i < num; ++i)
    {
        if (resBuf[i].distance > insts1[i].Fatness() + inst2.Fatness() + padding)
        {
            resBuf[i].vNindex = -1;
            resBuf[i].numPoints = 0;
        }
        else
        {
            resBuf[i].vNindex = i;
            insts1[i].GetMaximumFeature(1, resBuf[i].sepDir, resBuf[i].f1);
            inst2.GetMaximumFeature(0, -resBuf[i].sepDir, resBuf[i].f2);
        }
    }

    // The contact points of each pair.
    for (i = 0; i < num; ++i)
    {
        rwc_FeatureIntersectionPrism fip;
        fip.normalOverride = 0;
        if (resBuf[i].vNindex >= 0
            && FindFeatureIntersectionPrism(fip, resBuf[i].f1, resBuf[i].f2, resBuf[i].sepDir)
            && numIntersections < resBufMaxSize)
        {
            PrimitivePairIntersectResult &res = resBuf[numIntersections];
            int j;

            res.numPoints = fip.m_numpts;
            for (j = 0; j < fip.m_numpts; ++j)
            {
                res.pointsOn1[j] = fip.m_ptsOn1[j];
                res.pointsOn2[j] = fip.m_ptsOn2[j];
            }

            if (res.numPoints == 1)
            {
                // A single point pair: the normal is the direction between the points, unless they
                // coincide or it separates the primitives less than the separating direction.
                res.normal = res.pointsOn2[0] - res.pointsOn1[0];
                if (MagnitudeSquared(res.normal).GetFloat() > rw::math::EPSILON)
                {
                    res.normal = Normalize(res.normal);
                    VecFloat sep;
                    MaskScalar flip = ComputeSeparation(res.normal, insts1[i], inst2, sep);
                    if (resBuf[i].distance > sep)
                    {
                        res.normal = resBuf[i].sepDir;
                    }
                    else if (flip.GetBool())
                    {
                        res.normal = -res.normal;
                    }
                }
                else
                {
                    res.normal = resBuf[i].sepDir;
                }
                res.pointOn1 = res.pointsOn1[0] + res.normal * VecFloat(insts1[i].Fatness());
                res.pointOn2 = res.pointsOn2[0] - res.normal * VecFloat(inst2.Fatness());
            }
            else
            {
                // The centres of the contact points.
                res.pointOn1 = Vector3(0.0f, 0.0f, 0.0f);
                res.pointOn2 = Vector3(0.0f, 0.0f, 0.0f);
                for (unsigned int k = 0; k < res.numPoints; ++k)
                {
                    res.pointOn1 += res.pointsOn1[k];
                    res.pointOn2 += res.pointsOn2[k];
                }
                res.pointOn1 *= VecFloat(1.0f / (float)res.numPoints);
                res.pointOn2 *= VecFloat(1.0f / (float)res.numPoints);

                if (fip.normalOverride)
                {
                    res.normal = fip.normal;
                    VecFloat sep;
                    MaskScalar flip = ComputeSeparation(res.normal, insts1[i], inst2, sep);
                    if (resBuf[i].distance > sep)
                    {
                        res.normal = resBuf[i].sepDir;
                    }
                    else if (flip.GetBool())
                    {
                        res.normal = -res.normal;
                    }
                }
                else
                {
                    res.normal = resBuf[i].sepDir;
                }
                res.pointOn1 += res.normal * VecFloat(insts1[i].Fatness());
                res.pointOn2 -= res.normal * VecFloat(inst2.Fatness());
            }

            // Move the points out to the primitives' fat surfaces.
            for (unsigned int k = 0; k < res.numPoints; ++k)
            {
                res.pointsOn1[k] += res.normal * VecFloat(insts1[i].Fatness());
                res.pointsOn2[k] -= res.normal * VecFloat(inst2.Fatness());
                res.distances[k] = Dot(res.pointsOn2[k] - res.pointsOn1[k], res.normal);
            }
            res.distance = Dot(res.pointOn2 - res.pointOn1, res.normal);

            if (insts1[i].Type() == GPInstance::TRIANGLE
                && !FixUpTriangleResult(static_cast<const GPTriangle &>(insts1[i]), res.normal, false, fip, 1.0f, 0.0f, NULL, NULL, NULL))
            {
                res.numPoints = 0;
            }
            if (inst2.Type() == GPInstance::TRIANGLE
                && !FixUpTriangleResult(static_cast<const GPTriangle &>(inst2), res.normal, true, fip, 1.0f, 0.0f, NULL, NULL, NULL))
            {
                res.numPoints = 0;
            }

            if (res.numPoints)
            {
                res.v1 = reinterpret_cast<const Volume *>(insts1[i].mVolumeTag);
                res.tag1 = insts1[i].mUserTag;
                res.v2 = reinterpret_cast<const Volume *>(inst2.mVolumeTag);
                res.tag2 = inst2.mUserTag;
                res.sepDir = resBuf[i].sepDir;
                res.f1 = resBuf[i].f1;
                res.f2 = resBuf[i].f2;
                ++numIntersections;
            }
        }
    }

    return numIntersections;
}






























































/**
  \brief Intersects two primitive volumes: the separating direction (given or found), the
         maximum features along it, their contact points and the contact normal.
  \param res      Receives the intersection result.
  \param v1       The first volume.
  \param tm1      The transform of the first volume.
  \param v2       The second volume.
  \param tm2      The transform of the second volume.
  \param padding  Volumes further apart than this (plus their radii) do not intersect.
  \param sepDir   The separating direction (xyz) and separation (w) to use, or NULL to find them.
  \return         Nonzero when the volumes intersect.
*/
// 0x83419878
unsigned int PrimitivePairIntersect(PrimitivePairIntersectResult &res, const Volume *v1, const Matrix44Affine *tm1,
                                    const Volume *v2, const Matrix44Affine *tm2, float padding, const Vector4 *sepDir)
{
    if (!v1->IsEnabled() || !v2->IsEnabled())
    {
        return FALSE;
    }

    GPInstance inst1, inst2;
    v1->CreateGPInstance(inst1, tm1);
    v2->CreateGPInstance(inst2, tm2);

    Vector3 bestSepDir;
    float separation;
    if (sepDir)
    {
        bestSepDir = Vector3(sepDir->GetX(), sepDir->GetY(), sepDir->GetZ());
        separation = sepDir->GetW();
    }
    else
    {
        separation = FindBestSeparatingDir(bestSepDir, inst1, inst2);
    }

    if (separation > v1->GetRadius() + v2->GetRadius() + padding)
    {
        return FALSE;
    }

    res.sepDir = bestSepDir;
    res.sepDist = separation;

    Feature f1, f2;
    inst1.GetMaximumFeature(1, bestSepDir, f1);
    inst2.GetMaximumFeature(0, -bestSepDir, f2);

    rwc_FeatureIntersectionPrism fip;
    fip.normalOverride = 0;
    unsigned int found = FindFeatureIntersectionPrism(fip, f1, f2, bestSepDir);
    res.f1 = f1;
    res.f2 = f2;
    if (!found)
    {
        return FALSE;
    }

    // The contact normal: the direction between a single point pair or the normal the feature
    // intersection chose, unless it separates the volumes less than the separating direction.
    if (fip.m_numpts == 1)
    {
        res.normal = fip.m_ptsOn2[0] - fip.m_ptsOn1[0];
        if (MagnitudeSquared(res.normal).GetFloat() > rw::math::EPSILON)
        {
            res.normal = Normalize(res.normal);
            VecFloat sep;
            MaskScalar flip = ComputeSeparation(res.normal, inst1, inst2, sep);
            if (separation > sep)
            {
                res.normal = bestSepDir;
            }
            else if (flip.GetBool())
            {
                res.normal = -res.normal;
            }
        }
        else
        {
            res.normal = bestSepDir;
        }
    }
    else if (fip.normalOverride)
    {
        res.normal = fip.normal;
        VecFloat sep;
        MaskScalar flip = ComputeSeparation(res.normal, inst1, inst2, sep);
        if (separation > sep)
        {
            res.normal = bestSepDir;
        }
        else if (flip.GetBool())
        {
            res.normal = -res.normal;
        }
    }
    else
    {
        res.normal = bestSepDir;
    }

    res.v1 = v1;
    res.tag1 = 0;
    res.v2 = v2;
    res.tag2 = 0;
    res.numPoints = fip.m_numpts;
    unsigned int i;
    for (i = 0; i < res.numPoints; ++i)
    {
        res.pointsOn1[i] = fip.m_ptsOn1[i];
        res.pointsOn2[i] = fip.m_ptsOn2[i];
    }

    if (res.numPoints == 1)
    {
        res.pointOn1 = res.pointsOn1[0];
        res.pointOn2 = res.pointsOn2[0];
    }
    else
    {
        // The centres of the contact points.
        res.pointOn1 = Vector3(0.0f, 0.0f, 0.0f);
        res.pointOn2 = Vector3(0.0f, 0.0f, 0.0f);
        for (i = 0; i < res.numPoints; ++i)
        {
            res.pointOn1 += res.pointsOn1[i];
            res.pointOn2 += res.pointsOn2[i];
        }
        res.pointOn1 *= VecFloat(1.0f / (float)res.numPoints);
        res.pointOn2 *= VecFloat(1.0f / (float)res.numPoints);
    }

    // Move the points out to the volumes' fat surfaces.
    res.pointOn1 += res.normal * VecFloat(v1->GetRadius());
    res.pointOn2 -= res.normal * VecFloat(v2->GetRadius());
    for (i = 0; i < res.numPoints; ++i)
    {
        res.pointsOn1[i] += res.normal * VecFloat(v1->GetRadius());
        res.pointsOn2[i] -= res.normal * VecFloat(v2->GetRadius());
        res.distances[i] = Dot(res.pointsOn2[i] - res.pointsOn1[i], res.normal);
    }
    res.distance = Dot(res.pointOn2 - res.pointOn1, res.normal);

    return (inst1.Type() != GPInstance::TRIANGLE
            || FixUpTriangleResult(static_cast<const GPTriangle &>(inst1), res.normal, false, fip, 1.0f, 0.0f, NULL, NULL, NULL))
        && (inst2.Type() != GPInstance::TRIANGLE
            || FixUpTriangleResult(static_cast<const GPTriangle &>(inst2), res.normal, true, fip, 1.0f, 0.0f, NULL, NULL, NULL));
}





















































/**
  \brief Instances an array of volumes with an array of transforms.
  \param resBuf  Receives the instances.
  \param vN      The volumes.
  \param tmN     Their transforms.
  \param num     The number of volumes.
*/
// 0x83418080
void PrimitiveBatchInstance(GPInstance *resBuf, const Volume *vN, const Matrix44Affine *tmN, int num)
{
    for (int vi = 0; vi < num; ++vi)
    {
        vN[vi].CreateGPInstance(resBuf[vi], &tmN[vi]);
    }
}














/**
  \brief Instances an array of volumes with an array of transform pointers.
  \param resBuf  Receives the instances.
  \param vN      The volumes.
  \param tmN     Their transforms.
  \param num     The number of volumes.
*/
// 0x834180E0
void PrimitiveBatchInstance(GPInstance *resBuf, const Volume *vN, const Matrix44Affine **tmN, int num)
{
    for (int vi = 0; vi < num; ++vi)
    {
        vN[vi].CreateGPInstance(resBuf[vi], tmN[vi]);
    }
}



















/**
  \brief Intersects one volume with an array of volumes (contiguous arrays of volumes and transforms).
  \param resBuf          The results.
  \param resBufMaxSize   The size of resBuf.
  \param instancingSPR   Room for num + 1 instances.
  \param v1              The single volume.
  \param tm1             Its transform.
  \param vN              The other volumes.
  \param tmN             Their transforms.
  \param num             The number of other volumes.
  \return                The number of intersections.
*/
// 0x83419EF8
int PrimitiveBatchIntersect1xN(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR,
                               const Volume *v1, const Matrix44Affine *tm1, const Volume *vN, const Matrix44Affine *tmN,
                               int num)
{
    GPInstance *instN = instancingSPR;
    GPInstance &inst1 = instancingSPR[num];

    v1->CreateGPInstance(inst1, tm1);
    for (int vi = 0; vi < num; ++vi)
    {
        vN[vi].CreateGPInstance(instN[vi], &tmN[vi]);
    }

    return GPInstanceBatchIntersect1xN(resBuf, resBufMaxSize, inst1, instN, num, 0.0f);
}

















/**
  \brief Intersects one volume with an array of volumes (arrays of pointers to the volumes and
         transforms).
  \param resBuf          The results.
  \param resBufMaxSize   The size of resBuf.
  \param instancingSPR   Room for num + 1 instances.
  \param v1              The single volume.
  \param tm1             Its transform.
  \param vN              The other volumes.
  \param tmN             Their transforms.
  \param num             The number of other volumes.
  \return                The number of intersections.
*/
// 0x83419FB8
int PrimitiveBatchIntersect1xN(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR,
                               const Volume *v1, const Matrix44Affine *tm1, const Volume **vN, const Matrix44Affine **tmN,
                               int num)
{
    GPInstance *instN = instancingSPR;
    GPInstance &inst1 = instancingSPR[num];

    v1->CreateGPInstance(inst1, tm1);
    for (int vi = 0; vi < num; ++vi)
    {
        vN[vi]->CreateGPInstance(instN[vi], tmN[vi]);
    }

    return GPInstanceBatchIntersect1xN(resBuf, resBufMaxSize, inst1, instN, num, 0.0f);
}


















/**
  \brief Intersects two arrays of volumes, each of the M volumes with all N.
  \param resBuf          The results.
  \param resBufMaxSize   The size of resBuf.
  \param instancingSPR   Room for numN + numM instances.
  \param vN              The first volumes.
  \param tmN             Their transforms.
  \param numN            The number of first volumes.
  \param vM              The second volumes.
  \param tmM             Their transforms.
  \param numM            The number of second volumes.
  \return                The number of intersections, counting those that did not fit in resBuf.
*/
// 0x8341A078
int PrimitiveBatchIntersectNxM(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR,
                               const Volume **vN, const Matrix44Affine **tmN, int numN, const Volume **vM,
                               const Matrix44Affine **tmM, int numM)
{
    int vni, vmi;

    GPInstance *instN = instancingSPR;
    GPInstance *instM = instancingSPR + numN;

    for (vni = 0; vni < numN; ++vni)
    {
        vN[vni]->CreateGPInstance(instN[vni], tmN[vni]);
    }

    int numIntersections = 0;
    int bufPos = 0;
    // As the binary has it: the loop steps vni, not vmi, so it never ends for numM > 0 (it tests
    // vM[0] over and over), and bufPos takes the larger of the count and the buffer size.
    for (vmi = 0; vmi < numM; vni++)
    {
        vM[vmi]->CreateGPInstance(instM[vmi], tmM[vmi]);

        // Count all intersections even if they overrun the buffer.
        numIntersections += GPInstanceBatchIntersect1xN(resBuf + bufPos, resBufMaxSize - bufPos, instM[vmi], instN, numN, 0.0f);
        bufPos = numIntersections > resBufMaxSize ? numIntersections : resBufMaxSize;
    }

    return numIntersections;
}















/**
  \brief Intersects the volume pairs of a list of spans (VolRef1xN: one volume against several),
         as long as there is room in the result buffer.
  \param resBuf          The results.
  \param resBufMaxSize   The size of resBuf.
  \param instancingSPR   Room for the instances of the largest span.
  \param pairs           The spans, one after another.
  \param numPairs        The number of spans.
  \param padding         Pairs further apart than this (plus the fatnesses) are not tested.
  \return                The number of intersections in resBuf.
*/
// 0x8341A180
int PrimitiveBatchIntersect(PrimitivePairIntersectResult *resBuf, int resBufMaxSize, GPInstance *instancingSPR,
                            VolRefPair *pairs, int numPairs, float padding)
{
    int numIntersections = 0, numSpans = numPairs;
    VolRef1xN *curSpan = (VolRef1xN *)pairs;

    for (int i = 0; i < numSpans; i++)
    {
        if (numIntersections < resBufMaxSize)
        {
            curSpan->vRef1->volume->CreateGPInstance(instancingSPR[0], curSpan->vRef1->tm);
            instancingSPR[0].mUserTag = curSpan->vRef1->tag;
            for (unsigned int overlap = 0; overlap < curSpan->vRefsNCount; overlap++)
            {
                curSpan->vRefsN[overlap]->volume->CreateGPInstance(instancingSPR[1 + overlap], curSpan->vRefsN[overlap]->tm);
                instancingSPR[1 + overlap].mUserTag = curSpan->vRefsN[overlap]->tag;
            }

            if (curSpan->volumesSwapped)
            {
                numIntersections += GPInstanceBatchIntersectNx1(resBuf + numIntersections, resBufMaxSize - numIntersections,
                                                                instancingSPR + 1, (int)curSpan->vRefsNCount,
                                                                instancingSPR[0], padding);
            }
            else
            {
                numIntersections += GPInstanceBatchIntersect1xN(resBuf + numIntersections, resBufMaxSize - numIntersections,
                                                                instancingSPR[0], instancingSPR + 1,
                                                                (int)curSpan->vRefsNCount, padding);
            }
        }

        // The spans have variable length: vRefsN holds vRefsNCount pointers.
        curSpan = (VolRef1xN *)((unsigned int)curSpan + sizeof(VolRef1xN) + sizeof(VolRef *) * (curSpan->vRefsNCount - 1));
    }

    return numIntersections;
}










/**
  \brief Computes the contact points of two primitives.
  \param gp1                         The first primitive.
  \param gp2                         The second primitive.
  \param padding                     Primitives further apart than this (plus their fatnesses)
                                     have no contacts.
  \param result                      Receives the contact points.
  \param edgeCosBendNormalThreshold  Triangle edges whose cosine is at most this bend the normal.
  \param convexityEpsilon            The tolerance of the convex triangle edge test.
  \return                            The number of contact points.
*/
// 0x83418140
unsigned int ComputeContactPoints(const GPInstance &gp1, const GPInstance &gp2, const float &padding,
                                  GPInstance::ContactPoints &result, float edgeCosBendNormalThreshold,
                                  float convexityEpsilon)
{
    Vector3 separatingDir;
    float separation = findBestSepDirFuncs[gp1.Type()][gp2.Type()](separatingDir, gp1, gp2);
    if (separation > gp1.Fatness() + gp2.Fatness() + padding)
    {
        return 0;
    }

    Feature gp1Feature, gp2Feature;
    gp1.GetMaximumFeature(1, separatingDir, gp1Feature);
    gp2.GetMaximumFeature(0, -separatingDir, gp2Feature);

    rwc_FeatureIntersectionPrism fip;
    fip.normalOverride = 0;
    if (!FindFeatureIntersectionPrism(fip, gp1Feature, gp2Feature, separatingDir))
    {
        return 0;
    }

    // The contact normal: the direction between a single point pair or the normal the feature
    // intersection chose, when it separates the primitives at least as much.
    Vector3 normal = separatingDir;
    if (fip.m_numpts == 1)
    {
        Vector3 dir = fip.m_ptsOn2[0] - fip.m_ptsOn1[0];
        VecFloat magnitude = NormalizeReturnMagnitude(dir, dir);
        if (magnitude.GetFloat() > rw::math::EPSILON)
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
            normal = need_flip.GetBool() ? -fip.normal : fip.normal;
        }
    }

    if (gp1.Type() == GPInstance::TRIANGLE
        && !FixUpTriangleResult(static_cast<const GPTriangle &>(gp1), normal, false, fip, edgeCosBendNormalThreshold, convexityEpsilon, NULL, NULL, NULL))
    {
        return 0;
    }
    if (gp2.Type() == GPInstance::TRIANGLE
        && !FixUpTriangleResult(static_cast<const GPTriangle &>(gp2), normal, true, fip, edgeCosBendNormalThreshold, convexityEpsilon, NULL, NULL, NULL))
    {
        return 0;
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
    }
    return result.numPoints;
}
























































































/**
  \brief Computes the contact points of one primitive with an array of primitives.
  \param gp                 The single primitive.
  \param gps                The other primitives.
  \param count              The number of other primitives.
  \param padding            Primitives further apart than this have no contacts.
  \param results            Receives the contact points of each intersecting pair.
  \param intersectionCount  Receives the number of intersecting pairs.
  \return                   The total number of contact points.
*/
// 0x834184F0
unsigned int ComputeContactPoints(const GPInstance &gp, const GPInstance *gps, unsigned int count, const float &padding,
                                  GPInstance::ContactPoints *results, unsigned int &intersectionCount)
{
    unsigned int numIntersections = 0;
    unsigned int numPoints = 0;

    for (unsigned int i = 0; i < count; i++)
    {
        int hit = ComputeContactPoints(gp, gps[i], padding, results[numIntersections], -1.0f, 0.0f);
        numPoints += hit;
        // 1 when the pair has contact points (the sign bit of -hit, as the binary computes it)
        numIntersections += ((-hit) >> 31) & 1;
    }

    intersectionCount = numIntersections;
    return numPoints;
}

} // namespace collision
} // namespace rw

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The function below was emitted by the compiler from the class declaration (PDB: compiler
// generated, no source line), so it has no source and rw/collision/volume.h does not declare it.
// 0x83418598: rw::collision::Feature::operator=(const rw::collision::Feature &) (compiler-generated)
