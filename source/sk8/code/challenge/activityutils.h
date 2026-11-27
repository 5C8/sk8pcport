// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge activity utilities: the activity controller interface, prerequisite evaluation, activity
/// bounding boxes, sorting and filtering of challenges, and the Juice switches for new progression and the challenge cheat.

#ifndef CHALLENGE_ACTIVITYUTILS_H
#define CHALLENGE_ACTIVITYUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challengestatus.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {

class cLocationManager;

namespace Challenge {
namespace ActivityUtils {

/// The interface the challenge sign-up, film and character managers use to start and look up challenges
/// (implemented by cActivityManager).
class IActivityController
{
public:
    // 0x829B0530
    IActivityController()
    {
    }

    // 0x829B0548
    virtual ~IActivityController()
    {
    }

    virtual bool CanStartMainChallenge() const = 0;

    virtual void StartMainChallenge(const unsigned __int64 &mainChallenge) = 0;

    virtual const ChallengeRuntime::cActivity *GetMainChallenge() const = 0;

    virtual ChallengeRuntime::cActivity *GetMainChallenge() = 0;

    virtual ChallengeRuntime::cActivity *GetChallenge(const unsigned __int64 &challengeKey) const = 0;

    virtual bool IsChallengeRunning(const unsigned __int64 &challengeKey) const = 0;
};

/// Sort predicate: orders challenges by name.
struct SortByChallengeName
{
    bool operator()(const ChallengeRuntime::cActivity *challenge1, const ChallengeRuntime::cActivity *challenge2) const;
};

} // namespace ActivityUtils
} // namespace Challenge
} // namespace Sk8

void UpdateCallback();

namespace Sk8 {
namespace Challenge {
namespace ActivityUtils {

void JuiceSetUseNewProgression(bool enabled);

void EvaluateActivitiesForPrereqs(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &sourceActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &passedPrereqActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &failedPrereqActivities, const char *ignorePrereqProperty);

void EvaluateActivitiesForPrereqs(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &sourceActivities, const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &cachedPassedPrereqActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &passedPrereqActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &newlyPrereqPassedActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &newlyPrereqFailedActivities, const char *ignorePrereqProperty);

bool UseNewProgression();

void GenerateLocationActivityBBox(const ChallengeRuntime::cActivity *activity, const Sk8::Challenge::tLocationID &locationID, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const Sk8::cLocationManager &locationManager, bool useStreamerLocations);

void JuiceSetChallengeCheat(bool enabled);

bool IsChallengeCheatEnabled();

void ChallengeTypeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector, Sk8::Challenge::eChallengeTypes type);

void ChallengeNameSorter(eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &vector);

} // namespace ActivityUtils
} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_ACTIVITYUTILS_H
