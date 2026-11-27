// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cBoolMenuItem: menu item that toggles a bool flag.

#include "bool.h"

#include "util/menu/menu.h"
#include "xcore/impl/rect.h"

// 0x830A6BC0
cBoolMenuItem::cBoolMenuItem(int id, bool *flag, const char *cap, const char *on, const char *off)
    : cMenuItem(id)
    , Caption(cap)
    , OnText(on)
    , OffText(off)
    , Flag(flag)
{
}

/**
  \brief Handles the base item's keys, then toggles the flag on select, or on left/right when the
         item shows on/off texts.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B5B50
tMIR cBoolMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null)
    {
        if ((OnText != NULL && OffText != NULL && (getKey(inputIndex) == kMenuKeyLeft || getKey(inputIndex) == kMenuKeyRight))
            || getKey(inputIndex) == kMenuKeySelect)
        {
            *Flag = !*Flag;
            getMenu().onChange(this);
        }
    }

    return result;
}

/**
  \brief Sizes the item: with on/off texts, the caption plus the wider of the two; without, the
         caption alone.
  \return  The item's size.
*/
// 0x830BD658
xcore::tRect cBoolMenuItem::preRender()
{
    if (OnText != NULL && OffText != NULL)
    {
        xcore::tRect r1, r2;
        r1 = textPreRender(Caption, NULL, OnText);
        r2 = textPreRender(Caption, NULL, OffText);
        return (r1.W > r2.W) ? r1 : r2;
    }

    return textPreRender(NULL, Caption, NULL);
}

/**
  \brief Draws the caption and the on or off text, or the caption centred when the item has no
         on/off texts.
  \param rect  Where to draw the item.
*/
// 0x830C0E10
void cBoolMenuItem::render(const xcore::tRect &rect)
{
    if (OnText != NULL && OffText != NULL)
        textRender(rect, Caption, NULL, *Flag ? OnText : OffText, false);
    else
        textRender(rect, NULL, Caption, NULL, false);
}
