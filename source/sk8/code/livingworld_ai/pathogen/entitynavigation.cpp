// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::EntityNavigation: A* navigation of a living world pedestrian across the Pathogen nav mesh.

#include "entitynavigation.h"

#include "meshstore.h"
#include "navrig.h"
#include "solver.h"
#include "targetprovider.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/meshman.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "physics/collision/customcollision.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"

namespace Pathogen {

static cVarBoolRef kAllowAStar("AI_Pathogen_AStar", "kAllowAStar", "0. Allow AStar", true, NULL);
static cVarBoolRef kShowAStar("AI_Pathogen_AStar", "kShowAStar", "1. Show A Star Paths", false, NULL);
static cVarBoolRef kShowNavTargets("AI_Pathogen_AStar", "kShowNavTargets", "2. Show A Star Nav Targets", false, NULL);
static cVarBoolRef kDebugTargetingActions("AI_Pathogen_AStar", "kDebugTargetingActions", "8. Debug Targeting actions", false, NULL);
static cVarFloatRef kKDMeshNavArrivalRadius("AI_Pathogen_AStar", "kKDMeshNavArrivalRadius", "6. NavMesh Arrival Radius", 3.5, 0.0, 15.0, NULL);
static cVarBoolRef kShowPathCostThreshold("AI_Pathogen", "kShowPathCostThreshold", "7. Show Path Cost Threshold", false, NULL);
static cVarBoolRef kShowAStarAnalysis("AI_Pathogen_AStar", "kShowAStarAnalysis", "8. Show AStar Analysis", false, NULL);
static cVarBoolRef kShowNearestIntersection("AI_Pathogen_AStar", "kShowNearestIntersection", "9. Show NearestIntersection", false, NULL);
static cVarBoolRef kNavigationTargetingMode("AI_Navigation", "kNavigationTargetingMode", "Show Nav Targeting Mode", false, NULL);

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;

enum
{
    /// Most crossings of the heading line with path edges that GetNearestPathIntersectionPoint collects.
    kMaxPathIntersections = 10,
};

/// The frame time the target iterator is advanced by when Seek retargets.
static const float kRetargetDeltaTime = 0.166666f;

/**
  \brief With kDebugTargetingActions, marks a retarget of the target iterator with three circles over the entity.
  \param pEntity  The navigating entity.
*/
static __forceinline void DebugDrawRetarget(Sk8::ILivingEntity *pEntity)
{
    using rw::math::vpu::Vector3;

    if (kDebugTargetingActions)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 0.5f, 0.0f), 1.0f, 5, xcore::tRGBA::kGreen, xcore::tRGBA::kRed, 3);
        debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 0.501f, 0.0f), 0.7f, 5, xcore::tRGBA::kPurple, xcore::tRGBA::kPurple, 5);
        debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 0.502f, 0.0f), 0.4f, 5, xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 12);
    }
}

