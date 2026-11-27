// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore printing: the XCORE_PRINT / XCORE_SPAM / XCORE_PRINTV macros, the print manager they
/// print through, and the functions that choose the print manager.
///
/// The inline members sit on the lines the PDB gives them (44, 53, 78 and 85).

#ifndef XCORE_IMPL_PRINT_H
#define XCORE_IMPL_PRINT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>
#include <stddef.h>

///////////////////////////////////////////////////////////////////////
// XCORE_PRINT(channel, format, ...)   printf-style message on a named channel ("FE", "Scene", ...)
// XCORE_SPAM(format, ...)             message on no channel
// XCORE_PRINTV(channel, format, args) XCORE_PRINT with a va_list
//
// Each builds a PrintMacroHelper holding the file and line of the print (and the channel), which
// hands the message to the print manager: XCORE_PRINT and XCORE_PRINTV to its PrintChannel,
// XCORE_SPAM to its Print(file, line, ...). Nothing is printed while no print manager is set
// (except by XCORE_PRINTV, which needs one).
///////////////////////////////////////////////////////////////////////

#define XCORE_PRINT(channel, ...) xcore::PrintMacroHelper(__FILE__, __LINE__, channel).XPrintFormatted(__VA_ARGS__)
#define XCORE_SPAM(...) xcore::PrintMacroHelper(__FILE__, __LINE__).XSpamFormatted(__VA_ARGS__)
#define XCORE_PRINTV(channel, format, args) xcore::PrintMacroHelper(__FILE__, __LINE__, channel).XPrintFormattedV(format, args)

namespace xcore {

/// The print manager (sic): turns channels on and off and writes out what is printed. Print(buf)
/// writes to the debugger output; Print(file, line, ...) formats into a 2048-character buffer for
/// Print(buf). Print(file, line, ...) is declared first: overloaded virtuals go into the vtable in
/// reverse order, and the binary's vtable has Print(buf) first.
class IPrintManger
{
public:
    // 0x82A93FD0
    virtual ~IPrintManger() {}
    virtual void AddChannel(const char *channel_name, bool bEnable) = 0;     ///< Registers a channel, on or off.
    virtual void EnableChannel(const char *channel_name) = 0;
    virtual void DisableChannel(const char *channel_name) = 0;
    virtual bool IsChannelEnabled(const char *channel_name) = 0;
    virtual void PrintChannel(const char *channelName, const char *file, unsigned int line, const char *format, va_list args) = 0;
    virtual void Print(const char *file, unsigned int line, const char *format, va_list args);
    virtual void Print(const char *buf);
    // 0x82A93FE8: writes out anything buffered (FailAssert calls it before the assert callback).
    virtual void Flush() {}
};

/**
  \brief What the print macros build: the file and line of a print, and its channel (NULL for
         XCORE_SPAM). The members pass a message to the current print manager:
         - XPrintFormatted(format, ...): PrintChannel(channel, file, line, format, args), when a
           print manager is set.
         - XPrintFormattedV(format, args): the same with a va_list (the manager must be set).
         - XSpamFormatted(format, ...): Print(file, line, format, args), when a print manager is
           set; the channel plays no part.
*/
class PrintMacroHelper
{
public:
    // XCORE_PRINT and XCORE_PRINTV use the first constructor, XCORE_SPAM the second (no
    // channel): where the binary calls them out of line (734 and 24 calls), the three-argument
    // form is always followed by XPrintFormatted and the two-argument form by XSpamFormatted.
    // Elsewhere both are inlined into the print.
    //
    // 0x827A66D8
    PrintMacroHelper(const char *file, unsigned int line, const char *channelName)
        : mChannelName(channelName)
        , mFile(file)
        , mLine(line)
    {
    }

    // 0x827A66F0
    PrintMacroHelper(const char *file, unsigned int line)
        : mChannelName(NULL)
        , mFile(file), mLine(line)
    {
    }

    void XPrintFormatted(const char *pFormat, ...);

    void XPrintFormattedV(const char *pFormat, va_list argList);

    void XSpamFormatted(const char *pFormat, ...);

private:
    const char *mChannelName;
    const char *mFile;
    const unsigned int mLine;
};

/// \return  The current print manager (NULL until one is set).
IPrintManger *GetPrintManager();

/// Prints through printManger from now on.
void SetCustomPrintManager(IPrintManger *printManger);

/// Prints through the built-in manager from now on: every channel on, everything to the debugger
/// output.
void UseDefaultPrintManager();

/// Formats into a 2048-character buffer and writes it to the debugger output (OutputDebugStringA).
void ConsolePrintFunctionV(const char *fmt, va_list args);

/// ConsolePrintFunctionV with the arguments passed directly.
void ConsolePrintFunction(const char *formatMessage, ...);

} // namespace xcore

#endif // XCORE_IMPL_PRINT_H
