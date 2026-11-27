// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE shake channel: the timeline track of a take that shakes the camera.

#ifndef ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELSHAKE_H
#define ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELSHAKE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"

namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// Shake channel of an ICE take (type ID 4, icon label "Shake"): the camera shake track, hidden until
/// shown; its info list shows the shake name, amplitude and frequency.
class ICEChannelShake : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatShake;
    const char *mFormatAmpl;
    const char *mFormatFreq;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    // 0x83935B90
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEChannelShake");
    }

    static void operator delete(void *, void *);

    // 0x8393A840
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEChannelShake();

    virtual ~ICEChannelShake();

    // 0x8393A848
    virtual void Init()
    {
    }

    // 0x8393A850
    virtual void OnTakeSetup()
    {
    }

    // 0x8393A858
    virtual void OnTakeStart()
    {
    }

    // 0x8393A860
    virtual void OnTakeChange()
    {
    }

    // 0x8393A868
    virtual void OnSceneSetTime(float startTime)
    {
    }

    // 0x8393A870
    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    // 0x8393A878
    virtual void SetVisible(bool visible)
    {
        mVisible = visible;
    }

    // 0x8393A880
    virtual bool IsVisible()
    {
        return mVisible;
    }

    // 0x8393A888
    virtual int GetTypeID()
    {
        return mTypeID;
    }

    // 0x8393A890
    virtual const char *GetIconLabel()
    {
        return mIconLabel;
    }

    virtual const ICE::Vector4 *GetFillColor(ICETake *t, unsigned short interval, bool highlighted);

    virtual unsigned int GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc);

    virtual const char *GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue);

    virtual void RenderUI(ICETake *t);

    virtual void SetIcon(ICEWidgetTimeBar *timebar);
};

#endif // ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELSHAKE_H
