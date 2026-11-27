// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE menu widget: the on-screen text menus of the ICE editor UI.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETMENU_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Vector4;

} // namespace ICE

class ICEWidgetMenuItem;

// Menu layout in screen pixels, shared by every ICE editor menu (the PDB has these as constants of
// every ICE unit that includes this header: S_CONSTANT in ICESource.obj, data in ICEEditor.obj).
const float ICE_MENU_LINE_HEIGHT = 20.0f;
const float ICE_MENU_LEFT_MARGIN = 10.0f;
const float ICE_MENU_RIGHT_MARGIN = 10.0f;
const float ICE_MENU_TOP_MARGIN = 5.0f;
const float ICE_MENU_BOTTOM_MARGIN = 5.0f;
const float ICE_MENU_SCROLL_BAR_WIDTH = 4.0f;

/// On-screen menu of the ICE editor UI: an optional title over a list of rows of up to 3 text
/// columns, a window of visible rows that scrolls, and a highlight box on the selected row.
class ICEWidgetMenu
{
    const char *mTitle;
    int mNumItems;
    int mNumColumns;
    int mNumVisibleItems;
    int mFirstVisibleItem;
    int mSelectedItemID;
    const ICE::Vector4 *mSelectedBoxColor;
    ICEWidgetMenuItem *mMenuItems;
    float mX;
    float mY;
    float mColumnWidths[3];

public:
    static void *operator new(unsigned int, void *);

    // 0x83942430
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetMenu");
    }

    static void operator delete(void *, void *);

    // 0x83942440
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEWidgetMenu(const char *title, float x, float y, bool selectable, int numberOfItems, int numberOfVisibleItems, int numberOfColumns, float columnWidth0, float columnWidth1, float columnWidth2);

    ~ICEWidgetMenu();

    void Render();

    void SetSelectedItemIndex(int selectedItemID);

    // 0x839474C0
    void MoveUp()
    {
        // Moving up from the first row wraps to the last non-empty one.
        mSelectedItemID = (mSelectedItemID > 0) ? mSelectedItemID - 1 : GetNumNonEmptyItems() - 1;
    }

    // 0x83947510
    void MoveDown()
    {
        // Moving down from the last non-empty row wraps to the first.
        int selectedItemID = mSelectedItemID;
        mSelectedItemID = (selectedItemID < GetNumNonEmptyItems() - 1) ? selectedItemID + 1 : 0;
    }

    // 0x83942448
    int GetSelectedItemIndex()
    {
        return mSelectedItemID;
    }

    // 0x83942450
    void SetSelectedBoxColor(const ICE::Vector4 *color)
    {
        mSelectedBoxColor = color;
    }

    int GetMenuSize();

    void SetValueAt(int lineID, int colNum, const char *value);

    void SetFormattedValueAt(int lineID, int colNum, const char *fmt, ...);

    const char *GetValueAt(int lineID, int colNum);

    // 0x83942458
    void SetScreenPostion(float x, float y)
    {
        mX = x;
        mY = y;
    }

    void SetSubMenuPosition(ICEWidgetMenu *submenu, int lineID);

    // 0x83942468
    float GetX()
    {
        return mX;
    }

    // 0x83942470
    float GetY()
    {
        return mY;
    }

    float GetWidth();

    void ClearMenuContent();

    int GetNumNonEmptyItems();

private:
    // 0x83942478
    float GetColumnWidth(int columnNum)
    {
        return mColumnWidths[columnNum];
    }
};

/// One row of an ICEWidgetMenu: the text of up to 3 columns, 40 characters each.
class ICEWidgetMenuItem
{
    char mEntries[3][40];
    int mNumColumns;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x83942408
    static void *operator new[](unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetMenuItem");
    }

    // 0x83942418
    static void operator delete[](void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    // 0x83942420
    ICEWidgetMenuItem()
    : mNumColumns(0)
    {
    }

    void Init(int colNum);

    const char *GetEntryAtColumn(int colNum);

    void SetEntryAtColumn(int colNum, const char *value);
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETMENU_H
