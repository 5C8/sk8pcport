// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkateJuiceExtension: starts Juice (ini files, command line, connection), tells the Juice client the game's
/// server address, build, paths and retry settings, converts between game and Juice pads and shows the Juice
/// session id on screen.

#include "skatejuiceextension.h"

#include "juicehookmanager.h"
#include "juiceinireadermanager.h"
#include "juicexnet.h"
#include "skatejuicemessaging.h"
#include "juicecore/juicecore.h"
#include "juicecore/juicepad.h"
#include "juicecore/juiceutil.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/input/xenonpad.h"
#include "xcore/impl/print.h"

#include <string.h>
#include <xbdm.h>
#include <xtl.h>

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef SingletonHolder<Juice::JuiceIniReaderManager, DynamicMemorySingletonTypeTraits<Juice::JuiceIniReaderManager> > JuiceIniReaderManagerSingleton;
typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > SkateJuiceMessagingSingleton;

// The command line option that carries the Juice server's address ("-juice <ip>").
static const char *JUICE_IP_TOKEN = "-juice";
static const char *JUICEINIFILE = "data\\Juice.ini";
static const char *CHANGESFILE = "data\\Changes.txt";
static cVarBoolRef kbPrint_JuiceConsole("Debug", "kbPrint_JuiceConsole", "Enable JuiceConsole during boot. Set from startup.ini", false, NULL);

