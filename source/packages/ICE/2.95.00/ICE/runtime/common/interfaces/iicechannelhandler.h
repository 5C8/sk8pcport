// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE channel handler interface: the plug-in that plays one channel of a take and draws its editor UI.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICECHANNELHANDLER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICECHANNELHANDLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Vector4;

} // namespace ICE

class ICETake;
class ICEWidgetTimeBar;

/// Interface of an ICE channel handler (camera, lens, focus, shake, audio, ...): plays its channel of
/// the current take each frame and supplies the editor UI for it (time bar icon, labels, fill colours).
/// The handlers are kept in a list (ICETList<ICEChannelHandler>).
class ICEChannelHandler : public ICETNode<ICEChannelHandler>
{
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

    ICEChannelHandler()
    {
    }

    virtual ~ICEChannelHandler()
    {
    }

    virtual void Init() = 0;

    virtual void OnTakeSetup() = 0;

    virtual void OnTakeStart() = 0;

    virtual void OnTakeChange() = 0;

    virtual void OnSceneSetTime(float) = 0;

    virtual void OnRelease() = 0;

    virtual void UpdateFrameBegin(ICETake *, float) = 0;

    virtual void UpdateFrameEnd(ICETake *, float) = 0;

    virtual const char *GetIconLabel() = 0;

    virtual int GetTypeID() = 0;

    virtual const ICE::Vector4 *GetFillColor(ICETake *, unsigned short, bool) = 0;

    virtual unsigned int GetRelativeValue(unsigned int, int, unsigned int, int) = 0;

    virtual const char *GetLabel(unsigned int, int, unsigned int) = 0;

    virtual void SetIcon(ICEWidgetTimeBar *) = 0;

    virtual void RenderUI(ICETake *) = 0;

    virtual bool IsSelectable()
    {
        return true;
    }

    virtual void SetVisible(bool visible)
    {
    }

    virtual bool IsVisible()
    {
        return false;
    }
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICECHANNELHANDLER_H
