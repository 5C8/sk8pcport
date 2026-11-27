// (c) Electronic Arts. All Rights Reserved.

/// \file
/// InputManager: the game's input devices, input map, pad caches, inputs and vibration.

#ifndef INPUT_INPUTMAN_H
#define INPUT_INPUTMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inputsk8.h"
#include "xcore/impl/assert.h"

namespace InputDevices {

struct CacheLine;

} // namespace InputDevices

namespace Sk8 {
namespace Input {

class Vibration;

} // namespace Input
} // namespace Sk8

class cInputDeviceMgr;
class cInputMap;
class cInputPad;
class cPadCache;

namespace Sk8 {
namespace Input {

/// Number of game controllers (PDB constant).
const int kNumInputs = 4;

/// Owns the input device manager, the input map, a pad cache per input group (eINPUT_GROUP) and per
/// group a pad and a game input (InputSK8) for each controller, plus each pad device's vibration.
class InputManager
{
    Vibration *mVibration[4];
    cInputDeviceMgr *mInputDeviceMgr;
    cInputMap *mInputMaps[1];
    cPadCache *mPadCache[2];
    cInputPad *mInputPads[2][4];
    InputSK8 *mInputs[2][4];

public:
    InputManager();

    ~InputManager();

    void Init();

    void Purge();

    void PollHardwareForInput();

    void CacheInput(eINPUT_GROUP input_group);

    void FlushCache(eINPUT_GROUP input_group);

    unsigned int NumCached(eINPUT_GROUP input_group) const;

    bool NextInput(eINPUT_GROUP input_group);

    bool LastInput(eINPUT_GROUP input_group);

    // The one-line accessors sit on the original header's lines (their asserts pass them).
    // 0x82BE9380
#line 51
    InputSK8 *GetInput(eINPUT_GROUP input_group, int idx) { XCORE_ASSERT(idx >= 0 && idx < arraysize(mInputs[input_group]) && mInputs[input_group][idx]); return mInputs[input_group][idx]; }

    cInputMap *GetMap(int);

    void GenerateInputEvents(int);

    void GetRawInputCacheLine(InputDevices::CacheLine *cache_line, int idx);

    // 0x82BE9418
#line 77
    Vibration *GetVibration(int idx) { XCORE_ASSERT(idx >= 0 && idx < arraysize(mVibration) && mVibration[idx]); return mVibration[idx]; }

    void UpdateVibration();

private:
    cInputMap *LoadInputMap(const char *fn);
};

} // namespace Input
} // namespace Sk8

#endif // INPUT_INPUTMAN_H
