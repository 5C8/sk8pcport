// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI test scenario that matches a trick pattern against an AI path.

#ifndef AI_SKATER_TESTS_MATCHPATTERNTESTSCENARIO_H
#define AI_SKATER_TESTS_MATCHPATTERNTESTSCENARIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "testscenario.h"
#include "ai/aipaths/aipathid.h"

namespace Sk8 {
namespace AI {

/// Debug test scenario: checks whether a path (mPathID) matches a trick pattern (mTrickPattern).
class MatchPatternTestScenario : public TestScenario
{
    Sk8::AIPath::AIPathID mPathID;
    Sk8::Score::TrickPattern mTrickPattern;
    static AIProcessID mAIProcessID;

public:
    MatchPatternTestScenario();

protected:
    // 0x827FB518
#line 23
    virtual const char *GetName()
    {
        return "MatchPatternTestScenario";
    }

    virtual void OnBegin();

    virtual void OnEnd();

    virtual bool OnUpdate(const float dT);

public:
    // 0x827FB528
#line 32
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_TESTS_MATCHPATTERNTESTSCENARIO_H
