// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DebugSystem: Juice's debug output, warning and break helpers, and the JUICE_ASSERT macro.

#ifndef JUICECORE_JUICEDEBUGSYSTEM_H
#define JUICECORE_JUICEDEBUGSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

/// The asserts of this Juice version: break into the debugger when expr is false. Used inside
/// namespace Juice.
#define JUICE_ASSERT(expr) if (!(expr)) DebugSystem::Break()

namespace Juice {

/// Static debug helpers: printf-style output for each platform (Ps3Print, WinPrint, DebugSimPrint),
/// WarningOnMsg for a message Juice cannot handle (logged through JuiceHook::AssertLog, after which
/// Juice tells the server it is shutting off and disables itself), and Break (DebugBreak).
struct DebugSystem
{
    static void Ps3Print(const char *format, ...);

    static void WarningOnMsg(const int line, const char *func, const char *file, int message, const char *warning);

    static void WinPrint(const char *format, ...);

    static void DebugSimPrint(const char *format, ...);

    static void Break();
};

} // namespace Juice

#endif // JUICECORE_JUICEDEBUGSYSTEM_H
