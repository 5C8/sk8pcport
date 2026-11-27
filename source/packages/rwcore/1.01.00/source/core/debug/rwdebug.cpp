// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Generic debugging output functions, and the debug hooks behind the rw debug macros.

/*************************************************************************************************************
 Includes
 */
#include "rw/core/debug/debug.h"
#include "rw/core/debug/channel.h"
#include "rw/core/debug/manager.h"
#include "rw/core/string.h"

/*************************************************************************************************************
 Defines
 */

/*************************************************************************************************************
 Enums
 */

/*************************************************************************************************************
 Typedef Enums
 */

/*************************************************************************************************************
 Typedef Structs + Unions
 */

/*************************************************************************************************************
 Typedef Function Pointers
 */

/*************************************************************************************************************
 Structs + Unions
 */

/*************************************************************************************************************
 Static Variables
 */

/*************************************************************************************************************
 Global Variables
 */

/*************************************************************************************************************
 Function prototypes
 */

/*************************************************************************************************************
 Functions
 */

namespace rw
{
/**
Print out a message saying a function has been deprecated.

\param file the file containing the deprecated function.
\param line the line containing the deprecated function.
\param function the name of the deprecated function.
\param alternative a string describing an alternative to the deprecated function.
*/
// 0x833CFBC8
void Deprecated(char *file, int line, const char *function, const char *alternative)
{
    rw::core::debug::Manager::GetInstance()->
        GetSystemChannel()->Print("%s(%d): Deprecated function %s. %s\n",
            file, line, function, alternative);
}


/**
  sprintf style output to internal buffer

  \param format printf style format string
  \param ... the arguments of the format string
  \return the internal buffer, holding the formatted string (cut to rwMAXDEBUGSTRINGLEN - 1
          characters and always terminated).
*/
// 0x833C0EB8
char *rwDebugPrintHelper::WriteToBuffer(const char *format, ...)
{
    va_list ap;

    /* No debug macros here */

    va_start(ap, format);
    rwSafeVsnprintf(m_buf, rwMAXDEBUGSTRINGLEN, format, ap);   // RenderWare's RwVsnprintf
    va_end(ap);
    return m_buf;
}

} // namespace rw

namespace rw
{
namespace core
{
namespace debug
{

// Global debug vectors, set to NULL by default
RwDebugPrintAssertCallback    gDebugPrintAssertCallback = 0;
RwDebugMessageCallback        gDebugMessage             = 0;
RwDebugMessageChannelCallback gDebugMessageChannel      = 0;

/**
  Set the debug message callback function

  This callback is called whenever RenderWare uses the
  rwMESSAGE or rwCMESSAGE macros. This callback only provides
  the channel name that should handle this message and not
  the channel itself.

  \param callback the function CallDebugMessageCallback calls, or 0 for none (messages
         to named channels are then dropped).

  \see rw::core::debug::CallDebugMessageCallback()
  \see rw::core::debug::SetDebugMessageChannelFunction()
  \see rw::core::debug::SetDebugPrintAssertFunction()

  NOTE: If you initialize the debug system these callbacks
  will get set to use the debug manager object, only
  override these vectors if you do not plan to use
  the debug manager.
  Manager::CreateInstance sets all three hooks to its own handlers.
*/
// 0x833BB4A8
void SetDebugMessageFunction(RwDebugMessageCallback callback)
{
    // RenderWare stores the hook in debug builds (EA_DEBUG) only.
    gDebugMessage = callback;
}


/**
  Set the debug message callback function

  This callback is called whenever RenderWare uses the
  rwCHMESSAGE macro. This callback is provided with a reference to
  a channel object directly.

  \param callback the function CallDebugMessageChannelCallback calls, or 0 for none
         (messages to channel objects are then dropped).

  \see rw::core::debug::CallDebugMessageChannelCallback()
  \see rw::core::debug::SetDebugMessageFunction()
  \see rw::core::debug::SetDebugPrintAssertFunction()

  NOTE: If you initialize the debug system these callbacks
  will get set to use the debug manager object, only
  override these vectors if you do not plan to use
  the debug manager.
  Manager::CreateInstance sets all three hooks to its own handlers.
*/
// 0x833BB4B8
void SetDebugMessageChannelFunction(RwDebugMessageChannelCallback callback)
{
    // RenderWare stores the hook in debug builds (EA_DEBUG) only.
    gDebugMessageChannel = callback;
}

/**
  Set the debug assert callback function

  This callback is called whenever RenderWare uses the
  rwASSERT* macros. This callback matches the prototype of
  the debug managers AssertFailed function.

  \param callback the function CallDebugPrintAssertCallback calls, or 0 for none (every
         failed assert then breaks into the debugger).

  \see rw::core::debug::CallDebugPrintAssertCallback()
  \see rw::core::debug::SetDebugMessageFunction()
  \see rw::core::debug::SetDebugMessageChannelFunction()

  NOTE: If you initialize the debug system these callbacks
  will get set to use the debug manager object, only
  override these vectors if you do not plan to use
  the debug manager.
  Manager::CreateInstance sets all three hooks to its own handlers.
*/
// 0x833BB4C8
void SetDebugPrintAssertFunction(RwDebugPrintAssertCallback callback)
{
    // RenderWare stores the hook in debug builds (EA_DEBUG) only.
    gDebugPrintAssertCallback = callback;
}

/**
  Call the registered RwDebugMessageCallback, if there is one (used by the message macros).
*/
// 0x833BB4D8
void CallDebugMessageCallback(const char *channelname, const char *file,
                              unsigned int line, const char *format,
                              va_list args)
{
    if (gDebugMessage != 0)
    {
        gDebugMessage(channelname, file, line, format, args);
    }
}

/**
  Call the registered RwDebugMessageChannelCallback, if there is one (used by the message
  macros for messages to a channel object).
*/
// 0x833BB4F8
void CallDebugMessageChannelCallback(Channel *channel, const char *file,
                                     unsigned int line, const char *format,
                                     va_list args)
{
    if (gDebugMessageChannel != 0)
    {
        gDebugMessageChannel(channel, file, line, format, args);
    }
}

/**
  Call the registered RwDebugPrintAssertCallback (used by the assert macros).
  \return true (break into the debugger) when none is registered, else what it returns.
*/
// 0x833BB518
bool CallDebugPrintAssertCallback(const char *condition, const char *file,
                                  const char *function, unsigned int line,
                                  const char *format, va_list argList,
                                  unsigned int flags)
{
    if (gDebugPrintAssertCallback != 0)
    {
        return gDebugPrintAssertCallback(condition, file, function, line, format, argList, flags);
    }
    return true;
}

} // namespace debug
} // namespace core
} // namespace rw
