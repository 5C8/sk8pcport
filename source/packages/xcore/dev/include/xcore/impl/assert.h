// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore assertions: XCORE_ASSERT / XCORE_ASSERT_MSG at run time, XCORE_STATIC_ASSERT at compile time.

#ifndef XCORE_IMPL_ASSERT_H
#define XCORE_IMPL_ASSERT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>    // DebugBreak

///////////////////////////////////////////////////////////////////////
// XCORE_ASSERT(expr)
//     When expr is false: xcore::FailAssert reports the expression, spelled as written (#expr),
//     with the file and line of the assert, then DebugBreak stops in the debugger. Execution
//     goes on after the break. Every assert of this build is compiled in.
//
// XCORE_ASSERT_MSG(expr, format, ...)
//     The same, reporting a printf-style message (xcore::FmtAssertMessage) in place of the
//     expression. The message is formatted only when the assert fails.
//
// XCORE_STATIC_ASSERT(expr)
//     Compile-time assertion for class or namespace scope: a false expr asks for the size of
//     STATIC_ASSERTION_FAILURE<false>, which is never defined. It declares the typedef
//     xcore_static_assert_t, so it can be used once per scope.
//
// XCORE_ASSERT and XCORE_ASSERT_MSG are void expressions, usable wherever a statement or an
// expression is. They are not wrapped in do { } while (0): inside that loop the XDK compiler does
// not inline a branching function called in the asserted expression (ByteStream::IsValid in
// ReadBytes), where the binary has it inlined; as expressions they give the binary's code.
// They are written as expr || (fail, 0), not !(expr) ? fail : 0: at /Od an expr with && then
// branches as the binary does (the last operand jumps past the failure when true; the ?: form
// inverts it and adds a branch: be_lib's RateVideo and BackEndStateManager asserts), and at /Ox
// both forms give the same code (xcore22: six /Ox units identical).
///////////////////////////////////////////////////////////////////////

#define XCORE_ASSERT(expr) \
    ((void)((expr) || (xcore::FailAssert(#expr, __FILE__, __LINE__), DebugBreak(), 0)))

#define XCORE_ASSERT_MSG(expr, ...) \
    ((void)((expr) || (xcore::FailAssert(xcore::FmtAssertMessage(__VA_ARGS__), __FILE__, __LINE__), DebugBreak(), 0)))

#define XCORE_STATIC_ASSERT(expr) \
    typedef ::xcore::static_assert_test<sizeof(::xcore::STATIC_ASSERTION_FAILURE<(bool)(expr)>)> xcore_static_assert_t

/// The expression of an assert that always fails: XCORE_ASSERT(xFAIL) marks code that must never
/// be reached (the binary's message string is "xFAIL").
#define xFAIL false

/// Number of elements of an array, as a size_t (unsigned, unlike arraysize). Used in asserts
/// (memlog.cpp, the game's camera controller, debug front end and net listeners), whose expression
/// strings spell it.
#define xLENGTHOF(array) (sizeof(array) / sizeof((array)[0]))

/// Number of elements of an array, as an int: the asserts that use it (bounds checks in scaffold
/// input, the game's input manager, menus and text parser) compare it with signed counts (cmpwi).
#define arraysize(array) ((int)(sizeof(array) / sizeof((array)[0])))

namespace xcore {

/**
  \brief Sets the function FailAssert calls after it has printed a failure (the test framework
         uses it to catch asserts; NULL calls none).
  \param callback  Called as callback(data, "Assertion Failed", message, file, line).
  \param data      First argument of every call.
*/
void SetAssertCallback(void (*callback)(void *data, const char *header, const char *msg, const char *file, int line), void *data);

/**
  \brief Reports a failed assertion: prints "<file>(<line>) : Assertion '<msg>' failed." through
         the print system (XCORE_SPAM, no channel), flushes the print manager, then calls the
         assert callback, if one is set. It returns; the assert macros break into the debugger
         after it.
  \param msg   The asserted expression, or the formatted message.
  \param file  Source file of the assert.
  \param line  Line of the assert.
*/
void FailAssert(const char *msg, const char *file, int line);

/**
  \brief Formats an assert message (vsprintf) into a 2048-character buffer of its own.
  \param format  printf-style format, followed by its arguments.
  \return        The buffer, which the next call overwrites.
*/
const char *FmtAssertMessage(const char *format, ...);

/// The callback set by SetAssertCallback (NULL: none) and its data. The test framework reads
/// them to restore the previous callback after it has installed its own.
extern void (*xAssertCallback)(void *data, const char *header, const char *msg, const char *file, int line);
extern void *xAssertCallbackData;

/// Compile-time assertion support (see XCORE_STATIC_ASSERT): only the true form is defined.
template <bool x> struct STATIC_ASSERTION_FAILURE;

template <> struct STATIC_ASSERTION_FAILURE<true> { enum { value = 1 }; };

/// Turns the size of STATIC_ASSERTION_FAILURE<true> into a type to name; never instantiated.
template <int x> struct static_assert_test {};

} // namespace xcore

#endif // XCORE_IMPL_ASSERT_H
