// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI race test scenario.

#ifndef AI_SKATER_TESTS_RACETESTSCENARIO_H
#define AI_SKATER_TESTS_RACETESTSCENARIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "testscenario.h"
#include "ai/aipaths/aipathfilter.h"

namespace Sk8 {
namespace AI {

/// Debug test scenario run on the AI race paths a filter (mFilter) selects; mUpdateCount counts its
/// updates.
class RaceTestScenario : public TestScenario
{
    unsigned int mUpdateCount;
    Sk8::AIPath::MultipleFilter mFilter;
    static AIProcessID mAIProcessID;

public:
    RaceTestScenario();

protected:
    // 0x8281A0A0
#line 21
    virtual const char *GetName()
    {
        return "RaceTestScenario";
    }

    virtual void OnBegin();

    virtual void OnEnd();

    virtual bool OnUpdate(const float dT);

public:
    // 0x8281A0B0
#line 31
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_TESTS_RACETESTSCENARIO_H
