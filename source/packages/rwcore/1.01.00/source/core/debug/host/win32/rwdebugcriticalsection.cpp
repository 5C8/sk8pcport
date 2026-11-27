// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Xbox2 implementation of rw::core::debug::detail::DebugCriticalSection (a kernel critical section).

#include <xtl.h>
#include "rw/core/debug/detail/debugcriticalsection.h"

namespace rw {
namespace core {
namespace debug {
namespace detail {

/** \brief Initializes the host critical section in mData and marks it valid. */
// 0x833BFFC8
void DebugCriticalSection::Create()
{
    InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION *>(mData));
    mValid = true;
}

/** \brief Deletes the critical section if it was created (deleting one is a no-op on Xbox 360:
    RtlDeleteCriticalSection expands to nothing) and marks it invalid. */
// 0x833C0000
void DebugCriticalSection::Destroy()
{
    if (mValid)
    {
        DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION *>(mData));
        mValid = false;
    }
}

/** \brief Enters the critical section; does nothing if it was not created. */
// 0x833C0018
void DebugCriticalSection::Enter()
{
    if (mValid)
        EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION *>(mData));
}

/** \brief Leaves the critical section; does nothing if it was not created. */
// 0x833C0030
void DebugCriticalSection::Leave()
{
    if (mValid)
        LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION *>(mData));
}

} // namespace detail
} // namespace debug
} // namespace core
} // namespace rw