namespace Juice {

/// Nothing is read yet: empty names and addresses, Juice off.
// 0x82A9B8D8
SkateJuiceExtension::SkateJuiceExtension()
    : mInGameCount(0)
    , mIniServerPort(0)
    , mJuiceEnabled(false)
    , mStartTime(0)
    , mJuiceInitialized(false)
    , mJuiceStatus(NULL)
    , mPresJuiceSessionId(0)
    , mPresJuiceConnected(false)
{
    mIsDisableChangesTxt = false;
    rw::core::stdc::MemFill8(mParamIP, 0, sizeof(mParamIP));
    rw::core::stdc::MemFill8(mIniIP, 0, sizeof(mIniIP));
    rw::core::stdc::MemFill8(mIniBuildName, 0, sizeof(mIniBuildName));
    rw::core::stdc::MemFill8(mLabelBuildName, 0, sizeof(mLabelBuildName));
    rw::core::stdc::MemFill8(mJCONIP, 0, sizeof(mJCONIP));
    rw::core::stdc::MemFill8(mChangelist, 0, sizeof(mChangelist));
    rw::core::stdc::MemFill8(mIniXboxPath, 0, sizeof(mIniXboxPath));
}

// 0x82A954D8
SkateJuiceExtension::~SkateJuiceExtension()
{
}

/**
  \brief Starts Juice: reads Juice.ini and Changes.txt, falls back to the command line (ParseInitParam), then
         connects to the server and starts the Juice threads when Juice is enabled and the console has an IP.
  \param argc  The command line.
  \param argv
*/
// 0x82ABF4F8
void SkateJuiceExtension::InitJuice(int argc, char **argv)
{
    JuiceHookManagerSingleton::Instance();
    JuiceHook::SetEnableDebugPrint(kbPrint_JuiceConsole);

    JuiceIniReaderManagerSingleton::Instance();
    JuiceIniReaderManagerSingleton::Get().GetJuiceIniInstance()->ReadFromIniFile(JUICEINIFILE, NULL);
    if (!mIsDisableChangesTxt)
        JuiceIniReaderManagerSingleton::Get().GetChangesInstance()->ReadFromIniFile(CHANGESFILE, NULL);

    const char *debugIP = Util::GetXboxDebugIP();
    const char *noIP = "0.0.0.0";
    bool hasIP = strncmp(noIP, debugIP, strlen(noIP)) != 0;
    if (!mJuiceEnabled || !hasIP)
    {
#line 115
        XCORE_PRINT("Juice", "Juice not enabled via juice.ini nor BuildLabel.txt file or IP address unavailable, trying command line params\n");
        ParseInitParam(argc, argv);
        if (!mJuiceEnabled || !hasIP)
        {
#line 125
            XCORE_PRINT("Juice", "Juice not enabled via command line, not initializing Juice\n");
            return;
        }
    }

    JuiceUtils::SetCustomXPrintManager();
    SingletonHolder<JuiceXNet, DynamicMemorySingletonTypeTraits<JuiceXNet> >::Instance();
    JuiceHook::Instance()->Connect();
    JuiceHook::Instance()->InitTrapHandler();
    JuiceHook::Instance()->FrameUpdate();
    JuiceHook::Instance()->SpawnUpdateThread();
    JuiceHook::Instance()->AutomationCrashRebootOption(1);
    JuiceHook::Instance()->AutomationDisconnectRebootOption(1);
    mJuiceInitialized = true;
#line 166
    XCORE_PRINT("Juice", "Finished Juice Initialization with Result: %d\n", JuiceHook::Instance()->IsConnected());
}

/// Starts the Juice thread monitor with a two minute hang timeout.
// 0x82A956A0
void SkateJuiceExtension::InitJuiceThreadMonitor()
{
    JuiceHook::Instance()->ThreadMonitor();
    JuiceHook::Instance()->SetHangTimeout(120000);
}

// 0x82A95718
void SkateJuiceExtension::SetIniServerIp(const char *value)
{
    rw::core::stdc::Snprintf(mIniIP, MAX_IP_LENGTH, "%s", value);
}

// 0x82A95738
void SkateJuiceExtension::SetIniServerPort(const char *value)
{
    mIniServerPort = rw::core::stdc::ConvertAToI(value);
}

// 0x82A95780
void SkateJuiceExtension::SetJuiceEnabled(bool value)
{
    mJuiceEnabled = value;
}

// 0x82A95790
void SkateJuiceExtension::SetDisableChangesTxt(bool value)
{
    mIsDisableChangesTxt = value;
}

// 0x82A957A0
void SkateJuiceExtension::SetIniBuildName(const char *value)
{
    rw::core::stdc::Snprintf(mIniBuildName, MAX_NAME_LENGTH, "%s", value);
}

// 0x82A957C0
void SkateJuiceExtension::SetIniXboxPath(const char *value)
{
    rw::core::stdc::Snprintf(mIniXboxPath, MAX_NAME_LENGTH, "%s", value);
}

/**
  \brief Sets the label build name: the value (up to 102 characters) with " Opt-Debug" appended.
  \param value  The build label.
*/
// 0x82A957E0
void SkateJuiceExtension::SetLabelBuildName(const char *value)
{
    char qaBuildName[128];
    rw::core::stdc::MemFill8(qaBuildName, 0, sizeof(qaBuildName));
    rw::core::stdc::Snprintf(qaBuildName, 103, "%s", value);
    rw::core::stdc::Snprintf(mLabelBuildName, MAX_NAME_LENGTH, "%s%s%s", qaBuildName, " Opt-Debug", "");
}

/**
  \brief Sets the change list number ("0" for an empty value).
  \param value  The change list.
*/
// 0x82A95860
void SkateJuiceExtension::SetChangelist(const char *value)
{
    if (rw::core::stdc::StringLength(value) == 0)
        rw::core::stdc::Snprintf(mChangelist, sizeof(mChangelist), "%s", "0");
    else
        rw::core::stdc::Snprintf(mChangelist, sizeof(mChangelist), "%s", value);
}

/// Counts a game frame (GetGameProgressedDur).
// 0x82A958E8
void SkateJuiceExtension::IncrInGameCount()
{
    ++mInGameCount;
}

/// The time spent in the game, in seconds (frames at 60 per second).
// 0x82A95900
int SkateJuiceExtension::GetGameProgressedDur()
{
    return mInGameCount / 60;
}

/// Takes the start time of GetGameTime on the first presentation update.
// 0x82A95930
void SkateJuiceExtension::JuicePresentationUpdate()
{
    if (mStartTime == 0)
        mStartTime = JuiceHook::Instance()->GetCurrentSystemTime();
}

/// Draws the Juice session id on the screen: white while connected, red otherwise.
// 0x82AB7720
void SkateJuiceExtension::DisplayJuiceSessionId()
{
    if (mPresJuiceSessionId == 0)
        return;

    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
    font->SetColor(xcore::tRGBA::kWhite);
    font->SetDrawShadow(true);
    if (!mPresJuiceConnected)
        font->SetColor(xcore::tRGBA::kRed);
    font->Printf(300.0f, 50.0f, "Juice: %d", mPresJuiceSessionId);
    font->SetDrawShadow(false);
}

/// Clears the status string and the start time.
// 0x82A95990
void SkateJuiceExtension::Purge()
{
    mJuiceStatus.Reset(NULL);
    mJuiceStatus = NULL;
    mStartTime = 0;
}

/**
  \brief Sleeps.
  \param dur  The time, in milliseconds.
*/
// 0x82A95A10
void SkateJuiceExtension::ThreadYield(int dur)
{
    EA::Thread::ThreadSleep(dur);
}

/// After a Juice update: keeps the session id and the connection state for DisplayJuiceSessionId and
/// delivers the Juice replies queued for the game.
// 0x82A9F610
void SkateJuiceExtension::PostJuiceUpdate()
{
    if (mPresJuiceSessionId == 0)
        mPresJuiceSessionId = JuiceHook::Instance()->JuiceSessionID();
    mPresJuiceConnected = JuiceHook::Instance()->IsConnected() != 0;

    if (SkateJuiceMessagingSingleton::IsValid() && mJuiceInitialized)
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().Dispatch();
}

// 0x82A95A48
const char *SkateJuiceExtension::GetTitleName()
{
    return "Skate 07";
}

/// The label build name, else the Juice.ini build name, else "test-build".
// 0x82A95A58
const char *SkateJuiceExtension::GetBuildName()
{
    if (mLabelBuildName != NULL && rw::core::stdc::StringLength(mLabelBuildName) != 0)
        return mLabelBuildName;
    if (rw::core::stdc::StringLength(mIniBuildName) != 0)
        return mIniBuildName;
    return "test-build";
}

// 0x82A95AE0
const char *SkateJuiceExtension::GetChangeList()
{
    return "12345";
}

// 0x82A95AF0
const int SkateJuiceExtension::GetReadyToReset()
{
    return 1;
}

// 0x82A95B00
void SkateJuiceExtension::FileSyncUpdate()
{
}

// 0x82A95B08
const int SkateJuiceExtension::HasFileLoaded(const void *fileHandle)
{
    return 0;
}

/**
  \brief The Juice server's address: by the console's name (vmc..., or jcon<ip>-...), else from Juice.ini, else the
         build label server, else the command line, else 0.0.0.0.
  \return  The address.
*/
// 0x82A95B18
const char *SkateJuiceExtension::GetServerIP()
{
    char name[128];
    rw::core::stdc::MemClear(name, sizeof(name));
    unsigned long size = sizeof(name);
    if (DmGetXboxName(name, &size) == XBDM_NOERR)
    {
#line 456
        XCORE_PRINT("Juice", "Console: nickname is %s\n", name);
        int nameLength = rw::core::stdc::StringLength(name);
        const char *vmcPrefix = "vmc";
        if (nameLength >= 3 && rw::core::stdc::StringnNoCaseCompare(name, vmcPrefix, rw::core::stdc::StringLength(vmcPrefix)) == 0)
        {
            const char *vmcServerIP = "192.168.80.18";
#line 470
            XCORE_PRINT("Juice", "Juice Server IP (VMC): %s\n", vmcServerIP);
            return vmcServerIP;
        }

        // A JCON console's name carries the server's address after "jcon", up to a '-' or '_'.
        const char *jconPrefix = "jcon";
        if (nameLength >= 11)
        {
            int prefixLength = rw::core::stdc::StringLength(jconPrefix);
            if (rw::core::stdc::StringnNoCaseCompare(name, jconPrefix, prefixLength) == 0)
            {
                for (int ipLength = 0, i = prefixLength; i < MAX_IP_LENGTH; ++i, ++ipLength)
                {
                    char c = name[i];
                    if (c == '-' || c == '_')
                        break;
                    mJCONIP[ipLength] = c;
                }
#line 495
                XCORE_PRINT("Juice", "Juice Server IP (JCON): %s\n", mJCONIP);
                return mJCONIP;
            }
        }
    }

    if (mIniIP != NULL && rw::core::stdc::StringLength(mIniIP) != 0)
    {
#line 505
        XCORE_PRINT("Juice", "Juice Server IP (Ini File): %s\n", mIniIP);
        return mIniIP;
    }
    if (mLabelBuildName != NULL && rw::core::stdc::StringLength(mLabelBuildName) != 0)
    {
#line 510
        XCORE_PRINT("Juice", "Juice Server IP (Build Label): %s\n", "10.10.27.241");
        return "10.10.27.241";
    }
    if (mParamIP != NULL && rw::core::stdc::StringLength(mParamIP) != 0)
    {
#line 515
        XCORE_PRINT("Juice", "Juice Server IP (Params): %s\n", mParamIP);
        return mParamIP;
    }
#line 521
    XCORE_PRINT("Juice", "Juice Server IP (Default): %s\n", "0.0.0.0");
    return "0.0.0.0";
}

/// The Juice server's port: Juice.ini's, else 31001.
// 0x82A95E50
const int SkateJuiceExtension::GetServerPort()
{
    if (mIniServerPort == 0)
        return 31001;
    return mIniServerPort;
}

// 0x82A95E70
const char *SkateJuiceExtension::GetConsoleTarget()
{
    return "sk8_na_zd.xex";
}

/// The game's path on the console: Juice.ini's, else xe:\sk8\.
// 0x82A95E80
const char *SkateJuiceExtension::GetXboxPath()
{
    if (rw::core::stdc::StringLength(mIniXboxPath) != 0)
        return mIniXboxPath;
    return "xe:\\sk8\\";
}

// 0x82A95EF0
const char *SkateJuiceExtension::GetXboxExeName()
{
    return "sk8_na_zd.xex";
}

/**
  \brief Copies the pressed game pad buttons and axes to a Juice pad (scaled to the Juice range; the down and right
         stick directions negative).
  \param gameInput   The game pad's values (float per eXenonPadButtonMap).
  \param juiceInput  The Juice pad (only checked; JuicePad receives the buttons).
*/
// 0x82A9F6D0
void SkateJuiceExtension::GamePadToJuicePad(void *gameInput, tJuicePad *juiceInput)
{
    if (gameInput == NULL || juiceInput == NULL)
        return;

    const float *gameValues = static_cast<const float *>(gameInput);
    for (int gameButton = 0; gameButton < kXenonPad_NUM; ++gameButton)
    {
        if (gameValues[gameButton] > 0.0f)
        {
            float padDir;
            eJuiceButtonNames *juiceButton = mButtonMapping.GetMappedJuiceButton(gameButton, padDir);
            if (juiceButton != NULL)
            {
                JuicePad::Instance()->SetButton(*juiceButton, gameValues[gameButton] * padDir * JUICE_MAX_ANALOG);
                JuiceHookManagerSingleton::Get().JuiceDynamicPrintf(HookManager::JuiceChannels::kJUICE, HookManager::JuiceLevels::kENABLED,
                                                                    "GamePadToJuciePad - button[%d] = %.2f -> translated to - button[%d] = %.2f\n",
                                                                    gameButton, gameValues[gameButton], *juiceButton,
                                                                    gameValues[gameButton] * padDir * JUICE_MAX_ANALOG);
            }
        }
    }
}

/**
  \brief Copies the pressed Juice pad buttons to the game pad (scaled to 0..1), then clears the Juice pad.
  \param juiceInput  The Juice pad's values.
  \param gameInput   The game pad's values (float per eXenonPadButtonMap).
*/
// 0x82A9F870
void SkateJuiceExtension::JuicePadToGamePad(tJuicePad *juiceInput, void *gameInput)
{
    if (JuicePad::Instance()->DidInputHappen() != 1 || juiceInput == NULL || gameInput == NULL)
        return;

    float *gameValues = static_cast<float *>(gameInput);
    for (int juiceButton = 0; juiceButton < 32; ++juiceButton)
    {
        // As shipped, the last stick direction (JUICEPAD_RIGHTANALOG_RIGHT) is never translated.
        if (juiceButton >= JUICEPAD_RIGHTANALOG_RIGHT)
            break;

        if (JuicePad::Instance()->IsButtonPressed(static_cast<eJuiceButtonNames>(juiceButton)) != 0)
        {
            float juiceValue = juiceInput->mButtonVal[juiceButton] / JUICE_MAX_ANALOG;
            float buttonVal = juiceValue;
            int *gameButton = mButtonMapping.GetMappedGameButton(juiceButton, buttonVal);
            if (gameButton != NULL)
                gameValues[*gameButton] = buttonVal;
            // As shipped, the print reads the mapped button even when there is none.
            JuiceHookManagerSingleton::Get().JuiceDynamicPrintf(HookManager::JuiceChannels::kJUICE, HookManager::JuiceLevels::kENABLED,
                                                                "JuicePadToGamePad - button[%d] = %.2f -> translated to - button[%d] = %.2f\n",
                                                                juiceButton, juiceValue, *gameButton, buttonVal);
        }
    }
    JuicePad::Instance()->ResetButtons();
}

/// The console's name.
// 0x82A95F00
const char *SkateJuiceExtension::GetConsoleName()
{
    static char name[255];
    unsigned long size = sizeof(name);
    DmGetXboxName(name, &size);
    return name;
}

// 0x82A95F58
const int SkateJuiceExtension::NetworkInitRetries()
{
    return 10;
}

// 0x82A95F68
const int SkateJuiceExtension::InitialConnectionRetries()
{
    return 10;
}

// 0x82A95F78
const int SkateJuiceExtension::WaitBetweenInitialConnectionRretries()
{
    return 200;
}

// 0x82A95F88
const int SkateJuiceExtension::WaitBetweenNetworkInitRetries()
{
    return 200;
}

// 0x82A95F98
const unsigned int SkateJuiceExtension::GetInitializationTimeOut()
{
    return 200000;
}

// 0x82A95FA8
unsigned int SkateJuiceExtension::PreferedLoadAddress()
{
    return 0x82000000;
}

/**
  \brief Reads the Juice server's address from the command line ("-juice <ip>") and enables Juice when there is
         one; without the option Juice is disabled.
  \param argc  Unused (the command line comes from GetCommandLineA).
  \param argv  Unused.
*/
// 0x82A95FB8
void SkateJuiceExtension::ParseInitParam(int argc, char **argv)
{
    char commandline[128];
    rw::core::stdc::Snprintf(commandline, sizeof(commandline), "%s", GetCommandLineA());
#line 763
    XCORE_PRINT("Juice", "Command Line: '%s'\n", commandline);
    char *token = rw::core::stdc::FindSubStringInString(commandline, JUICE_IP_TOKEN);
    if (token != NULL)
    {
        const char *ip = token + rw::core::stdc::StringLength(JUICE_IP_TOKEN);
        if (ip != NULL)
        {
            // The address is the first word after the option (blanks skipped); none means no change.
            for (; *ip != '\0'; ++ip)
            {
                if (*ip != ' ')
                {
                    const char *ipEnd = rw::core::stdc::FindFirstCharInString(ip, ' ');
                    unsigned int ipLength = (ipEnd != NULL) ? ipEnd - ip : MAX_IP_LENGTH;
                    rw::core::stdc::StringnCopy(mParamIP, ip, ipLength);
#line 779
                    XCORE_PRINT("Juice", "Juice argument: '%s'\n", mParamIP);
                    mJuiceEnabled = true;
                    break;
                }
            }
        }
    }
    else
    {
        mJuiceEnabled = false;
    }
}

/// The time since the first presentation update, in milliseconds.
// 0x82A96138
float SkateJuiceExtension::GetGameTime()
{
    return static_cast<float>(JuiceHook::Instance()->GetCurrentSystemTime() - mStartTime);
}

} // namespace Juice
