// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The game's Juice extension: Skate's settings and callbacks for the Juice test automation
/// client (server address, build names, pad conversion, timing).

#ifndef JUICE_SKATEJUICEEXTENSION_H
#define JUICE_SKATEJUICEEXTENSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juiceextension.h"
#include "juicescriptingmanager.h"
#include "juiceutils.h"
#include "juicecore/juiceextension.h"
#include "scaffold/util/singletonholder.h"
#include "util/debugstringref.h"

namespace Juice {

struct tJuicePad;

/// Skate's implementation of the Juice console extension: reads the Juice server IP/port, build
/// and Xbox path from the command line and the ini file, converts between game and Juice pads,
/// creates the scripting manager and reports the connection state in a debug string.
class SkateJuiceExtension : public IExtension
{
protected:
    static const int MAX_IP_LENGTH = 128;
    static const int MAX_NAME_LENGTH = 128;
private:
    JuiceUtils::JuiceButtonMapping mButtonMapping;
    char mParamIP[128];
    char mParamBuildName[128];
    char mIniIP[128];
    char mJCONIP[128];
    char mIniBuildName[128];
    char mIniXboxPath[128];
    int mInGameCount;
    int mIniServerPort;
    char mLabelBuildName[128];
    bool mJuiceEnabled;
    bool mIsDisableChangesTxt;
    unsigned int mStartTime;
    char mChangelist[128];
    bool mJuiceInitialized;
    Sk8::DebugStringRef mJuiceStatus;
    volatile int mPresJuiceSessionId;
    volatile bool mPresJuiceConnected;

public:
    SkateJuiceExtension();

    virtual ~SkateJuiceExtension();

    void InitJuice(int argc, char **argv);

    void InitJuiceThreadMonitor();

    void SetIniServerIp(const char *value);

    void SetIniServerPort(const char *value);

    void SetIniBuildName(const char *value);

    void SetIniXboxPath(const char *value);

    void SetLabelBuildName(const char *value);

    void SetJuiceEnabled(bool value);

    void SetDisableChangesTxt(bool value);

    void SetChangelist(const char *value);

    const char *GetBuildLabelName();

    void IncrInGameCount();

    int GetGameProgressedDur();

    void JuicePresentationUpdate();

    void DisplayJuiceSessionId();

    void Purge();

    virtual void PostJuiceUpdate();

    virtual const char *GetTitleName();

    virtual const char *GetBuildName();

    virtual const char *GetChangeList();

    virtual const char *GetXboxPath();

    virtual const char *GetXboxExeName();

    virtual const char *GetConsoleTarget();

    virtual const char *GetServerIP();

    virtual const int GetServerPort();

    virtual const char *GetConsoleName();

    virtual void FileSyncUpdate();

    virtual const int HasFileLoaded(const void *fileHandle);

    virtual const int GetReadyToReset();

    virtual void ThreadYield(int dur);

    virtual void GamePadToJuicePad(void *gameInput, tJuicePad *juiceInput);

    virtual void JuicePadToGamePad(tJuicePad *juiceInput, void *gameInput);

    virtual const int NetworkInitRetries();

    virtual const int InitialConnectionRetries();

    virtual const int WaitBetweenInitialConnectionRretries();

    virtual const int WaitBetweenNetworkInitRetries();

    virtual const unsigned int GetInitializationTimeOut();

    virtual unsigned int PreferedLoadAddress();

    // 0x82AC5690
    virtual void InstantiateScriptExt()
    {
        SingletonHolder<Scripting::JuiceScriptingManager, DynamicMemorySingletonTypeTraits<Scripting::JuiceScriptingManager> >::Instance();
    }

    virtual float GetGameTime();

    // 0x82A95690
    virtual float GetButtonValueRange()
    {
        return JUICE_MAX_ANALOG;
    }

protected:
    virtual void ParseInitParam(int argc, char **argv);
};

} // namespace Juice

#endif // JUICE_SKATEJUICEEXTENSION_H
