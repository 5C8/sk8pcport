// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cInputDeviceMgr: creates the pad devices and samples them into the double-buffered input cache.
///
/// The assert passes __LINE__ and the binary has that number: the #line directive puts it on its
/// line of the original file.

#include "inputdevicemgr.h"

#include "paddevice.h"
#include "juicecore/juicecore.h"

#include <string.h>

/**
  \brief Creates the manager with an empty input cache and no pads (Init creates them).
*/
// 0x8373E238
cInputDeviceMgr::cInputDeviceMgr()
    : mActiveIndex(0)
    , mNumPadDevices(0)
{
}

/**
  \brief Creates the pad devices and clears the input cache.
*/
// 0x83743F18
void cInputDeviceMgr::Init()
{
    mNumPadDevices = cPadDevice::Construct(mPadDevices, xLENGTHOF(mPadDevices));
#line 22
    XCORE_ASSERT(mNumPadDevices > 0);

    rw::core::stdc::MemClear(mActive, sizeof(mActive));
    rw::core::stdc::MemClear(mInputCache, sizeof(mInputCache));
    mActiveIndex = 0;
}

/**
  \brief Deletes the pad devices.
*/
// 0x83739020
void cInputDeviceMgr::Purge()
{
    for (int i = 0; i < mNumPadDevices; ++i)
    {
        delete mPadDevices[i];
        mPadDevices[i] = NULL;
    }

    mNumPadDevices = 0;
}

/**
  \brief Samples every pad into the half of the input cache that readers are not using, passes
         the first pad's buttons to Juice, then makes that half the current one.
*/
// 0x8373E300
void cInputDeviceMgr::PollHardwareForInput()
{
    unsigned int current = mActiveIndex;
    unsigned int next = (current == 0);
    for (int i = 0; i < mNumPadDevices; ++i)
    {
        InputDevices::CacheLine &line = mInputCache[i][next];
        line.NumButtons = mPadDevices[i]->SampleButtons(line.Buttons, xLENGTHOF(line.Buttons));
        mActive[next][i] = line.NumButtons != 0;
    }

    Juice::JuiceHook::Instance()->UpdatePad(mInputCache[0][next].Buttons);
    mActiveIndex = next;
}
