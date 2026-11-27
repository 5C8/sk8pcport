// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_XGamesStreetSkating: back-end state of the X Games Street Skating challenge HUD.

#ifndef BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_STREETSKATING_H
#define BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_STREETSKATING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the X Games Street Skating challenge HUD (mStreetSkatingState is its
/// FE::eSk8HUDStreetSkatingState): OnEnter makes street skating the active mission type and hides the mini map,
/// SetState switches the HUD to a street skating state, OnLeave gives the mini map and the trick display back.
class BackEndState_XGamesStreetSkating : public BackEndState
{
    FE::eSk8HUDStreetSkatingState mStreetSkatingState;

public:
    BackEndState_XGamesStreetSkating();

    virtual ~BackEndState_XGamesStreetSkating();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual void SetState(int state);
};

} // namespace Sk8

#endif // BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_STREETSKATING_H
