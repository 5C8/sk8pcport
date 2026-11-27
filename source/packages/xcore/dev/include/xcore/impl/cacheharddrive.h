// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::HardDiskCache: copies game files to the Xbox 360 utility drive (CACHE:) for faster loading.

#ifndef XCORE_IMPL_CACHEHARDDRIVE_H
#define XCORE_IMPL_CACHEHARDDRIVE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace xcore {

/// The utility-drive file cache: MountCacheHardDrive mounts the drive (XMountUtilityDrive) at
/// mCacheDrivePath, ValidateCacheVersion checks the <path><version>.ver stamp file and the cached
/// files (erasing the cache when either is stale), and CopyFileToCache copies a source file in
/// through a temporary .tmp file. The copy can be paused or terminated from another thread
/// (mPauseCache, mTerminateCache).
class HardDiskCache
{
public:
    enum
    {
        kCacheDrivePathSize = 128,
    };

private:
    char mCacheDrivePath[128];
    volatile bool mPauseCache;
    volatile bool mTerminateCache;

public:
    HardDiskCache();

    bool IsCacheDriveAvailable() const;

    void MountCacheHardDrive(const char *gameId, bool bForceClearCache);

    bool ValidateCacheVersion(unsigned int versionNumber, const char **cacheFiles, unsigned int numCacheFile);

    void AddCacheDriveToSeachPath();

    bool CheckFileCached(const char *srcFilename);

    void InstallCacheData(const char *filename, EA::Allocator::ICoreAllocator &allocator, int priority);

    const char *const GetCacheHardDrivePath() const
    {
        return mCacheDrivePath;
    }

    bool CopyFileToCache(const char *srcFilename, EA::Allocator::ICoreAllocator &alloctor, int priority);

    void CopyFileToCachePause(bool PauseCache);

    bool IsCopyFileToCachePaused() const
    {
        return mPauseCache;
    }

    void TerminateCache();

private:
    bool DirectoryExists(const char *dir);

    bool CheckDirectory(const char *path);

    bool CreateVersionFile(unsigned int versionNumber);

    bool CheckVersionFile(unsigned int versionNumber);

    void Flush();

    bool ValidateCachedFiles(const char **cacheFiles, unsigned int numCacheFile);

    void EraseCache(const char **cacheFiles, unsigned int numCacheFile);
};

} // namespace xcore

#endif // XCORE_IMPL_CACHEHARDDRIVE_H
