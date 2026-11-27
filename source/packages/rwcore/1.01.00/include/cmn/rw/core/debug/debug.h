// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Debugging functions: the assert and message macros, and the hooks they call.
///
/// This is a debug build (EA_DEBUG): the assert and message macros are always active. (In a
/// release build RenderWare defines them to nothing.)

#ifndef RW_CORE_DEBUG_DEBUG_H
#define RW_CORE_DEBUG_DEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"   // xtl.h (DebugBreak)

#include <stdarg.h>

/**
 Joins two preprocessor tokens with recursive token expansion
*/
#define rwJOIN_TOKEN(a,b)          rwJOIN_TOKEN2(a,b)
#define rwJOIN_TOKEN2(a,b)         rwJOIN_TOKEN3(a,b)
#define rwJOIN_TOKEN3(a,b)         a##b

/**
 Stops in the debugger (xbox2 hostdbg.h): what a failed assertion does when its handler says so.
*/
#ifndef rwBREAK
#define rwBREAK() DebugBreak()
#endif

/**
 The name of the enclosing function, as the asserts report it ("rw::Resource::GetBaseResourceTypeName").
*/
#ifndef RW_CURRENT_FUNCTION
#define RW_CURRENT_FUNCTION __FUNCTION__
#endif

namespace rw
{

/**
 Macros for functions which have been deprecated: they report the call (file, line, function)
 on the system channel, with the replacement to use.
*/
#ifndef rwDEPRECATED
#define rwDEPRECATED() rw::Deprecated(__FILE__, __LINE__, RW_CURRENT_FUNCTION, "")
#endif // !rwDEPRECATED

#ifndef rwDEPRECATEDM
#define rwDEPRECATEDM(alternativeString) rw::Deprecated(__FILE__, __LINE__, RW_CURRENT_FUNCTION, alternativeString)
#endif // !rwDEPRECATEDM

/**
 \brief Reports a call to a deprecated function on the system channel (rwDEPRECATED, rwDEPRECATEDM).
 \param file         Source file of the call.
 \param line         Source line of the call.
 \param function     The deprecated function.
 \param alternative  What to use instead.
*/
extern void Deprecated(char *file, int line, const char *function, const char *alternative);

// Data members that were renamed are kept under their old names as proxies: a reference to
// the new member that reads and writes it (rwDEPRECATEACCESS, rwDEPRECATEACCESSPTRTYPE). The
// proxies hold references, so a class that has them binds them to the new members in its
// constructors (e.g. rw::core::arena::Arena's old member names).

/**
 Proxy for a renamed data member: converts to, and assigns, the member it refers to.
*/
template <class T>
struct DeprecatedProxied
{
public:
    // 0x833E11D8: DeprecatedProxied<unsigned int>
    // 0x833E11E0: DeprecatedProxied<unsigned int (*)(void *, unsigned int, unsigned int)>
    DeprecatedProxied(T &newMember)
        : m_forwardTo(newMember)
    {
    }

    operator T &()
    {
        return m_forwardTo;
    }

    operator T &() const
    {
        return m_forwardTo;
    }

    T &operator=(const T &rhs)
    {
        return m_forwardTo = rhs;
    }

    DeprecatedProxied<T> &operator=(const DeprecatedProxied<T> &rhs)
    {
        m_forwardTo = rhs.m_forwardTo;
        return *this;
    }

private:
    T &m_forwardTo;     ///< The member under its new name.
};

/**
 Proxy for a renamed pointer member: like DeprecatedProxied, and dereferences the pointer too.
*/
template <class T>
class DeprecatedProxiedPtrType
{
public:
    // 0x833E11D0: DeprecatedProxiedPtrType<rw::core::arena::Arena>
    // 0x833E11E8: DeprecatedProxiedPtrType<unsigned int>
    DeprecatedProxiedPtrType(T *&newMember)
        : m_forwardTo(newMember)
    {
    }

    T &operator*() const
    {
        return *m_forwardTo;
    }

    T *&operator->() const
    {
        return m_forwardTo;
    }

    T *&operator=(T *const &rhs)
    {
        return m_forwardTo = rhs;
    }

    DeprecatedProxiedPtrType<T> &operator=(const DeprecatedProxiedPtrType<T> &rhs)
    {
        m_forwardTo = rhs.m_forwardTo;
        return *this;
    }

