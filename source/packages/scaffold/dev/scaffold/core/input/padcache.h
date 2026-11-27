// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPadCache, a ring buffer of sampled pad input frames between the input device manager and the game.

#ifndef SCAFFOLD_CORE_INPUT_PADCACHE_H
#define SCAFFOLD_CORE_INPUT_PADCACHE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "paddefs.h"
#include "eathread/eathread_atomic.h"
#include "xcore/impl/assert.h"

class cInputDeviceMgr;

/// Ring buffer of pad input frames (kCacheSize frames of up to 4 pads each): CacheInput copies the
/// device manager's current input in at the write position, NextInput moves the read position on,
/// and NumButtons/ButtonValues read a pad of the frame at the read position. Both positions are
/// atomic, since the input is cached and read from different threads.
class cPadCache
{
public:
    static const int kCacheSize = 30;
private:
    InputDevices::CacheLine mInputCache[30][4];
    EA::Thread::AtomicInt<unsigned int> mCacheReadPos;
    EA::Thread::AtomicInt<unsigned int> mCacheWritePos;
    int mNumPadDevices;
    cInputDeviceMgr *mDeviceManager;

public:
    cPadCache(cInputDeviceMgr *device_manager);

    virtual ~cPadCache();

    void Init();

    void Purge();

    void CacheInput();

    bool NextInput();

    unsigned int NumCached() const;

    void Flush();

    // The two readers below sit on their original lines (their asserts report lines 27 and 34).

    /**
      \brief Number of button values the pad reported in the frame at the read position (0: no pad
             connected).
      \param pad  Pad index, 0 to GetNumPads() - 1.
    */
    // 0x82A7F3C8
#line 25
    int NumButtons(int pad) const
    {
        XCORE_ASSERT(pad >= 0 && pad < mNumPadDevices);
        return mInputCache[mCacheReadPos][pad].NumButtons;
    }

    // 0x82A7F490: the button and axis values of pad in the frame at the read position.
    const float *ButtonValues(int pad) const
    {
        XCORE_ASSERT(pad >= 0 && pad < mNumPadDevices);
        return mInputCache[mCacheReadPos][pad].Buttons;
    }

    int GetInputFrameBuffer();

    // Number of pads cached per frame (the device manager's pad count, set by Init).
    int GetNumPads() const { return mNumPadDevices; }       // 0x83738F00
    void SetNumPads(int pads) { mNumPadDevices = pads; }    // 0x83738F08
};

#endif // SCAFFOLD_CORE_INPUT_PADCACHE_H
