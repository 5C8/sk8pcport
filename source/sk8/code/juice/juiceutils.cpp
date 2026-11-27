// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice utilities: the print manager that copies xcore prints to the Juice hook manager, the assert
/// callback, the mapping between game pad buttons and Juice pad buttons, and a string helper.

#include "juiceutils.h"

#include "juicehookmanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/input/xenonpad.h"
#include "scaffold/util/singletonholder.h"

typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

/// Chains to the print manager installed before this one (none if that is this object itself).
// 0x82A9AFB0
JuicePrintManager::JuicePrintManager()
{
    mChainToPrintManager = xcore::GetPrintManager();
    if (mChainToPrintManager == this)
        mChainToPrintManager = NULL;
}

/// Puts the chained print manager back in place.
// 0x82A9B018
JuicePrintManager::~JuicePrintManager()
{
    xcore::SetCustomPrintManager(mChainToPrintManager);
}

// 0x82A93938
void JuicePrintManager::AddChannel(const char *channel_name, bool bEnabled)
{
    if (mChainToPrintManager != NULL)
        mChainToPrintManager->AddChannel(channel_name, bEnabled);
}

// 0x82A93968
void JuicePrintManager::EnableChannel(const char *channel_name)
{
    if (mChainToPrintManager != NULL)
        mChainToPrintManager->EnableChannel(channel_name);
}

// 0x82A93998
void JuicePrintManager::DisableChannel(const char *channel_name)
{
    if (mChainToPrintManager != NULL)
        mChainToPrintManager->DisableChannel(channel_name);
}

/**
  \brief Whether a channel prints: as the chained print manager says, or always without one.
  \param channel_name  The channel.
  \return              Whether it is enabled.
*/
// 0x82A939C8
bool JuicePrintManager::IsChannelEnabled(const char *channel_name)
{
    bool enabled = true;
    if (mChainToPrintManager != NULL)
        enabled = mChainToPrintManager->IsChannelEnabled(channel_name);
    return enabled;
}

/**
  \brief Prints a message of a channel through the chained print manager, then to the Juice hook
         manager.
  \param channelName  The channel.
  \param file         Source file of the print.
  \param line         Source line of the print.
  \param format       printf format of the message.
  \param args         Its arguments.
*/
// 0x82AA61B0
void JuicePrintManager::PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args)
{
    if (mChainToPrintManager != NULL)
        mChainToPrintManager->PrintChannel(channelName, file, line, format, args);
    DoPrint(channelName, file, line, format, args);
}

/**
  \brief Prints a message without a channel through the chained print manager, then formats it as
         DoPrint does (nothing reaches the hook manager without a channel).
  \param file    Source file of the print.
  \param line    Source line of the print.
  \param format  printf format of the message.
  \param args    Its arguments.
*/
// 0x82AA6238
void JuicePrintManager::Print(const char *file, unsigned int line, const char *format, char *args)
{
    if (mChainToPrintManager != NULL)
        mChainToPrintManager->Print(file, line, format, args);
    DoPrint(NULL, file, line, format, args);
}

/**
  \brief Formats a message (cut to 2047 characters) and sends a channel's message to the Juice hook
         manager as a debug print, "<channel>: message".
  \param channelName  The channel, or NULL.
  \param file         Source file of the print (not used).
  \param line         Source line of the print (not used).
  \param format       printf format of the message.
  \param args         Its arguments.
*/
// 0x82A9EDA0
void JuicePrintManager::DoPrint(const char *channelName, const char *file, unsigned int line, const char *format, char *args)
{
    char buf[2048];

    rw::core::stdc::Vsnprintf(buf, sizeof(buf), format, args);
    buf[sizeof(buf) - 1] = 0;

    if (channelName != NULL)
    {
        JuiceHookManagerSingleton::Get().JuiceDynamicPrintf(Juice::HookManager::JuiceChannels::kDEBUG, Juice::HookManager::JuiceLevels::kENABLED, "<%s>: %s", channelName, buf);
    }
    else
    {
        // The binary only fetches the hook manager here (asserting that it exists): whatever the
        // original sent it for a print without a channel compiled to nothing.
        JuiceHookManagerSingleton::Get();
    }
}

