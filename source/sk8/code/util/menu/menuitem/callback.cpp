// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCallbackMenuItem: menu item that calls a function when selected.

#include "callback.h"

#include "xcore/impl/rect.h"

// 0x830A6C08
cCallbackMenuItem::cCallbackMenuItem()
    : cMenuItem(-1)
    , Caption(NULL)
    , Callback(NULL)
{
}

// 0x830A6C60
cCallbackMenuItem::cCallbackMenuItem(int id, const char *cap, void (*callback)(void *))
    : cMenuItem(id)
    , Caption(cap)
    , Callback(callback)
{
}

// 0x830A1210
void cCallbackMenuItem::init(const char *cap, void (*callback)(void *))
{
    Caption = cap;
    Callback = callback;
}

/**
  \brief Handles the base item's keys, then calls the callback on select.
  \param inputIndex  The pad input.
  \return            What cMenuItem::input returned.
*/
// 0x830B5CB0
tMIR cCallbackMenuItem::input(int inputIndex)
{
    const tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null && getKey(inputIndex) == kMenuKeySelect)
        Callback(NULL);

    return result;
}

/**
  \brief Sizes the item for its caption and the "[Callback on Select]" text.
  \return  The item's size.
*/
// 0x830BD7B8
xcore::tRect cCallbackMenuItem::preRender()
{
    return textPreRender(Caption, NULL, "[Callback on Select]");
}

/**
  \brief Draws the caption and "[Callback on Select]".
  \param rect  Where to draw the item.
*/
// 0x830C0E78
void cCallbackMenuItem::render(const xcore::tRect &rect)
{
    textRender(rect, Caption, NULL, "[Callback on Select]", false);
}
