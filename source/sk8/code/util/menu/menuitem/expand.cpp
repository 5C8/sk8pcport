// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cExpandMenuItem: menu item holding a menu of its own, a title item that expands into its items
/// while it has the focus.

#include "expand.h"

enum
{
    kExpandIndent = 20    // pixels the expanded items are indented by (the title is not)
};

// #line: remItem, input and preRender sit on their PDB lines (their asserts pass __LINE__ 44, 71, 118).

// 0x830A1380
tMIR cExpandMenuItemMenu::onCommand(cMenuItem *item, int arg)
{
    return Item->onCommand(item, arg);
}

// 0x830A13A0
void cExpandMenuItemMenu::onChange(cMenuItem *item)
{
    Item->onChange(item);
}

// 0x830A72A8
cExpandMenuItem::cExpandMenuItem()
    : cMenuItem(-1)
    , Title(NULL)
{
    ExpandMenu.Item = this;
}

/**
  \brief Builds the item with its title item as the first item of its menu.
  \param id     The item's ID.
  \param title  The title item (none if NULL).
*/
// 0x830A7378
cExpandMenuItem::cExpandMenuItem(int id, cMenuItem *title)
    : cMenuItem(id)
    , Title(title)
{
    ExpandMenu.Item = this;

    if (Title != NULL)
        ExpandMenu.addItem(Title, -1);
}

// 0x830A1450
void cExpandMenuItem::zeroValue()
{
    ExpandMenu.getFocusItem()->zeroValue();
}

// 0x830A14A0
void cExpandMenuItem::addItem(cMenuItem *p, int pos)
{
    ExpandMenu.addItem(p, pos);
}

/**
  \brief Removes an item other than the title.
  \param pos  The item's position in the menu.
*/
// 0x830A7428
#line 42
void cExpandMenuItem::remItem(int pos)
{
    XCORE_ASSERT(ExpandMenu.Items[pos] != Title);
    ExpandMenu.remItem(pos);
}

/**
  \brief Removes every item but the title.
*/
// 0x830A14B0
void cExpandMenuItem::remAllItems()
{
    ExpandMenu.remAllItems();

    if (Title != NULL)
        ExpandMenu.addItem(Title, -1);
}

/**
  \brief Replaces the title item: removes the old one and puts the new one first.
  \param title  The new title item.
*/
// 0x830A74B8
void cExpandMenuItem::setTitle(cMenuItem *title)
{
    for (int itemIndex = 0; itemIndex < ExpandMenu.NumItems; ++itemIndex)
    {
        if (ExpandMenu.Items[itemIndex] == Title)
        {
            ExpandMenu.remItem(itemIndex);
            break;
        }
    }

    Title = title;
    ExpandMenu.addItem(title, 0);
}

/**
  \brief Passes the input to the focused item; moving past the first or last item hands the move
         on to the parent menu.
  \param inputIndex  The pad input.
  \return            MIR_NextItem/MIR_PrevItem when the focus leaves the item, MIR_Null when it moved
                     inside it, else what the focused item returned.
*/
// 0x830A7568
#line 69
tMIR cExpandMenuItem::input(int inputIndex)
{
    XCORE_ASSERT(ExpandMenu.NumItems > 0);
    ExpandMenu.checkFocus();

    const int oldFocus = ExpandMenu.FocusItem;
    const tMIR result = ExpandMenu.Items[oldFocus]->input(inputIndex);

    if (isLocked())
        return result;

    switch (result)
    {
    case MIR_NextItem:
        ExpandMenu.nextFocus();
        if (ExpandMenu.FocusItem <= oldFocus)
        {   // wrapped around past the last item: keep the focus, move on in the parent menu
            ExpandMenu.setFocus(oldFocus);
            return MIR_NextItem;
        }
        return MIR_Null;

    case MIR_PrevItem:
        ExpandMenu.prevFocus();
        if (ExpandMenu.FocusItem >= oldFocus)
        {   // wrapped around past the first item
            ExpandMenu.setFocus(oldFocus);
            return MIR_PrevItem;
        }
        return MIR_Null;

    default:
        return result;
    }
}

// 0x830A14E8
tMIR cExpandMenuItem::onCommand(cMenuItem *item, int arg)
{
    return getMenu().onCommand(item, arg);
}

/**
  \brief Tells the parent menu about a change of one of the items.
  \param item  The changed item (unused: the binary passes this expand item instead).
*/
// 0x830A1568
void cExpandMenuItem::onChange(cMenuItem *item)
{
    getMenu().onChange(this);
}

/**
  \brief Sizes every active item (into ItemRect); the item is as wide as the widest of them (plus
         the indent) and as high as the title, or as all of them while the item has the focus.
  \return  The item's size.
*/
// 0x830A7690
#line 116
xcore::tRect cExpandMenuItem::preRender()
{
    XCORE_ASSERT(ExpandMenu.NumItems > 0);
    xcore::tRect size;
    size.X = size.Y = 0.0f;
    size.W = size.H = 0.0f;

    ExpandMenu.MenuSys = getMenu().getMenuSys();

    for (int itemIndex = 0; itemIndex < ExpandMenu.NumItems; ++itemIndex)
    {
        if (ExpandMenu.Items[itemIndex]->isActive())
        {
            ItemRect[itemIndex] = ExpandMenu.Items[itemIndex]->preRender();

            if (this == getMenu().getFocusItem() || ExpandMenu.Items[itemIndex] == Title)
                size.H += ItemRect[itemIndex].H;

            const float width = ItemRect[itemIndex].W + (ExpandMenu.Items[itemIndex] == Title ? 0 : kExpandIndent);
            if (width > size.W)
                size.W = width;
        }
        else
        {
            ItemRect[itemIndex] = xcore::tRect(0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    return size;
}

/**
  \brief Draws the title, and below it the indented items while the item has the focus.
  \param irect  Where to draw the item.
*/
// 0x830A7900
void cExpandMenuItem::render(const xcore::tRect &irect)
{
    xcore::tRect rect = irect;    // rect.Y moves down item by item

    for (int itemIndex = 0; itemIndex < ExpandMenu.NumItems; ++itemIndex)
    {
        if (ExpandMenu.Items[itemIndex]->isActive()
            && (this == getMenu().getFocusItem() || ExpandMenu.Items[itemIndex] == Title))
        {
            const int indent = ExpandMenu.Items[itemIndex] == Title ? 0 : kExpandIndent;

            ItemRect[itemIndex].Y = rect.Y;
            ItemRect[itemIndex].X = rect.X + indent;
            ItemRect[itemIndex].W = rect.W - indent;
            ExpandMenu.Items[itemIndex]->render(ItemRect[itemIndex]);
            rect.Y += ItemRect[itemIndex].H;
        }
    }
}

/**
  \brief Takes the focus: the first item when coming from above, the last from below.
  \param whence  Where the focus comes from.
*/
// 0x830A7AB8
void cExpandMenuItem::gainFocus(tMIGainFocus whence)
{
    switch (whence)
    {
    case MIGF_FromAbove:
        ExpandMenu.setFocus(0);
        break;

    case MIGF_FromBelow:
        ExpandMenu.setFocus(-1);
        break;

    default:
        break;
    }

    ExpandMenu.onGainFocus(getMenu().getMenuSys());
}

// 0x830A7B68
void cExpandMenuItem::loseFocus()
{
    ExpandMenu.onLoseFocus();
}
