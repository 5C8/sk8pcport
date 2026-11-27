// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cVisualIndicatorManager: the challenge indicators placed at locations and at
/// trigger volumes, added from the activities' VisualIndicators attributes.
/// Asserts pass __LINE__: their statements sit on the shipped lines (#line directives).

#include "visualindicatormanager.h"

#include "locationmanager.h"
#include "challenge/stategraph/activity.h"
#include "sim/sim.h"
#include "trigger/triggervolumemanager.h"
#include "util/hashname.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/**
  \brief Constructs the manager with no indicators.
*/
// 0x829D00C0
cVisualIndicatorManager::cVisualIndicatorManager()
{
    Initialized = false;
}

/**
  \brief Marks the manager initialized.
*/
// 0x829B4608
void cVisualIndicatorManager::Init()
{
#line 18
    XCORE_ASSERT(!this->Initialized);
    Initialized = true;
}

/**
  \brief Removes every indicator and marks the manager not initialized.
*/
// 0x829CBFC8
void cVisualIndicatorManager::DeInit()
{
    mLocationData.clear();
    mTriggerData.clear();
    Initialized = false;
}

/**
  \brief Does nothing: the indicators are drawn from GetAllLocationData and GetAllTriggerData.
*/
// 0x829B4678
void cVisualIndicatorManager::Update()
{
}

/**
  \brief The sign-up indicator of an activity: the tutorial indicator for tutorials (and for the
         progression free path), otherwise the hero (SBM) or anti-hero (Thrasher) one by the
         activity's path. SignUpArrowOverride, when set, takes the place of the type and
         MajorTheme.
  \param activity  The activity.
  \return          eSk8ChallengeIndicators_Signup_Tutorial, _Signup_SBM or _Signup_Thrasher.
*/
// 0x829BA4D0
eSk8ChallengeIndicators cVisualIndicatorManager::GetSignUpIndicator(const ChallengeRuntime::cActivity *activity) const
{
    ChallengePrereq::eChallengePath path;

    if (activity->SignUpArrowOverride() != ChallengePrereq::eChallengePath_Count)
    {
        if (activity->SignUpArrowOverride() == ChallengePrereq::eChallengePath_ProgressionFree)
            return eSk8ChallengeIndicators_Signup_Tutorial;
        path = activity->SignUpArrowOverride();
    }
    else
    {
        if (activity->ChallengeType() == eChallengeTypes_Tutorial)
            return eSk8ChallengeIndicators_Signup_Tutorial;
        path = activity->MajorTheme();
    }

    return path == ChallengePrereq::eChallengePath_Hero ? eSk8ChallengeIndicators_Signup_SBM : eSk8ChallengeIndicators_Signup_Thrasher;
}

/**
  \brief Places an indicator at a location, replacing the one there. Sign-up indicators use the
         streamer location of that name when there is one; sign-up and teleporter indicators are
         raised 2 metres above the location.
  \param locationID  The location.
  \param Indicator   The indicator; eSk8ChallengeIndicators_None only removes the one there.
*/
// 0x829DE908
void cVisualIndicatorManager::AddIndicator(const tLocationID *locationID, eSk8ChallengeIndicators Indicator)
{
    RemoveIndicator(locationID);

    if (Indicator != eSk8ChallengeIndicators_None)
    {
        const cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();

        cLocationItem newLocationData;
        newLocationData.Transform = locationManager.GetLocationOrientation(locationID->LocationName);

        switch (Indicator)
        {
        case eSk8ChallengeIndicators_Signup_Thrasher:
        case eSk8ChallengeIndicators_Signup_SBM:
        case eSk8ChallengeIndicators_Signup_Tutorial:
            if (locationManager.IsValidStreamerLocation(locationID->LocationName))
                newLocationData.Transform = locationManager.GetStreamerLocation(locationID->LocationName);
            // Shown 2 metres above the location.
            newLocationData.Transform.wAxis += rw::math::vpu::GetVector3_YAxis() * 2.0f;
            break;
        case eSk8ChallengeIndicators_Teleporter:
            newLocationData.Transform.wAxis += rw::math::vpu::GetVector3_YAxis() * 2.0f;
            break;
        default:
            break;
        }

        newLocationData.IndicatorData = Indicator;
        newLocationData.Enabled = true;

        unsigned int locationHash = GetHashValue32(locationID->LocationName);
        mLocationData[locationHash] = newLocationData;
    }
}

/**
  \brief Removes the indicator at a location, if any.
  \param locationID  The location.
*/
// 0x829CC050
void cVisualIndicatorManager::RemoveIndicator(const tLocationID *locationID)
{
    unsigned int locationHash = GetHashValue32(locationID->LocationName);
    tLocationDataType::iterator foundit = mLocationData.find(locationHash);
    if (foundit != mLocationData.end())
        mLocationData.erase(locationHash);
}

/**
  \brief Places an indicator at a trigger volume, replacing the one there.
  \param triggerVolumeID  The trigger volume.
  \param Indicator        The indicator.
  \param intTime          Timer value shown with it, clamped to eMinTimeData..eMaxTimeData.
*/
// 0x829DEBA8
void cVisualIndicatorManager::AddIndicator(float triggerVolumeID, eSk8ChallengeIndicators Indicator, int intTime)
{
    RemoveIndicator(triggerVolumeID);

    const pegasus::tTriggerInstance *triggerInstance = SimulationSingleton::Get().GetTriggerVolumeManager().GetTriggerInstance(triggerVolumeID);

    if (intTime > eMaxTimeData)
        intTime = eMaxTimeData;
    else if (intTime < eMinTimeData)
        intTime = eMinTimeData;

    cTriggerItem newTriggerData;
    newTriggerData.TriggerData = triggerInstance;
    newTriggerData.IndicatorData = Indicator;
    newTriggerData.TimerValue = intTime;
    newTriggerData.Enabled = true;
    mTriggerData[triggerVolumeID] = newTriggerData;
}

