// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelOverlays: the ICE channel that shows the game's front-end overlays during a scene.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELOVERLAYS_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELOVERLAYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicechannelhandler.h"
#include "ice/sk8/channels/iceuserchannelnoise.h"
namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetInfoList;
class ICEWidgetTimeBar;

/// The game's ICE overlay channel (type 7): while a scene plays, UpdateFrameBegin reads the take's overlay value
/// (element 101) and, when it changes to one of the 81 gICEOverlayNames states, sends a cMsgNISFEEvent to the
/// front end. mCurrentOverlayState is reset to 82 (no overlay shown yet) when a take is set up or started.
class ICEUserChannelOverlays : public ICEChannelHandler
{
    int mCurrentOverlayState;
    const int mTypeID;
    const char *mFormat;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEUserChannelOverlays");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelOverlays();

    virtual ~ICEUserChannelOverlays();

    virtual void Init();

    virtual void OnTakeSetup();

    virtual void OnTakeStart();

    virtual void OnTakeChange();

    virtual void OnSceneSetTime(float startTime)
    {
    }

    virtual void OnRelease()
    {
    }

    virtual void UpdateFrameBegin(ICETake *t, float dT);

    virtual void UpdateFrameEnd(ICETake *t, float dT);

    virtual const char *GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue);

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

    virtual void RenderUI(ICETake *t);

    virtual void SetIcon(ICEWidgetTimeBar *timebar);
};

extern const char *gICEOverlayNames[81];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELOVERLAYS_H
