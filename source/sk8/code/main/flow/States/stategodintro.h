// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateGodIntro: the career intro flow state.

#ifndef MAIN_FLOW_STATES_STATEGODINTRO_H
#define MAIN_FLOW_STATES_STATEGODINTRO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// The career intro state (STATE_GodIntro, StateGodIntro.cpp): plays the intro movie, runs create-a-skater for the
/// new skater (StateCAC as the sub state) and plays the outro movie; entered through DoGodIntro.
class StateGodIntro : public State
{
public:
    enum
    {
        STATE_TYPE = 18,
    };

private:
    bool mMovieInitialized;

public:
    // 0x82C20B80, 0x82C20B90 (on one line of the original header)
#line 19
    virtual StateType GetType() const { return STATE_GodIntro; } virtual const char *GetName() const { return "StateGodIntro"; }

    StateGodIntro(Manager *manager);

    void DoGodIntro();

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void GotIntroMovie(EventType event);

    void DoNewSkaterCAC(EventType event);

    void GotOutroMovie(EventType event);

    void StartCaCDetails(EventType);
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEGODINTRO_H
