// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ESRB: back-end state of the ESRB rating screen.

#ifndef BE_BESTATES_MAIN_BESTATE_ESRB_H
#define BE_BESTATES_MAIN_BESTATE_ESRB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the ESRB rating screen shown at start-up: OnEnter opens the screen (eSk8FEScreenState_ESRB),
/// OnOutroDone sets mbDone, which IsDone reports.
class BackEndState_ESRB : public BackEndState
{
    bool mbDone;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnOutroDone();

    bool IsDone();
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_ESRB_H
