// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMenuItem: base class of the debug menu items: flags, the common keys, the pad accessors and the
/// left/centre/right text layout most items are drawn with.

#include "menuitem.h"

#include "render/font/font.h"
#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/impl/rect.h"

// The item box and text colours, focused (selected) and not.
const xcore::tRGBA cMenuItem::kBoxSelectedColor(0.8f, 0.8f, 0.8f, 0.8f);
const xcore::tRGBA cMenuItem::kBoxUnselectedColor(0.3f, 0.3f, 0.3f, 0.8f);

const xcore::tRGBA cMenuItem::kTextSelectedColor(0.3f, 0.3f, 0.4f, 1.0f);
const xcore::tRGBA cMenuItem::kTextUnselectedColor(0.8f, 0.8f, 0.8f, 1.0f);

// Layout: padding around an item's texts, the gaps between texts and items, the narrowest menu.
const float cMenuItem::kMenuWidthPad = 10.0f;
const float cMenuItem::kMenuItemGapX = 10.0f;
const float cMenuItem::kMenuItemGapY = 5.0f;
const float cMenuItem::kMinMenuWidth = 100.0f;

// 0x830A1908
cMenuItem::cMenuItem(int id)
    : Flags(MIF_ACTIVE)
    , ID(id)
    , Arg(NULL)
{
}

// 0x830A1958
cMenuItem::~cMenuItem()
{
}

/**
  \brief The keys every item handles: up/down move the focus, cancel leaves the menu system, back
         pops the menu.
  \param inputIndex  The pad input.
  \return            What the menu should do.
*/
// 0x830A85D8
tMIR cMenuItem::input(int inputIndex)
{
    switch (getKey(inputIndex))
    {
    case kMenuKeyBack:
        return MIR_PopMenu;

    case kMenuKeyCancel:
        return MIR_ExitMenu;

    case kMenuKeyUp:
        return MIR_PrevItem;

    case kMenuKeyDown:
        return MIR_NextItem;

    default:
        return MIR_Null;
    }
}

/**
  \brief Whether the item can take the focus: only when active and not locked.
  \return  1 if it can, else 0.
*/
// 0x830A8670
int cMenuItem::canHaveFocus()
{
    if (isActive() && !isLocked())
        return 1;

    return 0;
}

// 0x830A1970
void cMenuItem::gainFocus(tMIGainFocus whence)
{
}

// 0x830A1978
void cMenuItem::loseFocus()
{
}

// 0x830A1980
int cMenuItem::isActive()
{
    return Flags & MIF_ACTIVE;
}

// 0x830A1990
void cMenuItem::activate(int active)
{
    if (active)
        Flags |= MIF_ACTIVE;
    else
        Flags &= ~MIF_ACTIVE;
}

// 0x830A19C0
int cMenuItem::isLocked()
{
    return Flags & MIF_LOCKED;
}

// 0x830A19D0
void cMenuItem::lock(int iLock)
{
    if (iLock)
        Flags |= MIF_LOCKED;
    else
        Flags &= ~MIF_LOCKED;
}

// 0x830A1A00
int cMenuItem::isReadOnly()
{
    return Flags & MIF_READONLY;
}

// 0x830A1A10
void cMenuItem::readOnly(int iReadOnly)
{
    if (iReadOnly)
        Flags |= MIF_READONLY;
    else
        Flags &= ~MIF_READONLY;
}

// 0x830A1A40
tMenuKeys cMenuItem::getKey(int inputIndex)
{
    return Menu->getMenuSys()->getKey(inputIndex);
}

// 0x830A1A58
float cMenuItem::getLeft(int inputIndex)
{
    return Menu->getMenuSys()->getLeft(inputIndex);
}

// 0x830A1A68
float cMenuItem::getRight(int inputIndex)
{
    return Menu->getMenuSys()->getRight(inputIndex);
}

// 0x830A1A78
float cMenuItem::getUp(int inputIndex)
{
    return Menu->getMenuSys()->getUp(inputIndex);
}

// 0x830A1A88
float cMenuItem::getDown(int inputIndex)
{
    return Menu->getMenuSys()->getDown(inputIndex);
}

// 0x830A1A98
bool cMenuItem::getLeftShift(int inputIndex)
{
    return Menu->getMenuSys()->getLeftShift(inputIndex);
}

// 0x830A1AA8
bool cMenuItem::getRightShift(int inputIndex)
{
    return Menu->getMenuSys()->getRightShift(inputIndex);
}

