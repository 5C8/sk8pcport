// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::BackEndManager: creates, updates and destroys the back-end modules; and the
/// IBackEndModule base.

#include "be.h"

#include "be_cheats.h"
#include "be_eastereggs.h"
#include "be_fe.h"
#include "be_game.h"
#include "be_nis.h"
#include "be_players.h"
#include "be_profile.h"
#include "be_replay.h"
#include "be_stats.h"
#include "be_tricks.h"
#include "be/cac/be_cac.h"
#include "be/map/be_logbook.h"
#include "be/map/be_mapmanager.h"
#include "be/map/be_spotbible.h"
#include "be/missions/be_missionmanager.h"

namespace Sk8 {
namespace BE {

IBackEndModule *BackEndManager::mBEModules[BE_MODULE_TOTAL];

// 0x8385CC58
/**
  \brief Creates every back-end module (in this order, each in its eBE_MODULE slot), then
         initializes them in slot order.
*/
void BackEndManager::Init()
{
    for (int i = 0; i < BE_MODULE_TOTAL; ++i)
    {
        mBEModules[i] = NULL;
    }

    mBEModules[BE_MODULE_FE] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) FEBackEnd();
    mBEModules[BE_MODULE_PLAYERS] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) PlayersBackEnd();
    mBEModules[BE_MODULE_GAME] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) GameBackEnd();
    mBEModules[BE_MODULE_TRICKS] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) TricksBackEnd();
    mBEModules[BE_MODULE_MISSION] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) MissionBackEndManager();
    mBEModules[BE_MODULE_UNLOCKABLES] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) UnlockablesBackEnd();
    mBEModules[BE_MODULE_CAC] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) CACBackEnd();
    mBEModules[BE_MODULE_PROFILE] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) ProfileBackEnd();
    mBEModules[BE_MODULE_ONLINE] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) OnlineBackEnd();
    mBEModules[BE_MODULE_REPLAY] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) ReplayBackEnd();
    mBEModules[BE_MODULE_MAP] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) MapBackEndManager();
    mBEModules[BE_MODULE_NIS] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) NISBackEnd();
    mBEModules[BE_MODULE_SPOTBIBLE] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) SpotBibleBackend();
    mBEModules[BE_MODULE_CHEATS] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) CheatsBackEnd();
    mBEModules[BE_MODULE_LOGBOOK] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) LogBookBackend();
    mBEModules[BE_MODULE_STATS] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) StatsBackEnd();
    mBEModules[BE_MODULE_EASTEREGGS] = new (kMemCategory_BE, "BE", EA::Allocator::MEM_PERM) EasterEggsBackEnd();

    for (int i = 0; i < BE_MODULE_TOTAL; ++i)
    {
        if (mBEModules[i] != NULL)
        {
            mBEModules[i]->Init();
        }
    }
}

// 0x8385D310
/// Purges and deletes every module.
void BackEndManager::Purge()
{
    for (int i = 0; i < BE_MODULE_TOTAL; ++i)
    {
        if (mBEModules[i] != NULL)
        {
            mBEModules[i]->Purge();
            delete mBEModules[i];
            mBEModules[i] = NULL;
        }
    }
}

// 0x8385D418
void BackEndManager::SimUpdate()
{
    for (int i = 0; i < BE_MODULE_TOTAL; ++i)
    {
        if (mBEModules[i] != NULL)
            mBEModules[i]->SimUpdate();
    }
}

// 0x8385D4B0
void BackEndManager::RenderUpdate()
{
    for (int i = 0; i < BE_MODULE_TOTAL; ++i)
    {
        if (mBEModules[i] != NULL)
            mBEModules[i]->RenderUpdate();
    }
}

// 0x8385D548
/// Records the creating thread: modules must be called on that thread (TestThreadID).
IBackEndModule::IBackEndModule(eBE_MODULE interfaceIndex)
    : mInterfaceIndex(interfaceIndex)
{
    mLastThreadId = xcore::GetThreadId();
}
// 0x8385D598
void IBackEndModule::TestThreadID()
{
    void *currentThreadId = xcore::GetThreadId();
    XCORE_ASSERT_MSG(currentThreadId == mLastThreadId, "BE not called on same thread!");
}

} // namespace BE
} // namespace Sk8