    template <class U>
    operator U *()
    {
        return (U *)m_forwardTo;
    }

private:
    T *&m_forwardTo;    ///< The member under its new name.
};

/**
 Proxy for a renamed void pointer member (which cannot be dereferenced).
*/
template <>
class DeprecatedProxiedPtrType<void>
{
public:
    // 0x833E0070
    DeprecatedProxiedPtrType(void *&newMember)
        : m_forwardTo(newMember)
    {
    }

    DeprecatedProxiedPtrType &operator=(const DeprecatedProxiedPtrType &rhs)
    {
        m_forwardTo = rhs.m_forwardTo;
        return *this;
    }

    void *&operator->() const
    {
        return m_forwardTo;
    }

    void *&operator=(void *const &rhs)
    {
        return m_forwardTo = rhs;
    }

    template <class U>
    operator U *()
    {
        return (U *)m_forwardTo;
    }

private:
    void *&m_forwardTo; ///< The member under its new name.
};

/**
 Declares oldMember as a proxy for newMember (of type T), or for the pointer newMember (to T).
*/
#define rwDEPRECATEACCESS(T, oldMember, newMember) DeprecatedProxied<T> oldMember
#define rwDEPRECATEACCESSPTRTYPE(T, oldMember, newMember) DeprecatedProxiedPtrType<T> oldMember

/**
 Size of the buffer the debug messages are formatted into.
*/
#define rwMAXDEBUGSTRINGLEN 1024

/// Private helper for the debug message system.
///
/// Takes the variable argument list passed to a macro and formats it (vsnprintf) into a buffer
/// held by the object. The char * that WriteToBuffer and GetBuffer return must not be deleted:
/// it is destroyed with the object.
class rwDebugPrintHelper
{
public:
    rwDebugPrintHelper()
    {
        m_buf[0] = '\0';
    }

    /**
     \brief Formats into the buffer (sprintf style).
    */
    char *WriteToBuffer(const char *format, ...);

    /**
     \brief Returns the buffer.
    */
    char *GetBuffer()
    {
        return m_buf;
    }

private:
    char m_buf[rwMAXDEBUGSTRINGLEN];
};

} // namespace rw


// ------------------------------------------------------------
// Debug output system.
//
// The RenderWare debug system is 3 tiered starting with
// a debug hooks and ending with devices and assert handlers:
//
// DEBUG MACRO (in rw or user code)
//   |
//   RWCALLBACK  -> REGISTERED DEBUG HOOK        (1)
//                          |
//                     DEBUG MANAGER             (2)
//                          |
//                       + / \ +
//          OUTPUT DEVICES     ASSERT HANDLER    (3)
//
//
// The RenderWare debug macros currently include:
//      o  rwABORT(message)
//      o  rwASSERT(condition)
//      o  rwASSERTM(condition, message)
//      o  rwASSERTMFL(condition, message, file, line)
//      o  rwASSERTALIGN(ADDR, ALIGN)
//      o  rwMESSAGE(message)
//      o  rwCMESSAGE(channel, message)
//      o  rwCHMESSAGE(channel, message)
//      o  rwWARNING(condition, message)
//      o  rwVERBOSE(I)
//
// (1) Each of these macros in turn call one of the following
// callback hooks:
//      o CallDebugMessageCallback        - message being output to a named channel
//      o CallDebugMessageChannelCallback - message being output to a channel object directly
//      o CallDebugPrintAssertCallback    - assert message, either fatal or non fatal
//
// Users have several choices:
//    o (1) Register their own debugging hooks and NOT use the RenderWare debug manager
//    o (2) Initialize the debug manager and use the default devices and assert handler
//    o (3) Initialize the debug manager and customize it by writing their own
//             * Output device (registered per channel)
//             * Assert handler (registered globally on the manager)
//
namespace rw
{
    namespace core
    {
        namespace debug
        {
            // Channel class is forward declared here
            // users that do not want to use the
            // RenderWare debug manager could potentially
            // define their own channel class as long as
            // RW takes care to only operate on a channel
            // through the debug callback.
            class Channel;