/**
  \brief The size of an item showing up to three texts (left, centred, right) on one line: a font
         height plus padding high; the texts plus a gap between each two, plus padding, wide, at
         least kMinMenuWidth. With all three the left and right parts are as wide as the wider of
         them, so the centre text stays centred.
  \param left    The left text, or NULL.
  \param center  The centred text, or NULL.
  \param right   The right text, or NULL.
  \return        The size (X and Y 0).
*/
// 0x830B8480
xcore::tRect cMenuItem::textPreRender(const char *left, const char *center, const char *right)
{
    xcore::tRect size;
    size.X = size.Y = 0.0f;
    size.H = getFont().GetMaxCharHeight();

    if (left != NULL && center != NULL && right != NULL)
    {
        const float sideWidth = rw::math::Max(getFont().TextExtent(left), getFont().TextExtent(right));
        size.W = sideWidth * 2.0f + getFont().TextExtent(center) + 2.0f * kMenuItemGapX;
    }
    else
    {
        const float leftWidth = (left != NULL) ? getFont().TextExtent(left) : 0.0f;
        const float centerWidth = (center != NULL) ? getFont().TextExtent(center) : 0.0f;
        const float rightWidth = (right != NULL) ? getFont().TextExtent(right) : 0.0f;

        size.W = rightWidth + centerWidth + leftWidth;
        // Two of the texts: one gap between them.
        if ((left != NULL && center != NULL) || (left != NULL && right != NULL) || (center != NULL && right != NULL))
            size.W = rightWidth + centerWidth + leftWidth + kMenuItemGapX;
    }

    size.H += kMenuWidthPad;
    size.W = rw::math::Max(size.W, kMinMenuWidth) + 2.0f * kMenuWidthPad;

    return size;
}

/**
  \brief Draws the item box and up to three texts in it: left aligned, centred and right aligned,
         each centred vertically.
  \param rect     The item's rectangle.
  \param left     The left text, or NULL.
  \param center   The centred text, or NULL.
  \param right    The right text, or NULL.
  \param boxClr   The box colour.
  \param textClr  The text colour.
*/
// 0x830BE388
void cMenuItem::textRender(const xcore::tRect &rect, const char *left, const char *center, const char *right, const xcore::tRGBA &boxClr, const xcore::tRGBA &textClr)
{
    xcore::tRect boxRect = rect;
    boxRect.X -= 2.5f;
    boxRect.H -= 5.0f;
    getMenu().drawBox(boxRect, boxClr);

    xcore::tRect extent(0.0f, 0.0f, 0.0f, 0.0f);
    getFont().SetColor(textClr);

    if (left != NULL)
    {
        getFont().TextExtent(left, &extent);
        getFont().Text(rect.X + kMenuItemGapX, (rect.H - extent.H) * 0.5f + rect.Y - 2.0f, left);
    }

    if (center != NULL)
    {
        getFont().TextExtent(center, &extent);
        getFont().Text((rect.W - extent.W) * 0.5f + rect.X, (rect.H - extent.H) * 0.5f + rect.Y - 2.0f, center);
    }

    if (right != NULL)
    {
        getFont().TextExtent(right, &extent);
        getFont().Text(rect.W - extent.W + rect.X - kMenuItemGapX, (rect.H - extent.H) * 0.5f + rect.Y - 2.0f, right);
    }
}

/**
  \brief Draws the item box and texts in the focused colours when the item has its menu's focus or
         forceSelectedStyle is set, else in the unfocused ones.
  \param rect                Where to draw the item.
  \param left                The left text, or NULL.
  \param center              The centred text, or NULL.
  \param right               The right text, or NULL.
  \param forceSelectedStyle  Draw in the focused colours regardless.
*/
// 0x830BE7B8
void cMenuItem::textRender(const xcore::tRect &rect, const char *left, const char *center, const char *right, bool forceSelectedStyle)
{
    const xcore::tRGBA *boxColor;
    const xcore::tRGBA *textColor;
    if (this == getMenu().getFocusItem() || forceSelectedStyle)
    {
        textColor = &kTextSelectedColor;
        boxColor = &kBoxSelectedColor;
    }
    else
    {
        textColor = &kTextUnselectedColor;
        boxColor = &kBoxUnselectedColor;
    }
    textRender(rect, left, center, right, *boxColor, *textColor);
}
