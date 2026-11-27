// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The in-game application module: game load/unload, simulation and render update, debug menu.

#ifndef MAIN_MODULES_GAMEMODULE_H
#define MAIN_MODULES_GAMEMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/scoped_ptr.h"
#include "eathread/eathread_mutex.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/core/appman/appman.h"
#include "util/debugstringref.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/null.h"

namespace Profile {

class Analyzer;

} // namespace Profile

namespace Sk8 {

class BaseProfiler;
class GhostProxy;
class IGameUI;
class ISessionMarker;
class RecordedGameProxy;
class SimController;
class Sk8AppMan;
namespace Flow { class StateBootFlow; class StateLoading; class StateMainMenu; }
} // namespace Sk8

class cMenuItem;

namespace Sk8 {

/// Application module of the game itself (MODULE_TYPE 6): loads and unloads the game world in the
/// background, runs the simulation and render updates and owns the debug menu and the profilers.
class GameModule : public AppModule
{
public:
    /// Module type id GetType returns.
    enum
    {
        MODULE_TYPE = 6,
    };

    /// Game load/unload state machine (UpdateGameLoad advances it).
    enum eGameLoadState
    {
        eGameLoadState_None = 0,
        eGameLoadState_Enter_Loading = 1,
        eGameLoadState_In_Loading = 2,
        eGameLoadState_Exit_Loading = 3,
        eGameLoadState_In_Game = 4,
        eGameLoadState_Cleared = 5,
        eGameLoadState_Enter_Unloading = 6,
        eGameLoadState_In_Unloading = 7,
        eGameLoadState_Exit_Unloading = 8,
    };

    /// Menu shown when the game lost sync: a title and an Ok command.
    class SyncErrorMenu : public cMenu
    {
    public:
        /// Command ids of the menu items.
        enum
        {
            CMD_None = 0,
            CMD_Ok = 1,
        };

    private:
        GameModule *mModule;
        cNullMenuItem mTitleItem;
        cCommandMenuItem mCommandItem;

    public:
        SyncErrorMenu(GameModule *module);

        virtual tMIR input(int inputIndex);

        virtual tMIR onCommand(cMenuItem *item, int arg);
    };

private:
    EA::Thread::Mutex mMenuMutex;
    cMenuSys *mMenuSys;
    cMenu *mDebugMenu;
    GameModule::SyncErrorMenu *mSyncMenu;
    eastl::scoped_ptr<BaseProfiler,eastl::smart_ptr_deleter<BaseProfiler> > mProfiler;
    eastl::scoped_ptr<BaseProfiler,eastl::smart_ptr_deleter<BaseProfiler> > mRenderProfiler;
    eastl::scoped_ptr<BaseProfiler,eastl::smart_ptr_deleter<BaseProfiler> > mLoadProfiler;
    SimController *mSimController;
    GhostProxy *mGhostProxy;
    RecordedGameProxy *mRecordedGameProxy;
    IGameUI *mGameUI;
    ISessionMarker *mSessionMarker;
    bool mInputUpdate;
    bool mSentSyncCommand;
    bool mInSync;
    bool mLoadProxyWorld;
    bool mIsExiting;
    bool mAllowPreGameSubmit;
    bool mStreamerWasStalled;
    unsigned int mLastStreamerFocusTickInfo;
    rw::math::vpu::Vector3 mLastKnownStreamerPos;
    DebugStringRef mDebugStringReplayBandwidth;
    volatile GameModule::eGameLoadState mGameLoadState;
    volatile int mGameControllerIndex;

public:
    // 0x82BF9468
    virtual int GetType() const
    {
        return MODULE_TYPE;
    }
    friend class Flow::StateBootFlow; friend class Flow::StateLoading; friend class Flow::StateMainMenu; // make one (private ctor)
private:
    GameModule();

    virtual ~GameModule();

public:
    virtual void Load();

    virtual void Purge();

    virtual void GainFocus();

    virtual bool LoseFocus();

    virtual bool PreUpdate(bool bAppUpdate);

    void SetPreGameSubmit(bool bAllowPreGameSubmit);

    virtual void Update();

    virtual bool Render(float dT);

    virtual Profile::Analyzer *GetAnalyzer();

    virtual Profile::Analyzer *GetRenderAnalyzer();

    virtual Profile::Analyzer *GetLoadingAnalyzer();

    virtual bool IsThreadSafe() const;

    bool IsDebugMenuActive() const;

    void ResetGame(bool newGame);

    void ClearGame();

    // 0x82C1CFE0
    void StartGameLoad()
    {
        mGameLoadState = eGameLoadState_Enter_Loading;
    }

    // 0x82BEA028
    bool IsGameLoaded()
    {
        return mGameLoadState == eGameLoadState_In_Game || mGameLoadState == eGameLoadState_Cleared;
    }

    // 0x82C1CFF0
    void StartGameUnload()
    {
        mGameLoadState = eGameLoadState_Enter_Unloading;
    }

    // 0x82C1D000
    bool IsGameUnloaded()
    {
        return mGameLoadState == eGameLoadState_None;
    }

    // 0x82C1D018
    SimController *GetSimController()
    {
        return mSimController;
    }

    void ForceAnalyze();

    void ForceRenderAnalyze();

    // 0x838349C0
    const ISessionMarker *GetSessionMarker() const
    {
        return mSessionMarker;
    }

    void ActivateMenu(cMenu *menu, int inputID);

    void RenderMenuSys();

    void LoadDebugMenu();

    void EnterSpectatorMode();

private:
    void DoLoadScreenOnStreamerStalled();

    void DoInputUpdate();

    void DoGameUpdate();

    void UpdateGameLoad();

    void GameLoad();

    void GameUnload();

    static void backgroundGameLoad(void *pContext);

    static void backgroundGameLoadComplete(void *pContext);

    static void backgroundGameUnload(void *pContext);

    static void backgroundGameUnloadComplete(void *pContext);
};

} // namespace Sk8

namespace {

Sk8::BaseProfiler *CreateProfiler(const char *name);

Sk8::ISessionMarker *CreateSessionMarker();

}

namespace Sk8 {

extern Sk8AppMan *SK8App;

} // namespace Sk8

#endif // MAIN_MODULES_GAMEMODULE_H
