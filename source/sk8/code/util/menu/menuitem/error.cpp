// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cErrorMenu: debug menu showing an error message above a button that closes it.

#include "error.h"

/**
  \brief Builds an empty error menu: no message, a 10 pixel gap and an unlabelled pop button.
*/
// 0x830B6B90
cErrorMenu::cErrorMenu()
    : Error(NULL)
    , Space(10)
    , Ok(NULL)
{
    addItem(&Error, -1);
    addItem(&Space, -1);
    addItem(&Ok, -1);
}

/**
  \brief Builds the error menu: the message, a 30 pixel gap and the pop button.
  \param err  The error message.
  \param t    The pop button's caption.
*/
// 0x830A7168
cErrorMenu::cErrorMenu(const char *err, const char *t)
    : Error(err)
    , Space(30)
    , Ok(t)
{
    addItem(&Error, -1);
    addItem(&Space, -1);
    addItem(&Ok, -1);
}
