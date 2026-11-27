// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Tests::PerformTests: entry point of the unit tests (EATest and Trap2) built into the game.

#ifndef TESTS_TESTS_H
#define TESTS_TESTS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Tests {

// Runs the unit tests when the command line asks for them (see Runner::Run: first argument "-test", or the Trap2 test device
// taking over). With argc <= 1 it first reads the arguments through Trap::Parse_CommandLine and logs "cannot retrieve command
// arguments" when that fails. After a test run it relaunches the dashboard (XLaunchNewImage). Returns 0.
int PerformTests(int argc, char **argv);

} // namespace Tests

#endif // TESTS_TESTS_H
