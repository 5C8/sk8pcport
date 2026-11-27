// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cDynamicEnumMenuItem: menu item stepping an int through 0..Max-1, its text given by a callback.

#include "dynamicenum.h"

#include "util/menu/menu.h"
#include "xcore/impl/rect.h"

/// The value text shown when *Enum is not a valid value.
static const char *const kBadDynamicEnumText = "-- Invalid --";

enum
{
    kValueTextSize = 64    // size of the buffer the callback writes the value text into
};

// #line: preRender and render sit on their PDB lines (their asserts pass __LINE__ 67 and 86).

// 0x830A6F48
cDynamicEnumMenuItem::cDynamicEnumMenuItem()
    : cMenuItem(-1)
    , Caption(NULL)
    , Enum(NULL)
    , Max(0)
{
}

// 0x830A6F90
cDynamicEnumMenuItem::cDynamicEnumMenuItem(int id)
    : cMenuItem(id)
    , Caption(NULL)
    , Enum(NULL)
    , Max(0)
{
}

// 0x830A6FD0
cDynamicEnumMenuItem::cDynamicEnumMenuItem(int id, void (*callback)(void *, char *, unsigned int), void *callbackContext, int *flag, const char *cap, int max)
    : cMenuItem(id)
{
    Callback = callback;
    CallbackContext = callbackContext;
    Caption = cap;
    Max = max;
    Enum = flag;
}

/**
  \brief Handles the base item's keys, then sends a command on select or steps the value.
  \param inputIndex  The pad input.
  \return            The menu's onCommand result on select, else what cMenuItem::input returned.
*/
// 0x830B67A0
tMIR cDynamicEnumMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null)
    {
        const tMenuKeys key = getKey(inputIndex);

        if (key == kMenuKeySelect)
            return getMenu().onCommand(this, 0);

        if (Max > 0)
        {
            // Left/up steps back, right/down forward, wrapping around 0..Max-1.
            if (key == kMenuKeyLeft || key == kMenuKeyUp)
            {
                *Enum = (*Enum + Max - 1) % Max;
                getMenu().onChange(this);
            }
            else if (key == kMenuKeyRight || key == kMenuKeyDown)
            {
                *Enum = (*Enum + 1) % Max;
                getMenu().onChange(this);
            }
        }
    }

    return result;
}

/**
  \brief Sizes the item for its caption and the callback's value text.
  \return  The item's size.
*/
// 0x830BD8C8
#line 65
xcore::tRect cDynamicEnumMenuItem::preRender()
{
    XCORE_ASSERT_MSG(Callback != NULL, "Must specific text string callback.\n");
    char valueText[kValueTextSize];
    const char *right;
    xcore::tRect size;

    if (*Enum < Max)
    {
        Callback(CallbackContext, valueText, kValueTextSize);
        right = valueText;
    }
    else
    {
        right = kBadDynamicEnumText;
    }

    size = textPreRender(Caption, NULL, right);
    return size;
}

/**
  \brief Draws the caption and the callback's value text.
  \param rect  Where to draw the item.
*/
// 0x830C14F8
#line 84
void cDynamicEnumMenuItem::render(const xcore::tRect &rect)
{
    XCORE_ASSERT_MSG(Callback != NULL, "Must specific text string callback.\n");
    char valueText[kValueTextSize];
    const char *right;

    // Only exactly Max counts as invalid here (preRender tests >= Max): as in the binary.
    if (*Enum == Max)
    {
        right = kBadDynamicEnumText;
    }
    else
    {
        Callback(CallbackContext, valueText, kValueTextSize);
        right = valueText;
    }

    textRender(rect, Caption, NULL, right, false);
}