            /**
              Assert handler flags

              The assert handler called through the registered RwDebugPrintAssertCallback
              function can use these flags to determine if it should continue execution or
              attempt to terminate execution.

              \enum ASSERTFLAG_FATAL this failed assertion is fatal.  Further processsing
                    will result in undefined behaviour, such as a bus
                    error, illegal address error, etc.
              \enum ASSERTFLAG_NONFATAL This failed assertion is not fatal.  The application
                    may continue processing normally.
            */
            enum AssertFlags
            {
                ASSERTFLAG_FATAL    = 0x1,
                ASSERTFLAG_NONFATAL = 0x2
            };

            // ---------------------------------------------
            // DEBUG HOOK TYPES
            // ---------------------------------------------

            /**
              Callback type for named channel output
            */
            typedef void (*RwDebugMessageCallback)(const char *channelname, const char *file, unsigned int line, const char *format, va_list args);
            /**
              Callback type for a request to output to a channel object
            */
            typedef void (*RwDebugMessageChannelCallback)(Channel *channel, const char *file, unsigned int line, const char *format, va_list args);
            /**
              Callback type for assert messages: type of assert is controlled by the rw::core::debug::AssertFlags.
              \see rw::core::debug::Manager::AssertFailed, rwASSERT
            */
            typedef bool (*RwDebugPrintAssertCallback)(const char *condition, const char *file,
                                                       const char *function, unsigned int line,
                                                       const char *format, va_list argList,
                                                       unsigned int flags);

            // ---------------------------------------------
            // DEBUG HOOK PUBLIC API
            // ---------------------------------------------

            /**
              Register the debug callback to be called for named channel output
              \param callback Callback to be used in debug builds to output to a named channel
            */
            void SetDebugMessageFunction(RwDebugMessageCallback callback);
            /**
              Register the debug callback to be called for output directed at a particular channel object
              \param callback Callback to be used in debug builds to output to the provided channel object
            */
            void SetDebugMessageChannelFunction(RwDebugMessageChannelCallback callback);
            /**
              Register the debug callback to be called for assert and warning output
              \param callback Callback to be used in debug builds for assert messages
            */
            void SetDebugPrintAssertFunction(RwDebugPrintAssertCallback callback);

            /**
               Semi private method for calling the registered RwDebugMessageCallback, used by the debug macros
               to access the global debug hooks. Users wanting to write their own macros can use this interface
               to call the global debug hooks.
               \param channelname unique string name identifying the channel on which output should be output
               \param file filename in which this function was called
               \param line line number from which this function was called
               \param format printf style format string
               \param args variable length argument list corresponding to the format string
            */
            void CallDebugMessageCallback(const char *channelname, const char *file, unsigned int line, const char *format, va_list args);

            /**
               Semi private method for calling the registered RwDebugMessageChannelCallback, used by the debug macros
               to access the global debug hooks. Users wanting to write their own macros can use this interface
               to call the global debug hooks.
               \param channel channel object to be used for output
               \param file filename in which this function was called
               \param line line number from which this function was called
               \param format printf style format string
               \param args variable length argument list corresponding to the format string
            */
            void CallDebugMessageChannelCallback(Channel *channel, const char *file, unsigned int line, const char *format, va_list args);

            /**
               Semi private method for calling the registered RwDebugPrintAssertCallback, used by the debug macros
               to access the global debug hooks. Users wanting to write their own macros can use this interface
               to call the global debug hooks.
               \param condition string describing the assertion that failed
               \param file filename where this function was called
               \param line line number where this function was called
               \param format printf style format string
               \param argList variable length argument list corresponding to the format string
               \param flags one of the rw::core::debug::AssertFlags identifying if the assertion is a warning or a fatal error
               \return true if program execution should stop
            */
            bool CallDebugPrintAssertCallback(const char *condition, const char *file,
                                              const char *function, unsigned int line,
                                              const char *format, va_list argList,
                                              unsigned int flags);

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4793)  // native code generated for 'vararg' function
#endif
            // ------------------------------------------------------------
            /**
              Carries the file, line and channel of a message macro to the formatted print it
              is followed by (the macro's parenthesized arguments).
            */
            class PrintMacroHelper
            {
            public:
                // 0x833BADD0
                PrintMacroHelper(const char *file, unsigned int line, const char *channelName)
                    : mChannelName(channelName)
                    , mFile(file)
                    , mChannel(NULL)
                    , mLine(line)
                {
                }

