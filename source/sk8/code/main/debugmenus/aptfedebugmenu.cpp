// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AptFEDebugMenu: the Apt front end debug menu (a title and the front end debug submenu).

#include "aptfedebugmenu.h"

namespace Sk8 {

/// \brief Builds the menu: title, spacer and the entry that opens the front end debug menu.
// 0x82BECF00
AptFEDebugMenu::AptFEDebugMenu()
    : mTitleItem("APT FE Menu"), mSpaceItem(40), mFEDebugItem(&mFEDebugMenu, "FE Debug Menu")
{
    addItem(&mTitleItem, -1);  // -1: append
    addItem(&mSpaceItem, -1);
    addItem(&mFEDebugItem, -1);
}
// 0x82BECFD0
AptFEDebugMenu::~AptFEDebugMenu()
{
}

} // namespace Sk8
