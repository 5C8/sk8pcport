// (c) Electronic Arts. All Rights Reserved.
/// \file
/// InputManager: owns the input devices, the input map, the per-group pad caches, the game's
/// inputs (InputSK8) and the controllers' vibration.

#include "inputman.h"

#include "vibration.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgcontrollerinserted.h"
#include "generated/eventsys/messages/cmsgcontrollerremoved.h"
#include "scaffold/core/input/inputdevicemgr.h"
#include "scaffold/core/input/inputmap.h"
#include "scaffold/core/input/inputpad.h"
#include "scaffold/core/input/inputparse.h"
#include "scaffold/core/input/padcache.h"
#include "scaffold/core/input/paddevice.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;

namespace Sk8 {
namespace Input {

/**
  \brief Creates an empty manager; Init creates the devices, caches and inputs.
*/
// 0x82A7C538
InputManager::InputManager()
: mInputDeviceMgr(NULL)
{
    rw::core::stdc::MemClear(mPadCache, sizeof(mPadCache));
    rw::core::stdc::MemClear(mInputMaps, sizeof(mInputMaps));
    rw::core::stdc::MemClear(mInputPads, sizeof(mInputPads));
    rw::core::stdc::MemClear(mInputs, sizeof(mInputs));
    rw::core::stdc::MemClear(mVibration, sizeof(mVibration));
}

// 0x82A7FD88
InputManager::~InputManager()
{
    Purge();
}

/**
  \brief Loads an input map file (with its included files) and compiles every input state of the
         game (SK8_INPUT_STATES) into it under its name.
  \param fn  Path of the input map file.
  \return    The new input map.
*/
// 0x82A7C5C8
cInputMap *InputManager::LoadInputMap(const char *fn)
{
    cInputPreProcessor prepro;
    int dataSize;
    char *data = prepro.LoadFileSize(fn, &dataSize);

    cInputMap *theMap = new (kMemCategory_System, "InputMap", EA::Allocator::MEM_PERM) cInputMap;
    theMap->Init(kIS_Num);
    theMap->LoadMapFile(data, dataSize);

    delete data;

#define SK8_COMPILE_INPUT_STATE(name) theMap->CompileMap(kIS_##name, #name);
    SK8_INPUT_STATES(SK8_COMPILE_INPUT_STATE)
#undef SK8_COMPILE_INPUT_STATE

    theMap->PurgeMapFile();

    return theMap;
}

/**
  \brief Creates the input device manager, loads the input map, creates a pad cache per input group
         with a pad and a game input per controller, and a vibration per pad device.
*/
// 0x82A7FD90
void InputManager::Init()
{
    mInputDeviceMgr = new (kMemCategory_System, "cInputDeviceMgr", EA::Allocator::MEM_PERM) cInputDeviceMgr;
    mInputDeviceMgr->Init();

    mInputMaps[0] = LoadInputMap("config/input.cfg");

    for (int group = 0; group < kINPUT_GROUP_NUM; ++group)
    {
        cPadCache *pCache = new (kMemCategory_System, "cPadCache", EA::Allocator::MEM_PERM) cPadCache(mInputDeviceMgr);
        pCache->Init();
        mPadCache[group] = pCache;

        for (int idx = 0; idx < kNumInputs; ++idx)
        {
            mInputPads[group][idx] = new (kMemCategory_System, "cInputPad", EA::Allocator::MEM_PERM) cInputPad;
            mInputs[group][idx] = new (kMemCategory_System, "InputSK8", EA::Allocator::MEM_PERM) InputSK8(mInputPads[group][idx], mInputMaps[0]);
        }
    }

    for (int idx = 0; idx < mInputDeviceMgr->GetNumPads(); ++idx)
    {
        mVibration[idx] = new (kMemCategory_System, "Vibration", EA::Allocator::MEM_PERM) Vibration(mInputDeviceMgr->GetPadDevice(idx));
    }
}

/**
  \brief Deletes everything Init created.
*/
// 0x82A7D690
void InputManager::Purge()
{
    for (int idx = 0; idx < mInputDeviceMgr->GetNumPads(); ++idx)
    {
        delete mVibration[idx];
        mVibration[idx] = NULL;
    }

    for (int group = 0; group < kINPUT_GROUP_NUM; ++group)
    {
        for (int idx = 0; idx < kNumInputs; ++idx)
        {
            delete mInputs[group][idx];
            mInputs[group][idx] = NULL;
            delete mInputPads[group][idx];
            mInputPads[group][idx] = NULL;

            // Binary bug, kept: the group's pad cache is purged and deleted inside the per-input loop,
            // so the later passes call Purge on the NULL pointer.
            mPadCache[group]->Purge();
            delete mPadCache[group];
            mPadCache[group] = NULL;
        }
    }

    for (int map = 0; map < arraysize(mInputMaps); ++map)
    {
        delete mInputMaps[map];
        mInputMaps[map] = NULL;
    }

    mInputDeviceMgr->Purge();
    delete mInputDeviceMgr;
    mInputDeviceMgr = NULL;
}

/**
  \brief Samples the pads, then tells the front end (once it exists) about each controller that was
         plugged in or pulled out.
*/
// 0x82A83A00
void InputManager::PollHardwareForInput()
{
    mInputDeviceMgr->PollHardwareForInput();

    if (FrontEndManagerSingleton::IsValid())
    {
        for (int idx = 0; idx < mInputDeviceMgr->GetNumPads(); ++idx)
        {
            if (mInputDeviceMgr->WasInserted(idx))
            {
                cMsgControllerInserted msg(idx);
                FrontEndManagerSingleton::Get().GetBroadcaster().SendMsg(msg);
            }
            else if (mInputDeviceMgr->WasRemoved(idx))
            {
                cMsgControllerRemoved msg(idx);
                FrontEndManagerSingleton::Get().GetBroadcaster().SendMsg(msg);
            }
        }
    }
}

/**
  \brief Number of input frames cached for the group and not yet read.
*/
// 0x82A7D830
unsigned int InputManager::NumCached(eINPUT_GROUP input_group) const
{
    if (mPadCache[input_group] != NULL)
    {
        return mPadCache[input_group]->NumCached();
    }

    return 0;
}

// 0x82A7D858
void InputManager::FlushCache(eINPUT_GROUP input_group)
{
    if (mPadCache[input_group] != NULL)
    {
        mPadCache[input_group]->Flush();
    }
}

// 0x82A7D880
void InputManager::CacheInput(eINPUT_GROUP input_group)
{
    if (mPadCache[input_group] != NULL)
    {
        mPadCache[input_group]->CacheInput();
    }
}

/**
  \brief Moves the group's pads on to the next cached input frame.
  \return  Whether there was a cached frame.
*/
// 0x82A800C8
bool InputManager::NextInput(eINPUT_GROUP input_group)
{
    if (mPadCache[input_group] != NULL && mPadCache[input_group]->NextInput())
    {
        for (int i = 0; i < kNumInputs; ++i)
        {
            mInputPads[input_group][i]->Update(mPadCache[input_group]->ButtonValues(i), mPadCache[input_group]->NumButtons(i));
        }

        return true;
    }

    return false;
}

/**
  \brief Moves the group's pads on to the newest cached input frame, skipping the older ones.
  \return  Whether there was a cached frame.
*/
// 0x82A80190
bool InputManager::LastInput(eINPUT_GROUP input_group)
{
    bool gotInput = false;

    if (mPadCache[input_group] != NULL)
    {
        while (mPadCache[input_group]->NextInput())
        {
            gotInput = true;
        }

        if (gotInput)
        {
            for (int i = 0; i < kNumInputs; ++i)
            {
                mInputPads[input_group][i]->Update(mPadCache[input_group]->ButtonValues(i), mPadCache[input_group]->NumButtons(i));
            }
        }
    }

    return gotInput;
}

/**
  \brief Copies a pad's raw input from the device manager's current sample.
  \param cache_line  Receives the sample.
  \param idx         Index of the pad.
*/
// 0x82A80278
void InputManager::GetRawInputCacheLine(InputDevices::CacheLine *cache_line, int idx)
{
    mInputDeviceMgr->GetRawPadData(cache_line, idx);
}

// 0x82A802E0
void InputManager::UpdateVibration()
{
    for (int i = 0; i < mInputDeviceMgr->GetNumPads(); ++i)
    {
        mVibration[i]->Update();
    }
}

} // namespace Input
} // namespace Sk8
