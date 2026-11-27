// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EAAssert: the failure callback the assert macros report to, with its default (always break).

#include "eaassert/eaassert.h"

namespace EA {
namespace Assert {
namespace Detail {
namespace {

// 0x833BAD88
bool DefaultFailureCallback(const char *expr, const char *filename, int line, const char *function, const char *msg, va_list args)
{
    return true;
}

// 0x84491DF0
FailureCallback gFailureCallback = DefaultFailureCallback;

}
} // namespace Detail

/**
  \brief Installs the handler that failed assertions report to.
  \param failureCallback  The new handler.
*/
// 0x833BAD90
void SetFailureCallback(FailureCallback failureCallback)
{
    Detail::gFailureCallback = failureCallback;
}

/**
  \brief Returns the handler failed assertions report to.
  \return  The installed handler (DefaultFailureCallback until one is set).
*/
// 0x833BADA0
FailureCallback GetFailureCallback()
{
    return Detail::gFailureCallback;
}

} // namespace Assert
} // namespace EA
