// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::HDCacheMan: installs the game's data files to the Xbox 360 hard disk cache from a background
/// thread, pausing while the game loads.

#include "hdcacheman.h"

#include "debug/manager.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/cacheharddrive.h"
#include "xcore/impl/xallocator.h"

const char *kXboxBackgroundInstallList[63] = {
    "data/content/world/stream/DIST_ProxyHulls." ASSMANEX_STREAM_FILE_EXT,
    "data/big/miscload.big",
    "data/big/miscload.bh",
    "data/big/anim.bh",
    "data/big/miscgame.big",
    "data/big/miscgame.bh",
    "data/big/aipaths.bh",
    "data/big/ropa2.bh",
    "data/big/missions.bh",
    "data/content/livingworld.bh",
    "data/content/marquee.bh",
    "data/content/createacharacter.bh",
    "data/content/assettoc.big",
    "data/audio/ambienceresident.big",
    "data/audio/skate.ems",
    "data/audio/music/game.mpf",
    "data/audio/music/ipod.mpf",
    "data/audio/music/world.mpf",
    "data/content/world/models/DIST_skybox_Textures" ASSMANEX_ARENA_EXT,
    "data/content/world/models/visual_treatments_Textures" ASSMANEX_ARENA_EXT,
    "data/content/world/models/visual_treatments" ASSMANEX_ARENA_EXT,
    "data/content/world/models/DIST_skybox" ASSMANEX_ARENA_EXT,
    "data/content/world/models/DIST_ProxyWorld" ASSMANEX_ARENA_EXT,
    "data/content/textures/cubemap" ASSMANEX_ARENA_EXT,
    "data/content/livingworld.big",
    "data/content/marquee.big",
    "data/big/missions.big",
    "data/big/aipaths.big",
    "data/big/miscboot.bh",
    "data/big/miscboot.big",
    "data/db/skater.vlt",
    "data/db/skater.bin",
    "data/big/render.bh",
    "data/big/render.big",
    "data/big/scene.bh",
    "data/big/scene.big",
    "data/fe/screens.big",
    "data/audio/pedestrian.big",
    "data/audio/rolling.big",
    "data/audio/vehicle.big",
    "data/audio/crowds.big",
    "data/audio/splicerskateboard.big",
    "data/audio/fe.big",
    "data/audio/grains.big",
    "data/audio/splicercollision.big",
    "data/audio/skateboard.big",
    "data/audio/emitters2.big",
    "data/audio/ambience.big",
    "data/audio/emitters.big",
    "data/audio/MixMapSTREET.mxb",
    "data/audio/music/Game_Stream.mus",
    "data/content/textures/missingtexture" ASSMANEX_ARENA_EXT,
    "data/content/textures/particletextures" ASSMANEX_ARENA_EXT,
    "data/content/textures/globaltextures" ASSMANEX_ARENA_EXT,
    "data/big/anim.big",
    "data/content/world/stream/DIST_ProxyHulls." ASSMANEX_STREAM_TABLE_EXT,
    "data/content/world/stream/DIST_ProxyHulls." ASSMANEX_STREAM_MAP_EXT,
    "data/content/world/stream/BAM." ASSMANEX_STREAM_MINIMAP_EXT,
    "data/content/world/stream/BAM." ASSMANEX_STREAM_MAP_EXT,
    "data/content/world/stream/BAM." ASSMANEX_STREAM_TABLE_EXT,
    "data/content/world/stream/BAM.loc",
    "data/big/ropa2.big",
    "data/content/createacharacter.big"
};

