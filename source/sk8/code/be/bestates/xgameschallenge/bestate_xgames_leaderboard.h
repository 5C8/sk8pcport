// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_XGamesLeaderBoard: back-end state of the X Games leaderboard screen.

#ifndef BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_LEADERBOARD_H
#define BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_LEADERBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the X Games leaderboard screen: keeps the selected option, the number of options and the
/// last leader shown.
class BackEndState_XGamesLeaderBoard : public BackEndState
{
    int mSelectedOption;
    int mNumOptions;
    int mLastLeader;

public:
    BackEndState_XGamesLeaderBoard();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    int GetSelectedOption() const;
};

} // namespace Sk8

#endif // BE_BESTATES_XGAMESCHALLENGE_BESTATE_XGAMES_LEADERBOARD_H