                // 0x82880A28
                PrintMacroHelper(const char *file, unsigned int line, Channel *channel)
                    : mChannelName(NULL)
                    , mFile(file)
                    , mChannel(channel)
                    , mLine(line)
                {
                }

                // 0x833C0538 (CallDebugMessageCallback inlined, by link-time code generation)
                void PrintFormatted(const char *pFormat, ...)
                {
                    va_list argList;
                    va_start(argList, pFormat);
                    CallDebugMessageCallback(mChannelName, mFile, mLine, pFormat, argList);
                    va_end(argList);
                }

                // 0x82880A48
                void PrintFormattedChannel(const char *pFormat, ...)
                {
                    va_list argList;
                    va_start(argList, pFormat);
                    CallDebugMessageChannelCallback(mChannel, mFile, mLine, pFormat, argList);
                    va_end(argList);
                }

            private:
                PrintMacroHelper &operator=(const PrintMacroHelper &rhs); // not assignable (const member)

                const char         *mChannelName;   ///< Channel named by the macro, or NULL.
                const char         *mFile;          ///< __FILE__ of the macro.
                Channel            *mChannel;       ///< Channel object given to the macro, or NULL.
                const unsigned int  mLine;          ///< __LINE__ of the macro.
            };

            // ------------------------------------------------------------
            /**
              Carries the condition, file, function and line of a failed assert macro to the
              formatted message it is followed by (the macro's parenthesized arguments).
            */
            class AssertMacroHelper
            {
            public:
                // 0x82880AB8
                AssertMacroHelper(const char *condition, const char *file,
                                  const char *function, unsigned int line,
                                  unsigned int flags)
                    : mCondition(condition)
                    , mFile(file)
                    , mFunction(function)
                    , mLine(line)
                    , mFlags(flags)
                {
                }

                // 0x82880AD8
                bool AssertFormatted(const char *pFormat, ...)
                {
                    va_list argList;
                    va_start(argList, pFormat);
                    const bool ret = CallDebugPrintAssertCallback(mCondition, mFile, mFunction, mLine, pFormat, argList, mFlags);
                    va_end(argList);
                    return ret;
                }

            private:
                AssertMacroHelper &operator=(const AssertMacroHelper &rhs); // not assignable (const members)

                const char         *mCondition;     ///< The failed condition, as written.
                const char         *mFile;          ///< __FILE__ of the macro.
                const char         *mFunction;      ///< RW_CURRENT_FUNCTION of the macro.
                const unsigned int  mLine;          ///< __LINE__ of the macro.
                const unsigned int  mFlags;         ///< AssertFlags.
            };

            // The macros test the condition with the conditional operator ((condition) ? false :
            // ...), which is what the binary shows: a passing condition yields false without a
            // call, a failing one calls the hook, and a true result from the hook breaks.

            /**
              \brief System abort macro.

              This macro will halt the system after printing the message string.  The message
              string cannot contain additional parameters or format specifiers.  If you want
              to print a message which has format specifiers, use rwASSERTM.
              \see rw::core::debug::Manager::Abort, rwASSERTM
            */
#define rwABORT(message)                                                \
                if(rw::core::debug::CallDebugPrintAssertCallback("User Abort", __FILE__, RW_CURRENT_FUNCTION, __LINE__, message, NULL, rw::core::debug::ASSERTFLAG_FATAL)) {rwBREAK();}

