// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelPostModulate: the ICE channel that overrides the presentation's NIS near and far post-modulate
/// during a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELPOSTMODULATE_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELPOSTMODULATE_H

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

/// The game's ICE post-modulate channel (type 23): while element 109 (the near/far override) is on,
/// UpdateFrameEnd writes the near (70) and far (71) post-modulate values into the presentation's NIS post-effect
/// data, else the defaults.
class ICEUserChannelPostModulate : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatNear;
    const char *mFormatFar;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelPostModulate");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelPostModulate();

    virtual ~ICEUserChannelPostModulate();

    virtual void Init()
    {
    }

    virtual void OnTakeSetup()
    {
    }

    virtual void OnTakeStart()
    {
    }

    virtual void OnTakeChange()
    {
    }

    virtual void OnSceneSetTime(float startTime)
    {
    }

    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    virtual void SetVisible(bool x)
    {
        mVisible = x;
    }

    virtual bool IsVisible()
    {
        return mVisible;
    }

    virtual int GetTypeID()
    {
        return mTypeID;
    }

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

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELPOSTMODULATE_H
