// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE logo widget: the animated logo of the ICE editor.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETLOGO_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETLOGO_H

#if defined _MSC_VER
    #pragma once
#endif

/// Animated ICE logo of the editor UI: a set of quads drawn at (mX, mY) (600, 35 by default) that pulse
/// with a sine of the beat counter mBeatCount.
class ICEWidgetLogo
{
    float mX;
    float mY;
    int mBeatCount;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x839463A0
    ICEWidgetLogo();

    void SetPosition(float x, float y);

    // 0x839463C8
    void Render();
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETLOGO_H