namespace Sk8 {

/// \brief Constructs the manager: no thread yet, nothing installed or paused.
// 0x82BED798
#line 262
HDCacheMan::HDCacheMan() : mInstallThread(), mCacheDone(false), mThreadExit(true), mForceCacheDone(false), mPreInstallDone(false), mBackgroundInstallDone(false), mInitializationComplete(false)
{
    mHardDiskCache = new (kMemCategory_System, "xcore::HardDiskCache", 1) xcore::HardDiskCache();

    for (unsigned int i = 0; i < kInstallPause_Count; ++i)
    {
        mPauseTypes[i] = false;
    }
}

/**
  \brief Stops the install and waits for the install thread to exit (at most 6 seconds), then frees
         the hard disk cache.
*/
// 0x82BF4978
#line 279
HDCacheMan::~HDCacheMan()
{
    ForceCacheDone();

    EA::Thread::ThreadSleep(2);

    float waitTime = 0.0f;
    while (!mThreadExit && waitTime < 6000.0f)
    {
        waitTime += 50.0f;
        EA::Thread::ThreadSleep(50);
        xcore::ConsolePrintFunction("Waiting for HDCacheMan Thread (%02f seconds)\n", waitTime * 0.001f);
    }

    delete mHardDiskCache;
    mHardDiskCache = NULL;
}

/**
  \brief Mounts the hard disk cache of the game ("45410813", cleared when its version stamp or
         files do not match this build) and puts it in the file search path; the cache is complete
         when the last file of the install list is in it.
*/
// 0x82BED870
#line 298
void HDCacheMan::MountDrive()
{
    // The title ID; the cache is cleared when the build's version or the file list changed.
    mHardDiskCache->MountCacheHardDrive("45410813", true);

    if (mHardDiskCache->IsCacheDriveAvailable())
    {
        mHardDiskCache->ValidateCacheVersion(GetGameVersionNumber(), kXboxBackgroundInstallList, sizeof(kXboxBackgroundInstallList) / sizeof(kXboxBackgroundInstallList[0]));
        mHardDiskCache->AddCacheDriveToSeachPath();

        // The files are installed in list order: the last one marks a complete cache.
        mCacheDone = mHardDiskCache->CheckFileCached(kXboxBackgroundInstallList[sizeof(kXboxBackgroundInstallList) / sizeof(kXboxBackgroundInstallList[0]) - 1]);
    }


}

/**
  \brief Starts the install thread (once); without a cache drive there is nothing to install and the
         install counts as done.
*/
// 0x82C041B8
#line 339
void HDCacheMan::Install()
{
    // The thread copies the files of kXboxBackgroundInstallList to the cache drive at the lowest
    // priority on hardware thread 4, pausing while the game loads (PauseInstall).





    if (mInstallThread.GetId() == EA::Thread::kThreadIdInvalid)
    {

        if (!mHardDiskCache->IsCacheDriveAvailable())
        {
            mInitializationComplete = true;
            mPreInstallDone = true;
            mBackgroundInstallDone = true;
        }
        else
        {
            EA::Thread::ThreadParameters threadParams;
            threadParams.mnPriority = 0;
            threadParams.mnProcessor = 4;
            threadParams.mpName = "install_thread";
            threadParams.mnStackSize = 0x10000;
            const EA::Thread::ThreadId installThreadID = mInstallThread.Begin(_BackgroundInstallThread, this, &threadParams);
            XCORE_ASSERT(installThreadID != EA::Thread::kThreadIdInvalid);
        }
    }
}

/**
  \brief Pauses or resumes the install for one loading phase; the copy runs only while no phase
         pauses it.
  \param type    The loading phase.
  \param bPause  Whether the phase pauses the install.
*/
// 0x82BED928
#line 382
void HDCacheMan::PauseInstall(HDCacheMan::ePauseType type, bool bPause)
{
    if (mPauseTypes[type] != bPause)
    {
        // Lines 386-416 hold no code in the binary.
#line 417
        mPauseTypes[type] = bPause;
        const bool copyPaused = mHardDiskCache->IsCopyFileToCachePaused();
        bool pause = false;
        for (unsigned int i = 0; i < kInstallPause_Count; ++i)
        {
            if (mPauseTypes[i])
            {
                pause = true;
                break;
            }
        }

        if (pause != copyPaused)
        {

            mHardDiskCache->CopyFileToCachePause(pause);
        }
    }
}

/**
  \brief Whether a loading phase pauses the install.
  \param type  The loading phase.
  \return      Whether it does; the copy is then paused.
*/
// 0x82BED9A8
#line 442
bool HDCacheMan::IsInstallPaused(HDCacheMan::ePauseType type) const
{
    // A phase that pauses the install has paused the copy.

    if (mPauseTypes[type])
    {

        XCORE_ASSERT(mHardDiskCache->IsCopyFileToCachePaused());
    }

    return mPauseTypes[type];
}

/// \brief Whether the copy to the cache is paused.
// 0x82BEDA20
#line 464
bool HDCacheMan::IsInstallPaused() const
{

    return mHardDiskCache->IsCopyFileToCachePaused();
}

/// \brief Whether the hard disk cache drive is mounted and usable.
// 0x82BEDA30
#line 477
bool HDCacheMan::IsCacheDriveAvailable() const
{
    return mHardDiskCache->IsCacheDriveAvailable();
}

/// \brief Whether every install file was already in the cache when the drive was mounted.
// 0x82BEDA40
#line 485
bool HDCacheMan::IsCacheDone() const
{

    return mCacheDone;
}

/// \brief Stops the install: the thread exits after the current file, the cache stops copying.
// 0x82BEDA50
#line 494
void HDCacheMan::ForceCacheDone()
{
    mForceCacheDone = true;

    if (mHardDiskCache != NULL)
    {
        mHardDiskCache->TerminateCache();
    }
}

/// \brief Whether the install thread has finished (or never ran).
// 0x82BEDA78
#line 513
bool HDCacheMan::IsThreadExited() const
{

    return mThreadExit;
}

/// \brief The root path of the cache drive.
// 0x82BEDA88
#line 522
const char *HDCacheMan::GetCacheHardDrivePath() const
{

    return mHardDiskCache->GetCacheHardDrivePath();
}

/**
  \brief Whether the pre-install (the part needed before the game starts) is done.
  \param fPrecent  Receives the progress in percent (0 or 100).
  \return          Whether it is done.
*/
// 0x82BEDA98
#line 531
bool HDCacheMan::IsPreInstallDone(float &fPrecent) const
{
    // No progress is tracked: 0 until done, then 100.
    if (mPreInstallDone)
    {
        fPrecent = 100.0f;
    }
    else
    {
        fPrecent = 0.0f;
    }
    return mPreInstallDone;
}

/**
  \brief Whether the whole background install is done.
  \param fPrecent  Receives the progress in percent (0 or 100).
  \return          Whether it is done.
*/
// 0x82BEDAE0
#line 551
bool HDCacheMan::IsBackgroundInstallDone(float &fPrecent) const
{
    // No progress is tracked: 0 until done, then 100.
    if (mBackgroundInstallDone)
    {
        fPrecent = 100.0f;
    }
    else
    {
        fPrecent = 0.0f;
    }
    return mBackgroundInstallDone;
}

/// \brief Entry point of the install thread (its context is the manager).
// 0x82C01390
#line 574
int HDCacheMan::_BackgroundInstallThread(void *context)
{

    return static_cast<HDCacheMan *>(context)->BackgroundInstallThread();
}

/**
  \brief Body of the install thread: copies the install list's files to the cache in order, until
         all are copied or ForceCacheDone is called.
  \return  0.
*/
// 0x82BFA610
#line 582
int HDCacheMan::BackgroundInstallThread()
{
    mThreadExit = false;
    EA::Allocator::ICoreAllocator &allocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_System);

    // Nothing has to be in the cache before the game starts: the pre-install is done at once.

    mPreInstallDone = true;
    mInitializationComplete = true;

    for (unsigned int i = 0; i < sizeof(kXboxBackgroundInstallList) / sizeof(kXboxBackgroundInstallList[0]); ++i)
    {
        mHardDiskCache->InstallCacheData(kXboxBackgroundInstallList[i], allocator, -1);
        if (mForceCacheDone)
        {
            break;
        }
    }

    // The thread is done whether the install finished or was stopped.



    mBackgroundInstallDone = true;
    mThreadExit = true;
    return 0;
}

} // namespace Sk8
