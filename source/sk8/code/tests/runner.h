// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Tests::Runner: decides from the program's arguments whether the in-game unit tests run, and runs them.

#ifndef TESTS_RUNNER_H
#define TESTS_RUNNER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Tests {

/// Runs the EATest suites for the program's arguments (argc/argv, which it may consume): under the
/// Trap2 test device, or when the first argument is -test; keeps whether they ran and the result.
class Runner
{
    int m_argc;
    char **m_argv;
    bool m_bRunTests;
    bool m_bRunTrap2;
    int m_iResults;

public:
    Runner(int argc, char **argv);

    int GetArgc() const;

    char **GetArgv() const;

    int GetExitStatus() const;

    // 0x8308B538
    bool HasRunTests() const
    {
        return m_bRunTests;
    }

    // 0x8308B548
    bool HasRunTrap2() const
    {
        return m_bRunTrap2;
    }

    void Run();
};

} // namespace Tests

#endif // TESTS_RUNNER_H
