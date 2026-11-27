// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The best separating direction of two primitives (GPInstance) for the primitive pair query: the
/// candidate directions (face normals, cross products of edge directions, fallbacks for parallel
/// or missing edges), the separation of the two primitives along each, and the direction with the
/// largest separation. General pairs project through the GetIntervals method of their type; the
/// box-box and triangle-box pairs have versions of their own that test four directions at a time.
///
/// RenderWare Physics 5.01; no reference source covers this file. Each function's opening brace is
/// on its line in the original source (blank stretches keep that layout).

#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/detail/matrix44_type_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"

namespace rw {
namespace collision {

using namespace rw::math::vpu;


















































/**
  \brief Collects the candidate separating directions of two primitives: the face normals of both,
         the normalized cross products of their edge directions that are not near parallel, and,
         when that gives none, directions built from the vector between their centers.
  \param sep_dir_candidates  Receives the unit directions (room for 15).
  \param gp1                 The first primitive.
  \param gp2                 The second primitive.
  \return                    The end of the directions written, or NULL when there is none.
*/
// 0x83428EE8
Vector3 *FindBestSepDir_FindCandidates(Vector3 *sep_dir_candidates, const GPInstance &gp1, const GPInstance &gp2)
{
    Vector3 *candidate = sep_dir_candidates;

    // The face normals of both primitives (the cases fall through).
    switch (gp1.mNumFaceNormals)
    {
    case 3:
        *candidate++ = gp1.FaceNormal(2);
    case 2:
        *candidate++ = gp1.FaceNormal(1);
    case 1:
        *candidate++ = gp1.FaceNormal(0);
    }
    switch (gp2.mNumFaceNormals)
    {
    case 3:
        *candidate++ = gp2.FaceNormal(2);
    case 2:
        *candidate++ = gp2.FaceNormal(1);
    case 1:
        *candidate++ = gp2.FaceNormal(0);
    }

    // The cross products of the edge directions, except of near parallel ones.
    for (int i = 0; i < gp1.mNumEdgeDirections; ++i)
    {
        for (int j = 0; j < gp2.mNumEdgeDirections; ++j)
        {
            Vector3 edgeDir2 = gp2.EdgeDirection(j);
            *candidate = Cross(gp1.EdgeDirection(i), edgeDir2);
            float lengthSq = MagnitudeSquared(*candidate);
            if (lengthSq > 0.001f)
            {
                *candidate *= InvSqrt(lengthSq);
                ++candidate;
            }
        }
    }

    // Two segments: also the directions perpendicular to each edge in the plane of that edge and
    // the common normal.
    if (gp1.mNumEdgeDirections == 1 && gp2.mNumEdgeDirections == 1)
    {
        Vector3 edgeNormal = Cross(gp1.EdgeDirection(0), gp2.EdgeDirection(0));
        if (Magnitude(edgeNormal).GetFloat() > rw::math::fpu::EPSILON)
        {
            Vector3 inPlane1 = Cross(gp1.EdgeDirection(0), edgeNormal);
            Vector3 inPlane2 = Cross(gp2.EdgeDirection(0), edgeNormal);
            *candidate = inPlane1;
            if (Magnitude(*candidate).GetFloat() > rw::math::fpu::EPSILON)
            {
                *candidate = Normalize(*candidate);
                ++candidate;
            }
            *candidate = inPlane2;
            if (Magnitude(*candidate).GetFloat() > rw::math::fpu::EPSILON)
            {
                *candidate = Normalize(*candidate);
                ++candidate;
            }
        }
    }
    if (candidate == sep_dir_candidates)
    {
        // Nothing yet: parallel segments. The vector between the centers made perpendicular to
        // the edges.
        if (gp1.mNumEdgeDirections == 1 && gp2.mNumEdgeDirections == 1)
        {
            *candidate = Cross(Cross(gp1.Pos() - gp2.Pos(), gp1.EdgeDirection(0)), gp1.EdgeDirection(0));
            if (Magnitude(*candidate).GetFloat() > rw::math::fpu::EPSILON)
            {
                *candidate = Normalize(*candidate);
                ++candidate;
            }
        }

        // A segment and a primitive without edges: likewise with the one edge direction.
        if (gp1.mNumEdgeDirections + gp2.mNumEdgeDirections == 1)
        {
            Vector3 edgeDir;
            if (gp1.mNumEdgeDirections != 0)
            {
                edgeDir = gp1.EdgeDirection(0);
            }
            if (gp2.mNumEdgeDirections != 0)
            {
                edgeDir = gp2.EdgeDirection(0);
            }
            *candidate = Cross(Cross(gp1.Pos() - gp2.Pos(), edgeDir), edgeDir);
            if (Magnitude(*candidate).GetFloat() > rw::math::fpu::EPSILON)
            {
                *candidate = Normalize(*candidate);
                ++candidate;
            }
        }

        if (candidate == sep_dir_candidates)
        {
            // Last resort: the direction between the centers.
            *candidate = gp1.Pos() - gp2.Pos();
            if (Magnitude(*candidate).GetFloat() > rw::math::fpu::EPSILON)
            {
                *candidate = Normalize(*candidate);
                ++candidate;
            }

            if (candidate == sep_dir_candidates)
            {
                // Coincident centers: no direction at all.
                return NULL;
            }
        }
    }
    return candidate;
}


















































/**
  \brief Finds the direction along which two primitives are separated the most (or overlap the
         least), among the candidates of FindBestSepDir_FindCandidates.
  \param bestSepDir  Receives the direction, pointing from gp1 to gp2.
  \param gp1         The first primitive.
  \param gp2         The second primitive.
  \return            The separation along bestSepDir (negative when the primitives overlap).
*/
// 0x83429520
VecFloat FindBestSeparatingDirection(Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2)
{
    Vector3 sep_dir_candidates[15];
    Interval intervals1[15];
    Interval intervals2[15];

    Vector3 *end = FindBestSepDir_FindCandidates(sep_dir_candidates, gp1, gp2);
    if (end == NULL)
    {
        // No direction at all (coincident centers): any one will do.
        end = sep_dir_candidates;
        *end++ = Vector3(0.0f, 0.0f, 1.0f);
    }

    float bestSeparation = 0.0f;
    const Vector3 *bestCandidate = NULL;
    unsigned int reverse = 0;

    unsigned int numCandidates = end - sep_dir_candidates;
    gp1.GetIntervals(sep_dir_candidates, numCandidates, intervals1);
    gp2.GetIntervals(sep_dir_candidates, numCandidates, intervals2);

    for (unsigned int i = 0; i < numCandidates; ++i)
    {
        // The gap on either side; the larger one is the separation along this direction.
        float sep1 = intervals1[i].min - intervals2[i].max;
        float sep2 = intervals2[i].min - intervals1[i].max;
        float separation;
        unsigned int rev;
        if (sep1 > sep2)
        {
            separation = sep1;
            rev = 1;
        }
        else
        {
            separation = sep2;
            rev = 0;
        }

        if (bestCandidate == NULL || separation > bestSeparation)
        {
            bestCandidate = &sep_dir_candidates[i];
            bestSeparation = separation;
            reverse = rev;
        }
    }

    // gp1 beyond gp2 along the direction: reverse it, so that it points from gp1 to gp2.
    if (reverse)
    {
        bestSepDir = -*bestCandidate;
    }
    else
    {
        bestSepDir = *bestCandidate;
    }
    return bestSeparation;
}

/// v scaled to about unit length: by the hardware estimate of the reciprocal square root of its
/// squared length, without refinement (a zero vector gives infinities or NaNs).
static inline Vector3 EstimateNormalized(const Vector3 &v)
{
    return v * VecFloat(__vrsqrtefp(MagnitudeSquared(v).GetVector()));
}



























/**
  \brief Collects the 15 candidate separating directions of two boxes: the face normals of both and
         the cross products of their edge directions (normalized with the reciprocal square root
         estimate; a cross product of parallel edges stays a zero vector or worse, which the caller
         tolerates).
  \param gp1  The first box.
  \param gp2  The second box.
  \param c0   Receives the third face normal of gp1; c1 and c2 the second and the first.
  \param c3   Receives the third face normal of gp2; c4 and c5 the second and the first.
  \param c6   Receives the cross product of the first edge directions of gp1 and gp2; c7 to c14 the
              others, with gp1's edge in the outer order (c7 = edge 0 x edge 1, c9 = edge 1 x edge 0).
*/
// 0x834296B8
void FindBestSepDirBoxBox_FindCandidates(const GPInstance &gp1, const GPInstance &gp2, Vector4 &c0, Vector4 &c1, Vector4 &c2, Vector4 &c3, Vector4 &c4, Vector4 &c5, Vector4 &c6, Vector4 &c7, Vector4 &c8, Vector4 &c9, Vector4 &c10, Vector4 &c11, Vector4 &c12, Vector4 &c13, Vector4 &c14)
{
    // The edge directions are read first (the outputs may alias the boxes).
    const Vector3 edgeDir20 = gp2.EdgeDirection(0);
    const Vector3 edgeDir10 = gp1.EdgeDirection(0);
    const Vector3 edgeDir21 = gp2.EdgeDirection(1);
    const Vector3 edgeDir11 = gp1.EdgeDirection(1);
    const Vector3 edgeDir22 = gp2.EdgeDirection(2);
    const Vector3 edgeDir12 = gp1.EdgeDirection(2);

    c0 = gp1.FaceNormal(2);
    c1 = gp1.FaceNormal(1);
    c2 = gp1.FaceNormal(0);
    c3 = gp2.FaceNormal(2);
    c4 = gp2.FaceNormal(1);
    c5 = gp2.FaceNormal(0);

    c6 = EstimateNormalized(Cross(edgeDir10, edgeDir20));
    c7 = EstimateNormalized(Cross(edgeDir10, edgeDir21));
    c8 = EstimateNormalized(Cross(edgeDir10, edgeDir22));
    c9 = EstimateNormalized(Cross(edgeDir11, edgeDir20));
    c10 = EstimateNormalized(Cross(edgeDir11, edgeDir21));
    c11 = EstimateNormalized(Cross(edgeDir11, edgeDir22));
    c12 = EstimateNormalized(Cross(edgeDir12, edgeDir20));
    c13 = EstimateNormalized(Cross(edgeDir12, edgeDir21));
    c14 = EstimateNormalized(Cross(edgeDir12, edgeDir22));
}























































/**
  \brief Computes twelve dot products at once: those of three vectors with four others.
  \return  Row i holds the dot products of the i-th of v0a, v0b, v0c with v1a, v1b, v1c and v1d;
           the last row is zero.
*/
// 0x83429A18
Matrix44 DotProducts3x4(const Vector3 &v0a, const Vector3 &v0b, const Vector3 &v0c, const Vector3 &v1a, const Vector3 &v1b, const Vector3 &v1c, const Vector3 &v1d)
{
    return Matrix44(Vector4(Dot(v0a, v1a), Dot(v0a, v1b), Dot(v0a, v1c), Dot(v0a, v1d)),
                    Vector4(Dot(v0b, v1a), Dot(v0b, v1b), Dot(v0b, v1c), Dot(v0b, v1d)),
                    Vector4(Dot(v0c, v1a), Dot(v0c, v1b), Dot(v0c, v1c), Dot(v0c, v1d)),
                    GetVector4_Zero());
}






















/**
  \brief The best separating direction of two boxes: the candidate of
         FindBestSepDirBoxBox_FindCandidates along which they are separated the most, tested four
         at a time.
  \param bestSepDir  Receives the direction, pointing from gp1 to gp2.
  \param gp1         The first box.
  \param gp2         The second box.
  \return            The separation along bestSepDir (negative when the boxes overlap).
*/
// 0x83429AC8
VecFloat FindBestSeparatingDirectionBoxBox(Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2)
{
    // The 15 candidates and a copy of the last one, to make four groups of four.
    Vector4 sepDirs[16];
    FindBestSepDirBoxBox_FindCandidates(gp1, gp2, sepDirs[0], sepDirs[1], sepDirs[2], sepDirs[3], sepDirs[4], sepDirs[5], sepDirs[6], sepDirs[7], sepDirs[8], sepDirs[9], sepDirs[10], sepDirs[11], sepDirs[12], sepDirs[13], sepDirs[14]);
    sepDirs[15] = sepDirs[14];

    const Vector3 pos1 = gp1.Pos();
    const Vector3 pos2 = gp2.Pos();
    const Vector3 halfSize1 = gp1.mDimensions;
    const Vector3 halfSize2 = gp2.mDimensions;

    // The half axes of the boxes: their face normals scaled by their half sizes.
    const Vector3 axisX1 = gp1.FaceNormal(0) * halfSize1.X();
    const Vector3 axisY1 = gp1.FaceNormal(1) * halfSize1.Y();
    const Vector3 axisZ1 = gp1.FaceNormal(2) * halfSize1.Z();
    const Vector3 axisX2 = gp2.FaceNormal(0) * halfSize2.X();
    const Vector3 axisY2 = gp2.FaceNormal(1) * halfSize2.Y();
    const Vector3 axisZ2 = gp2.FaceNormal(2) * halfSize2.Z();

    // The first candidate gives the initial best.
    const Vector3 sepDir0(sepDirs[0]);
    const VecFloat center1 = Dot(sepDir0, pos1);
    const VecFloat center2 = Dot(sepDir0, pos2);
    const VecFloat radius1((Abs(Vector4(Dot(axisX1, sepDir0).GetVector())) + Abs(Vector4(Dot(axisY1, sepDir0).GetVector())) + Abs(Vector4(Dot(axisZ1, sepDir0).GetVector()))).mV);
    const VecFloat radius2((Abs(Vector4(Dot(axisX2, sepDir0).GetVector())) + Abs(Vector4(Dot(axisY2, sepDir0).GetVector())) + Abs(Vector4(Dot(axisZ2, sepDir0).GetVector()))).mV);
    const VecFloat sep1 = (center1 - radius1) - (center2 + radius2);
    const VecFloat sep2 = (center2 - radius2) - (center1 + radius1);
    const MaskScalar sep1Larger = CompGreaterThan(sep1, sep2);
    VecFloat bestSep = Select(sep1Larger, sep1, sep2);
    VecFloat bestSign = Select(sep1Larger, GetVecFloat_NegativeOne(), GetVecFloat_One());
    Vector4 bestAxis = sepDirs[0];

    for (unsigned int i = 0; i < 16; i += 4)
    {
        const Vector3 dirA(sepDirs[i]);
        const Vector3 dirB(sepDirs[i + 1]);
        const Vector3 dirC(sepDirs[i + 2]);
        const Vector3 dirD(sepDirs[i + 3]);

        // The projections of the boxes on the four directions: centers and radii.
        const Matrix44 dots1 = DotProducts3x4(axisX1, axisY1, axisZ1, dirA, dirB, dirC, dirD);
        const Matrix44 dots2 = DotProducts3x4(axisX2, axisY2, axisZ2, dirA, dirB, dirC, dirD);
        const Vector4 centers1(Dot(dirA, pos1), Dot(dirB, pos1), Dot(dirC, pos1), Dot(dirD, pos1));
        const Vector4 centers2(Dot(dirA, pos2), Dot(dirB, pos2), Dot(dirC, pos2), Dot(dirD, pos2));
        const Vector4 radii1 = Abs(dots1.xAxis) + Abs(dots1.yAxis) + Abs(dots1.zAxis);
        const Vector4 radii2 = Abs(dots2.xAxis) + Abs(dots2.yAxis) + Abs(dots2.zAxis);

        const Vector4 seps1 = (centers1 - radii1) - (centers2 + radii2);
        const Vector4 seps2 = (centers2 - radii2) - (centers1 + radii1);
        const Mask4 seps1Larger = CompGreaterThan(seps1, seps2);
        const Vector4 seps = Select(seps1Larger, seps1, seps2);
        const Vector4 signs = Select(seps1Larger, -GetVector4_One(), GetVector4_One());

        // The best of the four, in order (a tie keeps the earlier direction).
        MaskScalar better = CompGreaterThan(VecFloat(seps.X()), bestSep);
        bestSep = Select(better, VecFloat(seps.X()), bestSep);
        bestAxis = Select(better, sepDirs[i], bestAxis);
        bestSign = Select(better, VecFloat(signs.X()), bestSign);
        better = CompGreaterThan(VecFloat(seps.Y()), bestSep);
        bestSep = Select(better, VecFloat(seps.Y()), bestSep);
        bestAxis = Select(better, sepDirs[i + 1], bestAxis);
        bestSign = Select(better, VecFloat(signs.Y()), bestSign);
        better = CompGreaterThan(VecFloat(seps.Z()), bestSep);
        bestSep = Select(better, VecFloat(seps.Z()), bestSep);
        bestAxis = Select(better, sepDirs[i + 2], bestAxis);
        bestSign = Select(better, VecFloat(signs.Z()), bestSign);
        better = CompGreaterThan(VecFloat(seps.W()), bestSep);
        bestSep = Select(better, VecFloat(seps.W()), bestSep);
        bestAxis = Select(better, sepDirs[i + 3], bestAxis);
        bestSign = Select(better, VecFloat(signs.W()), bestSign);
    }

    bestSepDir = Vector3(bestAxis * bestSign);
    return bestSep;
}

















































































































/**
  \brief Collects the 13 candidate separating directions of a triangle and a box: the triangle
         normal, the face normals of the box and the cross products of the triangle's edge
         directions with the box's (normalized with the reciprocal square root estimate).
  \param gp1  The triangle.
  \param gp2  The box.
  \param c0   Receives the triangle normal.
  \param c1   Receives the third face normal of the box; c2 and c3 the second and the first.
  \param c4   Receives the cross product of the first edge directions of the triangle and the box;
              c5 to c12 the others, with the triangle's edge in the outer order.
*/
// 0x83429878
void FindBestSepDirTriBox_FindCandidates(const GPInstance &gp1, const GPInstance &gp2, Vector4 &c0, Vector4 &c1, Vector4 &c2, Vector4 &c3, Vector4 &c4, Vector4 &c5, Vector4 &c6, Vector4 &c7, Vector4 &c8, Vector4 &c9, Vector4 &c10, Vector4 &c11, Vector4 &c12)
{
    // The edge directions are read first (the outputs may alias the primitives).
    const Vector3 edgeDir20 = gp2.EdgeDirection(0);
    const Vector3 edgeDir10 = gp1.EdgeDirection(0);
    const Vector3 edgeDir21 = gp2.EdgeDirection(1);
    const Vector3 edgeDir11 = gp1.EdgeDirection(1);
    const Vector3 edgeDir22 = gp2.EdgeDirection(2);
    const Vector3 edgeDir12 = gp1.EdgeDirection(2);

    c0 = gp1.FaceNormal(0);
    c1 = gp2.FaceNormal(2);
    c2 = gp2.FaceNormal(1);
    c3 = gp2.FaceNormal(0);

    c4 = EstimateNormalized(Cross(edgeDir10, edgeDir20));
    c5 = EstimateNormalized(Cross(edgeDir10, edgeDir21));
    c6 = EstimateNormalized(Cross(edgeDir10, edgeDir22));
    c7 = EstimateNormalized(Cross(edgeDir11, edgeDir20));
    c8 = EstimateNormalized(Cross(edgeDir11, edgeDir21));
    c9 = EstimateNormalized(Cross(edgeDir11, edgeDir22));
    c10 = EstimateNormalized(Cross(edgeDir12, edgeDir20));
    c11 = EstimateNormalized(Cross(edgeDir12, edgeDir21));
    c12 = EstimateNormalized(Cross(edgeDir12, edgeDir22));
}



























































/**
  \brief The best separating direction of a triangle and a box: the candidate of
         FindBestSepDirTriBox_FindCandidates along which they are separated the most, the triangle
         normal first and the other twelve four at a time.
  \param bestSepDir  Receives the direction, pointing from gp1 to gp2.
  \param gp1         The triangle (vertices in the position and the second and third face normals).
  \param gp2         The box.
  \return            The separation along bestSepDir (negative when they overlap).
*/
// 0x83429F20
VecFloat FindBestSeparatingDirectionTriBox(Vector3 &bestSepDir, const GPInstance &gp1, const GPInstance &gp2)
{
    Vector4 sepDirs[13];
    FindBestSepDirTriBox_FindCandidates(gp1, gp2, sepDirs[0], sepDirs[1], sepDirs[2], sepDirs[3], sepDirs[4], sepDirs[5], sepDirs[6], sepDirs[7], sepDirs[8], sepDirs[9], sepDirs[10], sepDirs[11], sepDirs[12]);

    const Vector3 vertex0 = gp1.Pos();
    const Vector3 vertex1 = gp1.FaceNormal(1);
    const Vector3 vertex2 = gp1.FaceNormal(2);
    const Vector3 boxPos = gp2.Pos();
    const Vector3 halfSize = gp2.mDimensions;

    // The half axes of the box: its face normals scaled by its half sizes.
    const Vector3 axisX = gp2.FaceNormal(0) * halfSize.X();
    const Vector3 axisY = gp2.FaceNormal(1) * halfSize.Y();
    const Vector3 axisZ = gp2.FaceNormal(2) * halfSize.Z();

    // The triangle normal gives the initial best.
    const Vector3 normal(sepDirs[0]);
    const VecFloat triMin(Min(Vector4(Dot(normal, vertex0).GetVector()), Min(Vector4(Dot(normal, vertex1).GetVector()), Vector4(Dot(normal, vertex2).GetVector()))).mV);
    const VecFloat triMax(Max(Vector4(Dot(normal, vertex0).GetVector()), Max(Vector4(Dot(normal, vertex1).GetVector()), Vector4(Dot(normal, vertex2).GetVector()))).mV);
    const VecFloat boxCenter = Dot(normal, boxPos);
    const VecFloat boxRadius((Abs(Vector4(Dot(axisX, normal).GetVector())) + Abs(Vector4(Dot(axisY, normal).GetVector())) + Abs(Vector4(Dot(axisZ, normal).GetVector()))).mV);
    const VecFloat sep1 = triMin - (boxCenter + boxRadius);
    const VecFloat sep2 = (boxCenter - boxRadius) - triMax;
    const MaskScalar sep1Larger = CompGreaterThan(sep1, sep2);
    VecFloat bestSep = Select(sep1Larger, sep1, sep2);
    VecFloat bestSign = Select(sep1Larger, GetVecFloat_NegativeOne(), GetVecFloat_One());
    Vector4 bestAxis = sepDirs[0];

    for (unsigned int i = 1; i < 13; i += 4)
    {
        const Vector3 dirA(sepDirs[i]);
        const Vector3 dirB(sepDirs[i + 1]);
        const Vector3 dirC(sepDirs[i + 2]);
        const Vector3 dirD(sepDirs[i + 3]);

        // The projections of the triangle (its vertices) and of the box on the four directions.
        const Matrix44 triDots = DotProducts3x4(vertex0, vertex1, vertex2, dirA, dirB, dirC, dirD);
        const Matrix44 boxDots = DotProducts3x4(axisX, axisY, axisZ, dirA, dirB, dirC, dirD);
        const Vector4 triMins = Min(triDots.xAxis, Min(triDots.yAxis, triDots.zAxis));
        const Vector4 triMaxs = Max(triDots.xAxis, Max(triDots.yAxis, triDots.zAxis));
        const Vector4 boxCenters(Dot(dirA, boxPos), Dot(dirB, boxPos), Dot(dirC, boxPos), Dot(dirD, boxPos));
        const Vector4 boxRadii = Abs(boxDots.xAxis) + Abs(boxDots.yAxis) + Abs(boxDots.zAxis);

        const Vector4 seps1 = triMins - (boxCenters + boxRadii);
        const Vector4 seps2 = (boxCenters - boxRadii) - triMaxs;
        const Mask4 seps1Larger = CompGreaterThan(seps1, seps2);
        const Vector4 seps = Select(seps1Larger, seps1, seps2);
        const Vector4 signs = Select(seps1Larger, -GetVector4_One(), GetVector4_One());

        // The best of the four, in order (a tie keeps the earlier direction).
        MaskScalar better = CompGreaterThan(VecFloat(seps.X()), bestSep);
        bestSep = Select(better, VecFloat(seps.X()), bestSep);
        bestAxis = Select(better, sepDirs[i], bestAxis);
        bestSign = Select(better, VecFloat(signs.X()), bestSign);
        better = CompGreaterThan(VecFloat(seps.Y()), bestSep);
        bestSep = Select(better, VecFloat(seps.Y()), bestSep);
        bestAxis = Select(better, sepDirs[i + 1], bestAxis);
        bestSign = Select(better, VecFloat(signs.Y()), bestSign);
        better = CompGreaterThan(VecFloat(seps.Z()), bestSep);
        bestSep = Select(better, VecFloat(seps.Z()), bestSep);
        bestAxis = Select(better, sepDirs[i + 2], bestAxis);
        bestSign = Select(better, VecFloat(signs.Z()), bestSign);
        better = CompGreaterThan(VecFloat(seps.W()), bestSep);
        bestSep = Select(better, VecFloat(seps.W()), bestSep);
        bestAxis = Select(better, sepDirs[i + 3], bestAxis);
        bestSign = Select(better, VecFloat(signs.W()), bestSign);
    }

    bestSepDir = Vector3(bestAxis * bestSign);
    return bestSep;
}

} // namespace collision
} // namespace rw
