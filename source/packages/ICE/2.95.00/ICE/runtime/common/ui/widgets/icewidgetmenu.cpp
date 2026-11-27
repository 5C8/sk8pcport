// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE menu widget: the scrolling, multi-column text menus of the ICE editor.

#include "icewidgetmenu.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/icemath.h"  // ICE::Poly

#include <stdarg.h>
#include <stdio.h>

/// Maximum number of text columns of a menu row.
enum { kMaxMenuColumns = 3 };

/**
  \brief Sets the row's number of columns (limited to 0..3) and empties them.
  \param colNum  Number of columns.
*/
// 0x83945648
void ICEWidgetMenuItem::Init(int colNum)
{
    mNumColumns = ICE::Clamp(colNum, 0, kMaxMenuColumns);
    for (int column = 0; column < mNumColumns; ++column)
        ICE::StrCpy(mEntries[column], "");
}

/**
  \brief Text of one column of the row.
  \param colNum  Column index.
  \return        The column's text, or an error text for an invalid column.
*/
// 0x839456C8
const char *ICEWidgetMenuItem::GetEntryAtColumn(int colNum)
{
    if (colNum >= mNumColumns || colNum < 0)
        return "<invalid column ID!>";
    return mEntries[colNum];
}

/**
  \brief Sets the text of one column of the row (truncated to 39 characters); an invalid column is
         ignored.
  \param colNum  Column index.
  \param value   New text.
*/
// 0x83945700
void ICEWidgetMenuItem::SetEntryAtColumn(int colNum, const char *value)
{
    if (colNum < mNumColumns && colNum >= 0)
    {
        char *entry = mEntries[colNum];
        strncpy(entry, value, sizeof(mEntries[0]) - 1);
        entry[sizeof(mEntries[0]) - 1] = 0;
    }
}

/**
  \brief Creates a menu with empty rows.
  \param title                 Title shown above the rows ("" for none).
  \param x                     When positive, the menu is centred horizontally on x.
  \param y                     When positive, the menu (with its title) ends at y.
  \param selectable            true to show a selection, starting at the first row.
  \param numberOfItems         Number of rows.
  \param numberOfVisibleItems  Number of rows shown at once (the rest scroll).
  \param numberOfColumns       Number of text columns (limited to 1..3).
  \param columnWidth0          Width of the first column.
  \param columnWidth1          Width of the second column.
  \param columnWidth2          Width of the third column.
*/
// 0x83945768
ICEWidgetMenu::ICEWidgetMenu(const char *title, float x, float y, bool selectable, int numberOfItems, int numberOfVisibleItems, int numberOfColumns, float columnWidth0, float columnWidth1, float columnWidth2)
{
    mX = x;
    mY = y;
    mTitle = title;
    mNumVisibleItems = numberOfVisibleItems;
    mNumItems = numberOfItems;
    mNumColumns = numberOfColumns;

    if (x > 0.0f)
        mX = x - (columnWidth0 + columnWidth1 + columnWidth2) * 0.5f;
    if (y > 0.0f)
    {
        mY = y - numberOfVisibleItems * ICE_MENU_LINE_HEIGHT;
        if (*title != '\0')
            mY -= ICE_MENU_LINE_HEIGHT;
    }

    mNumColumns = ICE::Clamp(numberOfColumns, 1, kMaxMenuColumns);
    if (selectable)
        mSelectedItemID = 0;
    else
        mSelectedItemID = -1;
    mFirstVisibleItem = 0;
    mSelectedBoxColor = &Green;

    mMenuItems = new ICEWidgetMenuItem[mNumItems];
    if (mMenuItems != NULL)
    {
        for (int item = 0; item < mNumItems; ++item)
            mMenuItems[item].Init(mNumColumns);
    }

    mColumnWidths[0] = columnWidth0;
    mColumnWidths[1] = columnWidth1;
    mColumnWidths[2] = columnWidth2;
}

/**
  \brief Frees the rows.
*/
// 0x83945920
ICEWidgetMenu::~ICEWidgetMenu()
{
    delete[] mMenuItems;
}

