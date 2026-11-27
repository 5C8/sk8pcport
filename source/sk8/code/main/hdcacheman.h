// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HDCacheMan: copies the game data files to the Xbox 360 hard disk cache in a background thread.

#ifndef MAIN_HDCACHEMAN_H
#define MAIN_HDCACHEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_thread.h"
#include "main/pauseman.h"
namespace xcore {

class HardDiskCache;

} // namespace xcore

namespace Sk8 {

/// Installs the files of kXboxBackgroundInstallList to the hard disk cache (xcore::HardDiskCache) from its
/// own thread (BackgroundInstallThread), one after the other until all are copied or ForceCacheDone is
/// called. Loading phases pause the copy through PauseInstall.
class HDCacheMan
{
public:
    /// The loading phases that can pause the install; it runs only while none of them does.
    enum ePauseType
    {
        kInstallPause_InitApp = 0,
        kInstallPause_GameLoad = 1,
        kInstallPause_QuickLoad = 2,
        kInstallPause_Streaming = 3,
        kInstallPause_FrontEndLoad = 4,
        kInstallPause_Simulation = 5,
        kInstallPause_CreateACharacter = 6,
        kInstallPause_Count = 7,
    };

private:
    xcore::HardDiskCache *mHardDiskCache;
    EA::Thread::Thread mInstallThread;
    bool mCacheDone;
    volatile bool mThreadExit;
    volatile bool mForceCacheDone;
    volatile bool mPreInstallDone;
    volatile bool mBackgroundInstallDone;
    volatile bool mInitializationComplete;
    volatile bool mPauseTypes[7];

public:
    HDCacheMan();

    ~HDCacheMan();

    void MountDrive();

    void Install();

    bool IsInstallReady() const
    {
        return mInitializationComplete;
    }

    void PauseInstall(HDCacheMan::ePauseType type, bool bPause);

    bool IsInstallPaused() const;

    bool IsInstallPaused(HDCacheMan::ePauseType type) const;

    bool IsCacheDone() const;

    void ForceCacheDone();

    bool IsThreadExited() const;

    bool IsCacheDriveAvailable() const;

    const char *GetCacheHardDrivePath() const;

    bool IsPreInstallDone(float &fPrecent) const;

    bool IsBackgroundInstallDone(float &fPrecent) const;

private:
    static int _BackgroundInstallThread(void *);

    int BackgroundInstallThread();
};

} // namespace Sk8

/// The files HDCacheMan copies to the hard disk cache.
extern const char *kXboxBackgroundInstallList[63];

#endif // MAIN_HDCACHEMAN_H
