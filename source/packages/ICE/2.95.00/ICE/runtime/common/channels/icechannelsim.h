// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE sim channel: the timeline track of a take that sets the simulation time (eICE_CHANNEL_TIME).

#ifndef ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELSIM_H
#define ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELSIM_H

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

/// Sim channel of an ICE take (type ID 5 = eICE_CHANNEL_TIME, icon label "Sim"): the simulation time
/// track, hidden until shown; its info list shows "Sim  %d". All its frame and take handlers are empty.
class ICEChannelSim : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormat;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    // 0x83935B80
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEChannelSim");
    }

    static void operator delete(void *, void *);

    // 0x8393A698
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x8393A600
    ICEChannelSim();

    // 0x8393A6F0
    virtual ~ICEChannelSim();

    // 0x8393A6A0
    virtual void Init()
    {
    }

    // 0x8393A6A8
    virtual void OnTakeSetup()
    {
    }

    // 0x8393A6B0
    virtual void OnTakeStart()
    {
    }

    // 0x8393A6B8
    virtual void OnTakeChange()
    {
    }

    // 0x8393A6C0
    virtual void OnSceneSetTime(float startTime)
    {
    }

    // 0x8393A6C8
    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    // 0x8393A6D0
    virtual void SetVisible(bool visible)
    {
        mVisible = visible;
    }

    // 0x8393A6D8
    virtual bool IsVisible()
    {
        return mVisible;
    }

    // 0x8393A6E0
    virtual int GetTypeID()
    {
        return mTypeID;
    }

    // 0x8393A6E8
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

#endif // ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELSIM_H
