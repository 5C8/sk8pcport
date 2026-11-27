// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AptFEDebugMenu: debug menu for the Apt front end.

#ifndef MAIN_DEBUGMENUS_APTFEDEBUGMENU_H
#define MAIN_DEBUGMENUS_APTFEDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fedebugmenu.h"

namespace Sk8 {

/// Debug menu for the Apt front end: a title, a spacer and the submenu of the front end debug menu (cFEDebugMenu).
class AptFEDebugMenu : public cMenu
{
public:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cFEDebugMenu mFEDebugMenu;
    cSubMenuItem mFEDebugItem;

    AptFEDebugMenu();

    virtual ~AptFEDebugMenu();
};

} // namespace Sk8

#endif // MAIN_DEBUGMENUS_APTFEDEBUGMENU_H
