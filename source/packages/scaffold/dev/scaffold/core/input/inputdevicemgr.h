// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Input device manager: owns the pad devices and double-buffers their sampled input.

#ifndef SCAFFOLD_CORE_INPUT_INPUTDEVICEMGR_H
#define SCAFFOLD_CORE_INPUT_INPUTDEVICEMGR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "paddefs.h"
#include "eathread/eathread_atomic.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"

class cPadDevice;

/// Owns the pad devices (up to 4) and double-buffers their input. PollHardwareForInput samples every
/// pad into the inactive half of mInputCache and mActive (a pad is active when it reported buttons)
/// and then publishes that half by switching mActiveIndex, so readers on other threads always see one
/// complete sample; the other half keeps the previous sample for insertion and removal detection.
class cInputDeviceMgr
{
    InputDevices::CacheLine mInputCache[4][2];
    EA::Thread::AtomicInt<unsigned int> mActiveIndex;
    int mNumPadDevices;
    cPadDevice *mPadDevices[4];
    bool mActive[2][4];

public:
    cInputDeviceMgr();

    // 0x8373E2A8
    virtual ~cInputDeviceMgr()
    {
    }

    void Init();

    void Purge();

    void PollHardwareForInput();

    // 0x82A7C218
    int GetNumPads() const
    {
        return mNumPadDevices;
    }

    // The asserts pass the original header's line numbers.

    /// Whether pad idx is connected in the current sample but was not in the previous one.
    // 0x82A82A70
#line 24
    bool WasInserted(int idx) const { XCORE_ASSERT(idx < mNumPadDevices); return !Last()[idx] && Current()[idx]; }

    /// Whether pad idx was connected in the previous sample but is not in the current one.
    // 0x82A82B98
#line 25
    bool WasRemoved(int idx) const { XCORE_ASSERT(idx < mNumPadDevices); return Last()[idx] && !Current()[idx]; }

    // 0x82A7C228
#line 26
    cPadDevice *GetPadDevice(int idx) const { XCORE_ASSERT(idx < mNumPadDevices); return mPadDevices[idx]; }

    /**
      \brief Copies pad's input from the current sample.
      \param raw  Receives the sample.
      \param pad  Index of the pad.
    */
    // 0x82A7FD28
    void GetRawPadData(InputDevices::CacheLine *raw, int pad) const
    {
        rw::core::stdc::MemCopy(raw, &mInputCache[pad][mActiveIndex], sizeof(InputDevices::CacheLine));
    }

private:
    /// The active flags of the current sample (the half mActiveIndex selects).
    // 0x82A7FC90
    const bool *Current() const
    {
        return mActive[mActiveIndex];
    }

    /// The active flags of the previous sample (the other half).
    // 0x82A7FCD8
    const bool *Last() const
    {
        return mActive[!mActiveIndex];
    }
};

#endif // SCAFFOLD_CORE_INPUT_INPUTDEVICEMGR_H
