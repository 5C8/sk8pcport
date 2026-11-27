// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StatePlayHistory: the online play history flow state.

#ifndef MAIN_FLOW_STATES_STATEPLAYHISTORY_H
#define MAIN_FLOW_STATES_STATEPLAYHISTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// The online play history state (STATE_PlayHistory): shows the smartphone list of recently played online games and
/// opens the messenger, gamer card or profile of a player in it.
class StatePlayHistory : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 47,
    };

private:
    bool mMessengerOpen;
    bool mGoBack;
    bool mSelectionPending;
    int mSelectedIndex;
    bool mDataReady;
    bool mViewProfileFromGuide;
    __int64 mUserId;
    char mProfileName[33];
    bool mGotoProfileFootage;

public:
    // 0x82C5BB18, 0x82C5BB28 (on one line of the original header)
#line 21
    virtual StateType GetType() const { return STATE_PlayHistory; } virtual const char *GetName() const { return "StatePlayHistory"; }

    StatePlayHistory(Manager *manager);

    void DoPlayHistory();

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnLeaveState();

private:
    void PlayHistoryOpen(EventType event);

    void WaitingForData(EventType event);

    void MessengerOpen(EventType event);

    void LoadScreen(eSmartphoneScreens screen);

    void GetPlacementString(int placement, char *buffer, unsigned int bufferSize);

    void Reset();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEPLAYHISTORY_H
