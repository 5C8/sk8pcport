// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::MainFE: the main front end application module.

#ifndef MAIN_MODULES_MAINFE_H
#define MAIN_MODULES_MAINFE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/appman/appman.h"

class cMenu;
class cMenuSys;

namespace Sk8 {

/// Application module of the main front end (module type 5): owns the menu system and the debug menu.
class MainFE : public AppModule
{
public:
    enum
    {
        MODULE_TYPE = 5,
    };

private:
    cMenuSys *mMenuSys;
    cMenu *mDebugMenu;

public:
    virtual int GetType() const;

private:
    MainFE();

    virtual ~MainFE();

    virtual void Load();

    virtual void Purge();

    virtual void Update();

    virtual bool Render(float);

    virtual bool IsThreadSafe() const;
};

} // namespace Sk8

#endif // MAIN_MODULES_MAINFE_H