/**
  \brief A navigation with no path, seeking nothing (origin) yet.
  \param pEntity  The pedestrian to navigate.
*/
// 0x82BB4A78
EntityNavigation::EntityNavigation(Sk8::ILivingEntity *pEntity)
    : Sk8::LivingWorld::Navigation(pEntity)
{
    mbCanProceedToTarget = true;
    mfResumeSpeed = 0.0f;
    mNavPath.bPathValid = false;
    SetSeekDestination(rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
    ResetAStarFeedback();
    mbPathingFailureLastSeek = false;
}

// 0x82B7D600
bool EntityNavigation::HasValidPath()
{
    return mNavPath.bPathValid;
}

/**
  \brief Whether testPos lies in a mesh cell that scores 0 against the target iterator's path cost threshold.
  \param testPos  The position to test.
*/
// 0x82BE2518
bool EntityNavigation::PointIsInZeroCostCell(const rw::math::vpu::Vector3 &testPos) const
{
    const tMeshCell testMeshCell = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(testPos);
    return Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetCellScore(
               testMeshCell, GetCurrentTargetIterator()->GetPathCostThreshold())
           == 0.0f;
}

/**
  \brief Whether testPos lies in one of the (valid) cells of the current path.
  \param testPos  The position to test.
*/
// 0x82BE2688
bool EntityNavigation::PointIsInPath(const rw::math::vpu::Vector3 &testPos) const
{
    const tMeshCell testMeshCell = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore().GetMeshCell(testPos);

    for (unsigned int cellIndex = 0; cellIndex < mNavPath.numCells; ++cellIndex)
    {
        if (mNavPath.mCellList[cellIndex].IsValid() && testMeshCell == mNavPath.mCellList[cellIndex])
        {
            return true;
        }
    }
    return false;
}

/**
  \brief The point of the path's edges nearest to _position along the line to _target.

  The ground-plane line from _position towards _target is intersected with the path's edges; of the (at most
  kMaxPathIntersections) crossings ahead of _position and within an edge, the one nearest to _position is
  returned. Without any crossing, the nearest end point of the path's edges is returned. kShowNearestIntersection
  draws the heading line, the edges tested (red: crossed, green: not crossed) and the result.

  \param _position  The position to search from.
  \param _target    The position to search towards.
  \return           The nearest crossing or edge end point, or _position when there is no valid path.
*/
// 0x82BB4BB8
rw::math::vpu::Vector3 EntityNavigation::GetNearestPathIntersectionPoint(const rw::math::vpu::Vector3 &_position, const rw::math::vpu::Vector3 &_target) const
{
    using namespace rw::math::vpu;

    if (!mNavPath.bPathValid)
    {
        return _position;
    }

    Sk8::Physics::LineIntersectInfo lineIntersectInfo;
    const Vector3 _heading = _target - _position;
    const Vector3 heading = Math::NormalizeSafe(Vector3(_heading.GetX(), 0.0f, _heading.GetZ()));
    const Vector3 position(_position.GetX(), 0.0f, _position.GetZ());

    if (kShowNearestIntersection)
    {
        const Vector3 lineStart = position + Vector3(0.0f, _position.GetY(), 0.0f);
        DebugOverlayHolder::Get().DrawLine3D(lineStart, lineStart + heading * 2.0f, 1, xcore::tRGBA::kYellow, 2);
    }

    Vector3 intersectionPoint[kMaxPathIntersections];
    unsigned int numIntersections = 0;

    for (unsigned int edgeIndex = 0; edgeIndex < mNavPath.numEdges && numIntersections < kMaxPathIntersections; ++edgeIndex)
    {
        const tMeshEdge edge = mNavPath.mEdgeList[edgeIndex];
        Vector3 EdgePoint0 = edge.GetPoint(0);
        const Vector3 EdgeNormal = edge.GetLineNormal();
        const VecFloat edgeLength = edge.GetLineMagnitude();
        EdgePoint0.SetY(0.0f);

        Sk8::Physics::CustomCollision::Line_Line_Test(position, heading, EdgePoint0, EdgeNormal, lineIntersectInfo);

        // A crossing ahead of _position that lies on the edge (distance2 runs along the edge from its point 0).
        if (lineIntersectInfo.distance1 >= VecFloat(0.0f)
            && lineIntersectInfo.distance2 >= VecFloat(0.0f)
            && edgeLength >= lineIntersectInfo.distance2)
        {
            intersectionPoint[numIntersections++] = edge.GetPoint(0) + EdgeNormal * lineIntersectInfo.distance2;

            if (kShowNearestIntersection)
            {
                const Vector3 lineStart = EdgePoint0 + Vector3(0.0f, _position.GetY(), 0.0f);
                DebugOverlayHolder::Get().DrawLine3D(lineStart, lineStart + EdgeNormal * edgeLength, 1, xcore::tRGBA::kRed, 2);
            }
        }
        else if (kShowNearestIntersection)
        {
            const Vector3 lineStart = EdgePoint0 + Vector3(0.0f, _position.GetY(), 0.0f);
            DebugOverlayHolder::Get().DrawLine3D(lineStart, lineStart + EdgeNormal * edgeLength, 1, xcore::tRGBA::kGreen, 2);
        }
    }

    if (numIntersections < 1)
    {
        // No crossing: the nearest end point of the path's edges.
        Vector3 nearestPoint = mNavPath.mEdgeList[0].GetPoint(0);
        VecFloat nearestDistance = Magnitude(nearestPoint - _position);

        for (unsigned int edgeIndex = 0; edgeIndex < mNavPath.numEdges && numIntersections < kMaxPathIntersections; ++edgeIndex)
        {
            for (unsigned int pointIndex = 0; pointIndex < 2; ++pointIndex)
            {
                if (Math::CompareMagnitude(mNavPath.mEdgeList[edgeIndex].GetPoint(pointIndex) - _position, nearestDistance) <= 0.0f)
                {
                    // As shipped: the new nearest distance is measured to intersectionPoint[edgeIndex], which no
                    // crossing has set here, not to the end point just taken.
                    nearestDistance = Magnitude(intersectionPoint[edgeIndex] - _position);
                    nearestPoint = mNavPath.mEdgeList[edgeIndex].GetPoint(pointIndex);
                }
            }
        }

        if (kShowNearestIntersection)
        {
            DebugOverlayHolder::Get().DrawCircle(nearestPoint + Vector3(0.0f, 0.3f, 0.0f), 0.3f, 6, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 2);
        }
        return nearestPoint;
    }

    Vector3 nearestPoint = intersectionPoint[0];
    VecFloat nearestDistance = Magnitude(intersectionPoint[0] - _position);

    for (unsigned int intersectionIndex = 1; intersectionIndex < numIntersections; ++intersectionIndex)
    {
        if (Math::CompareMagnitude(intersectionPoint[intersectionIndex] - _position, nearestDistance) <= 0.0f)
        {
            nearestPoint = intersectionPoint[intersectionIndex];
            nearestDistance = Magnitude(intersectionPoint[intersectionIndex] - _position);
        }
    }

    if (kShowNearestIntersection)
    {
        DebugOverlayHolder::Get().DrawCircle(nearestPoint + Vector3(0.0f, 0.3f, 0.0f), 0.3f, 6, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 2);
    }
    return nearestPoint;
}

/**
  \brief Called before a nav mesh tile goes away: drops the path (and asks for a new A*) when any of its edges or
         valid cells lie in that tile.
  \param pHandle  The tile being released.
*/
// 0x82B7D610
void EntityNavigation::ReleaseNavMeshTile(NavTileHandle *pHandle)
{
    bool pathUsesTile = false;

    for (unsigned int edgeIndex = 0; edgeIndex < mNavPath.numEdges; ++edgeIndex)
    {
        if (mNavPath.mEdgeList[edgeIndex].pMeshHandle == pHandle)
        {
            pathUsesTile = true;
            break;
        }
    }

    for (unsigned int cellIndex = 0; cellIndex < mNavPath.numCells && !pathUsesTile; ++cellIndex)
    {
        if (mNavPath.mCellList[cellIndex].IsValid() && mNavPath.mCellList[cellIndex].pMeshHandle == pHandle)
        {
            pathUsesTile = true;
            break;
        }
    }

    if (pathUsesTile)
    {
        mNavPath.InvalidatePath();
        mNavPath.bPathValid = false;
        mNavPath.numEdges = 0;
        mNavPath.numCells = 0;
        mNavPath.pEnd = tMeshCell();
        mNavPath.pStart = tMeshCell();
        mbShouldAStar = true;
    }
}

/**
  \brief Updates the seek state from the entity and the target iterator: retargets when the iterator has no target,
         when the pedestrian arrived at the target, when forced or when no destination is set, and asks for a new A*
         when the seek destination's cell has left the path, the path's end was reached or there is no valid path.
         An A* is only kept asked for while the pedestrian is moving and navigating.
  \param bForceRetarget  Move the target iterator on even when the target was not reached.
  \return                Always true.
*/
// 0x82BE2800
bool EntityNavigation::Seek(bool bForceRetarget)
{
    using namespace rw::math::vpu;

    mbPathingFailureLastSeek = false;
    mSeekArrivalRadius = kKDMeshNavArrivalRadius;
    mHeading = mpEntity->GetHeading();
    SetPosition(mpEntity->GetPosition());

    Sk8::LivingWorld::MeshMan &meshMan = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan();
    Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(mpEntity);
    const tMeshCell currentCell = pPedestrian->GetPathogenCell();
    const tMeshCell targetCell = meshMan.GetMeshStore().GetMeshCell(GetSeekDestination());

    Sk8::LivingWorld::ITargetIterator *pTargetIterator = GetCurrentTargetIterator();
    const bool isAutoTargetMode = IsAutoTargetMode();
    const bool hasTargetIterator = pTargetIterator != NULL;
    bool hasTarget = false;
    if (pTargetIterator != NULL)
    {
        hasTarget = pTargetIterator->HasTarget();
    }

    if (hasTargetIterator && !hasTarget)
    {
        // The iterator ran out of targets: move it on (automatic mode) and seek whatever it has now.
        DebugDrawRetarget(pPedestrian);

        if (isAutoTargetMode)
        {
            pTargetIterator->IncrementTarget(mpEntity->GetPosition(), kRetargetDeltaTime);
            DebugDrawRetarget(pPedestrian);
        }

        if (pTargetIterator->HasTarget())
        {
            SetSeekDestination(pTargetIterator->GetTarget());
        }

        mbShouldAStar = true;
        pTargetIterator->ResetPathCostThreshold();
    }
    else if (isAutoTargetMode && hasTargetIterator && hasTarget)
    {
        const Vector3 target = pTargetIterator->GetTarget();
        const Vector3 seekDest = GetSeekDestination();
        bool hasArrived = HasArrivedXZ(target);

        if (hasArrived || bForceRetarget || IsZero(seekDest, VecFloat(rw::math::fpu::EPSILON)))
        {
            DebugDrawRetarget(pPedestrian);
            pTargetIterator->IncrementTarget(mpEntity->GetPosition(), kRetargetDeltaTime);
            pTargetIterator->ResetPathCostThreshold();
            mbShouldAStar = true;
            SetSeekDestination(pTargetIterator->GetTarget());
        }
        else
        {
            if (mNavPath.pEnd.IsValid())
            {
                hasArrived = HasArrivedXZ(mNavPath.pEnd.GetCentroid());

                // The entity's cell must still be one of the path's cells.
                bool cellInPath = false;
                for (unsigned int cellIndex = 0; cellIndex < mNavPath.numCells && !cellInPath; ++cellIndex)
                {
                    if (mNavPath.mCellList[cellIndex].IsValid() && currentCell.IsValid()
                        && mNavPath.mCellList[cellIndex].GetID() == currentCell.GetID())
                    {
                        cellInPath = true;
                    }
                }

                if (!cellInPath)
                {
                    mbShouldAStar = true;
                }
            }

            mbShouldAStar = mbShouldAStar || hasArrived;
        }
    }
    else if (!mNavPath.bPathValid)
    {
        mbShouldAStar = true;
    }

    mbShouldAStar = mbShouldAStar || bForceRetarget;
    mbShouldAStar = mbShouldAStar && GetSeekSpeed() > 0.0f && pPedestrian->IsNavigating();
    return true;
}

/**
  \brief Drops the path; the next ResolvePath runs a new A*.
*/
// 0x82B7D778
void EntityNavigation::ResetPath()
{
    mNavPath.bPathValid = false;
    mbShouldAStar = true;
}

/**
  \brief Runs the A* search Seek asked for (kAllowAStar, navigating pedestrians only) from the pedestrian's cell to
         the seek destination's cell, then solves the path's boundary. When the last searches show the destination
         cannot be reached (EvaluatePathing_ShouldReTarget), the pedestrian is told of the pathing failure with the
         path's direction (or its own facing when there is no valid path).
*/
// 0x82BE7550
void EntityNavigation::ResolvePath()
{
    using namespace rw::math::vpu;

    if (!mbShouldAStar || !kAllowAStar)
    {
        return;
    }

    Sk8::LivingWorld::MeshMan &meshMan = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan();
    Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(mpEntity);
    const unsigned int maxAStarDepth = pPedestrian->GetMaxAStarDepth();
    if (!pPedestrian->IsNavigating())
    {
        return;
    }

    const tMeshCell currentCell = pPedestrian->GetPathogenCell();
    const tMeshCell targetCell = meshMan.GetMeshStore().GetMeshCell(GetSeekDestination());

    if (!currentCell.IsValid() || !targetCell.IsValid())
    {
        mbShouldAStar = false;
        return;
    }

    if (kDebugTargetingActions)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawCircle(pPedestrian->GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1.0f, 5, xcore::tRGBA::kWhite, xcore::tRGBA::kWhite, 3);
        debugOverlay.DrawCircle(pPedestrian->GetPosition() + Vector3(0.0f, 1.01f, 0.0f), 0.7f, 5, xcore::tRGBA::kYellow, xcore::tRGBA::kYellow, 5);
        debugOverlay.DrawCircle(pPedestrian->GetPosition() + Vector3(0.0f, 1.02f, 0.0f), 0.4f, 5, xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 12);
    }

    mNavPath.Reset(currentCell, targetCell);
    meshMan.GetSolver().SolveAStar(mNavPath, maxAStarDepth, GetCurrentTargetIterator()->GetPathCostThreshold());
    mNavPath.bPathValid = mNavPath.currentCell.IsValid() && mNavPath.pEnd.IsValid() && mNavPath.numCells > 0;
    mbShouldAStar = false;

    if (EvaluatePathing_ShouldReTarget(mNavPath, pPedestrian->GetPosition()))
    {
        ResetAStarFeedback();

        Vector3 heading = pPedestrian->GetTransform().ZAxis();
        if (mNavPath.bPathValid)
        {
            const Vector3 newHeading = Math::NormalizeSafe(mNavPath.pEnd.GetCentroid() - mNavPath.pStart.GetCentroid());
            if (!IsZero(newHeading, VecFloat(rw::math::fpu::EPSILON)))
            {
                heading = newHeading;
            }
        }

        pPedestrian->OnPathingFailure(heading);
        mbPathingFailureLastSeek = true;
    }

    meshMan.GetSolver().SolvePathBoundary(mNavPath, GetCurrentTargetIterator()->GetPathCostThreshold());
}

