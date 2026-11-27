// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE main channel: the timeline track of a take that holds the camera itself.

#ifndef ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELMAIN_H
#define ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELMAIN_H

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

/// Main channel of an ICE take (type ID 0, icon label "Main"): the camera track, always visible;
/// its info list shows the camera position, look-at and eye points, dutch angle and lens.
class ICEChannelMain : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatCamera;
    const char *mFormatLook;
    const char *mFormatEye;
    const char *mFormatDutch;
    const char *mFormatLens;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;

public:
    static void *operator new(unsigned int, void *);

    // 0x83935BA0
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEChannelMain");
    }

    static void operator delete(void *, void *);

    // 0x8393AAD0
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEChannelMain();

    virtual ~ICEChannelMain();

    // 0x8393AAD8
    virtual void Init()
    {
    }

    // 0x8393AAE0
    virtual void OnTakeSetup()
    {
    }

    // 0x8393AAE8
    virtual void OnTakeStart()
    {
    }

    // 0x8393AAF0
    virtual void OnTakeChange()
    {
    }

    // 0x8393AAF8
    virtual void OnSceneSetTime(float startTime)
    {
    }

    // 0x8393AB00
    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    // 0x8393AB08
    virtual void SetVisible(bool visible)
    {
    }

    // 0x8393AB10
    virtual bool IsVisible()
    {
        return true;
    }

    // 0x8393AB18
    virtual const char *GetIconLabel()
    {
        return mIconLabel;
    }

    // 0x8393AB20
    virtual int GetTypeID()
    {
        return mTypeID;
    }

    virtual const ICE::Vector4 *GetFillColor(ICETake *t, unsigned short interval, bool highlighted);

    virtual unsigned int GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc);

    virtual const char *GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue);

    virtual void RenderUI(ICETake *t);

    virtual void SetIcon(ICEWidgetTimeBar *timebar);
};

#endif // ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELMAIN_H
