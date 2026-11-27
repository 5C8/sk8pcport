// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardPlat: the Xenon memory card state, which signs a player in before a memory card flow.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDXENON_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDXENON_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statememcard.hpp"

namespace EA {
namespace Memcard {

class IMemcardFile;

} // namespace Memcard
} // namespace EA

namespace Sk8 {
namespace Flow {

class Manager;

/// The memory card state of the Xenon build (the flow manager's STATE_Memcard): before a memory card
/// flow it has the player sign in (FLOW_PROMPT_FOR_XENON_SIGNIN, FLOW_XENON_SIGNIN).
class StateMemcardPlat : public StateMemcard
{
public:
    enum
    {
        STATE_TYPE = 19,
    };

    // 0x82C24A38, 0x82C24A48 (on one line of the original header); destructor 0x82C24A58
#line 20
    virtual StateType GetType() const { return STATE_Memcard; }
    virtual const char *GetName() const { return "StateMemcardPlat"; }
    StateMemcardPlat(Manager *manager);
    virtual ~StateMemcardPlat() {}

    virtual void DoMemcardFlow(EA::Memcard::MemcardEntryState memcardEntryState, EA::Memcard::IMemcardFile *file);

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

private:
    void MemcardXenonSignin(EventType event);

    void MemcardSignIn(EventType event);

    static void MemcardMessageSignInCallback(int popupId, int index, void *pObject);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDXENON_HPP