/**
  \brief Validates navPath and records its A* feedback; decides whether the destination should be given up.
  \param navPath  The path just searched (mNavPath).
  \param pos      The entity's position.
  \return         True when the path turns away from the destination (heading from the path's start to its end
                  and the direction to the seek destination differ by more than ~84 degrees), or when at least three
                  searches were made for this destination and fewer than two of the last three ratings grew the
                  distance to the destination by more than 6.
*/
// 0x82B90ED8
bool EntityNavigation::EvaluatePathing_ShouldReTarget(tNavPath &navPath, const rw::math::vpu::Vector3 &pos)
{
    using namespace rw::math::vpu;

    mNavPath.bPathValid = mNavPath.currentCell.IsValid() && mNavPath.pEnd.IsValid() && mNavPath.numCells > 0;

    if (navPath.bPathValid)
    {
        const Vector3 interimHeading = Math::NormalizeSafe(mNavPath.pEnd.GetCentroid() - mNavPath.pStart.GetCentroid());
        const Vector3 targetHeading = Math::NormalizeSafe(GetSeekDestination() - GetPosition());
        if (Dot(interimHeading, targetHeading).GetFloat() < 0.1f)
        {
            return true;
        }
    }

    // Age the feedback of the earlier searches and rate this one.
    mAStarFeedback[3].mfInterimTargetRating = mAStarFeedback[2].mfInterimTargetRating;
    mAStarFeedback[3].mTargetDistance = mAStarFeedback[2].mTargetDistance;
    mAStarFeedback[2].mfInterimTargetRating = mAStarFeedback[1].mfInterimTargetRating;
    mAStarFeedback[2].mTargetDistance = mAStarFeedback[1].mTargetDistance;
    mAStarFeedback[1].mfInterimTargetRating = mAStarFeedback[0].mfInterimTargetRating;
    mAStarFeedback[1].mTargetDistance = mAStarFeedback[0].mTargetDistance;
    mAStarFeedback[0].RatePath(navPath, GetSeekDestination(), pos);

    unsigned int numDistanceIncreases = 0;
    for (unsigned int evalIndex = 0; evalIndex < eNumAStarEvals - 1; ++evalIndex)
    {
        const bool distanceIncreased = mAStarFeedback[evalIndex].mTargetDistance - mAStarFeedback[evalIndex + 1].mTargetDistance > 6.0f;
        if (distanceIncreased)
        {
            ++numDistanceIncreases;
        }
    }

    if (mNumAStarsForDestination++ >= 3 && numDistanceIncreases < 2)
    {
        return true;
    }
    return false;
}

