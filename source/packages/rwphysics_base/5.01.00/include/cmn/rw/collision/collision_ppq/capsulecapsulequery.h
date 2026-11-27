// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CapsuleCapsuleQuery_Branchless, the closest points of two capsules computed without branches.
///
/// RenderWare Physics 5.01's collision_ppq version: every candidate pair of closest points is
/// evaluated and the nearest one picked with selects. (The later rwcollision_volumes and
/// eacollision_primitives versions use other formulations.)

#ifndef RW_COLLISION_COLLISION_PPQ_CAPSULECAPSULEQUERY_H
#define RW_COLLISION_COLLISION_PPQ_CAPSULECAPSULEQUERY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/maskscalar_operation_inline.h"
#include "rw/math/vpu/detail/scalar_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/collision/collision_ppq/math/math.h"

namespace collision_ppq {

/**
\brief Finds the closest points of two capsules, without branches.

A capsule is the segment c + t * a, -h <= t <= h, rounded by a radius. With o = cA - cB, the
squared distance between the axis points A(tA) = cA + tA * aA and B(tB) = cB + tB * aB is

    |o|^2 + tA^2 + tB^2 + 2 tA (o.aA) - 2 tB (o.aB) - 2 tA tB (aA.aB).

Every candidate pair of closest axis points is evaluated, its squared distance taken relative to
|o|^2 (the term common to all):
- edge-edge: the closest points of the two infinite axes, used when both lie inside the segments
  and the axes are not near parallel;
- edge-vertex (an end of B, tB = -hB or hB, and the point of A's axis nearest to it) and
  vertex-edge (an end of A and the point of B's axis nearest to it), valid when that point lies
  inside its segment;
- vertex-vertex (an end of each), valid when neither of the two edge solutions sharing its ends is.
Invalid candidates get a large distance and the nearest one is picked by a tournament of compares
and selects. The second contact (for near parallel axes) is the winner of a second tournament
among the candidates that share no end of an axis with the first.

\param cA              Center of capsule A.
\param aA              Unit axis of capsule A.
\param hA              Half length of capsule A's axis segment.
\param rA              Radius of capsule A.
\param cB              Center of capsule B.
\param aB              Unit axis of capsule B.
\param hB              Half length of capsule B's axis segment.
\param rB              Radius of capsule B.
\param padding         Separation below which a contact is reported.
\param angleTolerance  The axes are near parallel when (aA.aB)^2 is greater than this.
\param normal          Receives the unit direction from the closest point of A's axis to that of B's.
\param distance        Receives the separation of the capsule surfaces (negative when they overlap).
\param pointA0         Receives the contact point on the surface of capsule A.
\param pointA1         Receives the second contact point on capsule A.
\param pointB0         Receives the contact point on the surface of capsule B.
\param pointB1         Receives the second contact point on capsule B.
\param usePoint0       Receives whether distance is less than padding.
\param usePoint1       Receives whether the second contact is used: the axes are near parallel, the
                       first contact is used, and the second pair of axis points is offset from
                       the first in the direction in which the axes agree.
*/
// 0x82D09A60
inline void CapsuleCapsuleQuery_Branchless(const rw::math::vpu::Vector3 &cA, const rw::math::vpu::Vector3 &aA, const rw::math::vpu::VecFloat &hA, const rw::math::vpu::VecFloat &rA, const rw::math::vpu::Vector3 &cB, const rw::math::vpu::Vector3 &aB, const rw::math::vpu::VecFloat &hB, const rw::math::vpu::VecFloat &rB, const rw::math::vpu::VecFloat &padding, const rw::math::vpu::VecFloat &angleTolerance, rw::math::vpu::Vector3 &normal, rw::math::vpu::VecFloat &distance, rw::math::vpu::Vector3 &pointA0, rw::math::vpu::Vector3 &pointA1, rw::math::vpu::Vector3 &pointB0, rw::math::vpu::Vector3 &pointB1, rw::math::vpu::MaskScalar &usePoint0, rw::math::vpu::MaskScalar &usePoint1)
{
    using namespace rw::math::vpu;

    const VecFloat large = math::GetVecFloat_Large();

    // Common expressions
    const Vector3 o = cA - cB;
    const VecFloat aAaB = math::Dot(aA, aB);
    const VecFloat oaA = math::Dot(aA, o);
    const VecFloat oaB = math::Dot(aB, o);
    const VecFloat aAaB2 = aAaB * aAaB;
    const VecFloat alpha = GetVecFloat_One() - aAaB2;
    const MaskScalar nearParallel = CompGreaterThan(aAaB2, angleTolerance);
    const VecFloat twoHA = hA + hA;
    const VecFloat twoHB = hB + hB;
    const VecFloat hA2 = hA * hA;
    const VecFloat hB2 = hB * hB;

    // Edge-edge: the closest points of the infinite axes, tA = numeratorA / alpha and
    // tB = numeratorB / alpha (meaningless when the axes are near parallel).
    const VecFloat numeratorA = aAaB * oaB - oaA;
    const VecFloat numeratorB = oaB - aAaB * oaA;
    const VecFloat recipAlpha = ReciprocalFast(alpha);
    const VecFloat tAEdgeEdge = numeratorA * recipAlpha;
    const VecFloat tBEdgeEdge = numeratorB * recipAlpha;
    const MaskScalar useEdgeEdge = math::And(Not(nearParallel),
                                             math::CompMagnitudeLessThan(tAEdgeEdge, hA),
                                             math::CompMagnitudeLessThan(tBEdgeEdge, hB));
    const VecFloat distEdgeEdge = recipAlpha * (oaA * numeratorA - oaB * numeratorB);

    // Edge-vertex: an end of B (tB = -hB or hB) and the nearest point of A's axis, tA = tB aAaB - oaA.
    const VecFloat tAEdgeVertexNeg = -oaA - hB * aAaB;
    const VecFloat tAEdgeVertexPos = -oaA + hB * aAaB;
    const MaskScalar validEdgeVertexNeg = math::CompMagnitudeLessThan(tAEdgeVertexNeg, hA);
    const MaskScalar validEdgeVertexPos = math::CompMagnitudeLessThan(tAEdgeVertexPos, hA);
    const VecFloat edgeVertexBase = hB2 * alpha - oaA * oaA;
    const VecFloat edgeVertexSlope = twoHB * numeratorB;
    const VecFloat distEdgeVertexNeg = edgeVertexBase + edgeVertexSlope;
    const VecFloat distEdgeVertexPos = edgeVertexBase - edgeVertexSlope;

    // Vertex-edge: an end of A (tA = -hA or hA) and the nearest point of B's axis, tB = oaB + tA aAaB.
    const VecFloat tBVertexEdgeNeg = oaB - hA * aAaB;
    const VecFloat tBVertexEdgePos = oaB + hA * aAaB;
    const MaskScalar validVertexEdgeNeg = math::CompMagnitudeLessThan(tBVertexEdgeNeg, hB);
    const MaskScalar validVertexEdgePos = math::CompMagnitudeLessThan(tBVertexEdgePos, hB);
    const VecFloat vertexEdgeBase = hA2 * alpha - oaB * oaB;
    const VecFloat vertexEdgeSlope = twoHA * numeratorA;
    const VecFloat distVertexEdgeNeg = vertexEdgeBase + vertexEdgeSlope;
    const VecFloat distVertexEdgePos = vertexEdgeBase - vertexEdgeSlope;

    // Vertex-vertex: an end of each axis (Neg/Pos for A, then for B).
    const VecFloat twoHAoaA = twoHA * oaA;
    const VecFloat twoHBoaB = twoHB * oaB;
    const VecFloat twoHAhBaAaB = twoHA * hB * aAaB;
    const VecFloat vertexVertexSame = (hA2 + hB2) - twoHAhBaAaB;
    const VecFloat vertexVertexOpposite = (hA2 + hB2) + twoHAhBaAaB;
    const VecFloat distVertexVertexNegNeg = vertexVertexSame - (twoHAoaA - twoHBoaB);
    const VecFloat distVertexVertexPosPos = vertexVertexSame + (twoHAoaA - twoHBoaB);
    const VecFloat distVertexVertexNegPos = vertexVertexOpposite - (twoHAoaA + twoHBoaB);
    const VecFloat distVertexVertexPosNeg = vertexVertexOpposite + (twoHAoaA + twoHBoaB);

    // The candidates' distances, large where invalid. A vertex-vertex solution is not used when an
    // edge solution through one of its ends is valid (that one is nearer).
    const VecFloat dEVNeg = Select(validEdgeVertexNeg, distEdgeVertexNeg, large);
    const VecFloat dEVPos = Select(validEdgeVertexPos, distEdgeVertexPos, large);
    const VecFloat dVENeg = Select(validVertexEdgeNeg, distVertexEdgeNeg, large);
    const VecFloat dVEPos = Select(validVertexEdgePos, distVertexEdgePos, large);
    const VecFloat dVVNegNeg = Select(Or(validEdgeVertexNeg, validVertexEdgeNeg), large, distVertexVertexNegNeg);
    const VecFloat dVVPosPos = Select(Or(validEdgeVertexPos, validVertexEdgePos), large, distVertexVertexPosPos);
    const VecFloat dVVNegPos = Select(Or(validEdgeVertexPos, validVertexEdgeNeg), large, distVertexVertexNegPos);
    const VecFloat dVVPosNeg = Select(Or(validEdgeVertexNeg, validVertexEdgePos), large, distVertexVertexPosNeg);

    // First tournament. Each pair is an edge solution and the vertex-vertex solution at its end;
    // the first half holds the candidates with tA = -hA or tB = -hB, the second those with
    // tA = hA or tB = hB. A set mask means the right-hand side won.
    const MaskScalar win0 = CompGreaterThan(dEVNeg, dVVNegNeg);
    const VecFloat best0 = Select(win0, dVVNegNeg, dEVNeg);
    const MaskScalar win1 = CompGreaterThan(dVENeg, dVVNegPos);
    const VecFloat best1 = Select(win1, dVVNegPos, dVENeg);
    const MaskScalar win2 = CompGreaterThan(dEVPos, dVVPosPos);
    const VecFloat best2 = Select(win2, dVVPosPos, dEVPos);
    const MaskScalar win3 = CompGreaterThan(dVEPos, dVVPosNeg);
    const VecFloat best3 = Select(win3, dVVPosNeg, dVEPos);
    const MaskScalar win01 = CompGreaterThan(best0, best1);
    const VecFloat best01 = Select(win01, best1, best0);
    const MaskScalar win23 = CompGreaterThan(best2, best3);
    const VecFloat best23 = Select(win23, best3, best2);
    const MaskScalar winHalf = CompGreaterThan(best01, best23);
    const VecFloat bestCorner = Select(winHalf, best23, best01);

    // The winner's axis parameters (only edge-vertex solutions have a free tA, only vertex-edge
    // ones a free tB); the edge-edge solution replaces it when valid.
    const MaskScalar notEdgeVertexNeg = Or(win01, win0);
    const MaskScalar notEdgeVertexPos = Or(win23, win2);
    const VecFloat tA = Select(useEdgeEdge, tAEdgeEdge,
                               Select(winHalf, Select(notEdgeVertexPos, hA, tAEdgeVertexPos),
                                               Select(notEdgeVertexNeg, -hA, tAEdgeVertexNeg)));
    const VecFloat tB = Select(useEdgeEdge, tBEdgeEdge,
                               Select(winHalf, Select(win23, Select(win3, -hB, tBVertexEdgePos), hB),
                                               Select(win01, Select(win1, hB, tBVertexEdgeNeg), -hB)));
    const VecFloat bestDist = Select(useEdgeEdge, distEdgeEdge, bestCorner);

    // The contact: the squared distance is |o|^2 plus the relative one.
    const VecFloat dist2 = math::Dot(o, o) + bestDist;
    const VecFloat invDist = InvSqrtFast(dist2);
    const Vector3 aAtA = aA * tA;
    const Vector3 aBtB = aB * tB;
    const Vector3 unitNormal = (aBtB - (o + aAtA)) * invDist;
    const Vector3 normalRA = unitNormal * rA;
    const Vector3 normalRB = unitNormal * rB;
    const VecFloat separation = dist2 * invDist - rA - rB;
    const MaskScalar contact = CompGreaterThan(padding, separation);

    // Second tournament, without the first winner and the candidates sharing one of its ends.
    const VecFloat dEVNeg1 = Select(math::And(Not(winHalf), Not(win01), Not(win0)), large, dEVNeg);
    const VecFloat dVENeg1 = Select(math::And(Not(winHalf), win01, Not(win1)), large, dVENeg);
    const VecFloat dVEPos1 = Select(math::And(winHalf, win23, Not(win3)), large, dVEPos);
    const VecFloat dEVPos1 = Select(math::And(winHalf, Not(win23), Not(win2)), large, dEVPos);
    const VecFloat dVVNegNeg1 = Select(Or(Not(winHalf), And(win23, win3)), large, dVVNegNeg);
    const VecFloat dVVPosPos1 = Select(Or(winHalf, And(win01, win1)), large, dVVPosPos);
    const VecFloat dVVNegPos1 = Select(math::Select(winHalf, Not(win23), notEdgeVertexNeg), large, dVVNegPos);
    const VecFloat dVVPosNeg1 = Select(math::Select(winHalf, notEdgeVertexPos, Not(win01)), large, dVVPosNeg);

    const MaskScalar secondWin1 = CompGreaterThan(dVENeg1, dVVNegPos1);
    const VecFloat secondBest1 = Select(secondWin1, dVVNegPos1, dVENeg1);
    const MaskScalar secondWin0 = CompGreaterThan(dEVNeg1, dVVNegNeg1);
    const VecFloat secondBest0 = Select(secondWin0, dVVNegNeg1, dEVNeg1);
    const MaskScalar secondWin3 = CompGreaterThan(dVEPos1, dVVPosNeg1);
    const VecFloat secondBest3 = Select(secondWin3, dVVPosNeg1, dVEPos1);
    const MaskScalar secondWin2 = CompGreaterThan(dEVPos1, dVVPosPos1);
    const VecFloat secondBest2 = Select(secondWin2, dVVPosPos1, dEVPos1);
    const MaskScalar secondWin01 = CompGreaterThan(secondBest0, secondBest1);
    const VecFloat secondBest01 = Select(secondWin01, secondBest1, secondBest0);
    const MaskScalar secondWin23 = CompGreaterThan(secondBest2, secondBest3);
    const VecFloat secondBest23 = Select(secondWin23, secondBest3, secondBest2);
    const MaskScalar secondWinHalf = CompGreaterThan(secondBest01, secondBest23);

    const VecFloat tA1 = Select(secondWinHalf, Select(Or(secondWin23, secondWin2), hA, tAEdgeVertexPos),
                                               Select(Or(secondWin01, secondWin0), -hA, tAEdgeVertexNeg));
    const VecFloat tB1 = Select(secondWinHalf, Select(secondWin23, Select(secondWin3, -hB, tBVertexEdgePos), hB),
                                               Select(secondWin01, Select(secondWin1, hB, tBVertexEdgeNeg), -hB));

    // Results, all computed before the first store (the outputs could alias the inputs)
    const Vector3 surfaceA0 = cA + aAtA + normalRA;
    const Vector3 surfaceB0 = cB + aBtB - normalRB;
    const Vector3 surfaceA1 = cA + aA * tA1 + normalRA;
    const Vector3 surfaceB1 = cB + aB * tB1 - normalRB;
    const MaskScalar secondContact = math::And(nearParallel, contact,
                                               CompGreaterThan((tA1 - tA) * (tB1 - tB) * aAaB, GetVecFloat_Zero()));
    pointA0 = surfaceA0;
    pointB0 = surfaceB0;
    pointA1 = surfaceA1;
    pointB1 = surfaceB1;
    usePoint0 = contact;
    usePoint1 = secondContact;
    distance = separation;
    normal = unitNormal;
}

} // namespace collision_ppq

#endif // RW_COLLISION_COLLISION_PPQ_CAPSULECAPSULEQUERY_H
