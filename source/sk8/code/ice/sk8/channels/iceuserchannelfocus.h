// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelFocus: the ICE channel that sets the camera's depth of field.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELFOCUS_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELFOCUS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelfisheye.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE focus channel (type 2): UpdateFrameEnd computes the depth of field from the take's
/// aperture number (element 14, below 37), focus distance (15, metres, used in millimetres) and lens
/// length (4, millimetres) with the hyperfocal-distance formulas (circle of confusion 0.03 mm) and
/// passes the four resulting depth-of-field values to the ICE camera.
class ICEUserChannelFocus : public ICEChannelHandler
{
    const int mTypeID;
    const char *mFormatDOF0;
    const char *mFormatDOF1;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelFocus");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelFocus();

    virtual ~ICEUserChannelFocus();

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

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELFOCUS_H
