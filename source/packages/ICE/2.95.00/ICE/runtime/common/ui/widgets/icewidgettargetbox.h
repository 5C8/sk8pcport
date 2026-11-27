// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE target box widget: the box the ICE editor draws around a camera target.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETTARGETBOX_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETTARGETBOX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/common/icemath.h"

/// Box drawn around a camera target in the ICE editor, placed with the target's local-to-world matrix:
/// size mBoxSize (0.5 by default), colour OrangeAlpha, with a BlackAlpha shadow shown by default.
class ICEWidgetTargetBox
{
    float mBoxSize;
    bool mIsShadowVisible;
    ICE::Vector4 mBoxColor;
    ICE::Vector4 mShadowColor;
    ICE::Matrix4 mLocalWorld;

public:
    static void *operator new(unsigned int, void *);

    // 0x83942670
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetTargetBox");
    }

    static void operator delete(void *, void *);

    // 0x83942680
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x839472A0
    ICEWidgetTargetBox();

    void SetBoxSize(float size);

    // 0x83942688
    void SetLocalWorldMatrix(ICE::Matrix4 *localWorld)
    {
        mLocalWorld = *localWorld;
    }

    void SetShadowVisible(bool visible);

    // 0x839473A0
    void Render();
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETTARGETBOX_H
