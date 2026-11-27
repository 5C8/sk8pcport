// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelLightRig: the ICE channel that modifies the scene light rig.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELLIGHTRIG_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELLIGHTRIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelletterbox.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE light rig channel (type 10): UpdateFrameEnd passes the take's light direction (elements 27, 28)
/// and key, secondary, fill and rim intensity multipliers (29-32) to the presentation's light rig.
class ICEUserChannelLightRig : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatDirU;
    const char *mFormatDirV;
    const char *mFormatKeyIntensity;
    const char *mFormatSecIntensity;
    const char *mFormatFillIntensity;
    const char *mFormatRimIntensity;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelLightRig");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelLightRig();

    virtual ~ICEUserChannelLightRig();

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

    virtual void SetIcon(ICEWidgetTimeBar *timebar);

    virtual void RenderUI(ICETake *t);
};

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELLIGHTRIG_H
