// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cTextMenuItem: menu item that edits a short text string character by character.

#ifndef UTIL_MENU_MENUITEM_TEXT_H
#define UTIL_MENU_MENUITEM_TEXT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

#include <string.h>

/// Menu item (48 bytes) that edits a text of up to 15 characters (Text) after a caption: the pad moves
/// the cursor (CursorPos) along the text and steps the character under it through the allowed ones
/// (okchar: letters, '_' and '!'); mInputTick counts the input frames.
class cTextMenuItem : public cMenuItem
{
    const char *Caption;
    char Text[16];
    int CursorPos;
    unsigned int mInputTick;

public:
    cTextMenuItem(const char *caption, const char *init);

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    // 0x827EC278
    const char *gettext()
    {
        return Text;
    }

    // 0x827EC288
    void settext(const char *t)
    {
        Text[0] = '\0';
        strncat(Text, t, sizeof(Text) - 1);
    }
};

bool okchar(char c);

void nextchar(char &c);

void prevchar(char &c);

#endif // UTIL_MENU_MENUITEM_TEXT_H
