// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCallbackMenuItem: menu item that runs a callback when it is selected.

#ifndef UTIL_MENU_MENUITEM_CALLBACK_H
#define UTIL_MENU_MENUITEM_CALLBACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "util/menu/menuitem/bool.h"

/// Menu item (28 bytes) with a caption and a callback; selecting it calls the callback. Drawn as the caption
/// followed by "[Callback on Select]".
class cCallbackMenuItem : public cMenuItem
{
    const char *Caption;
    void (*Callback)(void *);

public:
    cCallbackMenuItem(int id, const char *cap, void (*callback)(void *));

    cCallbackMenuItem();

    void init(const char *cap, void (*callback)(void *));

    void setCaption(const char *);

    const char *getCaption() const;

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_CALLBACK_H
