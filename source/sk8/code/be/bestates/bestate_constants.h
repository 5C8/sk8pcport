// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8 back-end state stack entry types.

#ifndef BE_BESTATES_BESTATE_CONSTANTS_H
#define BE_BESTATES_BESTATE_CONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"
#include "fe/fe_thumbnail.h"
#include "audio/audiofesound.h"

namespace Sk8 {

/// How a back-end state is entered: its sub-state, whether the previous state stays (and stays
/// visible) underneath, and user data for the state.
struct sBEStateInfo
{
    int mSubState;
    bool mbKeepPrevious;
    bool mbKeepPreviousVisible;
    void *mpUserData;

    // 0x829E5E28
    sBEStateInfo()
    : mbKeepPrevious(false),
          mSubState(-1),
          mbKeepPreviousVisible(false),
          mpUserData(NULL)
    {
    }
};

/// One entry of the back-end state stack: the HUD state, how it was entered and the pending action.
struct sStateStack
{
    FE::eSk8HUDState mScreen;
    sBEStateInfo mInfo;
    eBEStateAction mAction;

    // 0x838ECE10
    sStateStack()
    : mAction(eBEStateAction_None)
    {
    }
};

} // namespace Sk8

#endif // BE_BESTATES_BESTATE_CONSTANTS_H
