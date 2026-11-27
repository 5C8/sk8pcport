// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE editor info list widget: a column of formatted text lines.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETINFOLIST_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETINFOLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

/// ICE editor widget that draws a column of up to ICE_INFO_LIST_MAX_ITEMS (15) printf-formatted text
/// lines of ICE_INFO_LIST_MAX_ITEM_LEN (40) characters at a screen position. The three constants are
/// defined in icewidgetinfolist.cpp (15, 40 and 18).
class ICEWidgetInfoList
{
    static const int ICE_INFO_LIST_MAX_ITEMS;
    static const int ICE_INFO_LIST_MAX_ITEM_LEN;
    static const int ICE_INFO_LIST_LINE_SPACE;
    char mItems[15][40];
    int mNumberOfItems;
    float mX;
    float mY;
    float mDeltaY;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetInfoList");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEWidgetInfoList();

    ICEWidgetInfoList(float x, float y);

    void AddFormattedItem(const char *fmt, ...);

    void Clear()
    {
        mNumberOfItems = 0;
    }

    void Render();

    void SetDeltaY(float deltaY)
    {
        mDeltaY = deltaY;
    }
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETINFOLIST_H
