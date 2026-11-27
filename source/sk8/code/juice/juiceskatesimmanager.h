// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Juice::SkateSimManager::JuiceSkateSimManager, the simulation switches and object lists shared with the Juice tool.

#ifndef JUICE_JUICESKATESIMMANAGER_H
#define JUICE_JUICESKATESIMMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicedata.h"

namespace Juice {
namespace SkateSimManager {

/// Singleton holding simulation state set from Juice: the T-pose switch, the trick bonus and forced
/// trick (name, height) the skater code reads, and the rails, entities and geometry holes found
/// by the Juice object queries.
class JuiceSkateSimManager
{
    Juice::Scripting::JuiceObjects mJuiceObjects;
    bool mjuiceEnableTPose;
    bool mjuiceEnableTrickBonus;
    int mjuiceTrickBonusAmount;
    bool mjuiceEnableTrickPerform;
    char mjuiceTrickName[128];
    float mjuiceTrickHeight;

public:
    // 0x82BF3590
    JuiceSkateSimManager()
    {
    }

    ~JuiceSkateSimManager();

    // 0x82A989B0
    Juice::Scripting::JuiceObjects *GetJuiceObjects()
    {
        return &mJuiceObjects;
    }

    // 0x82A989B8
    void SetEnableTPose(bool enabled)
    {
        mjuiceEnableTPose = enabled;
    }

    // 0x82A989C8
    void SetEnableTrickBonus(bool enabled)
    {
        mjuiceEnableTrickBonus = enabled;
    }

    // 0x82FC2300
    void SetTrickBonusAmount(int bonus)
    {
        mjuiceTrickBonusAmount = bonus;
    }

    // 0x82FC2310
    void SetEnableTrickPerform(bool enabled)
    {
        mjuiceEnableTrickPerform = enabled;
    }

    // 0x82FC2320
    void SetTrickToPerform(const char *trickName)
    {
        strncpy(mjuiceTrickName, trickName, sizeof(mjuiceTrickName));
    }

    // 0x82FC2330
    void SetTrickHeight(float height)
    {
        mjuiceTrickHeight = height;
    }

    // 0x82A989D8
    const bool GetEnableTPose()
    {
        return mjuiceEnableTPose;
    }

    // 0x82A989E8
    const bool GetEnableTrickBonus()
    {
        return mjuiceEnableTrickBonus;
    }

    // 0x82F80F78
    const int GetTrickBonusAmount()
    {
        return mjuiceTrickBonusAmount;
    }

    // 0x83005CE0
    const bool GetEnableTrickPerform()
    {
        return mjuiceEnableTrickPerform;
    }

    // 0x83005CF0
    const char *GetTrickToPerform()
    {
        return mjuiceTrickName;
    }

    // 0x83005D00
    const float GetTrickHeight()
    {
        return mjuiceTrickHeight;
    }
};

} // namespace SkateSimManager
} // namespace Juice

#endif // JUICE_JUICESKATESIMMANAGER_H
