// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE channel manager: the registered channel handlers and the editor's current channel.

#ifndef ICE_RUNTIME_COMMON_ICECHANNELMANAGER_H
#define ICE_RUNTIME_COMMON_ICECHANNELMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "icelist.h"
#include "ICE/runtime/common/interfaces/iicechannelhandler.h"

namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICETakeData;
class ICEWidgetMenu;
class ICEWidgetTimeBar;

/// The ICE channel handlers registered with the runtime (owned by ICEManager, GetChannelManager):
/// forwards take, scene and frame events to every channel and drives the editor's current channel
/// (selection, UI, visibility menu, time bar icon, interval labels and fill colors).
class ICEChannelManager
{
    ICETList<ICEChannelHandler> mChannels;
    ICEChannelHandler *mCurrentChannel;
    int mNumChannels;

public:
    static void *operator new(unsigned int, void *);

    // 0x83935228
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEChannelManager");
    }

    static void operator delete(void *, void *);

    // 0x8393D400
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEChannelManager();

    virtual ~ICEChannelManager();

    void RegisterChannel(ICEChannelHandler *c);

    void Init();

    void OnTakeSetup();

    void OnTakeStart();

    void OnTakeChange();

    void OnSceneSetTime(float time);

    void OnRelease();

    void UpdateFrameBegin(ICETake *t, float dt);

    void UpdateFrameEnd(ICETake *t, float dt);

    int GetNumChannels();

    void FlipChannelUp();

    void FlipChannelDown();

    int GetCurrentChannelID();

    void SetCurrentChannel(int id);

    void RenderCurrentUI(ICETake *t);

    void InitVisibility(ICETakeData *data);

    void PopulateMenu(ICEWidgetMenu *menu);

    void ToggleVisibilityByIndex(int index);

    void SetCurrentIcon(ICEWidgetTimeBar *timebar);

    const char *GetCurrentLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue);

    unsigned int GetCurrentRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc);

    const char *GetLabelByIndex(int elementIndex, unsigned int sceneHash, unsigned int intervalValue);

    const ICE::Vector4 *GetFillColorByID(int id, ICETake *t, unsigned short interval, bool highlighted);
};

#endif // ICE_RUNTIME_COMMON_ICECHANNELMANAGER_H
