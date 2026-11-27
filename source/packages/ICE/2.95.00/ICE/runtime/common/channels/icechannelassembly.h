// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE assembly channel: the timeline track of a take that marks how takes are assembled.

#ifndef ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELASSEMBLY_H
#define ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELASSEMBLY_H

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

/// Assembly channel of an ICE take (type ID 32): an editor timeline track with its own icon and an
/// info list ("Take%d (%d:%d) is Marked"); it does no per-frame work and is neither visible nor
/// selectable.
class ICEChannelAssembly : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormat;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;

public:
    static void *operator new(unsigned int, void *);

    // 0x83935BB0
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEChannelAssembly");
    }

    static void operator delete(void *, void *);

    // 0x8393B008
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEChannelAssembly();

    virtual ~ICEChannelAssembly();

    // 0x8393B010
    virtual void Init()
    {
    }

    // 0x8393B018
    virtual void OnTakeSetup()
    {
    }

    // 0x8393B020
    virtual void OnTakeStart()
    {
    }

    // 0x8393B028
    virtual void OnTakeChange()
    {
    }

    // 0x8393B030
    virtual void OnSceneSetTime(float startTime)
    {
    }

    // 0x8393B038
    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    // 0x8393B040
    virtual const char *GetIconLabel()
    {
        return mIconLabel;
    }

    // 0x8393B048
    virtual void SetVisible(bool visible)
    {
    }

    // 0x8393B050
    virtual bool IsVisible()
    {
        return false;
    }

    // 0x8393B058
    virtual bool IsSelectable()
    {
        return false;
    }

    // 0x8393B060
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

#endif // ICE_RUNTIME_COMMON_CHANNELS_ICECHANNELASSEMBLY_H
