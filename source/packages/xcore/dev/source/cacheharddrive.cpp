// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::HardDiskCache: copies game files to the Xbox 360 utility drive (CACHE:) for faster loading.
///
/// The asserts and the spam message sit on the lines the binary passes as __LINE__ (#line).

#include <xtl.h>    // First: rw/core/filesys/device.h undoes winbase.h's CreateDirectory/RemoveDirectory macros.

#include "coreallocator/icoreallocator.h"
#include "eathread/eathread.h"
#include "rw/core/filesys/async.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/filesys/loadsave.h"
#include "rw/core/filesys/manager.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/cacheharddrive.h"
#include "xcore/impl/fileloader.h"  // xcore::ConvertSlashes
#include "xcore/impl/print.h"

#include <string.h>

/// XMountUtilityDrive parameters: the utility drive's cluster size and the size of its file cache.
enum
{
    kUtilityDriveBytesPerCluster = 0x2000,  // 8 KB
    kUtilityDriveFileCacheSize = 0x7D000    // 500 KB
};

/// The buffer CopyFileToCache copies through: its size (the size of each read and write) and
/// alignment.
enum
{
    kCopyBufferSize = 0x10000,  // 64 KB
    kCopyBufferAlign = 4
};

/// How long CopyFileToCache sleeps between checks while it is paused, in milliseconds.
enum
{
    kPauseSleepTime = 250
};

/// How the cache's files are opened for writing: created, or emptied when they exist.
enum
{
    kOpenWriteFlags = rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE |
                      rw::core::filesys::AsyncOp::FOPEN_OVERWRITE
};

