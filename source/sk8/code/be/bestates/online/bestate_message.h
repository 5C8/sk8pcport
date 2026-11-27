// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Message: back-end state of the message screen.

#ifndef BE_BESTATES_ONLINE_BESTATE_MESSAGE_H
#define BE_BESTATES_ONLINE_BESTATE_MESSAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the message screen, which shows a received message (a text message or a game invite). OnEnter asks
/// the flow for the game invite details (FE_GetGameInviteDetails) and LoadMessageDetails calls the screen's
/// ActionScript function (eASCall_LoadMessageDetails); ReceiveInput answers an invite with FE_GameInviteResponse, first
/// abandoning a running challenge (cMsgAbandonChallenge). SetChallengeInfo stores the invite's challenge type and key and
/// marks the message ready, ClearChallengeInfo resets them (Challenge_Count means none).
class BackEndState_Message : public BackEndState
{
    Net::ChallengeType mChallengeType;
    unsigned __int64 mChallengeKey;
    bool mIsMessageReady;
    static const int kMessageASCallMax;
    char asCall_getMessageDetails[256];

public:
    BackEndState_Message();

    virtual ~BackEndState_Message();

    virtual void Initialise();

    virtual void Shutdown();

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void SetChallengeInfo(Net::ChallengeType chalType, unsigned __int64 chalKey);

    void ClearChallengeInfo();

    Net::ChallengeType GetChallengeType();

    unsigned __int64 GetChallengeKey();

    bool IsMessageReady();

private:
    void LoadMessageDetails();
};

} // namespace Sk8

#endif // BE_BESTATES_ONLINE_BESTATE_MESSAGE_H
