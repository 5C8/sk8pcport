// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_NewSkater: back-end state that walks through creating a new skater.

#ifndef BE_BESTATES_MAIN_BESTATE_NEWSKATER_H
#define BE_BESTATES_MAIN_BESTATE_NEWSKATER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the new skater flow: each OnEnter (it runs again whenever a pushed state pops)
/// advances mCurrentStep through intro movie, player details, create-a-skater (CaC) and outro movie, pushing
/// the state of the step. Cancelling the details returns to the start; a committable CaC starts the memory
/// card flow for the new profile; the outro movie ends by starting the game module.
class BackEndState_NewSkater : public BackEndState
{
public:
    /// Steps of the new skater flow, in order.
    enum eNewSkaterSteps
    {
        eNewSkaterStep_None = 0,
        eNewSkaterStep_IntroMovie = 1,
        eNewSkaterStep_PlayerDetails = 2,
        eNewSkaterStep_CAC = 3,
        eNewSkaterStep_OutroMovie = 4,
    };

private:
    BackEndState_NewSkater::eNewSkaterSteps mCurrentStep;

public:
    BackEndState_NewSkater();

    virtual void OnEnter();
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_NEWSKATER_H
