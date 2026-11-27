// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCACDebugMenu: the Create-a-Character debug menu.

#ifndef MAIN_DEBUGMENUS_CACDEBUGMENU_HPP
#define MAIN_DEBUGMENUS_CACDEBUGMENU_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/enum.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"

class cMenuItem;

/// The "Create a Character Test Menu" (516 bytes): an enum item "CaC Screen:" that picks the Create-a-Character front end
/// screen (mCaCScreenSelected, initially 1) and a "Player Details" command. onCommand pushes a state on the back end state
/// manager (the chosen screen for OpenFE, another state for OpenCaCDetails) and exits the menu.
class cCACDebugMenu : public cMenu
{
public:
    /// Ids of the commands of the menu: open the chosen screen, open the player details.
    enum eCACDebugMenuCommands
    {
        OpenFE = 0,
        OpenCaCDetails = 1,
    };

    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    int mCaCScreenSelected;
    cEnumMenuItem mCaCFEItem;
    cCommandMenuItem mCaCDetails;
private:
    int mTestScreenID;

public:
    cCACDebugMenu();

    virtual ~cCACDebugMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);
};

#endif // MAIN_DEBUGMENUS_CACDEBUGMENU_HPP
