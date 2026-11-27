// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AppInitModule: the application start-up module.

#ifndef MAIN_MODULES_APPINITMODULE_H
#define MAIN_MODULES_APPINITMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/appman/appman.h"

namespace Sk8 {

/// The application module that starts the game: loads the front end's core components and starts the application
/// once it may (mbCanStartApp).
class AppInitModule : public AppModule
{
public:
    enum
    {
        MODULE_TYPE = 2,
    };

private:
    bool mbLoadingFECoreComponents;
    bool mbCanStartApp;
    unsigned int mCurrentTime;

public:
    // 0x82BEC1F0
#line 12
    virtual int GetType() const { return 2; }

    AppInitModule();

    virtual void Load();

    virtual void Purge();

    virtual void GainFocus();

    virtual bool LoseFocus();

    virtual void Update();

    virtual bool Render(float dT);

    // 0x82BEC200
#line 22
    virtual bool IsThreadSafe() const { return true; }
};

} // namespace Sk8

#endif // MAIN_MODULES_APPINITMODULE_H
