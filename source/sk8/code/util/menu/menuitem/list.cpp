// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cListMenuItem: menu item showing a title and below it a scrolling list of menu items, with a
/// "List Empty" placeholder while the list has none.

#include "list.h"

#include "render/font/font.h"
#include "util/menu/menusys.h"
#include "xcore/impl/rect.h"

enum
{
    kMaxVisibleItems = 10    // items drawn below the title; the list scrolls to keep the focus among them
};

// 0x830A7E00
cListMenuItemMenu::cListMenuItemMenu()
    : IsEmpty(true)
    , InFocus(false)
    , PlaceHolder(0, "List Empty", 0)
{
    cMenu::addItem(&PlaceHolder, -1);
}

/**
  \brief The focused item of the list; the placeholder while the list does not have the focus.
  \return  The item.
*/
// 0x830A7F78
cMenuItem *cListMenuItemMenu::getFocusItem()
{
    if (!InFocus)
        return &PlaceHolder;

    checkFocus();
    return Items[FocusItem];
}

/**
  \brief Adds an item, replacing the placeholder when the list was empty.
  \param p    The item.
  \param pos  Where to insert it (-1: at the end).
*/
// 0x830A7FF8
void cListMenuItemMenu::addItem(cMenuItem *p, int pos)
{
    if (IsEmpty)
        cMenu::remItem(0);

    cMenu::addItem(p, pos);
    IsEmpty = false;
}

/**
  \brief Removes an item; the placeholder comes back when the list is left empty.
  \param pos  The item's position.
*/
// 0x830A8058
void cListMenuItemMenu::remItem(int pos)
{
    cMenu::remItem(pos);

    // The binary re-adds the placeholder also when the removed item was the placeholder itself
    // (IsEmpty set), so removing from an empty list keeps it as it was.
    if (IsEmpty || NumItems == 0)
    {
        cMenu::addItem(&PlaceHolder, -1);
        IsEmpty = true;
    }
}

/**
  \brief Removes every item and puts the placeholder back.
*/
// 0x830A1730
void cListMenuItemMenu::remAllItems()
{
    cMenu::remAllItems();
    cMenu::addItem(&PlaceHolder, -1);
    IsEmpty = true;
}

// 0x830A1790
tMIR cListMenuItemMenu::onCommand(cMenuItem *item, int arg)
{
    return Item->onCommand(item, arg);
}

// 0x830A17B0
void cListMenuItemMenu::onChange(cMenuItem *item)
{
    Item->onChange(item);
}

// 0x830A80D0
cListMenuItem::cListMenuItem()
    : cMenuItem(-1)
    , Title("List")
{
    ListMenu.Item = this;
    ListMenu.SetPlaceholderCaption("List Empty");
}

/**
  \brief Builds an empty list.
  \param id           The item's ID.
  \param title        The title shown above the list.
  \param placeHolder  The caption shown while the list is empty.
*/
// 0x830A8190
cListMenuItem::cListMenuItem(int id, const char *title, const char *placeHolder)
    : cMenuItem(id)
    , Title(title)
{
    ListMenu.Item = this;
    ListMenu.SetPlaceholderCaption(placeHolder);
}

// 0x830A17D0
void cListMenuItem::zeroValue()
{
    ListMenu.getFocusItem()->zeroValue();
}

// 0x830A8218
void cListMenuItem::addItem(cMenuItem *p, int pos)
{
    ListMenu.addItem(p, pos);
}

// 0x830A8280
void cListMenuItem::remItem(int pos)
{
    ListMenu.remItem(pos);
}

// 0x830A1820
void cListMenuItem::remAllItems()
{
    ListMenu.remAllItems();
}

/**
  \brief Passes the input to the list's focused item; moving past the first or last item hands
         the move on to the parent menu.
  \param inputIndex  The pad input.
  \return            MIR_NextItem/MIR_PrevItem when the focus leaves the list, MIR_Null when it moved
                     inside it, else what the focused item returned.
*/
// 0x830A82F8
#line 106
tMIR cListMenuItem::input(int inputIndex)
{
    XCORE_ASSERT(ListMenu.NumItems > 0);
    ListMenu.checkFocus();

    const int oldFocus = ListMenu.FocusItem;
    const tMIR result = ListMenu.Items[oldFocus]->input(inputIndex);

    if (isLocked())
        return result;

    switch (result)
    {
    case MIR_NextItem:
        ListMenu.nextFocus();
        if (ListMenu.FocusItem <= oldFocus)
        {   // wrapped around past the last item: keep the focus, move on in the parent menu
            ListMenu.setFocus(oldFocus);
            return MIR_NextItem;
        }
        return MIR_Null;

    case MIR_PrevItem:
        ListMenu.prevFocus();
        if (ListMenu.FocusItem >= oldFocus)
        {   // wrapped around past the first item
            ListMenu.setFocus(oldFocus);
            return MIR_PrevItem;
        }
        return MIR_Null;

    default:
        return result;
    }
}

