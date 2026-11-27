// xstorage.cpp - Xbox utility drive ("cache:") API family on PC (declared in port/xdk_shim/xbox.h).
//
// STUBS.  The console's utility partition is a scratch drive the game installs ~30 data files
// to.  PC reads the data directory directly, so mounting reports failure (the game's
// HardDiskCache then runs without a cache drive) and flushing succeeds trivially.  The platform
// lane decides whether a writable cache directory is ever wanted.
#include <xbox.h>
#include "sk8pc/stub.h"

extern "C" DWORD WINAPI XMountUtilityDrive(BOOL /*fFormatClean*/, DWORD /*dwBytesPerCluster*/,
                                          SIZE_T /*dwFileCacheSize*/)
{
    SK8_STUB_MSG("no utility drive on PC: reporting mount failure");
    // The XDK returns an error code; the old BOOL FALSE (0) read as ERROR_SUCCESS, so the game
    // put an empty CACHE: at the head of the search path (every open tried it first).
    return ERROR_NOT_READY;
}

extern "C" DWORD WINAPI XFlushUtilityDrive(void)
{
    SK8_STUB();
    return ERROR_SUCCESS;
}
