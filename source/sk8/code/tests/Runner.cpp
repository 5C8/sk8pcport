// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The test runner: runs the EATest suites when the Trap2 test device takes over the program's
/// arguments or the first argument is -test.

#include "runner.h"

#include "support.h"
#include "testapi/testapidevice.h"
#include "xcore/impl/print.h"

#include <string.h>

/// Set once the first runner has installed the adapters.
static bool s_bInit;
namespace Tests {

// 0x841F0E40: dynamic initializer (registers the atexit destructor)
#line 12
static Trap2Adapter s_Trap2Adapter;

// 0x841F0E50: dynamic initializer (registers the atexit destructor)
#line 17
static EATestAdapter s_EATestAdapter;

/**
  \brief A runner for the program's arguments; the first one installs the Trap2 and EATest
         adapters.
  \param argc  Argument count.
  \param argv  Arguments.
*/
// 0x8308B5E8
#line 32
Runner::Runner(int argc, char **argv)
{
    m_argc = argc;
    m_argv = argv;
    m_bRunTests = false;
    m_bRunTrap2 = false;
    m_iResults = 0;

    if (!s_bInit)
    {
        s_bInit = true;
        Trap::TestAPI::SetTestAPIOverrider(&s_Trap2Adapter);
        EATest::Allocator::SetAllocator(&s_EATestAdapter);
    }
}

/**
  \brief Runs the tests, once: when the Trap2 test device takes arguments the tests run under
         Trap2 (asserts recover), otherwise they run when the first argument is -test (removed
         from the arguments). The result of EATest::DoTests is kept for GetExitStatus.
*/
// 0x8308C878
#line 42
void Runner::Run()
{
    const int argcBefore = m_argc;

    if (!m_bRunTests)
    {
        // The Trap2 device takes the arguments it understands out of argc/argv.
        EATest::TestApiDevice trapDevice(m_argc, m_argv);

        if (m_argc != argcBefore)
        {
            m_bRunTests = true;
            m_bRunTrap2 = true;
        }

        if (!m_bRunTests && m_argc > 1 && strcmp(m_argv[1], "-test") == 0)
        {
            // Drop -test: argv[0] becomes it, as if it were the program name.
            ++m_argv;
            m_bRunTests = true;
            --m_argc;
        }

        if (m_bRunTests)
        {
            EATest::SetTestListenerDevice(&trapDevice);
#line 89
            XCORE_PRINT("Tests", "BEGIN TESTING\n");

            AssertHandler::Get().PushHandler();
            if (m_bRunTrap2)
            {
                AssertHandler::Get().SetRecover(true);
            }

            m_iResults = EATest::DoTests(m_argc, m_argv);
            AssertHandler::Get().PopHandler();

#line 101
            XCORE_PRINT("Tests", "END TESTING (exit=%d)\n", m_iResults);
        }
    }
}

} // namespace Tests
