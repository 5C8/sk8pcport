// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore printing: the print macros' helpers, the current print manager and the default one,
/// which sends every message to the debugger output.

#include "xcore/impl/print.h"

#include "rw/core/stdc/string.h"   // rw::core::stdc::Vsnprintf

#include <stdarg.h>
#include <xtl.h>                   // OutputDebugStringA

/// The print manager the print macros send their messages to (NULL: none, messages are dropped).
static xcore::IPrintManger *spPrintManager;

/**
  \brief The built-in print manager: it has no channel list, so every channel counts as enabled,
         and every message goes through IPrintManger::Print(file, line, ...) to the debugger
         output. The channel functions do nothing.
*/
class DefaultPrintManager : public xcore::IPrintManger
{
public:
    DefaultPrintManager();

    virtual ~DefaultPrintManager();

    virtual void AddChannel(const char *channel_name, bool bEnable);

    virtual void EnableChannel(const char *channel_name);

    virtual void DisableChannel(const char *channel_name);

    /// \return  true: every channel prints.
    virtual bool IsChannelEnabled(const char *channel_name);

    /// Prints the message whatever the channel, through the virtual Print(file, line, format, args).
    virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, va_list args);
};

namespace xcore {

/// Size of the buffers messages are formatted into.
enum { kPrintBufferSize = 2048 };

/**
  \brief Prints a formatted message on the helper's channel (XCORE_PRINT).
  \param pFormat  printf format.
  \param ...      Its arguments.
*/
// 0x83910030
void PrintMacroHelper::XPrintFormatted(const char *pFormat, ...)
{
    if (spPrintManager != NULL)
    {
        va_list argList;

        va_start(argList, pFormat);
        spPrintManager->PrintChannel(mChannelName, mFile, mLine, pFormat, argList);
        va_end(argList);
    }
}

/**
  \brief Prints a formatted message on the helper's channel (XCORE_PRINTV); a print manager
         must be set.
  \param pFormat  printf format.
  \param argList  Its arguments.
*/
// 0x839100B0
void PrintMacroHelper::XPrintFormattedV(const char *pFormat, va_list argList)
{
    spPrintManager->PrintChannel(mChannelName, mFile, mLine, pFormat, argList);
}

/**
  \brief Prints a formatted message whatever the channels (XCORE_SPAM).
  \param pFormat  printf format.
  \param ...      Its arguments.
*/
// 0x839100E0
void PrintMacroHelper::XSpamFormatted(const char *pFormat, ...)
{
    if (spPrintManager != NULL)
    {
        va_list argList;

        va_start(argList, pFormat);
        spPrintManager->Print(mFile, mLine, pFormat, argList);
        va_end(argList);
    }
}

/**
  \brief The current print manager (NULL if none is set).
*/
// 0x83910158
IPrintManger *GetPrintManager()
{
    return spPrintManager;
}

/**
  \brief Sets the print manager messages go to.
  \param printManger  The print manager (NULL: drop messages).
*/
// 0x83910168
void SetCustomPrintManager(IPrintManger *printManger)
{
    spPrintManager = printManger;
}

/**
  \brief Sends messages to the built-in DefaultPrintManager (debugger output).
*/
// 0x83918B08
void UseDefaultPrintManager()
{
    static DefaultPrintManager defaultPrintManager;

    spPrintManager = &defaultPrintManager;
}

} // namespace xcore

// 0x839148E8
DefaultPrintManager::DefaultPrintManager()
{
}

// 0x83910178
DefaultPrintManager::~DefaultPrintManager()
{
}

// 0x83910188
void DefaultPrintManager::AddChannel(const char *channel_name, bool bEnable)
{
}

// 0x83910190
void DefaultPrintManager::EnableChannel(const char *channel_name)
{
}

// 0x83910198
void DefaultPrintManager::DisableChannel(const char *channel_name)
{
}

// 0x839101A0
bool DefaultPrintManager::IsChannelEnabled(const char *channel_name)
{
    return true;
}

// 0x839101A8
void DefaultPrintManager::PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, va_list args)
{
    Print(file, line, format, args);
}

namespace xcore {

/**
  \brief Formats a message (at most 2047 characters) and prints it with Print(buf).
  \param file    Source file of the print (unused).
  \param line    Its line (unused).
  \param format  printf format.
  \param args    Its arguments.
*/
// 0x839101C8
void IPrintManger::Print(const char *file, unsigned int line, const char *format, va_list args)
{
    char buf[kPrintBufferSize];

    rw::core::stdc::Vsnprintf(buf, sizeof(buf), format, args);
    buf[sizeof(buf) - 1] = '\0';
    Print(buf);
}

/**
  \brief Prints a message to the debugger output.
  \param buf  The message.
*/
// 0x83910228
void IPrintManger::Print(const char *buf)
{
    OutputDebugStringA(buf);
}

/**
  \brief Formats a message and prints it to the debugger output. Unlike IPrintManger::Print, the
         buffer is not terminated when the message is cut off.
  \param fmt   printf format.
  \param args  Its arguments.
*/
// 0x83910230
void ConsolePrintFunctionV(const char *fmt, va_list args)
{
    char buf[kPrintBufferSize];

    rw::core::stdc::Vsnprintf(buf, sizeof(buf), fmt, args);
    OutputDebugStringA(buf);
}

/**
  \brief ConsolePrintFunctionV with the arguments passed directly.
  \param formatMessage  printf format.
  \param ...            Its arguments.
*/
// 0x83910268
void ConsolePrintFunction(const char *formatMessage, ...)
{
    va_list va;

    va_start(va, formatMessage);
    ConsolePrintFunctionV(formatMessage, va);
    va_end(va);
}

} // namespace xcore