/**
  \brief Draws the menu: a translucent background, the title bar, the selection box and a scroll bar
         when not every row fits, then the title and the visible rows' text column by column.
*/
// 0x83949778
void ICEWidgetMenu::Render()
{
    int numItems = GetNumNonEmptyItems();
    if (numItems == 0)
        return;

    ICE::Poly poly;

    int numVisible = numItems;
    if (mNumVisibleItems <= numItems)
        numVisible = mNumVisibleItems;
    int titleLines = (*mTitle != '\0') ? 1 : 0;

    // Room for the scroll bar right of the columns.
    float scrollBarSpace = 0.0f;
    if (numVisible < numItems)
        scrollBarSpace = ICE_MENU_SCROLL_BAR_WIDTH + 2.0f;

    // Background.
    poly.Vertices[0].x = poly.Vertices[3].x = mX;
    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 8.0f;
    poly.Vertices[1].x = poly.Vertices[2].x = GetWidth() + mX + scrollBarSpace;
    poly.Vertices[0].y = poly.Vertices[1].y = mY;
    // The rows plus the top and bottom margins.
    poly.Vertices[2].y = poly.Vertices[3].y =
        (titleLines + numVisible) * ICE_MENU_LINE_HEIGHT + mY + 2.0f * ICE_MENU_TOP_MARGIN;
    TheICERenderer->RenderPoly(&poly, &BlackAlpha, &BlackAlpha, ICE::eAlpha, NULL);

    if (mSelectedItemID >= 0)
    {
        // Scroll the visible window to the selected row.
        int selectedItemID = mSelectedItemID;
        if (selectedItemID >= mFirstVisibleItem + numVisible)
            mFirstVisibleItem = selectedItemID - numVisible + 1;
        else if (selectedItemID < mFirstVisibleItem)
            mFirstVisibleItem = selectedItemID;

        // Title bar.
        if (titleLines > 0)
        {
            poly.Vertices[0].x = poly.Vertices[3].x = mX + ICE_MENU_TOP_MARGIN;
            poly.Vertices[1].x = poly.Vertices[2].x = GetWidth() + mX - ICE_MENU_TOP_MARGIN;
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
            poly.Vertices[0].y = poly.Vertices[1].y = mY;
            poly.Vertices[2].y = poly.Vertices[3].y = mY + ICE_MENU_LINE_HEIGHT;
            TheICERenderer->RenderPoly(&poly, &White, &White, ICE::eSolid, NULL);
        }

        // Selection box.
        int selectedLine = mSelectedItemID - mFirstVisibleItem + titleLines;
        poly.Vertices[0].x = poly.Vertices[3].x = mX + ICE_MENU_TOP_MARGIN;
        poly.Vertices[1].x = poly.Vertices[2].x = GetWidth() + mX - ICE_MENU_TOP_MARGIN;
        poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
        poly.Vertices[0].y = poly.Vertices[1].y = selectedLine * ICE_MENU_LINE_HEIGHT + mY + ICE_MENU_TOP_MARGIN;
        poly.Vertices[2].y = poly.Vertices[3].y = (selectedLine + 1) * ICE_MENU_LINE_HEIGHT + mY + ICE_MENU_TOP_MARGIN;
        TheICERenderer->RenderPoly(&poly, mSelectedBoxColor, mSelectedBoxColor, ICE::eSolid, NULL);

        // Scroll bar: a frame over the height of the visible rows, and a thumb at the visible
        // window's place in all rows.
        if (numVisible < numItems)
        {
            float barX = GetWidth() + mX;
            float listHeight = numVisible * ICE_MENU_LINE_HEIGHT;
            float listTop = titleLines * ICE_MENU_LINE_HEIGHT + mY + ICE_MENU_TOP_MARGIN;
            float thumbTop = mFirstVisibleItem / (float)numItems * listHeight;
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
            poly.Vertices[1].x = poly.Vertices[2].x = barX + ICE_MENU_SCROLL_BAR_WIDTH + 2.0f;
            poly.Vertices[0].x = poly.Vertices[3].x = barX - 2.0f;
            poly.Vertices[0].y = poly.Vertices[1].y = listTop - 2.0f;
            poly.Vertices[2].y = poly.Vertices[3].y = listHeight + listTop + 2.0f;
            TheICERenderer->RenderPoly(&poly, &BlackAlpha, &BlackAlpha, ICE::eAlpha, NULL);

            poly.Vertices[1].x = poly.Vertices[2].x = barX + ICE_MENU_SCROLL_BAR_WIDTH;
            poly.Vertices[0].y = poly.Vertices[1].y = thumbTop + listTop;
            poly.Vertices[0].x = poly.Vertices[3].x = barX;
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 6.0f;
            poly.Vertices[2].y = poly.Vertices[3].y = numVisible / (float)numItems * listHeight + thumbTop + listTop;
            TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
        }
    }

    float textX = mX + ICE_MENU_LEFT_MARGIN;
    if (titleLines > 0)
        TheICERenderer->ScrPrintf((int)textX, (int)mY, &Black, mTitle);

    for (int column = 0; column < mNumColumns; ++column)
    {
        for (int item = mFirstVisibleItem; ; ++item)
        {
            int lastItem = mFirstVisibleItem + numVisible;
            if (lastItem >= numItems)
                lastItem = numItems;
            if (item >= lastItem)
                break;
            float lineY = (item - mFirstVisibleItem + titleLines) * ICE_MENU_LINE_HEIGHT + mY + ICE_MENU_TOP_MARGIN;
            TheICERenderer->ScrPrintf((int)textX, (int)lineY, &White, GetValueAt(item, column));
        }
        textX += mColumnWidths[column];
    }
}

