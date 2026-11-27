// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCommandMenuItem: menu item that sends a command to its menu when selected.

#include "command.h"

#include "util/menu/menu.h"
#include "xcore/impl/rect.h"

// 0x830A6E70
cCommandMenuItem::cCommandMenuItem()
    : cMenuItem(-1)
{
    Caption = NULL;
    Arg = 0;
    Data = NULL;
    State = NULL;
}

// 0x830A6EB8
cCommandMenuItem::cCommandMenuItem(int id)
    : cMenuItem(id)
{
    Caption = NULL;
    Arg = 0;
    Data = NULL;
    State = NULL;
}

// 0x830A6F00
cCommandMenuItem::cCommandMenuItem(int id, const char *cap, int arg)
    : cMenuItem(id)
{
    Caption = cap;
    Arg = arg;
    Data = NULL;
    State = NULL;
}

// 0x830A12E0
void cCommandMenuItem::init(const char *cap, int arg)
{
    Caption = cap;
    Arg = arg;
    State = NULL;
}

/**
  \brief Handles the base item's keys, then sends the command to the menu on select.
  \param inputIndex  The pad input.
  \return            The menu's onCommand result on select, else what cMenuItem::input returned.
*/
// 0x830B66A8
tMIR cCommandMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null && getKey(inputIndex) == kMenuKeySelect)
        return getMenu().onCommand(this, Arg);

    return result;
}

/**
  \brief Sizes the item: Caption centred, or Caption on the left and State on the right.
  \return  The item's size.
*/
// 0x830BD858
xcore::tRect cCommandMenuItem::preRender()
{
    if (State != NULL)
        return textPreRender(Caption, NULL, State);

    return textPreRender(NULL, Caption, NULL);
}

/**
  \brief Draws the item: Caption centred, or Caption on the left and State on the right.
  \param rect  Where to draw the item.
*/
// 0x830C14C0
void cCommandMenuItem::render(const xcore::tRect &rect)
{
    if (State != NULL)
        textRender(rect, Caption, NULL, State, false);
    else
        textRender(rect, NULL, Caption, NULL, false);
}
