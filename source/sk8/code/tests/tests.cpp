// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Tests::PerformTests: entry point of the unit tests (EATest and Trap2) built into the game.

#include "tests.h"

#include "runner.h"
#include "testapi/testapi.h"
#include "unit/unit.h"
#include "xcore/impl/print.h"

#include <xtl.h>

namespace Trap {

// Trap2's (testapiparsecmdline.h is private to the library; the game declared it itself).
int Parse_CommandLine(int &, char **);

} // namespace Trap

namespace Tests {

/// Number of command-line arguments read when the program got none.
enum { kMaxArgs = 16 };

/// Longest command-line argument read, terminator included.
enum { kMaxArgLength = 128 };

/**
  \brief Runs the unit tests when the command line asks for them (Runner::Run: first argument
         -test, or the Trap2 test device taking over); without arguments (argc <= 1) they are read
         first through Trap::Parse_CommandLine. After a test run (one second later under Trap2, so
         its results get out) the title relaunches itself, so it does not return.
  \param argc  Argument count.
  \param argv  Arguments.
  \return      0 when no tests ran, or when the arguments could not be read.
*/
// 0x8308CA68
#line 18
int PerformTests(int argc, char **argv)
{
    if (argc <= 1)
    {
        static char argArray[kMaxArgs][kMaxArgLength];
        static char *argPtrs[kMaxArgs];

        for (int i = 0; i < kMaxArgs; ++i)
        {
            argPtrs[i] = argArray[i];
            argPtrs[i][0] = '\0';
        }

        argv = argPtrs;
        if (!Trap::Parse_CommandLine(argc, argv))
        {
#line 40
            XCORE_PRINT("Tests", "Tests::PerformTests() - cannot retrieve command arguments\n");
            return 0;
        }
    }

    Runner runner(argc, argv);
    runner.Run();

    if (runner.HasRunTests())
    {
        if (runner.HasRunTrap2())
        {
            Sleep(1000);
        }

        XLaunchNewImage(XLAUNCH_KEYWORD_DEFAULT_APP, 0);
    }

    return 0;
}

} // namespace Tests
