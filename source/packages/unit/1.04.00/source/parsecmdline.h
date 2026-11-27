// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::Parse_CommandLine: splits the title's command line into the unit test runner's arguments.
///
/// The unit library shipped without debug info, so this header was rebuilt (Skate 2's PDB names it in
/// the file lists of unit.cpp and parsecmdline.cpp; the declaration is the binary's symbol).

#ifndef UNIT_PARSECMDLINE_H
#define UNIT_PARSECMDLINE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EATest {

/// Copies the words of the command line into argList and sets argCount.
void Parse_CommandLine(int &, char **);

} // namespace EATest

#endif // UNIT_PARSECMDLINE_H
