// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Debug output of the rwmovie library: rw::movie::debug::Print and the rwmovieMESSAGE trace macro.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (the PDB file lists
/// name it; rwmovieMESSAGE is the macro of the rwmovie 2.03.01 reference movierenderer.cpp).

#ifndef RWMOVIE_PRIVATE_DEBUG_H
#define RWMOVIE_PRIVATE_DEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace movie {
namespace debug {

/// Formats a message (printf format) and prints it with a "RwMovie - " prefix.
void Print(const char *format, ...);

} // namespace debug
} // namespace movie
} // namespace rw

/// Traces the library's calls: rwmovieMESSAGE((format, ...)). Compiled out in this build (no call of
/// debug::Print in the binary comes from it; reconstruction, not in the binary).
#define rwmovieMESSAGE(args)

#endif // RWMOVIE_PRIVATE_DEBUG_H
