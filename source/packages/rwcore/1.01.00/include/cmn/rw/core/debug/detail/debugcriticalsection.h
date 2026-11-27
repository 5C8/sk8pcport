// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Private mutex class for the debugging system.

#ifndef RW_CORE_DEBUG_DETAIL_DEBUGCRITICALSECTION_H
#define RW_CORE_DEBUG_DETAIL_DEBUGCRITICALSECTION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace debug {
namespace detail {

// CRITICAL_SECTION is 28 bytes on Xbox 360; the buffer is a bit bigger, which only costs
// space in the debug system.
const int HOST_CRITICAL_SECTION_SIZE = 32;

/// Wrapper for the system's critical section API, used by the debug channels and devices (the
/// thread module's one is not used: the debug and thread modules would depend on each other).
class DebugCriticalSection
{
    int mValid;     // 4-byte member first, so that mData is 4-byte aligned
    char mData[HOST_CRITICAL_SECTION_SIZE];     // the host critical section, cast internally

public:
    // 0x833BADE8
    DebugCriticalSection()
    : mValid(0)
    {
    }

    // 0x833BADF8
    ~DebugCriticalSection()
    {
    }

    // Not created in the constructor and destroyed in the destructor, because a channel or
    // device is not necessarily thread-safe: Create is called when a thread-safe one is
    // created, Destroy when it is destroyed.
    void Create();

    void Destroy();

    // Enter and Leave can be called whether the critical section is created or not; when it
    // is not, they do nothing.
    void Enter();

    void Leave();
};

} // namespace detail
} // namespace debug
} // namespace core
} // namespace rw

#endif // RW_CORE_DEBUG_DETAIL_DEBUGCRITICALSECTION_H
