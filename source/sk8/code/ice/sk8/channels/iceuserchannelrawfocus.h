// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelRawFocus: the ICE channel that drives the camera's depth of field directly from keyed focus and
/// blur values.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELRAWFOCUS_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELRAWFOCUS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchanneloverlays.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE raw focus channel (type 3): while element 98 is on, UpdateFrameEnd sets the User_ICECamera's
/// focal distance and depth of field from the keyed near (20) and far (19) focus, and its DOF falloff and maximum
/// intensity from the blur falloff (17) and intensity (18); Init switches the depth of field off.
class ICEUserChannelRawFocus : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatFocus;
    const char *mFormatBlur;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelRawFocus");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelRawFocus();

    virtual ~ICEUserChannelRawFocus();

    virtual void Init();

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

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELRAWFOCUS_H