/**
  \brief Removes the indicator at a trigger volume, if any.
  \param triggerVolumeID  The trigger volume.
*/
// 0x829CC0C8
void cVisualIndicatorManager::RemoveIndicator(float triggerVolumeID)
{
    tTriggerDataType::iterator foundit = mTriggerData.find(triggerVolumeID);
    if (foundit != mTriggerData.end())
        mTriggerData.erase(triggerVolumeID);
}

/**
  \brief Removes the location indicators of a type.
  \param delType  The indicator type.
*/
// 0x829C77A8
void cVisualIndicatorManager::ClearByTypeLocations(eSk8ChallengeIndicators delType)
{
    for (tLocationDataType::iterator iter = mLocationData.begin(); iter != mLocationData.end(); )
    {
        if (iter->second.IndicatorData == delType)
            iter = mLocationData.erase(iter);
        else
            ++iter;
    }
}

/**
  \brief Removes the trigger volume indicators of a type.
  \param delType  The indicator type.
*/
// 0x829C7868
void cVisualIndicatorManager::ClearByTypeTriggers(eSk8ChallengeIndicators delType)
{
    for (tTriggerDataType::iterator iter = mTriggerData.begin(); iter != mTriggerData.end(); )
    {
        cTriggerItem trigData = iter->second;
        if (trigData.IndicatorData == delType)
            iter = mTriggerData.erase(iter);
        else
            ++iter;
    }
}

/**
  \brief Removes the indicators of a type, at locations and at trigger volumes.
  \param delType  The indicator type.
*/
// 0x829C7958
void cVisualIndicatorManager::ClearByType(eSk8ChallengeIndicators delType)
{
    ClearByTypeLocations(delType);
    ClearByTypeTriggers(delType);
}

/**
  \brief Removes every sign-up indicator.
*/
// 0x829C79B0
void cVisualIndicatorManager::ClearAllSignups()
{
    ClearByType(eSk8ChallengeIndicators_Signup_SBM);
    ClearByType(eSk8ChallengeIndicators_Signup_Thrasher);
    ClearByType(eSk8ChallengeIndicators_Signup_Tutorial);
}

/**
  \brief Shows or hides the location indicators of a type.
  \param indicatorType  The indicator type.
  \param enabled        Whether they are shown.
*/
// 0x829C2390
void cVisualIndicatorManager::SetEnabledByTypeLocations(eSk8ChallengeIndicators indicatorType, bool enabled)
{
    for (tLocationDataType::iterator iter = mLocationData.begin(); iter != mLocationData.end(); ++iter)
    {
        if (iter->second.IndicatorData == indicatorType)
            iter->second.Enabled = enabled;
    }
}

/**
  \brief Shows or hides the trigger volume indicators of a type.
  \param indicatorType  The indicator type.
  \param enabled        Whether they are shown.
*/
// 0x829C23F0
void cVisualIndicatorManager::SetEnabledByTypeTriggers(eSk8ChallengeIndicators indicatorType, bool enabled)
{
    for (tTriggerDataType::iterator iter = mTriggerData.begin(); iter != mTriggerData.end(); ++iter)
    {
        if (iter->second.IndicatorData == indicatorType)
            iter->second.Enabled = enabled;
    }
}

/**
  \brief Shows the indicators of a type.
  \param indicatorType  The indicator type.
*/
// 0x829C2450
void cVisualIndicatorManager::EnableByType(eSk8ChallengeIndicators indicatorType)
{
    SetEnabledByTypeLocations(indicatorType, true);
    SetEnabledByTypeTriggers(indicatorType, true);
}

/**
  \brief Hides the indicators of a type.
  \param indicatorType  The indicator type.
*/
// 0x829C24E8
void cVisualIndicatorManager::DisableByType(eSk8ChallengeIndicators indicatorType)
{
    SetEnabledByTypeLocations(indicatorType, false);
    SetEnabledByTypeTriggers(indicatorType, false);
}

/**
  \brief Removes every indicator.
*/
// 0x829C7A38
void cVisualIndicatorManager::ClearAll()
{
    mLocationData.clear();
    mTriggerData.clear();
}

/**
  \brief Places the indicators an activity lists in its VisualIndicators attribute.
  \param activity  The activity.
*/
// 0x829DED28
void cVisualIndicatorManager::AddChallengeIndicators(const ChallengeRuntime::cActivity *activity)
{
    for (unsigned int i = 0; i < activity->Num_VisualIndicators(); ++i)
    {
        tVisualEditorData curIndicatorData = activity->VisualIndicators(i);
        if (curIndicatorData.isTrigger)
            AddIndicator((float)curIndicatorData.triggerData.VolumeID, curIndicatorData.Indicator, 0);
        else
            AddIndicator(&curIndicatorData.locationData, curIndicatorData.Indicator);
    }
}

/**
  \brief Removes the indicators an activity lists in its VisualIndicators attribute.
  \param activity  The activity.
*/
// 0x829CC148
void cVisualIndicatorManager::RemoveChallengeIndicators(const ChallengeRuntime::cActivity *activity)
{
    for (unsigned int i = 0; i < activity->Num_VisualIndicators(); ++i)
    {
        tVisualEditorData curIndicatorData = activity->VisualIndicators(i);
        if (curIndicatorData.isTrigger)
            RemoveIndicator((float)curIndicatorData.triggerData.VolumeID);
        else
            RemoveIndicator(&curIndicatorData.locationData);
    }
}

} // namespace Challenge
} // namespace Sk8
