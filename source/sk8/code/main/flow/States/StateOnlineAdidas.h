// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineAdidas: the online flow state that fetches an Adidas unlock key.

#ifndef MAIN_FLOW_STATES_STATEONLINEADIDAS_H
#define MAIN_FLOW_STATES_STATEONLINEADIDAS_H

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

/// The Adidas offer state (STATE_OnlineAdidas): signs in to the Adidas server, checks for a used or free unlock key
/// of an offer slot, fetches the key blob and posts it as used; entered through GetAdidasKey.
class StateOnlineAdidas : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 8,
    };

private:
    bool mConnected;
    bool mBlobsAvailable;
    int mSlot;
    __int64 mUsedId;
    eastl::fixed_string<char,128,1,eastl::allocator> mAdidasKey;
    int mError;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;

public:
    // 0x82C78878, 0x82C78888 (on one line of the original header)
#line 19
    virtual StateType GetType() const { return STATE_OnlineAdidas; } virtual const char *GetName() const { return "StateOnlineAdidas"; }

    StateOnlineAdidas(Manager *manager);

    void GetAdidasKey(int slot);

private:
    void AdidasSigninState(EventType event);

    void CheckForUsedKey(EventType event);

    void GetUsedKey(EventType event);

    void CheckForKey(EventType event);

    void GetAdidasServer(EventType event);

    void GetBlob(EventType event);

    void DisconnectFromAdidasServer(EventType event);

    void PostUsedBlob(EventType event);

    void Reset();

#line 40
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return FR_NotFiltered; }
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId);

    virtual void OnLeaveState();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEADIDAS_H
