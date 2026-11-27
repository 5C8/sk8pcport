// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE avatar pointer widget: the marker the ICE editor draws on an avatar.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETAVATARPOINTER_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETAVATARPOINTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/common/icemath.h"

/// Marker drawn on an avatar in the ICE editor: size mPointerSize and offset mPointerOffset (both 0.5
/// by default), colour OrangeAlpha, placed with the avatar's local-to-world matrix moved up z by the offset.
class ICEWidgetAvatarPointer
{
    float mPointerSize;
    float mPointerOffset;
    ICE::Vector4 mPointerColor;
    ICE::Matrix4 mLocalWorld;

public:
    static void *operator new(unsigned int, void *);

    // 0x83942710
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetAvatarPointer");
    }

    static void operator delete(void *, void *);

    // 0x83942720
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x839473C8
    ICEWidgetAvatarPointer();

    void SetPointerSize(float size);

    // 0x83942728
    void SetLocalWorldMatrix(ICE::Matrix4 *localWorld)
    {
        mLocalWorld = *localWorld;
        mLocalWorld.v3.z = mPointerOffset + mLocalWorld.v3.z;
    }

    // 0x83947498
    void Render();
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETAVATARPOINTER_H
