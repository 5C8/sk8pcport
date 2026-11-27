// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::MenuItemWidget: the items of the debug menus (a tree of widgets), with the function item and the
/// group item that holds child items.

#ifndef DEBUG_WIDGET_MENUITEMWIDGET_H
#define DEBUG_WIDGET_MENUITEMWIDGET_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include "widget.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "scaffold/singletons/thefileloader.h"
namespace Sk8 {
namespace Debug {

class GroupMenuItemWidget;

/// An item of a debug menu: a widget in its group's list of items (mNextSibling), drawn in the colour of its state.
/// An item owns the items after it in the list: deleting it deletes them too.
class MenuItemWidget : public Widget
{
protected:
    static const int mMaxLabelLength = 40;
    static const int mMaxDescriptionLength = 100;
    GroupMenuItemWidget *mGroup;
    MenuItemWidget *mNextSibling;
    bool mSkipped;

public:
    MenuItemWidget(GroupMenuItemWidget *group, const WidgetSettings *settings);

    virtual ~MenuItemWidget()
    {
        delete mNextSibling;
    }

    virtual void DrawRecursive(int &x, int &y, int &skipCount, MenuItemWidget *selectedMenuItemWidget);

    virtual bool CanBeSelected() const
    {
        return true;
    }

    virtual const char *GetDescription()
    {
        return "";
    }

    void SetIsVisible(bool visible)
    {
        mVisible = visible;
    }

    virtual bool IsGroup()
    {
        return false;
    }

    GroupMenuItemWidget *GetGroup()
    {
        return mGroup;
    }

    bool GetIsVisible() const
    {
        return mVisible;
    }

    int GetWidth() const;

    int GetHeight() const
    {
        return mSettings->mItemHeight;
    }

    static xcore::tRGBA GetSelectedRGBA()
    {
        return xcore::tRGBA(1.0f, 0.75f, 0.0f, 1.0f);
    }

    static xcore::tRGBA GetDeselectedRGBA()
    {
        return xcore::tRGBA(0.85f, 0.85f, 0.85f, 1.0f);
    }

    static xcore::tRGBA GetDisabledRGBA()
    {
        return xcore::tRGBA(0.4f, 0.4f, 0.4f, 1.0f);
    }

    static xcore::tRGBA GetGroupRGBA();

    xcore::tRGBA GetRGBAByState(Widget::State state) const;

    virtual bool GetIsUnfolded() const
    {
        return true;
    }

    virtual void SetIsUnfolded(bool unfolded)
    {
    }

    virtual void SetIsUnfoldedRecursive(bool unfolded)
    {
    }

    MenuItemWidget *GetNextSibling()
    {
        return mNextSibling;
    }

    void SetNextSibling(MenuItemWidget *menuItemWidget)
    {
        mNextSibling = menuItemWidget;
    }

    virtual MenuItemWidget *GetDeepest()
    {
        return this;
    }

    virtual MenuItemWidget *GetNextUp();

    virtual MenuItemWidget *GetNextDown();

    int GetX() const;

    int GetY() const
    {
        return mY;
    }

    bool GetSkipped() const
    {
        return mSkipped;
    }

    void SetSkipped(bool skipped)
    {
        mSkipped = skipped;
    }

protected:
    void BaseDrawRecursive(int &x, int &y, int &skipCount, MenuItemWidget *selectedMenuItemWidget);
};

/// A menu item with a label that runs an action when its function button is pressed (OnFunction).
class FunctionMenuItemWidget : public MenuItemWidget
{
protected:
    char mLabel[40];

public:
    FunctionMenuItemWidget(GroupMenuItemWidget *group, const char *label, const WidgetSettings *settings)
    : MenuItemWidget(group, settings)
    {
        SetLabel(label);
    }

    virtual void Draw(int x, int y, Widget::State state);

    void SetLabel(const char *label)
    {
// The assert passes the line of the original header.
#line 127
        XCORE_ASSERT(int(strlen( label )) < mMaxLabelLength);
        strcpy(mLabel, label);
    }
};

/// A menu item that holds a list of child items (mFirstChild), shown when the group is unfolded; it owns them.
class GroupMenuItemWidget : public MenuItemWidget
{
    char mLabel[40];
    bool mUnfolded;
    MenuItemWidget *mFirstChild;

public:
    GroupMenuItemWidget(GroupMenuItemWidget *group, const char *label, const WidgetSettings *settings)
    : MenuItemWidget(group, settings),
      mUnfolded(true),
      mFirstChild(NULL)
    {
        SetLabel(label);
    }

    virtual ~GroupMenuItemWidget()
    {
        delete mFirstChild;
    }

    virtual MenuItemWidget *GetNextDown();

    virtual bool IsGroup()
    {
        return true;
    }

    virtual void Draw(int x, int y, Widget::State state);

    virtual void DrawRecursive(int &x, int &y, int &skipCount, MenuItemWidget *selectedMenuItemWidget);

    virtual void OnFunction(IWidgetContext *context, int functionIndex);

    virtual void OnEdit(IWidgetContext *context, float dT, float amount);

    virtual bool GetIsUnfolded() const
    {
        return mVisible && mUnfolded;
    }

    virtual void SetIsUnfolded(bool unfolded)
    {
        mUnfolded = unfolded;
    }

    virtual void SetIsUnfoldedRecursiveUp(bool unfolded);

    virtual void SetIsUnfoldedRecursiveDown(bool unfolded);

    virtual char *GetFunctionName(const IWidgetContext *context, int functionIndex, char *name);

    virtual const char *GetDescription()
    {
        return "Click to open / close";
    }

    const char *GetLabel();

    void DeleteChildren()
    {
        delete mFirstChild;
        mFirstChild = NULL;
    }

    void AddChildToEnd(MenuItemWidget *child);

    MenuItemWidget *GetChild(int index);

    virtual MenuItemWidget *GetDeepest();

    void SetLabel(const char *label)
    {
// The assert passes the line of the original header.
#line 107
        XCORE_ASSERT(int(strlen( label )) < mMaxLabelLength);
        strcpy(mLabel, label);
    }
};

extern WidgetSettings defaultWidgetSettings;

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_WIDGET_MENUITEMWIDGET_H
