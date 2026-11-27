// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE editor color picker widget: a color wheel with optional intensity and contrast bars.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETCOLORPICKER_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETCOLORPICKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

/// Color picker of the ICE editor UI: a color wheel at (mX, mY) with the selected color's position on
/// it, and optional left/right intensity bars and a contrast bar beside it.
class ICEWidgetColorPicker
{
    float mX;
    float mY;
    float mRadius;
    float mWheelPosX;
    float mWheelPosY;
    float mWheelPosZ;
    float mIntensityL;
    float mIntensityR;
    float mContrast;
    float mBarWidth;
    bool mEnableLeft;
    bool mEnableRight;
    bool mEnableContrast;
    float mDeltaY;

public:
    static void *operator new(unsigned int, void *);

    // 0x82A6DDB8
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetColorPicker");
    }

    static void operator delete(void *, void *);

    // 0x82A6DDC8
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEWidgetColorPicker();

    ICEWidgetColorPicker(float x, float y, float radius);

    void Render();

    // 0x82A6DDD0
    void SetSelectedColorPos(float x, float y, float z)
    {
        mWheelPosX = x;
        mWheelPosY = y;
        mWheelPosZ = z;
    }

    void SetIntensity(float, bool);

    void SetContrast(float);

    float GetRenderHeight();

    // 0x82A6DDE8
    void EnableLeftIntensity(bool x)
    {
        mEnableLeft = x;
    }

    // 0x82A6DDF8
    void EnableRightIntensity(bool x)
    {
        mEnableRight = x;
    }

    // 0x82A6DE08
    void EnableContrast(bool x)
    {
        mEnableContrast = x;
    }

    // 0x82A6DE18
    void SetDeltaY(float y)
    {
        mDeltaY = y;
    }

private:
    void RenderColorWheel(float x, float y, float z);

    void RenderIntensityBar(float intensity, bool leftSide);

    void RenderContrastBar(float contrast);
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETCOLORPICKER_H
