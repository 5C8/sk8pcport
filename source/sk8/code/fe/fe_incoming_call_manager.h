// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The front end's incoming calls (phone calls from sponsors and friends): the list of calls the player can see,
/// playing a call's speech, and the call code lookups the game uses to receive and complete calls.

#ifndef FE_FE_INCOMING_CALL_MANAGER_H
#define FE_FE_INCOMING_CALL_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "eventsys/runtime/hermes.h"
#include "fe/fe_thumbnail.h"
#include "xcore/impl/assert.h"
#include "generated/eventsys/messages/cmsgcallspeechended.h"
#include "generated/eventsys/messages/cmsgcallspeechstarted.h"
#line 19
class cMsgCallSpeechEnded;
class cMsgCallSpeechStarted;

namespace Sk8 {
namespace FE {

/// Keeps the visible list of incoming calls, whether the HUD shows the call overlay, the online game invite flag,
/// and the call playing now (its speech started/ended messages arrive through two Hermes handlers).
class IncomingCallManager
{
    eastl::fixed_vector<enum eIncomingCalls,74,1,eastl::allocator> mVisibleList;
    bool mShowHUDOverlay;
    bool mOnlineGameInvite;
    eIncomingCalls mLastPlayedCall;
    Hermes::SmartHandle mSpeechStartedMessageHandler;
    Hermes::SmartHandle mSpeechEndedMessageHandler;
    bool mIsPlaying;

public:
    IncomingCallManager();

    ~IncomingCallManager();

    void Init();

    // 0x83835AD8
    unsigned int GetNumberOfCalls() const
    {
        return mVisibleList.size();
    }

    // 0x83835B00 (the assert reports line 181)
#line 180
    const eIncomingCalls GetCall(unsigned int index) const
    {
        XCORE_ASSERT_MSG(index < mVisibleList.size(), "Trying to get an incoming call at index %d that isn't on the visible list!", index);
        return mVisibleList[index];
    }

    void GenerateVisibleList();

    // 0x838ECF08
    const bool GetShowHUDOverlay()
    {
        return mShowHUDOverlay;
    }

    // 0x838ECF18
    void SetShowHUDOverlay(bool flag)
    {
        mShowHUDOverlay = flag;
    }

    const bool GetOnlineGameInvite();

    void SetOnlineGameInvite(bool);

    void PlayCall(eIncomingCalls call);

    int GetLastPlayedCallIndex();

    // 0x83835B88
    bool GetIsCallPlaying()
    {
        return mIsPlaying;
    }

private:
    void ReceiveSpeechStartedMessage(const cMsgCallSpeechStarted &msg);

    void ReceiveSpeechEndedMessage(const cMsgCallSpeechEnded &msg);
};

eIncomingCalls GetCallIdFromCode(const char *callCode);

void ReceiveIncomingCall(const char *callCode);

void MarkReceiveIncomingCall(const char *callCode);

void MarkIncomingCallComplete(const char *callCode);

extern sIncomingCallTemplates gIncomingCallTemplates[74];

} // namespace FE
} // namespace Sk8

#endif // FE_FE_INCOMING_CALL_MANAGER_H