namespace Juice {
namespace JuiceUtils {

/// Installs the Juice print manager (created on the first call) as xcore's print manager.
// 0x82A9EEA8
void SetCustomXPrintManager()
{
    static JuicePrintManager juicePrintManager;

    xcore::SetCustomPrintManager(&juicePrintManager);
}

/**
  \brief Assert callback: logs a failed assertion through the Juice hook manager, when there is one.
  \param data    Callback data (not used).
  \param header  Assert header, logged as the condition.
  \param msg     Assert message.
  \param file    Source file of the assert.
  \param line    Source line of the assert.
*/
// 0x82A9EF48
void DbAssertCallback(void *data, const char *header, const char *msg, const char *file, int line)
{
    if (JuiceHookManagerSingleton::IsValid())
        JuiceHookManagerSingleton::Get().JuiceDynamicLogAssert(HookManager::JuiceChannels::kDEBUG, HookManager::JuiceLevels::kENABLED, line, "---", file, header, msg, HookManager::JuiceGroups::kASSERTS);
}

/// Fills both mapping tables.
// 0x82A9B078
JuiceButtonMapping::JuiceButtonMapping()
{
    InitJuiceButtonMapping();
    InitGameButtonMapping();
}

// 0x82A93A00
JuiceButtonMapping::~JuiceButtonMapping()
{
}

/// The Juice button of each game pad button; both directions of a stick axis map to the axis.
// 0x82A93A08
void JuiceButtonMapping::InitJuiceButtonMapping()
{
    mJuiceButtonMapping[kXenonPad_DPadU] = JUICEPAD_DPADUP;
    mJuiceButtonMapping[kXenonPad_DPadD] = JUICEPAD_DPADDOWN;
    mJuiceButtonMapping[kXenonPad_DPadL] = JUICEPAD_DPADLEFT;
    mJuiceButtonMapping[kXenonPad_DPadR] = JUICEPAD_DPADRIGHT;
    mJuiceButtonMapping[kXenonPad_Start] = JUICEPAD_BUTTONSTART;
    mJuiceButtonMapping[kXenonPad_Back] = JUICEPAD_BUTTONSELECT;
    mJuiceButtonMapping[kXenonPad_LStick] = JUICEPAD_BUTTONL3;
    mJuiceButtonMapping[kXenonPad_RStick] = JUICEPAD_BUTTONR3;
    mJuiceButtonMapping[kXenonPad_LBumper] = JUICEPAD_BUTTONL1;
    mJuiceButtonMapping[kXenonPad_RBumper] = JUICEPAD_BUTTONR1;
    mJuiceButtonMapping[kXenonPad_LTrigger] = JUICEPAD_BUTTONL2;
    mJuiceButtonMapping[kXenonPad_RTrigger] = JUICEPAD_BUTTONR2;
    mJuiceButtonMapping[kXenonPad_A] = JUICEPAD_BUTTON1;
    mJuiceButtonMapping[kXenonPad_B] = JUICEPAD_BUTTON2;
    mJuiceButtonMapping[kXenonPad_X] = JUICEPAD_BUTTON4;
    mJuiceButtonMapping[kXenonPad_Y] = JUICEPAD_BUTTON3;
    mJuiceButtonMapping[kXenonPad_LStickR] = JUICEPAD_LEFTANALOG_LEFTRIGHT;
    mJuiceButtonMapping[kXenonPad_LStickL] = JUICEPAD_LEFTANALOG_LEFTRIGHT;
    mJuiceButtonMapping[kXenonPad_LStickU] = JUICEPAD_LEFTANALOG_UPDOWN;
    mJuiceButtonMapping[kXenonPad_LStickD] = JUICEPAD_LEFTANALOG_UPDOWN;
    mJuiceButtonMapping[kXenonPad_RStickR] = JUICEPAD_RIGHTANALOG_LEFTRIGHT;
    mJuiceButtonMapping[kXenonPad_RStickL] = JUICEPAD_RIGHTANALOG_LEFTRIGHT;
    mJuiceButtonMapping[kXenonPad_RStickU] = JUICEPAD_RIGHTANALOG_UPDOWN;
    mJuiceButtonMapping[kXenonPad_RStickD] = JUICEPAD_RIGHTANALOG_UPDOWN;
}

/// The game pad button of each Juice button; each stick axis has one entry per direction.
// 0x82A93AF0
void JuiceButtonMapping::InitGameButtonMapping()
{
    mGameButtonMapping[0] = kXenonPad_DPadU;    // (no Juice button 0)
    mGameButtonMapping[JUICEPAD_DPADUP] = kXenonPad_DPadU;
    mGameButtonMapping[JUICEPAD_DPADDOWN] = kXenonPad_DPadD;
    mGameButtonMapping[JUICEPAD_DPADLEFT] = kXenonPad_DPadL;
    mGameButtonMapping[JUICEPAD_DPADRIGHT] = kXenonPad_DPadR;
    mGameButtonMapping[JUICEPAD_BUTTON1] = kXenonPad_A;
    mGameButtonMapping[JUICEPAD_BUTTON2] = kXenonPad_B;
    mGameButtonMapping[JUICEPAD_BUTTON3] = kXenonPad_Y;
    mGameButtonMapping[JUICEPAD_BUTTON4] = kXenonPad_X;
    mGameButtonMapping[JUICEPAD_BUTTONL1] = kXenonPad_LBumper;
    mGameButtonMapping[JUICEPAD_BUTTONL2] = kXenonPad_LTrigger;
    mGameButtonMapping[JUICEPAD_BUTTONL3] = kXenonPad_LStick;
    mGameButtonMapping[JUICEPAD_BUTTONR1] = kXenonPad_RBumper;
    mGameButtonMapping[JUICEPAD_BUTTONR2] = kXenonPad_RTrigger;
    mGameButtonMapping[JUICEPAD_BUTTONR3] = kXenonPad_RStick;
    mGameButtonMapping[JUICEPAD_BUTTONSTART] = kXenonPad_Start;
    mGameButtonMapping[JUICEPAD_BUTTONSELECT] = kXenonPad_Back;
    mGameButtonMapping[JUICEPAD_LEFTANALOG_UP] = kXenonPad_LStickU;
    mGameButtonMapping[JUICEPAD_LEFTANALOG_LEFT] = kXenonPad_LStickL;
    mGameButtonMapping[JUICEPAD_RIGHTANALOG_UP] = kXenonPad_RStickU;
    mGameButtonMapping[JUICEPAD_RIGHTANALOG_LEFT] = kXenonPad_RStickL;
    mGameButtonMapping[JUICEPAD_LEFTANALOG_DOWN] = kXenonPad_LStickD;
    mGameButtonMapping[JUICEPAD_LEFTANALOG_RIGHT] = kXenonPad_LStickR;
    mGameButtonMapping[JUICEPAD_RIGHTANALOG_DOWN] = kXenonPad_RStickD;
    mGameButtonMapping[JUICEPAD_RIGHTANALOG_RIGHT] = kXenonPad_RStickR;
}

/**
  \brief The Juice button of a game pad button.
  \param gameInputId  The game pad button (eXenonPadButtonMap).
  \param padDir       Set to the sign of the button's direction on its Juice axis: -1 for the
                      sticks' right and down, 1 for everything else.
  \return             The Juice button, or NULL for an id out of range.
*/
// 0x82A93BF0
Juice::eJuiceButtonNames *JuiceButtonMapping::GetMappedJuiceButton(int gameInputId, float &padDir)
{
    if (gameInputId < 0 || gameInputId >= kXenonPad_NUM)
        return NULL;

    if (gameInputId == kXenonPad_LStickR || gameInputId == kXenonPad_LStickD || gameInputId == kXenonPad_RStickR || gameInputId == kXenonPad_RStickD)
        padDir = -1.0f;
    else
        padDir = 1.0f;

    return &mJuiceButtonMapping[gameInputId];
}

/**
  \brief The game pad button of a Juice button. A stick axis value that is not positive stands for
         the axis's other direction (down or right): its button is returned and the value is made
         positive.
  \param juiceInputId  The Juice button (eJuiceButtonNames).
  \param value         The button's value; negated when not positive.
  \return              The game pad button (eXenonPadButtonMap), or NULL for an id out of range.
*/
// 0x82A93C68
int *JuiceButtonMapping::GetMappedGameButton(int juiceInputId, float &value)
{
    // (Ids 25 to 31 pass this check but read past the 25 entries of mGameButtonMapping.)
    if (juiceInputId < 0 || juiceInputId > 31)
        return NULL;

    if (value > 0.0f)
        return &mGameButtonMapping[juiceInputId];

    value = -value;
    switch (juiceInputId)
    {
    case JUICEPAD_LEFTANALOG_UPDOWN:
        juiceInputId = JUICEPAD_LEFTANALOG_DOWN;
        break;
    case JUICEPAD_LEFTANALOG_LEFTRIGHT:
        juiceInputId = JUICEPAD_LEFTANALOG_RIGHT;
        break;
    case JUICEPAD_RIGHTANALOG_UPDOWN:
        juiceInputId = JUICEPAD_RIGHTANALOG_DOWN;
        break;
    case JUICEPAD_RIGHTANALOG_LEFTRIGHT:
        juiceInputId = JUICEPAD_RIGHTANALOG_RIGHT;
        break;
    }
    return &mGameButtonMapping[juiceInputId];
}

/**
  \brief Skips the leading run of a character in a string.
  \param sourcePtr  The string.
  \param chr        The character to skip.
  \return           The first character that is not chr, or NULL for a NULL or empty string or one
                    made only of chr.
*/
// 0x82A93D48
char *FindFirstNotCharInString(const char *sourcePtr, char chr)
{
    if (sourcePtr == NULL)
        return NULL;

    while (*sourcePtr != 0)
    {
        if (*sourcePtr != chr)
            return const_cast<char *>(sourcePtr);
        ++sourcePtr;
    }
    return NULL;
}

} // namespace JuiceUtils
} // namespace Juice
