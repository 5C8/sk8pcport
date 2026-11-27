// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPadCache: a ring buffer of pad input frames, filled from the input device manager and read by
/// the game, possibly on another thread.
///
/// The asserts pass __LINE__ and the binary has those numbers: the #line directives put them on
/// their lines of the original file.

#include "padcache.h"

#include "inputdevicemgr.h"

#include <string.h>

/**
  \brief Creates an empty cache for the device manager's pads (Init sets it up).
  \param device_manager  The device manager whose input is cached.
*/
// 0x8373DD58
cPadCache::cPadCache(cInputDeviceMgr *device_manager)
    : mCacheReadPos(0)
    , mCacheWritePos(0)
    , mNumPadDevices(0)
    , mDeviceManager(device_manager)
{
}

// 0x83738F10
cPadCache::~cPadCache()
{
}

/**
  \brief Empties the cache and takes the pad count from the device manager. The write position
         runs one frame ahead of the read position: the frame at the read position is the
         current one.
*/
// 0x8373DE38
void cPadCache::Init()
{
    mCacheWritePos = 1;
    mCacheReadPos = 0;
#line 22
    XCORE_ASSERT(mDeviceManager);
    mNumPadDevices = mDeviceManager->GetNumPads();
}

// 0x83738F20
void cPadCache::Purge()
{
}

/**
  \brief Copies the device manager's current input of every pad (at most 4) into the frame at the
         write position, then moves the write position on.
*/
// 0x8373DED0
void cPadCache::CacheInput()
{
#line 33
    XCORE_ASSERT(mDeviceManager->GetNumPads() == GetNumPads());

    int numPads = GetNumPads() < 4 ? GetNumPads() : 4;
    for (int pad = 0; pad < numPads; ++pad)
        mDeviceManager->GetRawPadData(&mInputCache[mCacheWritePos][pad], pad);

    mCacheWritePos = (mCacheWritePos + 1) % kCacheSize;
}

/**
  \brief Returns the number of frames cached after the current one.
  \return  The number of frames NextInput can still move to.
*/
// 0x8373E018
unsigned int cPadCache::NumCached() const
{
    return ((int)mCacheWritePos - (int)mCacheReadPos + kCacheSize - 1) % kCacheSize;
}

/**
  \brief Drops the cached frames: the frame last cached becomes the current one.
*/
// 0x8373E098
void cPadCache::Flush()
{
    mCacheReadPos = (mCacheWritePos + kCacheSize - 1) % kCacheSize;
#line 58
    XCORE_ASSERT(NumCached()==0);
}

/**
  \brief Moves the read position to the next cached frame.
  \return  false if no frame is cached after the current one.
*/
// 0x8373E1A0
bool cPadCache::NextInput()
{
    unsigned int next = (mCacheReadPos + 1) % kCacheSize;
    if (next == mCacheWritePos)
        return false;

    mCacheReadPos = next;
    return true;
}