namespace xcore {

/**
  \brief Constructs a cache without a drive (MountCacheHardDrive mounts it).
*/
// 0x83911B20
HardDiskCache::HardDiskCache()
    : mPauseCache(false),
      mTerminateCache(false)
{
    mCacheDrivePath[0] = 0;
}

/**
  \brief Whether the utility drive is mounted.
*/
// 0x83911B38
bool HardDiskCache::IsCacheDriveAvailable() const
{
    return mCacheDrivePath[0] != 0;
}

/**
  \brief Makes a copy in progress (CopyFileToCache, on another thread) give up, and every later
         one fail.
*/
// 0x83911B50
void HardDiskCache::TerminateCache()
{
    mTerminateCache = true;
}

/**
  \brief Mounts the utility drive as the cache; its path becomes "CACHE:\". When mounting fails,
         the cache stays unavailable.
  \param gameId            Not used.
  \param bForceClearCache  Format the utility drive, discarding what was cached before.
*/
// 0x83916D00
void HardDiskCache::MountCacheHardDrive(const char *gameId, bool bForceClearCache)
{
    mCacheDrivePath[0] = 0;
    const DWORD result = XMountUtilityDrive(bForceClearCache, kUtilityDriveBytesPerCluster, kUtilityDriveFileCacheSize);
#line 65
    XCORE_SPAM("XMountUtilityDrive : %d\n", result);
    if (result == ERROR_SUCCESS)
    {
        rw::core::stdc::StringCopy(mCacheDrivePath, "CACHE:\\");
        XFlushUtilityDrive();
    }
}

/**
  \brief Checks that the cache holds a complete set of files of this game version. When it does
         not, it is emptied and stamped with this version, to be filled again.
  \param versionNumber  The game's cache version.
  \param cacheFiles     The files that are cached.
  \param numCacheFile   How many there are.
  \return               Whether the cache is valid as it is (false without a cache drive).
*/
// 0x83919B68
bool HardDiskCache::ValidateCacheVersion(unsigned int versionNumber, const char **cacheFiles, unsigned int numCacheFile)
{
    if (IsCacheDriveAvailable())
    {
        if (CheckVersionFile(versionNumber) && ValidateCachedFiles(cacheFiles, numCacheFile))
            return true;

        ConsolePrintFunction("***HardDisk Cache Incomplete or Game Version %d, Invalid. Cache will be repopulated\n", versionNumber);
        EraseCache(cacheFiles, numCacheFile);
        CreateVersionFile(versionNumber);
    }

    return false;
}

/**
  \brief Puts the cache drive at the head of the file system's search path, so that cached files
         are found before the originals.
*/
// 0x83911B60
void HardDiskCache::AddCacheDriveToSeachPath()
{
    if (IsCacheDriveAvailable())
        rw::core::filesys::Manager::GetInstance()->AddSearchLocation("CACHE:", rw::core::filesys::Manager::SEARCHPATH_ADD_TO_HEAD);
}

/**
  \brief Whether a file is in the cache: its copy there has the size of the original (in the
         file system's current directory).
  \param srcFilename  The file, as the game opens it.
*/
// 0x83911BA8
bool HardDiskCache::CheckFileCached(const char *srcFilename)
{
    if (!IsCacheDriveAvailable())
        return false;

    char finalFilename[256];
    char fullsrcFilename[256];
    rw::core::stdc::Snprintf(finalFilename, sizeof(finalFilename), "%s%s", mCacheDrivePath, srcFilename);
    rw::core::stdc::Snprintf(fullsrcFilename, sizeof(fullsrcFilename), "%s/%s", rw::core::filesys::Manager::GetInstance()->GetCWD(), srcFilename);
    ConvertSlashes(finalFilename, finalFilename);
    ConvertSlashes(fullsrcFilename, fullsrcFilename);
    return rw::core::filesys::GetSize(finalFilename) == rw::core::filesys::GetSize(fullsrcFilename);
}

/**
  \brief Copies a file to the cache unless it is there already.
  \param filename   The file, as the game opens it.
  \param allocator  Allocator of the copy buffer.
  \param priority   Priority of the file operations.
*/
// 0x8391B938
void HardDiskCache::InstallCacheData(const char *filename, EA::Allocator::ICoreAllocator &allocator, int priority)
{
    if (IsCacheDriveAvailable() && !CheckFileCached(filename))
        CopyFileToCache(filename, allocator, priority);
}

/**
  \brief Copies a file to the cache, through a temporary file (<name>.tmp) that is renamed once the
         copy is complete. Between pieces of kCopyBufferSize bytes it waits while the copy is paused
         (CopyFileToCachePause) and gives up when TerminateCache has been called.
  \param srcFilename  The file, as the game opens it; it gets the same path on the cache drive.
  \param alloctor     Allocator of the copy buffer.
  \param priority     Priority of the file operations.
  \return             Whether the file is now cached.
*/
// 0x83919C30
bool HardDiskCache::CopyFileToCache(const char *srcFilename, EA::Allocator::ICoreAllocator &alloctor, int priority)
{
    if (!IsCacheDriveAvailable())
        return false;

    char finalFilename[256];
    char tmpFilename[256];
    rw::core::stdc::Snprintf(finalFilename, sizeof(finalFilename), "%s%s", mCacheDrivePath, srcFilename);
    rw::core::stdc::Snprintf(tmpFilename, sizeof(tmpFilename), "%s%s.tmp", mCacheDrivePath, srcFilename);
    ConvertSlashes(finalFilename, finalFilename);
    ConvertSlashes(tmpFilename, tmpFilename);

    if (mTerminateCache)
        return false;

    rw::core::filesys::Delete(finalFilename);
    rw::core::filesys::Delete(tmpFilename);
    XFlushUtilityDrive();

    if (!CheckDirectory(tmpFilename))
        return false;

    void *buffer = alloctor.Alloc(kCopyBufferSize, "TempBuffer", EA::Allocator::MEM_TEMP, kCopyBufferAlign, 0);
#line 261
    XCORE_ASSERT(buffer);

    // Every way out of the block below destroys ao before the buffer is freed (done:).
    bool success = false;
    {
        rw::core::filesys::AsyncOp ao;

        if (mTerminateCache)
            goto done;

        ao.Open(srcFilename, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, priority);
        ao.Wait();
        rw::core::filesys::Handle *const srcHandle = ao.GetResultHandle();
        if (srcHandle == NULL || mTerminateCache)
            goto done;

        ao.Open(tmpFilename, kOpenWriteFlags, NULL, NULL, priority);
        ao.Wait();
        rw::core::filesys::Handle *const tmpHandle = ao.GetResultHandle();
        if (tmpHandle == NULL)
        {
            ao.Close(srcHandle, NULL, NULL, 0);
            ao.Wait();
            goto done;
        }

        success = true;
        unsigned __int64 offset = 0;
        const unsigned __int64 fileSize = rw::core::filesys::GetSize(srcHandle);
        do
        {
            if (mTerminateCache)
            {
                ConsolePrintFunction("FileCache read - fast exit \n");
                success = false;
                goto done;
            }

            ao.Read(srcHandle, buffer, offset, kCopyBufferSize, NULL, NULL, priority);
            ao.Wait();
            const unsigned __int64 bytesRead = ao.GetResultSize();
            if (bytesRead > 0)
            {
                if (mTerminateCache)
                {
                    ConsolePrintFunction("FileCache write - fast exit \n");
                    success = false;
                    goto done;
                }

                ao.Write(tmpHandle, buffer, offset, bytesRead, NULL, NULL, priority);
                ao.Wait();
                if (ao.GetResultSize() != bytesRead)
                {
#line 319
                    XCORE_ASSERT_MSG(false, "Write Failed!\n");
                    success = false;
                    break;
                }
                offset += bytesRead;
            }
            else
            {
#line 326
                XCORE_ASSERT_MSG(false, "Read Failed!\n");
                success = false;
                break;
            }

            while (mPauseCache)
            {
                EA::Thread::ThreadSleep(kPauseSleepTime);
                if (mTerminateCache)
                {
                    ConsolePrintFunction("FileCache pause - fast exit \n");
                    success = false;
                    goto done;
                }
            }
        }
        while (offset < fileSize);

        ao.Close(srcHandle, NULL, NULL, 0);
        ao.Wait();
        ao.Close(tmpHandle, NULL, NULL, 0);
        ao.Wait();
        XFlushUtilityDrive();

        if (mTerminateCache)
        {
            success = false;
        }
        else
        {
            if (success)
            {
                if (!rw::core::filesys::Move(tmpFilename, finalFilename))
                {
#line 354
                    XCORE_ASSERT_MSG(false, "Failed to move file %s -> %s", tmpFilename, finalFilename);
                    success = false;
                }
            }
            else
            {
                rw::core::filesys::Delete(tmpFilename);
            }
            XFlushUtilityDrive();
        }
    }

done:
    // The buffer goes back to the default allocator, not to alloctor.
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(buffer, 0);
    return success;
}

/**
  \brief Pauses or resumes a copy in progress (CopyFileToCache, on another thread).
  \param PauseCache  Whether to pause.
*/
// 0x83911C70
void HardDiskCache::CopyFileToCachePause(bool PauseCache)
{
    mPauseCache = PauseCache;
}

/**
  \brief Whether a directory exists.
*/
// 0x83911C78
bool HardDiskCache::DirectoryExists(const char *dir)
{
    rw::core::filesys::DirectoryEntry entry;
    entry.OpenDirectory(dir, NULL);
    return entry.IsValid();
}

/**
  \brief Makes sure the directory of a file exists, creating it (and the directories above it) when
         it does not.
  \param path  The file's path.
  \return      Whether the directory exists now.
*/
// 0x83916D80
bool HardDiskCache::CheckDirectory(const char *path)
{
    const char *lastSlash = strrchr(path, '\\');
#line 417
    XCORE_ASSERT(lastSlash!=NULL);
    const int dirLength = lastSlash - path;
    char dir[256];
    rw::core::stdc::StringnCopy(dir, path, dirLength + 1);
    dir[dirLength] = 0;

    if (DirectoryExists(dir))
        return true;

    if (rw::core::filesys::CreateDirectory(dir))
    {
        XFlushUtilityDrive();
        return true;
    }

    // Creating it failed (its parent is missing): make the parent first, through dir's own
    // check, then try again.
    rw::core::filesys::RemoveDirectory(dir);
    XFlushUtilityDrive();
    return CheckDirectory(dir) && CheckDirectory(path);
}

/**
  \brief Whether the cache is stamped with a version: the file <cache path><version>.ver exists.
*/
// 0x83911CC8
bool HardDiskCache::CheckVersionFile(unsigned int versionNumber)
{
    char versionCacheFilename[256];
    rw::core::stdc::Snprintf(versionCacheFilename, sizeof(versionCacheFilename), "%s%d.ver", mCacheDrivePath, versionNumber);
    ConvertSlashes(versionCacheFilename, versionCacheFilename);
    return rw::core::filesys::Exists(versionCacheFilename);
}

/**
  \brief Stamps the cache with a version: writes the file <cache path><version>.ver (holding its
         own name).
  \return  Whether the file was written.
*/
// 0x83916E78
bool HardDiskCache::CreateVersionFile(unsigned int versionNumber)
{
    char versionCacheFilename[256];
    rw::core::stdc::Snprintf(versionCacheFilename, sizeof(versionCacheFilename), "%s%d.ver", mCacheDrivePath, versionNumber);
    ConvertSlashes(versionCacheFilename, versionCacheFilename);

    bool success = true;
    rw::core::filesys::AsyncOp ao;
    ao.Open(versionCacheFilename, kOpenWriteFlags, NULL, NULL, 0);
    ao.Wait();
    rw::core::filesys::Handle *const handle = ao.GetResultHandle();
    if (handle == NULL)
    {
#line 485
        XCORE_ASSERT_MSG(false, "Failed to create %s!\n", versionCacheFilename);
        return false;
    }

    const unsigned int length = rw::core::stdc::StringLength(versionCacheFilename);
    ao.Write(handle, versionCacheFilename, 0, length, NULL, NULL, 0);
    ao.Wait();
    if (ao.GetResultSize() != length)
    {
#line 499
        XCORE_ASSERT_MSG(false, "Write Failed!\n");
        success = false;
    }

    ao.Close(handle, NULL, NULL, 0);
    ao.Wait();
    XFlushUtilityDrive();
    return success;
}

/**
  \brief Writes the utility drive's cached data out.
*/
// 0x83911D18
void HardDiskCache::Flush()
{
    XFlushUtilityDrive();
}

/**
  \brief Checks the cached files: a cached file must open and read. Unreadable or empty copies are
         deleted; files not cached yet do not count against the cache.
  \param cacheFiles    The files that are cached.
  \param numCacheFile  How many there are.
  \return              Whether every cached copy was good.
*/
// 0x83911D20
bool HardDiskCache::ValidateCachedFiles(const char **cacheFiles, unsigned int numCacheFile)
{
    bool valid = true;
    for (unsigned int i = 0; i < numCacheFile; ++i)
    {
        char cachedFilename[256];
        rw::core::stdc::Snprintf(cachedFilename, sizeof(cachedFilename), "%s%s", mCacheDrivePath, cacheFiles[i]);
        ConvertSlashes(cachedFilename, cachedFilename);

        if (!rw::core::filesys::Exists(cachedFilename))
        {
            rw::core::filesys::Delete(cachedFilename);
            if (!rw::core::filesys::Exists(cacheFiles[i]))
                ConsolePrintFunction("File %s does not exist! Please remove this from the list of files to cache on the hard disk\n", cacheFiles[i]);
            continue;
        }

        rw::core::filesys::AsyncOp ao;
        ao.Open(cachedFilename, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
        ao.Wait();
        rw::core::filesys::Handle *const handle = ao.GetResultHandle();
        if (handle != NULL)
        {
            const unsigned __int64 size = rw::core::filesys::GetSize(cachedFilename);
            if (size == 0)
            {
                ao.Close(handle, NULL, NULL, 0);
                ao.Wait();
                rw::core::filesys::Delete(cachedFilename);
                valid = false;
                if (rw::core::filesys::GetSize(cacheFiles[i]) == 0)
                    ConsolePrintFunction("File %s is 0 bytes in size! Please remove this file from the list of files to cache on the hard disk\n", cacheFiles[i]);
                continue;
            }

            // Reading the start of the file is enough to know it is readable.
            char testBuffer[64];
            const unsigned __int64 testSize = (size > sizeof(testBuffer)) ? sizeof(testBuffer) : size;
            ao.Read(handle, testBuffer, 0, testSize, NULL, NULL, 0);
            ao.Wait();
            const unsigned __int64 bytesRead = ao.GetResultSize();
            ao.Close(handle, NULL, NULL, 0);
            ao.Wait();
            if (bytesRead == testSize)
                continue;
        }

        rw::core::filesys::Delete(cachedFilename);
        valid = false;
    }

    return valid;
}

/**
  \brief Deletes the cached files and their temporary files.
  \param cacheFiles    The files that are cached.
  \param numCacheFile  How many there are.
*/
// 0x83911F50
void HardDiskCache::EraseCache(const char **cacheFiles, unsigned int numCacheFile)
{
    for (unsigned int i = 0; i < numCacheFile; ++i)
    {
        char cachedFilename[256];
        char tmpFilename[256];
        rw::core::stdc::Snprintf(cachedFilename, sizeof(cachedFilename), "%s%s", mCacheDrivePath, cacheFiles[i]);
        rw::core::stdc::Snprintf(tmpFilename, sizeof(tmpFilename), "%s%s.tmp", mCacheDrivePath, cacheFiles[i]);
        ConvertSlashes(cachedFilename, cachedFilename);
        ConvertSlashes(tmpFilename, tmpFilename);
        rw::core::filesys::Delete(cachedFilename);
        rw::core::filesys::Delete(tmpFilename);
    }

    XFlushUtilityDrive();
}

} // namespace xcore
