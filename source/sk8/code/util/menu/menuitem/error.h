// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cErrorMenu: small menu that shows an error message with a button that closes it.

#ifndef UTIL_MENU_MENUITEM_ERROR_H
#define UTIL_MENU_MENUITEM_ERROR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "null.h"
#include "popmenu.h"
#include "space.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/dynamicenum.h"

/// Menu (460 bytes) that shows an error: Error is a label with the message (err), Space a gap (30 with the two-string
/// constructor, 10 with the default one) and Ok a cPopMenuItem button (caption t) that closes the menu. setError and setText
/// are not in the binary.
class cErrorMenu : public cMenu
{
    cNullMenuItem Error;
    cSpaceMenuItem Space;
    cPopMenuItem Ok;

public:
    cErrorMenu(const char *err, const char *t);

    cErrorMenu();

    void setError(const char *);

    void setText(const char *);
};

#endif // UTIL_MENU_MENUITEM_ERROR_H
