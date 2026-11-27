// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The debug menu items: navigation through the item tree, drawing, and the group item (fold, children).

#include "menuitemwidget.h"

#include "widgetrenderer.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace Debug {

/// Items are drawn only while their row starts above this line (screen pixels).
enum { kMenuBottomY = 630 };

/// The settings every debug menu uses unless it passes its own.
WidgetSettings defaultWidgetSettings;

/**
  \brief A visible item at the end of group's list.
  \param group     The group the item belongs to, or NULL for a root item.
  \param settings  Layout settings.
*/
// 0x82A1FAF8
MenuItemWidget::MenuItemWidget(GroupMenuItemWidget *group, const WidgetSettings *settings)
    : Widget(settings), mGroup(group), mNextSibling(NULL), mSkipped(false)
{
    if (group != NULL)
        group->AddChildToEnd(this);
}

/**
  \brief The item above this one in the drawn menu: the deepest shown item of the previous sibling, or the group
         itself when this is its first child.
  \return  That item, or NULL at the top (a root group is not drawn).
*/
// 0x82A1FB88
MenuItemWidget *MenuItemWidget::GetNextUp()
{
    GroupMenuItemWidget *group = mGroup;
    if (group == NULL)
        return NULL;

    MenuItemWidget *previous = group->GetChild(0);
    if (previous == this)
    {
        if (!group->GetIsVisible() || group->GetGroup() == NULL)
            return NULL;
        return group;
    }

    while (previous->mNextSibling != this)
        previous = previous->mNextSibling;

    // Skip hidden items and the root group.
    MenuItemWidget *item = previous->GetDeepest();
    while (!item->GetIsVisible() || item->GetGroup() == NULL)
        item = item->GetNextUp();
    return item;
}

/**
  \brief The item below this one: the next visible sibling, else the next visible sibling of the nearest
         enclosing group that has one.
  \return  That item, or NULL at the bottom.
*/
// 0x82A19CD0
MenuItemWidget *MenuItemWidget::GetNextDown()
{
    for (MenuItemWidget *sibling = mNextSibling; sibling != NULL; sibling = sibling->mNextSibling)
    {
        if (sibling->mVisible)
            return sibling;
    }

    for (GroupMenuItemWidget *group = mGroup; group != NULL; group = group->mGroup)
    {
        if (group->GetNextSibling() != NULL && group->GetNextSibling()->GetIsVisible())
            return group->GetNextSibling();
    }
    return NULL;
}

/**
  \brief The colour an item is drawn in.
  \param state  The item's state.
  \return       Orange when selected, light grey normally, dark grey when disabled.
*/
// 0x82A1FC60
xcore::tRGBA MenuItemWidget::GetRGBAByState(Widget::State state) const
{
    switch (state)
    {
    case DESELECTED:
        return GetDeselectedRGBA();
    case SELECTED:
        return GetSelectedRGBA();
    default:
        return GetDisabledRGBA();
    }
}

/**
  \brief Draws the item (BaseDrawRecursive); groups also draw their children.
*/
// 0x82A1FD00
void MenuItemWidget::DrawRecursive(int &x, int &y, int &skipCount, MenuItemWidget *selectedMenuItemWidget)
{
    BaseDrawRecursive(x, y, skipCount, selectedMenuItemWidget);
}

/**
  \brief Draws a shown item at (x, y) unless it is one of the skipCount items scrolled off the top, records where it
         was placed and moves y down one row (skipped items take no row).
  \param x                       Column of the item.
  \param y                       Row of the item; advanced past it.
  \param skipCount               Items still to skip; decremented for a skipped item.
  \param selectedMenuItemWidget  The selected item, drawn as SELECTED.
*/
// 0x82A19D58
void MenuItemWidget::BaseDrawRecursive(int &x, int &y, int &skipCount, MenuItemWidget *selectedMenuItemWidget)
{
    // The root group (no group of its own) is not drawn.
    if (!mVisible || mGroup == NULL)
        return;

    if (skipCount == 0)
    {
        if (y < kMenuBottomY)
            Draw(x, y, selectedMenuItemWidget == this ? SELECTED : DESELECTED);
        mSkipped = false;
    }
    else
    {
        mSkipped = true;
    }
    mX = x;
    mY = y;

    if (skipCount > 0)
        --skipCount;
    else
        y += mSettings->mItemHeight;
}

/**
  \brief Moves down to the first child when the group is unfolded, else as any item.
*/
// 0x82A19E50
MenuItemWidget *GroupMenuItemWidget::GetNextDown()
{
    if (mUnfolded && mFirstChild != NULL)
        return mFirstChild;
    return MenuItemWidget::GetNextDown();
}

/**
  \brief Names the group's only function (fold or unfold).
  \param context        Unused.
  \param functionIndex  Function button index; only 0 has a function.
  \param name           Receives the name.
  \return               name, or NULL for other buttons.
*/
// 0x82A19E80
char *GroupMenuItemWidget::GetFunctionName(const IWidgetContext *context, int functionIndex, char *name)
{
    if (functionIndex != 0)
        return NULL;

    if (mUnfolded)
        strcpy(name, "Close group");
    else
        strcpy(name, "Open group");
    return name;
}

