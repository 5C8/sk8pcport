// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8AppMan: the game's application manager (boot, input, rendering, data and thread messaging).

#ifndef MAIN_SK8APPMAN_H
#define MAIN_SK8APPMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "input/inputsk8.h"
#include "scaffold/core/appman/appman.h"

namespace Juice {
namespace JuiceMessaging {

class SkateJuiceMessaging;

} // namespace JuiceMessaging
} // namespace Juice

namespace xcore {

class IMemLog;

} // namespace xcore

namespace Sk8 {

class BigFileMan;
class DataSysMan;
class HDCacheMan;
class PresThreadBroadcaster;
class PresThreadMsgMan;
class SimThreadBroadcaster;
class SimThreadMsgMan;
class SplashMan;

namespace Flow {

class Manager;

} // namespace Flow

namespace Input {

class InputManager;
class InputSK8;
class Vibration;

} // namespace Input

namespace Net {

class GameInvite;

} // namespace Net

namespace Render {

class RenderMan;

} // namespace Render

/// The game's AppMan: boots and purges the application, owns the input manager, render manager,
/// thread message managers, data system, flow manager, big file/HD cache managers and splash screen.
class Sk8AppMan : public AppMan
{
    volatile bool mbAppInitalized;
    volatile bool mbAppStarted;
    int : 32;   // 4 unnamed bytes (PDB: mInputManager at 128, mFlowMan at 160; not in the PDB member list)
    Input::InputManager *volatile mInputManager;
    Render::RenderMan *mRenderMan;
    int mLocalPlayerIndex;
    xcore::IMemLog *mMemLog;
    SimThreadMsgMan *mSimThreadMsgMan;
    PresThreadMsgMan *mPresThreadMsgMan;
    Juice::JuiceMessaging::SkateJuiceMessaging *mSkateJuiceMessaging;
    DataSysMan *mDataSysMan;
    Flow::Manager *mFlowMan;
    BigFileMan *mBigFileMan;
    HDCacheMan *mHDCacheMan;
    SplashMan *mSplashMan;

public:
    Sk8AppMan();

    void MemLogStart();

    void MemLogStop();

    void MemLogFlush();

    void MemLogTick();

    void MemLogLabel(const char *label);

    Input::InputSK8 *GetSimInput(int idx);

    Input::InputSK8 *GetPresInput(int idx);

    Input::InputSK8 *GetInput(Input::eINPUT_GROUP input_group, int idx);

    Input::Vibration *GetVibration(int idx);

    bool NextInput(Input::eINPUT_GROUP input_group);

    bool LastInput(Input::eINPUT_GROUP input_group);

    // 0x830983B8
    Input::InputManager *GetInputManager()
    {
        return mInputManager;
    }

    SimThreadBroadcaster &GetSimThreadBroadcaster() const;

    PresThreadBroadcaster &GetPresThreadBroadcaster() const;

    DataSysMan &GetDataSysMan() const;

    // 0x82BE8E90
    bool GetIsFlowManActive()
    {
        return mFlowMan != 0;
    }

    Flow::Manager &GetFlowMan() const;

    HDCacheMan &GetHDCacheMan() const;

    BigFileMan &GetBigFileMan() const;

    SplashMan &GetSplashMan() const;

    void EnterFE();

    // 0x838EE0C8
    unsigned int GetModuleUpdateTick() const
    {
        return GetUpdateTick();
    }

    // 0x82C32DD8
    unsigned int GetModuleRenderTick() const
    {
        // AppMan::GetRenderTick inlined: an atomic add of 0 to the private mRenderTick.
        return GetRenderTick();
    }

    void RebootTitle(const Net::GameInvite *invite);

    const char *GetPS3ProductCode();

    void InitApp();

    void StartApp();

    // 0x82BE8EB0
    bool IsAppInitialized()
    {
        return mbAppInitalized;
    }

    // 0x82BE8EC0
    bool IsAppStarted()
    {
        return mbAppStarted;
    }

    virtual bool CanExit();

protected:
    virtual void Init(int argc, char **argv);

    virtual void Purge();

    virtual int Flush();

    virtual bool PreUpdate();

    virtual void TimerCallback();

    virtual void SystemEvent(unsigned __int64, unsigned __int64 status);

    virtual void PanicExit();

    virtual void PanicExitPrep();

private:
    void InitBoot(int argc, char **argv);

    void InitBootDebug(int argc, char **argv);

    void PurgeBoot();

    void PurgeBootDebug();

    void PurgeApp();
};

/// The application (defined in sk8appman.cpp; also declared in modules/gamemodule.h).
extern Sk8AppMan *SK8App;

} // namespace Sk8

void Sk8_EAThread_AssertionFailureFunction(const char *pExpression, void *pContext);

const char *GetActiveTitle();

#endif // MAIN_SK8APPMAN_H
