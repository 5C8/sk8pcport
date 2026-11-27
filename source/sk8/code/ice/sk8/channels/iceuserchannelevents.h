// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelEvents: the ICE channel of scene event tags, and the scene -> event tag table.

#ifndef ICE_SK8_CHANNELS_ICEUSERCHANNELEVENTS_H
#define ICE_SK8_CHANNELS_ICEUSERCHANNELEVENTS_H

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

/// The game's ICE events channel: each interval names one of the scene's event tags (gEventTagMap); the editor
/// steps through a scene's tags; UpdateFrameBegin tracks the last tag reached (FireEventTag does nothing here).
class ICEUserChannelEvents : public ICEChannelHandler
{
    unsigned short mOldTagInterval;
    unsigned int mOldTag;
    const int mTypeID;
    const char *mFormat;
    int mIconTexture;
    const char *mIconLabel;
    ICEWidgetInfoList *mInfoList;
    bool mVisible;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEUserChannelEvents();

    virtual ~ICEUserChannelEvents();

    virtual void Init();

    virtual void OnTakeSetup()
    {
    }

    virtual void OnTakeStart();

    virtual void OnTakeChange();

    virtual void OnSceneSetTime(float startTime);

    virtual void OnRelease();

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

private:
    void FireEventTag(unsigned int tag);

    int GetEventTagCount(unsigned int scene_hash);

    int GetEventTagIndex(unsigned int scene_hash, unsigned int tag_hash);

    const char *GetNameOfEventTagIndex(unsigned int scene_hash, int index);

    const char *GetNameOfEventTag(unsigned int scene_hash, unsigned int tag_hash);

    unsigned int GetRelativeEventTag(unsigned int scene_hash, unsigned int tag_hash, int inc);
};

/// ICE (UI) types.
struct tICEEventTagMap
{
    unsigned int Key;
    unsigned int Hash;
};

extern tICEEventTagMap gEventTagMap[958];

#endif // ICE_SK8_CHANNELS_ICEUSERCHANNELEVENTS_H
