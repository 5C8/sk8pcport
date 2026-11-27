// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cSubMenuItem: menu item that opens a sub menu.

#include "submenu.h"

#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "xcore/impl/rect.h"

// 0x830A1BF8
cSubMenuItem::cSubMenuItem(cMenu *sub, const char *cap)
    : cMenuItem(-1)
    , Caption(cap)
    , Sub(sub)
{
}

/**
  \brief Handles the base item's keys, then on select pushes the sub menu on the menu system.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B8B08
tMIR cSubMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null && getKey(inputIndex) == kMenuKeySelect)
        getMenu().getMenuSys()->pushMenu(Sub);

    return result;
}

/**
  \brief Sizes the item: Caption centred.
  \return  The item's size.
*/
// 0x830B8BA8
xcore::tRect cSubMenuItem::preRender()
{
    return textPreRender(NULL, Caption, NULL);
}

// 0x830BE8E0
void cSubMenuItem::render(const xcore::tRect &rect)
{
    textRender(rect, NULL, Caption, NULL, false);
}
