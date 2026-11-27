// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen::TargetProvider: keeps movement targets and NavRig rays inside the bounds of a navigation path.
#include "targetprovider.h"
#include "navrig.h"
#include "navrigvalidator.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "physics/collision/customcollision.h"
#include "sim/sim.h"

static cVarFloatRef kPhysicsTestFatness("AI_Pathogen_NavRig", "kPhysicsTestFatness", "Physics: NavRig Physics Test Fatness", 0.5, 0.0, 15.0, NULL);
static cVarFloatRef kPhysicsTestClearance("AI_Pathogen_NavRig", "kPhysicsTestClearance", "Physics: NavRig Physics Test Clearance", 1.0, 0.0, 15.0, NULL);
static cVarBoolRef kShowPathPhysicsTests("AI_Pathogen_NavRig", "kShowPathPhysicsTests", "Deprecated: Show Path Physics Tests", false, NULL);

// The #line directives below put the profiler sites and asserts on the lines the binary passes.
// kShowPathEdgeIntersections is a file static of solver.cpp, which the livingworld_ai unity unit
// includes before this file.

namespace Pathogen {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Finds the furthest target within the path's bounds: the destination itself, else the
         centroid or a corner of the path's cells, from the last cell back to the first.
  \param path         The path.
  \param pos          Where the agent is.
  \param destination  Where the agent wants to go.
  \param target       Receives the target found.
  \return             Whether a target was found (never for an invalid path or one without edges).
*/
// 0x82BDAF40
bool TargetProvider::FindFurthestValidPathTarget(tNavPath &path, const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &destination, rw::math::vpu::Vector3 &target)
{
#line 15
    PROFILE_FUNCTION();

    if (path.bPathValid && path.numEdges > 0)
    {
        if (ResolveTargetWithinPathBounds(path, pos, destination, target))
        {
            return true;
        }

        for (int cellIndex = path.numCells - 1; cellIndex >= 0; --cellIndex)
        {
            const tMeshCell &cell = path.mCellList[cellIndex];
            if (ResolveTargetWithinPathBounds(path, pos, cell.GetCentroid(), target))
            {
                return true;
            }

            for (unsigned int point = 0; point < 3; ++point)
            {
                if (ResolveTargetWithinPathBounds(path, pos, cell.GetPoint(point), target))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

/**
  \brief Takes destination as the target when the line from pos to it crosses no edge of the path.
  \param path         The path.
  \param pos          Where the agent is.
  \param destination  The candidate target.
  \param target       Receives destination when it is valid.
  \return             Whether destination is valid (never for an invalid path or one without edges).
*/
// 0x82BD6188
bool TargetProvider::ResolveTargetWithinPathBounds(tNavPath &path, const rw::math::vpu::Vector3 &pos, const rw::math::vpu::Vector3 &destination, rw::math::vpu::Vector3 &target)
{
#line 66
    PROFILE_FUNCTION();

    if (path.bPathValid && path.numEdges > 0)
    {
        float distance = 0.0f;
        if (!LineIntersectsEdgeList(pos, destination, path, distance))
        {
            target = destination;
            return true;
        }
    }

    return false;
}

/**
  \brief Shortens each ray of the rig that crosses an edge of the path to the crossing.
  \param path    The path.
  \param pos     Where the rig is.
  \param navRig  The rig.
*/
// 0x82BD6270
void TargetProvider::ResolveNavRigWithinPathBounds(tNavPath &path, const rw::math::vpu::Vector3 &pos, NavRig &navRig)
{
#line 89
    PROFILE_FUNCTION();

    for (unsigned int ray = 0; ray < NavRig::eNumTransforms; ++ray)
    {
        float distance = 0.0f;
        const rw::math::vpu::Vector3 rayEnd = pos + navRig.GetRay(ray) * navRig.GetDistance(ray);
        if (LineIntersectsEdgeList(pos, rayEnd, path, distance))
        {
            navRig.SetDistance(ray, rw::math::vpu::VecFloat(distance));
        }
    }
}

/**
  \brief Deprecated (asserts): shortens the rig's physics distances with physics line tests of
         each ray, raised by the test fatness and clearance.
  \param pos     Where the rig is.
  \param navRig  The rig.
*/
// 0x82BB36A8
void TargetProvider::ResolveNavRigWithPhysicsTests(const rw::math::vpu::Vector3 &pos, NavRig &navRig)
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector3;

#line 103
    XCORE_ASSERT(0 && "deprecated function: avoid this as it is slow");

    Sk8::Debug::DebugOverlay *pDebugOverlay = NULL;
    if (kShowPathPhysicsTests)
    {
        pDebugOverlay = &DebugOverlayHolder::Get();
    }

    float distance = 0.0f;
    const VecFloat fatness(kPhysicsTestFatness);
    const VecFloat clearance(kPhysicsTestClearance);
    const Vector3 startPos(pos.GetX(), pos.GetY() + fatness + clearance, pos.GetZ());

    for (unsigned int ray = 0; ray < NavRig::eNumTransforms; ++ray)
    {
        const Vector3 endPos = startPos + navRig.GetRay(ray) * navRig.GetPhysicsDistance(ray);
        if (Sk8::LivingWorld::Manager::TestLineWithPhysicsLineTest(fatness, startPos, endPos, distance, pDebugOverlay))
        {
            navRig.SetPhysicsDistance(ray, VecFloat(distance));
        }
    }
}

/**
  \brief Tests the line from p0 to p1 against the edges of the path, on the ground plane at the
         height of p0. With kShowPathEdgeIntersections, draws the first crossing found.
  \param p0        Start of the line.
  \param p1        End of the line.
  \param path      The path.
  \param distance  Receives the distance along the line to the first crossing found.
  \return          Whether the line crosses an edge (within both segments).
*/
// 0x82BBF530
bool TargetProvider::LineIntersectsEdgeList(const rw::math::vpu::Vector3 &p0, const rw::math::vpu::Vector3 &p1, const tNavPath &path, float &distance)
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector3;

#line 129
    PROFILE_FUNCTION();

    const VecFloat zero(0.0f);
    Sk8::Physics::LineIntersectInfo lineIntersectInfo;

    // Both lines are flattened to the height of p0.
    const float height = p0.GetY();
    Vector3 lineStart = p0;
    lineStart.SetY(height);
    Vector3 lineEnd = p1;
    lineEnd.SetY(height);
    const Vector3 lineHeading = Normalize(lineEnd - lineStart);
    const VecFloat lineMag = Magnitude(lineStart - lineEnd);

    for (unsigned int edgeIndex = 0; edgeIndex < path.numEdges; ++edgeIndex)
    {
        const tMeshEdge &edge = path.mEdgeList[edgeIndex];
        Vector3 edgeStart = edge.GetPoint(0);
        const Vector3 edgeHeading = edge.GetLineNormal();
        const VecFloat edgeMag = edge.GetLineMagnitude();
        edgeStart.SetY(height);

        Sk8::Physics::CustomCollision::Line_Line_Test(lineStart, lineHeading, edgeStart, edgeHeading, lineIntersectInfo);

        // The closest points lie on both segments.
        if (lineIntersectInfo.distance2 >= zero && edgeMag >= lineIntersectInfo.distance2
            && lineIntersectInfo.distance1 >= zero && lineMag >= lineIntersectInfo.distance1)
        {
            distance = lineIntersectInfo.distance1;

            if (kShowPathEdgeIntersections)
            {
                Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

                // Binary bug, kept: the crossing is drawn at edgeHeading * edgeStart + distance2
                // (MultAdd arguments swapped), not at edgeStart + edgeHeading * distance2.
                const Vector3 crossing = MultAdd(edgeHeading, edgeStart, lineIntersectInfo.distance2);
                Vector3 drawLineEnd = MultAdd(lineHeading, lineMag, lineStart);
                drawLineEnd.SetY(height);
                Vector3 drawEdgeStart = edgeStart;
                drawEdgeStart.SetY(height);
                Vector3 drawEdgeEnd = MultAdd(edgeHeading, edgeMag, edgeStart);
                drawEdgeEnd.SetY(height);

                debugOverlay.DrawLine3D(crossing - Vector3(0.0f, 5.0f, 0.0f), crossing + Vector3(0.0f, 5.0f, 0.0f), 1, xcore::tRGBA::kGray, 15);
                debugOverlay.DrawLine3D(drawEdgeStart, drawEdgeEnd, 1, xcore::tRGBA::kRed, 15);
                debugOverlay.DrawLine3D(lineStart, lineStart + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kBlack, 15);
                debugOverlay.DrawLine3D(drawLineEnd, drawLineEnd + Vector3(0.0f, 1.0f, 0.0f), 1, xcore::tRGBA::kBlack, 15);
                debugOverlay.DrawLine3D(lineStart, drawLineEnd, 1, xcore::tRGBA::kYellow, 15);
            }

            return true;
        }
    }

    return false;
}

/**
  \brief Adds a test of every ray of the rig against every edge of the path to the living world
         mesh manager's NavRigValidator batch.
  \param path    The path.
  \param pos     Where the rig is.
  \param navRig  The rig.
*/
// 0x82BBFC10
void TargetProvider::AddNavRigPathBoundsLineTestsToBatch(tNavPath &path, const rw::math::vpu::Vector3 &pos, NavRig &navRig)
{
    NavRigValidator &navRigValidator = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator();

#line 195
    PROFILE_FUNCTION();

    for (unsigned int ray = 0; ray < NavRig::eNumTransforms; ++ray)
    {
        for (unsigned int edgeIndex = 0; edgeIndex < path.numEdges; ++edgeIndex)
        {
            const tMeshEdge &edge = path.mEdgeList[edgeIndex];
            navRigValidator.AddNavRigTest(pos, navRig.GetRay(ray), rw::math::vpu::VecFloat(navRig.GetDistance(ray)), edge.GetPoint(0), edge.GetLineNormal(), edge.GetLineMagnitude(), &navRig, ray);
        }
    }
}

} // namespace Pathogen
