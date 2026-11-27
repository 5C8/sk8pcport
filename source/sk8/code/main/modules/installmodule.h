// (c) Electronic Arts. All Rights Reserved.

/// \file
/// InstallModule: the hard disk install module.

#ifndef MAIN_MODULES_INSTALLMODULE_H
#define MAIN_MODULES_INSTALLMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/appman/appman.h"

namespace Sk8 {

/// The application module that installs the game data to the hard disk cache: mounts the cache, runs the pre-install
/// with a progress bar (eInstallState) and leaves the rest to the background install; it handles a disc ejected meanwhile.
class InstallModule : public AppModule
{
public:
    enum
    {
        MODULE_TYPE = 1,
    };

    enum eInstallState
    {
        kState_PreMount = 0,
        kState_Mounted = 1,
        kState_PreInstallStart = 2,
        kState_PreInstalling = 3,
        kState_PreInstallEnd = 4,
        kState_BackgroundInstalling = 5,
        kState_NUM = 6,
    };

private:
    unsigned int mProgressPercent;
    InstallModule::eInstallState mInstallState;
    bool mbLoseFocusAllowed;
    bool mbDiskEjected;

public:
    // 0x82BEC098
#line 11
    virtual int GetType() const { return 1; }

    InstallModule();

    virtual void Load();

    virtual void GainFocus();

    virtual bool LoseFocus();

    virtual void Update();

    virtual bool Render(float dT);

    void OnDiskEject();

    void OnDiskRecover();

private:
    bool CreateProgressBar();

    void UpdateProgressBar(float fPercent);

    void DestroyProgressBar();

    const char *GetProgressBarMsgString();
};

} // namespace Sk8

#endif // MAIN_MODULES_INSTALLMODULE_H
