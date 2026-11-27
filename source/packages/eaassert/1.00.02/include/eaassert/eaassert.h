// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EAAssert: the EA_ASSERT family of assertion macros and the replaceable failure callback they report to.

#ifndef EAASSERT_EAASSERT_H
#define EAASSERT_EAASSERT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"
#include <stdarg.h> // va_list, va_start (Forwarder::Call)

// The assert macros halt with DebugBreak. It is declared here, as in the XDK's winbase.h, instead of
// through <xtl.h>: the original header included only EABase and stdarg.h (PDB file lists of
// eaassert.cpp.obj and blend.cpp.obj), and blend.cpp needs vectorintrinsics.h not to be included
// before its colourcube fastblend.h.
extern "C" void __stdcall DebugBreak(void);

// A failed assertion constructs a Forwarder with the stringized expression, the file, the line and the
// full function signature, and reports through the failure callback; the debugger is entered when the
// callback returns true (the default callback always does). EA_ASSERT passes "none" as its message,
// EA_FAIL_MSG reports the fixed expression "EA_FAIL". EA_ASSERT_FORMATTED takes the message and its
// arguments as one parenthesized list, passed on to Call as is:
// EA_ASSERT_FORMATTED(index < count, ("index %d out of range", index)); EA_FAIL_FORMATTED is the
// same for EA_FAIL_MSG.
// Each macro is one if-else statement (the else keeps a following else from binding to it), the form
// of EA's Forwarder-based asserts (eacollision_primitives' cpassert.h), not a do { } while (0) block:
// inside that loop this compiler inlines calls made in the asserted expression (Manager::GetInstance
// in rwfilesystem's Device::GetInstance and OpenDirectory), which the binary never does.
#define EA_ASSERT(expr) \
    if (!(expr) && EA::Assert::Detail::Forwarder(#expr, __FILE__, __LINE__, __FUNCSIG__).Call("none")) DebugBreak(); else ((void)0)
#define EA_ASSERT_MSG(expr, msg) \
    if (!(expr) && EA::Assert::Detail::Forwarder(#expr, __FILE__, __LINE__, __FUNCSIG__).Call(msg)) DebugBreak(); else ((void)0)
#define EA_ASSERT_FORMATTED(expr, fmt) \
    if (!(expr) && EA::Assert::Detail::Forwarder(#expr, __FILE__, __LINE__, __FUNCSIG__).Call fmt) DebugBreak(); else ((void)0)
#define EA_FAIL_MSG(msg) \
    if (EA::Assert::Detail::Forwarder("EA_FAIL", __FILE__, __LINE__, __FUNCSIG__).Call(msg)) DebugBreak(); else ((void)0)
#define EA_FAIL_FORMATTED(fmt) \
    if (EA::Assert::Detail::Forwarder("EA_FAIL", __FILE__, __LINE__, __FUNCSIG__).Call fmt) DebugBreak(); else ((void)0)

namespace EA {
namespace Assert {

/// Assertion failure handler: receives the failed expression, file, line, function signature and the
/// printf-style message with its arguments; returns true to break into the debugger.
typedef bool (*FailureCallback)(const char *expr, const char *filename, int line, const char *function, const char *msg, va_list args);

void SetFailureCallback(FailureCallback failureCallback);

FailureCallback GetFailureCallback();

namespace Detail {

/// Carries the location of a failed assertion to the installed failure callback.
struct Forwarder
{
    const char *mExpr;
    const char *mFunction;
    const char *mFilename;
    int mLine;

    // 0x82840A18
    Forwarder(const char *expr, const char *filename, int line, const char *function)
    : mExpr(expr),
          mFunction(function),
          mFilename(filename),
          mLine(line)
    {
    }

    /**
      \brief Reports the assertion failure to the installed failure callback.
      \param msg  printf-style message, followed by its arguments.
      \return     True when the caller should break into the debugger.
    */
    // 0x82840A38
    bool Call(const char *msg, ...) const
    {
        va_list args;
        va_start(args, msg);
        return GetFailureCallback()(mExpr, mFilename, mLine, mFunction, msg, args);
    }
};

} // namespace Detail
} // namespace Assert
} // namespace EA

#endif // EAASSERT_EAASSERT_H
