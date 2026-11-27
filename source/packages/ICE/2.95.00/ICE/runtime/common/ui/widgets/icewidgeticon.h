// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEWidgetIcon: a small icon of the ICE on-screen widgets.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETICON_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETICON_H

#if defined _MSC_VER
    #pragma once
#endif

/// Icon of the ICE on-screen widgets: a rectangle (position and size), a texture index and a name of up to 7 characters.
/// Render prints the name right aligned in the rectangle with a shadow through TheICERenderer.
class ICEWidgetIcon
{
    float mX;
    float mY;
    float mWidth;
    float mHeight;
    int mTexture;
    char mName[8];

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEWidgetIcon();

    void Init(float x, float y, float width, float height, int texture, const char *name);

    void SetTexture(int texture, const char *name);

    void Render();
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETICON_H