            /**
              \brief Fatal assert macro without message

              Use this macro for asserts without a message
              \see rw::core::debug::Manager::AssertFailed, rwASSERTM, rwWARNING
            */
#define rwASSERT(condition)                                             \
                if((condition) ? false : rw::core::debug::CallDebugPrintAssertCallback(#condition, __FILE__, RW_CURRENT_FUNCTION, __LINE__, NULL, NULL, rw::core::debug::ASSERTFLAG_FATAL)) {rwBREAK();}

            /**
              \brief Fatal assert macro with formatted message, for a given file and line

              Note that the message format string plus any
              args must be enclosed in parenthesis
            */
#define rwASSERTMFL(condition, message, file, line)                     \
                if((condition) ? false : rw::core::debug::AssertMacroHelper(#condition, file, RW_CURRENT_FUNCTION, line, rw::core::debug::ASSERTFLAG_FATAL).AssertFormatted message) {rwBREAK();}

            /**
              \brief Fatal assert macro with formatted message

              Use this macro when there are additional arguments after the message argument.
              \see rw::core::debug::Manager::AssertFailed, rwASSERT
            */
#define rwASSERTM(condition, message)                                   \
                rwASSERTMFL(condition, message, __FILE__, __LINE__)

            /**
              \brief Fatal assert that ADDR is aligned to ALIGN bytes (condition "Misaligned address").
            */
#define rwASSERTALIGN(ADDR, ALIGN)                                      \
                if(!rw::IsMemAligned(ADDR, ALIGN) && rw::core::debug::CallDebugPrintAssertCallback("Misaligned address", __FILE__, RW_CURRENT_FUNCTION, __LINE__, #ADDR" must have alignment of at least "#ALIGN, NULL, rw::core::debug::ASSERTFLAG_FATAL)) {rwBREAK();}

            /**
              \brief debug print to system channel.

              this macro will print the given printf() formatted
              string to the system channel. The nature of this macro requires that the entire
              printf() formatted string be enclosed in parenthesis.
              \par Example:
              <tt>rwMESSAGE(("testing \%d \%d \%d", 1, 2, 3));</tt>
            */
#define rwMESSAGE(message)                                              \
                rw::core::debug::PrintMacroHelper(__FILE__,__LINE__,(rw::core::debug::Channel *)NULL).PrintFormattedChannel message

            /**
              \brief debug print to named channel.

              this macro will print the given printf() formatted
              string to the named channel. The nature of this macro requires that the entire
              printf() formatted string be enclosed in parenthesis.
              \par Example:
              <tt>rwCMESSAGE("my channel",("testing \%d \%d \%d", 1, 2, 3));</tt>
            */
#define rwCMESSAGE(channelname, message)                                \
                rw::core::debug::PrintMacroHelper(__FILE__,__LINE__,(const char *)channelname).PrintFormatted message

            /**
              \brief debug print to channel pointer.

              Given a channel pointer, this macro will print the given printf() formatted
              string to the channel. The nature of this macro requires that the entire
              printf() formatted string be enclosed in parenthesis.
              \par Example:
              <tt>rwCHMESSAGE(&myChannel, ("testing \%d \%d \%d", 1, 2, 3));</tt>
            */
#define rwCHMESSAGE(pChannel, message)                                  \
                rw::core::debug::PrintMacroHelper(__FILE__,__LINE__,(rw::core::debug::Channel *)pChannel).PrintFormattedChannel message

            /**
              \brief Non-fatal assert macro with formatted message

              Warnings are considered non-fatal, so processing can continue after the
              assert is handled.  Use this macro when there are additional arguments after
              the message argument.
              \see rw::core::debug::Manager::AssertFailed, rwASSERT, rwASSERTM
            */
#define rwWARNING(condition, message)                                   \
                if (!(condition)                                        \
                    && rw::core::debug::AssertMacroHelper(#condition, __FILE__, RW_CURRENT_FUNCTION, __LINE__, rw::core::debug::ASSERTFLAG_NONFATAL).AssertFormatted message) \
                {rwBREAK();}

// rwVERBOSE can be defined per host, or defaults to rwMESSAGE if RWVERBOSE is defined, or dissolves otherwise
#ifndef rwVERBOSE
# ifdef RWVERBOSE
#  define rwVERBOSE(I) rwMESSAGE(I)
# else
#  define rwVERBOSE(I)
# endif
#endif

            // The generated sources that are not rewritten yet spell some of the macros
            // differently: rwASSERTMSG (an assert with a fixed message, as rwASSERTALIGN expands),
            // rwCHANNELPRINTF (rwCHMESSAGE) and rwPRINTF (rwCMESSAGE).
#define rwASSERTMSG(condition, message)                                 \
                if((condition) ? false : rw::core::debug::CallDebugPrintAssertCallback(#condition, __FILE__, RW_CURRENT_FUNCTION, __LINE__, message, NULL, rw::core::debug::ASSERTFLAG_FATAL)) {rwBREAK();}
#define rwCHANNELPRINTF(pChannel, message) rwCHMESSAGE(pChannel, message)
#define rwPRINTF(channelname, message) rwCMESSAGE(channelname, message)

#ifdef _MSC_VER
#pragma warning(pop)
#endif

        } // end namespace debug
    } // end namespace core
} // end namespace rw

#endif // RW_CORE_DEBUG_DEBUG_H
