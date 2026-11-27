// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_LoadSkater: back-end state of the load skater screen.

#ifndef BE_BESTATES_MAIN_BESTATE_LOADSKATER_H
#define BE_BESTATES_MAIN_BESTATE_LOADSKATER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the load skater screen: opens the screen, pops the state on keycode 3 (back), and
/// on a menu selection starts the memory card flow that loads the chosen skater file.
class BackEndState_LoadSkater : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_LOADSKATER_H