/**
  \brief Clears the A* feedback distances and the count of searches for the destination.
*/
// 0x82B7D798
void EntityNavigation::ResetAStarFeedback()
{
    for (unsigned int evalIndex = 0; evalIndex < eNumAStarEvals; ++evalIndex)
    {
        mAStarFeedback[evalIndex].mTargetDistance = 0.0f;
    }
    mNumAStarsForDestination = 0;
}

/**
  \brief Ramps the speed, then follows the path: holds still (keeping the speed to resume) while the target iterator
         cannot proceed, retargets on arrival in automatic mode, and steers to the furthest point of the path that can
         be reached in a straight line. kNavigationTargetingMode shows the target mode, kShowAStar the path.
  \param dT  The frame time.
*/
// 0x82BDB190
void EntityNavigation::Update(float dT)
{
    using namespace rw::math::vpu;

    Sk8::LivingWorld::Navigation::Update(dT);
    UpdateSeekDirection();

    Sk8::LivingWorld::ITargetIterator *pTargetIterator = GetCurrentTargetIterator();

    if (kNavigationTargetingMode)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        switch (GetTargetMode())
        {
        case Sk8::LivingWorld::eNavTargetMode_Auto:
            debugOverlay.DrawText3D(mpEntity->GetPosition() + Vector3(0.0f, 0.75f, 0.0f), 1000.0f, xcore::tRGBA::kBlue, "NAVMODE: Auto");
            break;
        case Sk8::LivingWorld::eNavTargetMode_ExplicitDoAStar:
            debugOverlay.DrawText3D(mpEntity->GetPosition() + Vector3(0.0f, 0.75f, 0.0f), 1000.0f, xcore::tRGBA::kBlue, "NAVMODE: ExplicitDoAStar");
            break;
        case Sk8::LivingWorld::eNavTargetMode_ExplicitNoSeekNoAstar:
            debugOverlay.DrawText3D(mpEntity->GetPosition() + Vector3(0.0f, 0.75f, 0.0f), 1000.0f, xcore::tRGBA::kBlue, "NAVMODE: ExplicitNoSeekNoAstar");
            break;
        }
    }

    if (pTargetIterator == NULL)
    {
        return;
    }

    if (!pTargetIterator->CanProceedToTarget())
    {
        mbCanProceedToTarget = false;
        mfResumeSpeed = GetSeekSpeed();
        SetSeekSpeed(0.0f);
        return;
    }

    if (!mbCanProceedToTarget && pTargetIterator->CanProceedToTarget())
    {
        mbCanProceedToTarget = true;
        SetSeekSpeed(mfResumeSpeed);
    }

    if (IsAutoTargetMode() && GetCurrentTargetIterator() != NULL)
    {
        if (HasArrivedXZ(GetSeekDestination()))
        {
            mbShouldAStar = true;
            mNavPath.InvalidatePath();
            SetSeekDestination(GetCurrentTargetIterator()->GetTarget());
            return;
        }
    }
    else if (IsExplicitNoSeekMode())
    {
        return;
    }

    mNavPath.bHiFiValidation = GetEntity()->GetLOSimType() != Sk8::LivingWorld::eLOSimType_NoFI;

    if (!mNavPath.bPathValid)
    {
        mbShouldAStar = true;
        return;
    }

    const Vector3 pathDestination = GetSeekDestination();
    if (HasArrivedXZ(pathDestination))
    {
        mbShouldAStar = true;
    }

    Vector3 newTarget;
    if (TargetProvider::FindFurthestValidPathTarget(mNavPath, GetPosition(), pathDestination, newTarget))
    {
        if (kShowAStar)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            const float height = GetPosition().GetY() + 4.0f;
            Vector3 point0 = GetPosition();
            point0.SetY(height);
            Vector3 point1 = newTarget;
            point1.SetY(height);

            debugOverlay.DrawLine3D(mpEntity->GetPosition(), point0, 1, xcore::tRGBA::kBlue, 12);
            // Yellow when the target is the destination itself.
            debugOverlay.DrawLine3D(point0, point1, 1, (newTarget == pathDestination) ? xcore::tRGBA::kYellow : xcore::tRGBA::kBlue, 15);
            Sk8::LivingWorld::MeshMan::DEBUGDRAW_PATH(mNavPath, debugOverlay, height);
        }

        SetPathTarget(newTarget);
    }
}

