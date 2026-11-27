// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptPubDebugCallStack: the game's read access to the ActionScript debug call stack (the names of
/// the functions being run).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// AptPubDebugCallStack.cpp (EA_DEBUG build). The binary's assert names this file
/// "AptPubDebugCallStack.cpp" without a path (#line gives it with the binary's line).

#include "_Apt.h"
#include "_AptValue.h"
#include "_aptactions.h"
#include "AptPubDebugCallStack.h"

namespace EA
{
    namespace Apt
    {
        namespace Debug
        {
            /**
              \brief The function name of an entry of the debug call stack.
              \param Index  The entry.
              \return       Its name, or NULL (asserting) for an invalid index.
            */
            // 0x839FA828
            const char *AptPubDebugCallStackC::_GetFunctionName(unsigned int Index)
            {
                unsigned int size;
                size = gAptActionInterpreter.debugCallStack.GetSize();
                if (Index < size)
                {
                    return gAptActionInterpreter.debugCallStack.At(Index)->sFunctionName.c_str();
                }
                else
                {
#line 70 "AptPubDebugCallStack.cpp"
                    APT_ASSERT(0);
                }
                return NULL;
            }

            /// \return  The number of entries on the debug call stack.
            // 0x839FA8A8
            unsigned int AptPubDebugCallStackC::_GetNumItems()
            {
                return gAptActionInterpreter.debugCallStack.GetSize();
            }
        }
    }
}
