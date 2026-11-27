// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BootFlowModule: the application module that runs while the boot flow plays its splash screens.

#ifndef MAIN_MODULES_BOOTFLOWMODULE_H
#define MAIN_MODULES_BOOTFLOWMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/appman/appman.h"

namespace Sk8 {
namespace Flow { class StateBootFlow; class StateMainMenu; }

/// Application module of the boot flow (MODULE_TYPE 4): StateBootFlow loads it to render the splash
/// screens; it lets the application switch away once AllowLoseFocus was called.
class BootFlowModule : public AppModule
{
    // Only the boot flow state makes one (the constructor is private).
    friend class Flow::StateBootFlow;
    friend class Flow::StateMainMenu;   // LoadFEState calls AllowLoseFocus
public:
    enum
    {
        MODULE_TYPE = 4,
    };

private:
    bool mCanLoseFocus;
    bool mbShowSplash;

public:
    // 0x82BEC318
#line 26
    virtual int GetType() const { return MODULE_TYPE; }

private:
    BootFlowModule();

    // 0x82C20578
#line 33
    void AllowLoseFocus() { mCanLoseFocus = true; }

    virtual void Update();

    virtual bool Render(float dT);

    // 0x82BEC328, 0x82BEC338
#line 39
    virtual bool LoseFocus() { return mCanLoseFocus; }
    virtual void Purge();
    virtual bool IsThreadSafe() const { return true; }
};

} // namespace Sk8

#endif // MAIN_MODULES_BOOTFLOWMODULE_H
