// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game back end's modules: the IBackEndModule interface and BackEndManager, which creates and updates them.

#ifndef BE_BE_H
#define BE_BE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace BE {

/// The back-end modules, by their slot in BackEndManager::mBEModules.
enum eBE_MODULE
{
    BE_MODULE_FE = 0,
    BE_MODULE_GAME = 1,
    BE_MODULE_PLAYERS = 2,
    BE_MODULE_MISSION = 3,
    BE_MODULE_TRICKS = 4,
    BE_MODULE_UNLOCKABLES = 5,
    BE_MODULE_CAC = 6,
    BE_MODULE_PROFILE = 7,
    BE_MODULE_ONLINE = 8,
    BE_MODULE_REPLAY = 9,
    BE_MODULE_MAP = 10,
    BE_MODULE_NIS = 11,
    BE_MODULE_SPOTBIBLE = 12,
    BE_MODULE_CHEATS = 13,
    BE_MODULE_LOGBOOK = 14,
    BE_MODULE_STATS = 15,
    BE_MODULE_EASTEREGGS = 16,
    BE_MODULE_TOTAL = 17,
};

class IBackEndModule;

/// Owner of the back-end modules (static only): Init creates them, Purge, SimUpdate and RenderUpdate
/// call every module, GetInterface returns one by its eBE_MODULE slot.
class BackEndManager
{
    static IBackEndModule *mBEModules[BE_MODULE_TOTAL];

public:
    static void Init();

    static void Purge();

    static void SimUpdate();

    static void RenderUpdate();

    // 0x827ED938
    static IBackEndModule *GetInterface(eBE_MODULE interfaceIndex)
    {
        return mBEModules[interfaceIndex];
    }

private:
    virtual ~BackEndManager();
};

/// Interface of a back-end module: Init/Purge plus per-frame simulation and render updates, and a
/// check (TestThreadID) that the module is always called from the same thread.
class IBackEndModule
{
    eBE_MODULE mInterfaceIndex;
    void *mLastThreadId;

    IBackEndModule();

public:
    IBackEndModule(eBE_MODULE interfaceIndex);

    // 0x838E48E0
    virtual ~IBackEndModule()
    {
    }

    virtual void Init() = 0;

    virtual void Purge() = 0;

    // 0x838E4850
    virtual void SimUpdate()
    {
    }

    // 0x838E4858
    virtual void RenderUpdate()
    {
    }

protected:
    void TestThreadID();
};

} // namespace BE
} // namespace Sk8

#endif // BE_BE_H
