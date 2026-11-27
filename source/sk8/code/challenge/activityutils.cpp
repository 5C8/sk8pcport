// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge activity utilities: prerequisite evaluation of activity lists, location activity
/// bounding boxes, filtering and sorting of challenges, and the Juice switches for the new
/// progression and the challenge cheat.

#include "activityutils.h"

#include "activitymanager.h"
#include "locationmanager.h"
#include "progressionmanager.h"
#include "sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "sim/sim.h"
#include "util/hashname.h"

#include <string.h>

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;

/// A list of activities (the type of the lists the prerequisite evaluation fills).
typedef eastl::fixed_vector<ChallengeRuntime::cActivity *, 128, true> tActivityList;

} // namespace Challenge
} // namespace Sk8

/**
  \brief Called when kUseNewProgression changes: the activities' prerequisites are evaluated again.
*/
// 0x829E41D8
void UpdateCallback()
{
    Sk8::Challenge::SimulationSingleton::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
}

static cVarBoolRef kUseNewProgression("Challenge_ActivityManager", "kUseNewProgression", "Use New Progression", true, UpdateCallback);

namespace Sk8 {
namespace Challenge {
namespace ActivityUtils {

/**
  \brief Juice switch for the new progression: sets kUseNewProgression and evaluates the
         activities' prerequisites again.
  \param enabled  Whether the new progression is used.
*/
// 0x829E4298
void JuiceSetUseNewProgression(bool enabled)
{
    kUseNewProgression.Set(enabled);
    SimulationSingleton::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
}

/**
  \brief Sorts activities by whether their prerequisites are met. In a network game, activities not
         available online are left out. An activity passes when its ignorePrereqProperty attribute
         is set, when the progression opens it (every activity passes without the new
         progression), or when it is available online and the game is a network game.
  \param sourceActivities        The activities to evaluate.
  \param passedPrereqActivities  Receives the activities that pass.
  \param failedPrereqActivities  Receives the activities that do not.
  \param ignorePrereqProperty    Name of a bool attribute that lets an activity skip the
                                 prerequisites, or NULL.
*/
// 0x829D5080
void EvaluateActivitiesForPrereqs(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &sourceActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &passedPrereqActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &failedPrereqActivities, const char *ignorePrereqProperty)
{
    const unsigned int activityCount = sourceActivities.size();
    for (unsigned int i = 0; i < activityCount; ++i)
    {
        ChallengeRuntime::cActivity *activity = sourceActivities[i];

        if (SimulationSingleton::Get().IsNetworkGame() && !activity->AvailableOnline())
            continue;

        bool passed = false;
        if (ignorePrereqProperty != NULL)
        {
            Attrib::Attribute attribute = activity->GetBase().Get(Attrib::StringToKey(ignorePrereqProperty));
            passed = attribute.Get<bool>(0);
        }

        if (!passed)
        {
            if (kUseNewProgression)
                passed = ProgressionManagerSingleton::Get().ShouldBeOpen(activity->Name());
            else
                passed = true;
        }

        // Online activities are always open in a network game.
        if (!passed && activity->AvailableOnline() && SimulationSingleton::Get().IsNetworkGame())
            passed = true;

        if (passed)
            passedPrereqActivities.push_back(activity);
        else
            failedPrereqActivities.push_back(activity);
    }
}

/**
  \brief Evaluates the prerequisites of activities against the previous result: which activities
         pass now, which passed for the first time and which stopped passing.
  \param sourceActivities              The activities to evaluate.
  \param cachedPassedPrereqActivities  The activities that passed last time, sorted by address.
  \param passedPrereqActivities        Receives the activities that pass now (sorted by address).
  \param newlyPrereqPassedActivities   Receives those that pass now but did not last time.
  \param newlyPrereqFailedActivities   Receives those that passed last time but do not now.
  \param ignorePrereqProperty          Name of a bool attribute that lets an activity skip the
                                       prerequisites, or NULL.
*/
// 0x829D7B10
void EvaluateActivitiesForPrereqs(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &sourceActivities, const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &cachedPassedPrereqActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &passedPrereqActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &newlyPrereqPassedActivities, eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &newlyPrereqFailedActivities, const char *ignorePrereqProperty)
{
    tActivityList failedPrereqs;
    EvaluateActivitiesForPrereqs(sourceActivities, passedPrereqActivities, failedPrereqs, ignorePrereqProperty);

    // Both lists sorted, so the set differences give what changed.
    eastl::quick_sort(passedPrereqActivities.begin(), passedPrereqActivities.end());

    const int cachedCount = cachedPassedPrereqActivities.end() - cachedPassedPrereqActivities.begin();
    if (cachedCount > 0)
    {
        newlyPrereqFailedActivities.resize(cachedCount);
        tActivityList::iterator newlyFailedEnd = eastl::set_difference(cachedPassedPrereqActivities.begin(), cachedPassedPrereqActivities.end(), passedPrereqActivities.begin(), passedPrereqActivities.end(), newlyPrereqFailedActivities.begin());
        newlyPrereqFailedActivities.erase(newlyFailedEnd, newlyPrereqFailedActivities.end());
    }

    const int passedCount = passedPrereqActivities.end() - passedPrereqActivities.begin();
    if (passedCount > 0)
    {
        newlyPrereqPassedActivities.resize(passedCount);
        tActivityList::iterator newlyPassedEnd = eastl::set_difference(passedPrereqActivities.begin(), passedPrereqActivities.end(), cachedPassedPrereqActivities.begin(), cachedPassedPrereqActivities.end(), newlyPrereqPassedActivities.begin());
        newlyPrereqPassedActivities.erase(newlyPassedEnd, newlyPrereqPassedActivities.end());
    }
}

/**
  \brief Whether the new progression decides which challenges are open.
  \return  kUseNewProgression.
*/
// 0x829B2CA0
bool UseNewProgression()
{
    return kUseNewProgression;
}

static cVarFloatRef kDefaultLocationTrackingRadius("Challenge_ActivityManager_Location", "kDefaultLocationTrackingRadius", "Default Location Tracking Radius", 40.0, 20.0, 100.0, NULL);

/**
  \brief The bounding box of a location activity: a cube around the location, half side the
         activity's GlobalActivateRadius (kDefaultLocationTrackingRadius when that is not positive).
  \param activity              The activity.
  \param locationID            Its location.
  \param bbox                  Receives the box.
  \param locationManager       The locations.
  \param useStreamerLocations  Take the location from the streamer locations instead of the
                               location list.
*/
// 0x829CECC0
void GenerateLocationActivityBBox(const ChallengeRuntime::cActivity *activity, const Sk8::Challenge::tLocationID &locationID, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const Sk8::cLocationManager &locationManager, bool useStreamerLocations)
{
    rw::math::vpu::Vector3 locationPosition;
    locationPosition.SetZero();
    if (useStreamerLocations)
        locationPosition = locationManager.GetStreamerLocation(locationID.LocationName).GetW();
    else
        locationPosition = locationManager.GetLocationPosition(GetHashValue32(locationID.LocationName));

    float radius = activity->GlobalActivateRadius();
    if (radius <= 0.0f)
        radius = kDefaultLocationTrackingRadius;

    const rw::math::vpu::Vector3 halfExtent(radius, radius, radius);
    bbox.m_min = locationPosition - halfExtent;
    bbox.m_max = locationPosition + halfExtent;
}

static cVarBoolRef kChallengeCheat("Challenge_ActivityManager", "kChallengeCheat", "Challenge Cheat Enabled", false, NULL);

/**
  \brief Juice switch for the challenge cheat.
  \param enabled  Whether the cheat is enabled.
*/
// 0x829B2CC0
void JuiceSetChallengeCheat(bool enabled)
{
    kChallengeCheat.Set(enabled);
}

/**
  \brief Whether the challenge cheat is enabled.
  \return  kChallengeCheat.
*/
// 0x829B2CD8
bool IsChallengeCheatEnabled()
{
    return kChallengeCheat;
}

/**
  \brief Removes from a list of challenge keys the challenges of another type.
  \param vector  Challenge collection keys; keeps only the challenges of the type.
  \param type    The challenge type to keep.
*/
// 0x829CEDB8
void ChallengeTypeFilter(eastl::vector<unsigned __int64,eastl::allocator> &vector, Sk8::Challenge::eChallengeTypes type)
{
    for (eastl::vector<unsigned __int64>::iterator iter = vector.begin(); iter != vector.end(); )
    {
        Attrib::Gen::challenges challenge(*iter, 0);
        if (challenge.ChallengeType() != type)
            iter = vector.erase(iter);
        else
            ++iter;
    }
}

/**
  \brief Orders challenges by name, ignoring case.
  \param challenge1  First challenge.
  \param challenge2  Second challenge.
  \return            True when challenge1's name comes first.
*/
// 0x829B2CF8
bool SortByChallengeName::operator()(const ChallengeRuntime::cActivity *challenge1, const ChallengeRuntime::cActivity *challenge2) const
{
    return stricmp(challenge1->Name(), challenge2->Name()) < 0;
}

/**
  \brief Sorts activities by name.
  \param vector  The activities.
*/
// 0x829D5428
void ChallengeNameSorter(eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &vector)
{
    eastl::quick_sort(vector.begin(), vector.end(), SortByChallengeName());
}

} // namespace ActivityUtils
} // namespace Challenge
} // namespace Sk8
