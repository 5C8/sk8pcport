// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cFloatMenuItem: menu item that edits a float.

#ifndef UTIL_MENU_MENUITEM_FLOAT_H
#define UTIL_MENU_MENUITEM_FLOAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "menuitem.h"
#include "util/menu/menuitem/error.h"

/// A menu item showing Caption and the float *Value as *Value * ValueScale + ValueOffset (fewer
/// decimals the larger it is): the stick moves the shown value between Min and Max, faster the longer
/// it is held (per pad acceleration state), slower with the shoulder buttons.
class cFloatMenuItem : public cMenuItem
{
public:
    /// Stick acceleration state: frames held (AccelCount) in the direction AccelDir (-1, 0, 1).
    struct tAccelInfo
    {
        int AccelCount;
        int AccelDir;

        // 0x830A1620
        tAccelInfo()
            : AccelCount(0)
            , AccelDir(0)
        {
        }
    };

    enum
    {
        kMaxAccelInputs = 4,
    };

private:
    const char *Caption;
    float *Value;
    float Min;
    float Max;
    float ValueScale;
    float ValueOffset;
    cFloatMenuItem::tAccelInfo DefaultAccelInfo;
    cFloatMenuItem::tAccelInfo AccelInfos[4];

public:
    cFloatMenuItem(int id, float *value, float minf, float maxf, const char *cap);

    cFloatMenuItem();

    virtual tMIR input(int inputIndex);

    virtual xcore::tRect preRender();

    virtual void render(const xcore::tRect &rect);

    // 0x830A15F0
    void setValue(float value)
    {
        *Value = value;
    }

    void setValue(float *);

    void setMinMax(float, float);

    void setCaption(const char *);

    void setValueScale(float, float);

    virtual void zeroValue();

    // 0x830A1600
    float getValue()
    {
        return *Value * ValueScale + ValueOffset;
    }
};

#endif // UTIL_MENU_MENUITEM_FLOAT_H