/**
  \brief Draws the group's row, then its children indented when it is unfolded and shown.
*/
// 0x82A19F20
void GroupMenuItemWidget::DrawRecursive(int &x, int &y, int &skipCount, MenuItemWidget *selectedMenuItemWidget)
{
    const int groupX = x;

    BaseDrawRecursive(x, y, skipCount, selectedMenuItemWidget);
    x += mSettings->mIndent;
    if (mUnfolded && mVisible)
    {
        for (MenuItemWidget *child = mFirstChild; child != NULL; child = child->GetNextSibling())
            child->DrawRecursive(x, y, skipCount, selectedMenuItemWidget);
    }
    x = groupX;
}

/**
  \brief Folds or unfolds this group and every group above it.
*/
// 0x82A19FE8
void GroupMenuItemWidget::SetIsUnfoldedRecursiveUp(bool unfolded)
{
    SetIsUnfolded(unfolded);
    if (mGroup != NULL)
        mGroup->SetIsUnfoldedRecursiveUp(unfolded);
}

/**
  \brief Folds or unfolds this group and passes the state on to its children.
*/
// 0x82A1A070
void GroupMenuItemWidget::SetIsUnfoldedRecursiveDown(bool unfolded)
{
    SetIsUnfolded(unfolded);
    for (MenuItemWidget *child = mFirstChild; child != NULL; child = child->GetNextSibling())
        child->SetIsUnfoldedRecursive(unfolded);
}

/**
  \brief Appends child to the group's list of items.
*/
// 0x82A1A108
void GroupMenuItemWidget::AddChildToEnd(MenuItemWidget *child)
{
    if (mFirstChild == NULL)
    {
        mFirstChild = child;
        return;
    }

    for (MenuItemWidget *item = mFirstChild; item != NULL; item = item->GetNextSibling())
    {
        if (item->GetNextSibling() == NULL)
        {
            item->SetNextSibling(child);
            return;
        }
    }
}

/**
  \brief The group's child at index (asserts that it exists).
*/
// 0x82A1A150
MenuItemWidget *GroupMenuItemWidget::GetChild(int index)
{
    MenuItemWidget *child = mFirstChild;
    for (int i = 0; i < index; ++i)
    {
        child = child->GetNextSibling();
// The assert passes the line of the original source.
#line 234
        XCORE_ASSERT_MSG(child != NULL, "Error: Trying to index a child which doesn't exist");
    }
    return child;
}

/**
  \brief The bottom item of the group as drawn: the deepest item of its last child when unfolded, else the group.
*/
// 0x82A1A1D0
MenuItemWidget *GroupMenuItemWidget::GetDeepest()
{
    if (!GetIsUnfolded())
        return this;

    MenuItemWidget *last = mFirstChild;
    if (last == NULL)
        return this;
    while (last->GetNextSibling() != NULL)
        last = last->GetNextSibling();
    return last->GetDeepest();
}

/**
  \brief Draws the group's row: a bar in the state's colour under "[+] label" ("[-]" when unfolded) in black.
*/
// 0x82A306C8
void GroupMenuItemWidget::Draw(int x, int y, Widget::State state)
{
    xcore::tRGBA rgba(1.0f, 1.0f, 1.0f, 1.0f);
    rgba = GetRGBAByState(state);

    char printText[48];
    sprintf(printText, "[%c] %s", mUnfolded ? '-' : '+', mLabel);

    // The bar runs from 12 pixels above the text baseline to 3 below it, out to the line end.
    WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2((float)x, (float)y - 12.0f),
                                  rw::math::vpu::Vector2((float)mSettings->mLineEnd, (float)y + 3.0f), rgba);
    WidgetRenderer::DrawText2D(x, y, xcore::tRGBA::kBlack, printText);
}

/**
  \brief Function 0 folds or unfolds the group.
*/
// 0x82A1A290
void GroupMenuItemWidget::OnFunction(IWidgetContext *context, int functionIndex)
{
    if (functionIndex == 0)
        mUnfolded = !mUnfolded;
}

/**
  \brief Left on the stick folds the group, right unfolds it (default settings' digital dead zone).
*/
// 0x82A1A2B8
void GroupMenuItemWidget::OnEdit(IWidgetContext *context, float dT, float amount)
{
    if (amount < -defaultWidgetSettings.mDigitalXDeadZone)
        mUnfolded = false;
    else if (amount > defaultWidgetSettings.mDigitalXDeadZone)
        mUnfolded = true;
}

/**
  \brief Draws the item's label in the state's colour (the label is passed as the format string).
*/
// 0x82A308A0
void FunctionMenuItemWidget::Draw(int x, int y, Widget::State state)
{
    const xcore::tRGBA rgba = GetRGBAByState(state);
    WidgetRenderer::DrawText2D(x, y, rgba, mLabel);
}

} // namespace Debug
} // namespace Sk8
