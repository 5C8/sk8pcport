// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cDynamicEnumMenuItem: menu item that steps an int through 0..Max, its value text supplied by a callback.

#ifndef UTIL_MENU_MENUITEM_DYNAMICENUM_H
#define UTIL_MENU_MENUITEM_DYNAMICENUM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "util/menu/menuitem/char.h"

/// Menu item (40 bytes) that steps the int *Enum through 0..Max-1 (wrapping; select sends onCommand), like an
/// enum item, but gets the text of the current value from Callback(CallbackContext, buffer, size) when it is
/// drawn (render asserts "Must specific text string callback.").
class cDynamicEnumMenuItem : public cMenuItem
{
    typedef void (*StringCallback)(void *, char *, unsigned int);
    const char *Caption;
    int *Enum;
    int Max;
    void (*Callback)(void *, char *, unsigned int);
    void *CallbackContext;

public:
    cDynamicEnumMenuItem(int id, void (*callback)(void *, char *, unsigned int), void *callbackContext, int *flag, const char *cap, int max);

    cDynamicEnumMenuItem(int id);

    cDynamicEnumMenuItem();

    // 0x830A1300
    void setCallback(void (*callback)(void *, char *, unsigned int), void *callbackContext)
    {
        Callback = callback;
        CallbackContext = callbackContext;
    }

    // 0x830A1310
    void setEnumVariable(int *enm)
    {
        Enum = enm;
    }

    int getEnumVariable();

    // 0x827EC258
    void setEnumMax(int max)
    {
        Max = max;
    }

    // 0x830A1320
    void setCaption(const char *cap)
    {
        Caption = cap;
    }

    const char *getCaption() const;

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_DYNAMICENUM_H
