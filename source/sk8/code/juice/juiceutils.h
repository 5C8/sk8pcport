// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice utilities: input button mapping, print manager chaining and assert logging.

#ifndef JUICE_JUICEUTILS_H
#define JUICE_JUICEUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inireader.h"
#include "xcore/impl/print.h"
#include "juicecore/juicepaddata.h"
#include "scaffold/core/input/xenonpad.h"

namespace Juice {
namespace JuiceUtils {

/// Maps game input ids to Juice pad buttons (24 entries, with the direction sign of the analog axes) and Juice button
/// ids back to game input ids (25 entries); both tables are filled by the constructor.
class JuiceButtonMapping
{
    Juice::eJuiceButtonNames mJuiceButtonMapping[24];
    int mGameButtonMapping[25];

public:
    JuiceButtonMapping();

    ~JuiceButtonMapping();

    Juice::eJuiceButtonNames *GetMappedJuiceButton(int gameInputId, float &padDir);

    int *GetMappedGameButton(int juiceInputId, float &value);

private:
    void InitJuiceButtonMapping();

    void InitGameButtonMapping();
};

} // namespace JuiceUtils
} // namespace Juice

/// xcore print manager that passes every channel call on to the print manager that was installed before it
/// (mChainToPrintManager) and sends the formatted text (at most 2047 characters) to the Juice hook manager as a debug
/// print, prefixed "<channel>: " for channel prints.
class JuicePrintManager : public xcore::IPrintManger
{
    xcore::IPrintManger *mChainToPrintManager;

public:
    JuicePrintManager();

    virtual ~JuicePrintManager();

    virtual void AddChannel(const char *channel_name, bool bEnabled);

    virtual void EnableChannel(const char *channel_name);

    virtual void DisableChannel(const char *channel_name);

    virtual bool IsChannelEnabled(const char *channel_name);

    virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, char *args);

    virtual void Print(const char *file, unsigned int line, const char *format, char *args);

private:
    void DoPrint(const char *channelName, const char *file, unsigned int line, const char *format, char *args);
};

namespace Juice {
namespace JuiceUtils {

/// SetCustomXPrintManager installs a static JuicePrintManager as the xcore print manager; DbAssertCallback logs a failed
/// assertion (header, message, file, line) through the Juice hook manager when it exists; FindFirstNotCharInString returns
/// the first character of the string that is not chr (null for a null or empty string or one made only of chr).
void SetCustomXPrintManager();

void DbAssertCallback(void *data, const char *header, const char *msg, const char *file, int line);

char *FindFirstNotCharInString(const char *sourcePtr, char chr);

} // namespace JuiceUtils
} // namespace Juice

#endif // JUICE_JUICEUTILS_H
