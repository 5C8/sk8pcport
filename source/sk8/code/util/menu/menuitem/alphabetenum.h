// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAlphabetEnumMenuItem: an enum menu item that jumps through its tags by first letter.

#ifndef UTIL_MENU_MENUITEM_ALPHABETENUM_H
#define UTIL_MENU_MENUITEM_ALPHABETENUM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "enum.h"
#include "util/menu/menuinclude.h"
#include "util/menu/menuitem/graph.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/list.h"
#include "util/menu/menuitem/submenu.h"
#include "util/menu/menuitem/text.h"

/// Enum menu item whose left and right shift keys move to the previous or next tag that starts with a different
/// letter (to the first or last tag when the current value is none of the tags).
class cAlphabetEnumMenuItem : public cEnumMenuItem
{
public:
    cAlphabetEnumMenuItem(int id, int *flag, const char *cap, int num, const tCFMEnumTag *tags);

    cAlphabetEnumMenuItem(int id);

    cAlphabetEnumMenuItem();

    virtual tMIR input(int inputIndex);
};

#endif // UTIL_MENU_MENUITEM_ALPHABETENUM_H
