// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cPopMenuItem: menu item that closes its menu (pops it off the menu system) when selected.

#include "popmenu.h"

#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "xcore/impl/rect.h"

// 0x830A1B00
cPopMenuItem::cPopMenuItem(const char *cap)
    : cMenuItem(-1)
    , Caption(cap)
{
}

/**
  \brief Handles the base item's keys; select (unless locked) pops the menu.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B8850
tMIR cPopMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null && getKey(inputIndex) == kMenuKeySelect)
        getMenu().getMenuSys()->popMenu();

    return result;
}

// 0x830B88E0
xcore::tRect cPopMenuItem::preRender()
{
    return textPreRender(NULL, Caption, NULL);
}

// 0x830BE8C0
void cPopMenuItem::render(const xcore::tRect &rect)
{
    textRender(rect, NULL, Caption, NULL, false);
}
