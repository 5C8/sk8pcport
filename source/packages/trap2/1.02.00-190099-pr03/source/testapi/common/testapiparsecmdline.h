// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trap::Parse_CommandLine: splits the title's command line into the test API's argument list.
///
/// The trap2 library shipped without debug info, so this header was rebuilt (Skate 2's PDB names it in
/// the file lists of TestAPI.cpp and TestAPIImpl.cpp; the declaration is the binary's symbol).

#ifndef TESTAPI_COMMON_TESTAPIPARSECMDLINE_H
#define TESTAPI_COMMON_TESTAPIPARSECMDLINE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Trap {

/// Copies the space-separated words of the command line into argList (when argCount is not yet
/// positive) and returns the new argCount.
int Parse_CommandLine(int &, char **);

} // namespace Trap

#endif // TESTAPI_COMMON_TESTAPIPARSECMDLINE_H