/**
  \brief Shortens the nav rig's rays to the bounds of the path.
  \param navRig  The entity's nav rig.
*/
// 0x82BD6420
void EntityNavigation::ValidateNavRig(NavRig &navRig)
{
    TargetProvider::ResolveNavRigWithinPathBounds(mNavPath, GetPosition(), navRig);
}

/**
  \brief Adds the line tests of the nav rig's rays against the path's bounds to the batch.
  \param navRig  The entity's nav rig.
*/
// 0x82BBFEC8
void EntityNavigation::AddNavRigPathBoundaryTestsToBatch(NavRig &navRig)
{
    TargetProvider::AddNavRigPathBoundsLineTestsToBatch(mNavPath, GetPosition(), navRig);
}

/**
  \brief Draws the target iterator's debug, and with kShowPathCostThreshold / kShowAStarAnalysis the path cost
         threshold and the A* feedback above the entity.
*/
// 0x82BB5800
void EntityNavigation::DebugDraw()
{
    using rw::math::vpu::Vector3;

    GetCurrentTargetIterator()->DebugDraw();
    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

    if (kShowPathCostThreshold && GetCurrentTargetIterator() != NULL)
    {
        debugOverlay.DrawText3D(GetPosition() + Vector3(0.0f, 2.1f, 0.0f), 100.0f, xcore::tRGBA::kRed, "PathCostThreshold: %f",
                                GetCurrentTargetIterator()->GetPathCostThreshold());
    }

    if (kShowAStarAnalysis)
    {
        float lineOffset = 0.1f;
        for (unsigned int evalIndex = 0; evalIndex < eNumAStarEvals; ++evalIndex)
        {
            debugOverlay.DrawText3D(GetPosition() + Vector3(0.0f, 4.0f - lineOffset, 0.0f), 100.0f, xcore::tRGBA::kRed, "%d: %f %f", evalIndex,
                                    mAStarFeedback[evalIndex].mfInterimTargetRating, mAStarFeedback[evalIndex].mTargetDistance);
            lineOffset += 1.0f;
        }
    }
}

/**
  \brief Rates a path: the distance from pos to the destination, and the length of the path (start to end cell)
         relative to it; 1 when the path has no valid start or end.
  \param path             The path searched.
  \param seekDestination  The destination.
  \param pos              The entity's position.
*/
// 0x82B7D7D0
void EntityNavigation::tAStarFeedback::RatePath(tNavPath &path, const rw::math::vpu::Vector3 &seekDestination, const rw::math::vpu::Vector3 &pos)
{
    using namespace rw::math::vpu;

    if (path.pStart.IsValid() && path.pEnd.IsValid())
    {
        const VecFloat pathLength = Magnitude(path.pEnd.GetCentroid() - path.pStart.GetCentroid());
        const VecFloat targetDistanceToDestination = Magnitude(pos - seekDestination);
        mTargetDistance = targetDistanceToDestination;
        mfInterimTargetRating = pathLength / targetDistanceToDestination;
    }
    else
    {
        mfInterimTargetRating = 1.0f;
    }
}

} // namespace Pathogen
