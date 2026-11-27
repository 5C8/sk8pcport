// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceScreenshotMgr: the Juice manager for the server's screenshot tool. Has the game take the
/// screenshots the server asks for and reports the game's current event info with them.

#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juiceutil.h"
#include "screenshot/juicescreenshotmgr.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>

namespace Juice {

/**
  \brief Starts disabled and not initialized with empty event info, and registers the manager in
         JuiceMgrAccess.
*/
// 0x83719568
JuiceScreenshotMgr::JuiceScreenshotMgr()
{
    mEnabled = false;
    mInitialized = false;
    memset(mEventName, 0, mkEventDataSize);
    memset(mOutcome, 0, mkEventDataSize);
    mIntValue = 0;
    mFloatResult = 0.0f;
    memset(mImageName, 0, mkEventDataSize);
    memset(mCoordinates, 0, mkEventDataSize);
    JuiceMgrAccess::pJuiceScreenshotMgr = this;
}

/**
  \brief Returns the screenshot manager, constructing it on first use.
*/
// 0x83719640
JuiceScreenshotMgr *JuiceScreenshotMgr::Instance()
{
    static JuiceScreenshotMgr juiceScreenshotMgrInstance;

    return &juiceScreenshotMgrInstance;
}

/**
  \brief Handles a message from the server.

  JUICE_SCREENSHOT_ENABLE answers with the console's debug IP (the server grabs the screen through
  it); JUICE_TAKE_SCREENSHOT carries the file name, which the game's extension takes the screenshot
  under, and is answered with the event info, as is JUICE_SCREENSHOT_GET_EVENT_INFO.

  \param message  A Command of the screenshot block.
*/
// 0x837196B0
void JuiceScreenshotMgr::ProcessMessage(const int message)
{
    switch (message)
    {
        case JUICE_SCREENSHOT_ENABLE:
            mEnabled = true;
            mInitialized = true;
            SendDebugIP();
            break;

        case JUICE_SCREENSHOT_DISABLE:
            mEnabled = false;
            mInitialized = true;
            break;

        case JUICE_TAKE_SCREENSHOT:
        {
            char *filename = mCom->GetString();
            IExtension::ActiveExtension()->JuiceScreenshot(filename);
            SendEventInfo();
            break;
        }

        case JUICE_SCREENSHOT_GET_EVENT_INFO:
            SendEventInfo();
            break;

        default:
            // 97 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(97, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Screenshot Manager.");
            break;
    }
}

/**
  \brief Takes the communicator and tells the server the screenshot manager is there
         (JUICE_SCREENSHOT_INIT).
  \param communicator  The Juice communicator.
*/
// 0x837197F8
void JuiceScreenshotMgr::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom->NewMsg(JUICE_SCREENSHOT_INIT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Does nothing.
*/
// 0x83719850
void JuiceScreenshotMgr::Disable()
{
}

/**
  \brief Sends the console's debug IP address to the server (JUICE_SCREENSHOT_DEBUGIP).
*/
// 0x83719858
void JuiceScreenshotMgr::SendDebugIP()
{
    const char *IP = Util::GetXboxDebugIP();

    mCom->NewMsg(JUICE_SCREENSHOT_DEBUGIP);
    mCom->PutString(IP);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Asks the server to take a screenshot for the game (JUICE_TAKE_SCREENSHOT_FROM_CONSOLE).
  \param fileName  The name to save it under.
*/
// 0x837198B8
void JuiceScreenshotMgr::TakeScreenshot(char *fileName)
{
    mCom->NewMsg(JUICE_TAKE_SCREENSHOT_FROM_CONSOLE);
    mCom->PutString(fileName);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Tells the server the screenshot is finished (JUICE_SCREENSHOT).
*/
// 0x83719918
void JuiceScreenshotMgr::FinishScreenshot()
{
    mCom->NewMsg(JUICE_SCREENSHOT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Sends the game's current event info (JUICE_SCREENSHOT_EVENT_INFO): event name, outcome,
         int value, float result, image name, coordinates, then the Juice frame and game time.

  The extension's strings are copied into fixed buffers of mkEventDataSize characters (always
  mkEventDataSize bytes are read) and cut at the last one.
*/
// 0x83719960
void JuiceScreenshotMgr::SendEventInfo()
{
    IExtension *extFunc = IExtension::ActiveExtension();
    int gameFrame = JuiceHook::Instance()->GetFrame();
    float gameTime = extFunc->GetGameTime();

    char eventName[mkEventDataSize];
    memcpy(eventName, extFunc->JuiceScreenshotEventName(), mkEventDataSize);
    eventName[mkEventDataSize - 1] = '\0';

    char outcome[mkEventDataSize];
    memcpy(outcome, extFunc->JuiceScreenshotEventOutcome(), mkEventDataSize);
    outcome[mkEventDataSize - 1] = '\0';

    int intValue = extFunc->JuiceScreenshotIntValue();
    float floatResult = extFunc->JuiceScreenshotFloatResult();

    // The image name is asked of the active extension again rather than of extFunc.
    char imageName[mkEventDataSize];
    memcpy(imageName, IExtension::ActiveExtension()->JuiceScreenshotImageName(), mkEventDataSize);
    imageName[mkEventDataSize - 1] = '\0';

    char coordinates[mkEventDataSize];
    memcpy(coordinates, extFunc->JuiceScreenshotCoordinate(), mkEventDataSize);
    coordinates[mkEventDataSize - 1] = '\0';

    mCom->NewMsg(JUICE_SCREENSHOT_EVENT_INFO);
    mCom->PutString(eventName);
    mCom->PutString(outcome);
    mCom->PutInt(intValue);
    mCom->PutFloat(floatResult);
    mCom->PutString(imageName);
    mCom->PutString(coordinates);
    mCom->PutInt(gameFrame);
    mCom->PutFloat(gameTime);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Tells the server the game cannot take screenshots (JUICE_SCREENSHOT_UNAVAILABLE).
*/
// 0x83719B68
void JuiceScreenshotMgr::ScreenshotUnavailable()
{
    mCom->NewMsg(JUICE_SCREENSHOT_UNAVAILABLE);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Does nothing.
*/
// 0x83719BB0
void JuiceScreenshotMgr::Update()
{
}

} // namespace Juice
