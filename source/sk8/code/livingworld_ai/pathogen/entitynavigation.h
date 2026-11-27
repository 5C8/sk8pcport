// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pathogen::EntityNavigation: navigation of a living world pedestrian across the Pathogen nav mesh (A* paths).

#ifndef LIVINGWORLD_AI_PATHOGEN_ENTITYNAVIGATION_H
#define LIVINGWORLD_AI_PATHOGEN_ENTITYNAVIGATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "types.h"
#include "livingworld_ai/Navigation/navigation.h"

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {

class ILivingEntity;

} // namespace Sk8

namespace Pathogen {

/// Navigation of a pedestrian across the Pathogen nav mesh: seeks the target iterator's targets (or an explicit one),
/// solves an A* path of mesh cells to the seek destination, steers to the furthest point of the path that can be
/// reached in a straight line, keeps the pedestrian's nav rig inside the path and rates the last searches to give up
/// on destinations that cannot be reached.
class EntityNavigation : public Sk8::LivingWorld::Navigation
{
public:
    /// Rating of one A* search: the path's length relative to the distance left to the destination, and that distance.
    struct tAStarFeedback
    {
        float mfInterimTargetRating;
        float mTargetDistance;

        // 0x82B73698
        tAStarFeedback()
            : mfInterimTargetRating(1.0f)
            , mTargetDistance(0.0f)
        {
        }

        void RatePath(tNavPath &path, const rw::math::vpu::Vector3 &seekDestination, const rw::math::vpu::Vector3 &pos);
    };

    /// Number of A* searches whose feedback is kept.
    enum
    {
        eNumAStarEvals = 4,
    };

private:
    tNavPath mNavPath;
    EntityNavigation::tAStarFeedback mAStarFeedback[4];
    unsigned int mNumAStarsForDestination;
    bool mbShouldAStar;
    float mfResumeSpeed;
    bool mbCanProceedToTarget;
    bool mbPathingFailureLastSeek;

public:
    EntityNavigation(Sk8::ILivingEntity *pEntity);

    // 0x82B20858
    virtual ~EntityNavigation()
    {
    }

    virtual bool Seek(bool bForceRetarget);

    virtual void Update(float dT);

    virtual void ResolvePath();

    virtual void ResetPath();

    virtual void DebugDraw();

    virtual bool HasValidPath();

    virtual void ValidateNavRig(NavRig &navRig);

    virtual void AddNavRigPathBoundaryTestsToBatch(NavRig &navRig);

    virtual void ReleaseNavMeshTile(NavTileHandle *pHandle);

    // 0x82B20960
    virtual Sk8::LivingWorld::INavigation::eNavigationType GetNavigationType() const
    {
        return eNavigationType_Mesh;
    }

    bool PointIsInPath(const rw::math::vpu::Vector3 &testPos) const;

    rw::math::vpu::Vector3 GetNearestPathIntersectionPoint(const rw::math::vpu::Vector3 &_position, const rw::math::vpu::Vector3 &_target) const;

    bool PointIsInZeroCostCell(const rw::math::vpu::Vector3 &testPos) const;

    // 0x82B79248
    bool PathingFailureLastSeek() const
    {
        return mbPathingFailureLastSeek;
    }

private:
    bool EvaluatePathing_ShouldReTarget(tNavPath &navPath, const rw::math::vpu::Vector3 &pos);

    void ResetAStarFeedback();
};

} // namespace Pathogen

#endif // LIVINGWORLD_AI_PATHOGEN_ENTITYNAVIGATION_H