/**
  \brief Selects a row; an invalid index is ignored.
  \param selectedItemID  Row index.
*/
// 0x83945928
void ICEWidgetMenu::SetSelectedItemIndex(int selectedItemID)
{
    if (selectedItemID < mNumItems && selectedItemID >= 0)
        mSelectedItemID = selectedItemID;
}

/**
  \brief Sets the text of one cell; an invalid row or column is ignored.
  \param lineID  Row index.
  \param colNum  Column index.
  \param value   New text (truncated to 39 characters).
*/
// 0x83945948
void ICEWidgetMenu::SetValueAt(int lineID, int colNum, const char *value)
{
    if (lineID < mNumItems && lineID >= 0)
        mMenuItems[lineID].SetEntryAtColumn(colNum, value);
}

/**
  \brief Sets the text of one cell from a printf format.
  \param lineID  Row index.
  \param colNum  Column index.
  \param fmt     printf format of the text.
*/
// 0x83945980
void ICEWidgetMenu::SetFormattedValueAt(int lineID, int colNum, const char *fmt, ...)
{
    char valueBuffer[100];
    va_list argList;
    va_start(argList, fmt);
    vsprintf(valueBuffer, fmt, argList);
    va_end(argList);
    SetValueAt(lineID, colNum, valueBuffer);
}

/**
  \brief Text of one cell.
  \param lineID  Row index.
  \param colNum  Column index.
  \return        The cell's text, or an error text for an invalid row or column.
*/
// 0x839459F8
const char *ICEWidgetMenu::GetValueAt(int lineID, int colNum)
{
    if (lineID >= mNumItems || lineID < 0)
        return "<invalid line ID!>";
    return mMenuItems[lineID].GetEntryAtColumn(colNum);
}

/**
  \brief Places a sub-menu right of this menu, level with one of its rows.
  \param submenu  The menu to place.
  \param lineID   Row the sub-menu opens from.
*/
// 0x83949D38
void ICEWidgetMenu::SetSubMenuPosition(ICEWidgetMenu *submenu, int lineID)
{
    int titleLines = (*mTitle != '\0') ? 1 : 0;
    float y = (titleLines + lineID) * ICE_MENU_LINE_HEIGHT + mY + ICE_MENU_TOP_MARGIN;
    float x = GetWidth() + mX;
    submenu->mY = y;
    submenu->mX = x;
}

/**
  \brief Width of the menu on screen.
  \return  The columns' widths plus the left and right margins.
*/
// 0x83945A60
float ICEWidgetMenu::GetWidth()
{
    float width = ICE_MENU_LEFT_MARGIN;
    for (int column = 0; column < mNumColumns; ++column)
        width += GetColumnWidth(column);
    return width + ICE_MENU_LEFT_MARGIN;
}

/**
  \brief Empties every cell.
*/
// 0x83945AF8
void ICEWidgetMenu::ClearMenuContent()
{
    for (int item = 0; item < mNumItems; ++item)
    {
        for (int column = 0; column < mNumColumns; ++column)
            SetValueAt(item, column, "");
    }
}

/**
  \brief Number of rows up to the last one with any text.
  \return  Index of the last non-empty row plus one, 0 when every row is empty.
*/
// 0x83945BB8
int ICEWidgetMenu::GetNumNonEmptyItems()
{
    for (int item = mNumItems - 1; item >= 0; --item)
    {
        for (int column = 0; column < mNumColumns; ++column)
        {
            if (ICE::StrCmp(GetValueAt(item, column), "") != 0)
                return item + 1;
        }
    }
    return 0;
}
