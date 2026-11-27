// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cVisualIndicatorManager: the challenge indicators shown in the world and on the map, at
/// locations and at trigger volumes.

#ifndef CHALLENGE_VISUALINDICATORMANAGER_H
#define CHALLENGE_VISUALINDICATORMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challengestatus.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/matrix44affine.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace Challenge {

/// Keeps the challenge indicators (sign-ups, challenge types, timers) placed at locations (by location hash)
/// and at trigger volumes (by volume ID), and enables, disables and clears them by type.
class cVisualIndicatorManager
{
public:
    /// An indicator at a location: its transform, type and whether it is shown.
    struct cLocationItem
    {
        rw::math::vpu::Matrix44Affine Transform;
        eSk8ChallengeIndicators IndicatorData;
        bool Enabled;

        // 0x829B2690
        cLocationItem()
        : Transform(rw::math::vpu::GetMatrix44Affine_Identity()),
          IndicatorData(eSk8ChallengeIndicators_Unknown),
          Enabled(false)
        {
        }
    };

    /// An indicator at a trigger volume: the trigger, its type, a timer value and whether it is shown.
    struct cTriggerItem
    {
        const pegasus::tTriggerInstance *TriggerData;
        eSk8ChallengeIndicators IndicatorData;
        int TimerValue;
        bool Enabled;

        // 0x829B2700
        cTriggerItem()
        : TriggerData(NULL),
          IndicatorData(eSk8ChallengeIndicators_Unknown),
          TimerValue(0),
          Enabled(false)
        {
        }
    };

    enum
    {
        eMaxLocationMapData = 100,
        eMaxTriggerMapData = 100,
        eMaxTimeData = 99,
        eMinTimeData = 0,
    };

    typedef eastl::fixed_map<unsigned int,cVisualIndicatorManager::cLocationItem,100,0,eastl::less<unsigned int>,eastl::allocator> tLocationDataType;
    typedef eastl::fixed_map<float,cVisualIndicatorManager::cTriggerItem,100,0,eastl::less<float>,eastl::allocator> tTriggerDataType;
private:
    eastl::fixed_map<unsigned int,cVisualIndicatorManager::cLocationItem,100,0,eastl::less<unsigned int>,eastl::allocator> mLocationData;
    eastl::fixed_map<float,cVisualIndicatorManager::cTriggerItem,100,0,eastl::less<float>,eastl::allocator> mTriggerData;
    bool Initialized;

public:
    cVisualIndicatorManager();

    // 0x829CEC70 (the two maps' destructors free their nodes)
    ~cVisualIndicatorManager()
    {
    }

    void Init();

    void DeInit();

    void Update();

    eSk8ChallengeIndicators GetSignUpIndicator(const ChallengeRuntime::cActivity *activity) const;

    void AddChallengeIndicators(const ChallengeRuntime::cActivity *activity);

    void RemoveChallengeIndicators(const ChallengeRuntime::cActivity *activity);

    void AddIndicator(float triggerVolumeID, eSk8ChallengeIndicators indicator, int intTime);

    void AddIndicator(const tLocationID *locationID, eSk8ChallengeIndicators indicator);

    void RemoveIndicator(float triggerVolumeID);

    void RemoveIndicator(const tLocationID *locationID);

    // 0x82E842C8
    eastl::fixed_map<unsigned int,cVisualIndicatorManager::cLocationItem,100,0,eastl::less<unsigned int>,eastl::allocator> *GetAllLocationData()
    {
        return &mLocationData;
    }

    // 0x82E842D0
    eastl::fixed_map<float,cVisualIndicatorManager::cTriggerItem,100,0,eastl::less<float>,eastl::allocator> *GetAllTriggerData()
    {
        return &mTriggerData;
    }

    void ClearByType(eSk8ChallengeIndicators delType);

    void ClearAllSignups();

    void EnableByType(eSk8ChallengeIndicators indicatorType);

    void DisableByType(eSk8ChallengeIndicators indicatorType);

    void ClearAll();

private:
    void ClearByTypeLocations(eSk8ChallengeIndicators delType);

    void ClearByTypeTriggers(eSk8ChallengeIndicators delType);

    void SetEnabledByTypeLocations(eSk8ChallengeIndicators indicatorType, bool enabled);

    void SetEnabledByTypeTriggers(eSk8ChallengeIndicators indicatorType, bool enabled);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_VISUALINDICATORMANAGER_H
