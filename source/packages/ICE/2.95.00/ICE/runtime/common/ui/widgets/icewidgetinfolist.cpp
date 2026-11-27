// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE editor info list widget: a column of printf-formatted text lines.

#include "icewidgetinfolist.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"

#include <stdarg.h>
#include <stdio.h>

// Position of the editor's main bar, defined in icecontroller.cpp (the ICE editor sources were built as
// one unity translation unit, ICEEditor.obj; the binary loads both values from memory).
extern const float MAIN_BAR_X;
extern const float MAIN_BAR_Y;

const int ICEWidgetInfoList::ICE_INFO_LIST_MAX_ITEMS = 15;
const int ICEWidgetInfoList::ICE_INFO_LIST_MAX_ITEM_LEN = 40;
const int ICEWidgetInfoList::ICE_INFO_LIST_LINE_SPACE = 18;

/**
  \brief Creates an empty info list at a screen position.
  \param x  Screen x of the lines.
  \param y  Screen y of the first line.
*/
// 0x83946208
ICEWidgetInfoList::ICEWidgetInfoList(float x, float y)
    : mNumberOfItems(0),
      mX(x),
      mY(y),
      mDeltaY(0.0f)
{
}

/**
  \brief Creates an empty info list just above the right part of the editor's main bar.
*/
// 0x83946228
ICEWidgetInfoList::ICEWidgetInfoList()
{
    mNumberOfItems = 0;
    mX = MAIN_BAR_X + 415.0f;
    mY = MAIN_BAR_Y - 25.0f;
    mDeltaY = 0.0f;
}

/**
  \brief Appends a line formatted with vsprintf.
  \param fmt  printf format of the line, followed by its arguments.
*/
// 0x83946270
void ICEWidgetInfoList::AddFormattedItem(const char *fmt, ...)
{
    // The bound lets one line more than the ICE_INFO_LIST_MAX_ITEMS rows of mItems through (the 16th is
    // written past the array, over mNumberOfItems and the position).
    if (mNumberOfItems <= ICE_INFO_LIST_MAX_ITEMS)
    {
        va_list args;
        va_start(args, fmt);
        vsprintf(mItems[mNumberOfItems], fmt, args);
        va_end(args);
        mNumberOfItems++;
    }
}

/**
  \brief Draws the lines, white with a black shadow, the first at the list position (moved by the delta y)
         and each next one ICE_INFO_LIST_LINE_SPACE pixels higher.
*/
// 0x839462F0
void ICEWidgetInfoList::Render()
{
    int x = (int)mX;
    int y = (int)(mDeltaY + mY);

    for (int item = 0; item < mNumberOfItems; item++)
    {
        // The line itself is passed as the format string.
        TheICERenderer->ScrShadowPrintf(x, y, &White, &Black, mItems[item]);
        y -= ICE_INFO_LIST_LINE_SPACE;
    }
}
