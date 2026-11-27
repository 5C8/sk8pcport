// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The string formatting hook EASTL leaves to the application (eastl::Vsnprintf calls it for
/// char strings): formats through RenderWare's stdc library.

#include "EASTL/string.h"
#include "rw/core/stdc/string.h"

/**
  \brief Formats a string into a buffer (vsnprintf).
  \param pDestination  The buffer.
  \param n             The size of the buffer.
  \param pFormat       The format string.
  \param arguments     The format arguments.
  \return              What rw::core::stdc::Vsnprintf returns.
*/
// 0x837344B8
int Vsnprintf8(char *pDestination, size_t n, const char *pFormat, va_list arguments)
{
    return rw::core::stdc::Vsnprintf(pDestination, n, pFormat, arguments);
}
