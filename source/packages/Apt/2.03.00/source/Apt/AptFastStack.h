// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptFastStack: the PS2 scratchpad stack of the action interpreter; empty on the other platforms.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (the three members
/// are inline, map f i, and do nothing) and the Apt 3.02.02 AptFastStack.h (the Skate 2 PDB names
/// source\apt\aptfaststack.h too).

#ifndef APT_APTFASTSTACK_H
#define APT_APTFASTSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

/// The fast (scratchpad) stack: only the PS2 build has one, so on Xbox 360 Begin and End do
/// nothing and the stack is never active.
class AptFastStack
{
public:
    // 0x839EB590
    static inline void Begin(unsigned int FrameSize, unsigned int SprAddr)
    {
    }

    // 0x839EB598
    static inline void End()
    {
    }

    // 0x839EB5A0
    static inline bool IsActive()
    {
        return 0;
    }
};

#endif // APT_APTFASTSTACK_H