/**
  \brief Sends a command of a list item to the parent menu as a command of this item.
  \param item  The item (unused: the binary passes this list item).
  \param arg   The command's argument (unused: the binary passes the focused position).
  \return      The parent menu's result.
*/
// 0x830A8420
tMIR cListMenuItem::onCommand(cMenuItem *item, int arg)
{
    cMenu &menu = getMenu();
    return menu.onCommand(this, ListMenu.getFocus());
}

/**
  \brief Tells the parent menu about a change of one of the items.
  \param item  The changed item (unused: the binary passes this list item instead).
*/
// 0x830A1880
void cListMenuItem::onChange(cMenuItem *item)
{
    getMenu().onChange(this);
}

/**
  \brief Sizes the title and every active item (into ItemRect): the item is as high as the title
         and the first kMaxVisibleItems items, plus padding.
  \return  The item's size.
*/
// 0x830BDB60
#line 156
xcore::tRect cListMenuItem::preRender()
{
    XCORE_ASSERT(ListMenu.NumItems > 0);
    xcore::tRect size;
    size.X = size.Y = 0.0f;
    size.W = size.H = 0.0f;

    ListMenu.MenuSys = getMenu().getMenuSys();

    size = textPreRender(Title, NULL, NULL);
    size.W += kMenuWidthPad;
    size.H += kMenuWidthPad;

    for (int itemIndex = 0; itemIndex < ListMenu.NumItems; ++itemIndex)
    {
        if (ListMenu.Items[itemIndex]->isActive())
        {
            ItemRect[itemIndex] = ListMenu.Items[itemIndex]->preRender();

            if (itemIndex < kMaxVisibleItems)
                size.H += ItemRect[itemIndex].H;

            // Binary bug, kept: a wider item adds its width to the size instead of replacing it.
            if (ItemRect[itemIndex].W > size.W)
                size.W += ItemRect[itemIndex].W;
        }
        else
        {
            ItemRect[itemIndex] = xcore::tRect(0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    return size;
}

/**
  \brief Draws the box and the title, then up to kMaxVisibleItems active items below it, scrolled
         so that the focused item is among them.
  \param irect  Where to draw the item.
*/
// 0x830BDEE0
void cListMenuItem::render(const xcore::tRect &irect)
{
    xcore::tRect rect = irect;    // rect.Y moves down item by item

    // Only the title's height is used (the binary still measures its width).
    const float titleHeight = textPreRender(Title, NULL, NULL).H;

    const bool isSelected = (getMenu().getFocusItem() == this);
    getMenu().drawBox(rect, isSelected);
    getFont().SetColor(isSelected ? kTextSelectedColor : kTextUnselectedColor);
    getFont().Text(rect.X + kMenuWidthPad, rect.Y + kMenuWidthPad - 1.0f, Title);

    // Scroll: the first item shown moves down until it reaches the focus or the last page.
    int firstItem = 0;
    if (ListMenu.NumItems > kMaxVisibleItems)
    {
        while (firstItem < ListMenu.getFocus() && firstItem < ListMenu.NumItems - kMaxVisibleItems)
            ++firstItem;
    }

    for (int itemIndex = firstItem; itemIndex < ListMenu.NumItems; ++itemIndex)
    {
        if (ListMenu.Items[itemIndex]->isActive() && itemIndex < firstItem + kMaxVisibleItems)
        {
            ItemRect[itemIndex].X = rect.X + 5.0f;
            ItemRect[itemIndex].Y = rect.Y + titleHeight;
            ItemRect[itemIndex].W = rect.W - kMenuWidthPad;
            ListMenu.Items[itemIndex]->render(ItemRect[itemIndex]);
            rect.Y += ItemRect[itemIndex].H;
        }
    }
}

/**
  \brief Takes the focus: the first item when coming from above, the last from below.
  \param whence  Where the focus comes from.
*/
// 0x830A84A8
void cListMenuItem::gainFocus(tMIGainFocus whence)
{
    switch (whence)
    {
    case MIGF_FromAbove:
        ListMenu.setFocus(0);
        break;

    case MIGF_FromBelow:
        ListMenu.setFocus(-1);
        break;

    default:
        break;
    }

    ListMenu.onGainFocus(getMenu().getMenuSys());
}

// 0x830A8558
void cListMenuItem::loseFocus()
{
    ListMenu.onLoseFocus();
}
