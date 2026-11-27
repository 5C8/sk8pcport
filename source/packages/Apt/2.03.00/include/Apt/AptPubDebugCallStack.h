// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptPubDebugCallStack: read access to the ActionScript debug call stack for the game.
/// Apt.lib shipped without debug info: rebuilt from the binary's symbols and the Apt 3.02.02
/// include/Apt/AptPubDebugCallStack.h. Location UNPROVEN (Apt 3.02.02's).

#ifndef APT_APTPUBDEBUGCALLSTACK_H
#define APT_APTPUBDEBUGCALLSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA
{
    namespace Apt
    {
        namespace Debug
        {
            /// The entries of gAptActionInterpreter's debug call stack (function names).
            class AptPubDebugCallStackC
            {
            public:
                static unsigned int _GetNumItems();
                static const char *_GetFunctionName(unsigned int Index);
            };
        }
    }
}

#endif // APT_APTPUBDEBUGCALLSTACK_H
