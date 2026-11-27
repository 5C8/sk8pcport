// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEnumMenuItem: a debug menu item that picks the value of an int from a list of named values.

#ifndef UTIL_MENU_MENUITEM_ENUM_H
#define UTIL_MENU_MENUITEM_ENUM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"

struct tCFMEnumTag;

/// A menu item showing Caption and the Text of the tag (of the NumTags in Tags) whose Value *Enum
/// holds: left/up and right/down step *Enum through the tag values, wrapping around, and tell the
/// menu (onChange); select calls the menu's onCommand with the item and 0.
class cEnumMenuItem : public cMenuItem
{
protected:
    const char *Caption;
    int NumTags;
    const tCFMEnumTag *Tags;
    int *Enum;

public:
    cEnumMenuItem(int id, int *flag, const char *cap, int num, const tCFMEnumTag *tags);

    cEnumMenuItem(int id);

    cEnumMenuItem();

    // 0x82BEA110
    void setEnumTags(int num, const tCFMEnumTag *tags)
    {
        NumTags = num;
        Tags = tags;
    }

    void setEnumTagsNullTerm(const tCFMEnumTag *tags);

    // 0x82BEA120
    void setEnum(int *enm)
    {
        Enum = enm;
    }

    // 0x82BEA130
    int getEnum()
    {
        return *Enum;
    }

    // 0x82BEA140
    void setCaption(const char *cap)
    {
        Caption = cap;
    }

    const char *getCaption() const;

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);
};

#endif // UTIL_MENU_MENUITEM_ENUM_H
