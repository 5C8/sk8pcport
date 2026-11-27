// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_LeaderBoard: back-end state of the event leaderboard screen.

#ifndef BE_BESTATES_COMMON_BESTATE_LEADERBOARD_H
#define BE_BESTATES_COMMON_BESTATE_LEADERBOARD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the leaderboard shown after an event round (party play rounds, leave-event and
/// party-play-quit popups, going on to replay or party play).
class BackEndState_LeaderBoard : public BackEndState
{
    bool mPlayingOutro;
    bool mRoundUpdateRedraw;
    bool mbToPartyPlay;
    bool mbQuitting;
    bool mbToReplay;
    int mPopupId;

public:
    BackEndState_LeaderBoard();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual void OnOutroDone();

    bool IsRoundUpdateNeeded();

    bool GetPlayingOutro();

    void SetPlayingOutro(bool playingOutro);

    void OpenLeaveEventPopup();

    // 0x838ECFD0
    void MarkPopupClosed()
    {
        mPopupId = -1;
    }

    bool CheckForRefresh();

protected:
    void SetupLeaderboard();

private:
    static void LeaveEventPopupCallback(int popupid, int index, void *pObject);

    static void PartyPlayQuitPopupCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_LEADERBOARD_H
