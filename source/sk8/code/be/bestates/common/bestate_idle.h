// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_Idle: the back-end state of FE::eSk8HUDState_Idle, the bottom of both state stacks.
///
/// Recreated (files1): the PDB names it in the file list of be_lib.obj only, and no function or line record of
/// the binary comes from it. BackEndState_Idle (52 bytes, no members of its own) has only compiler-generated
/// members (its constructor 0x838EBE68 and ??_G are be_lib COMDATs) and overrides no virtual of BackEndState
/// (game224: vtable 0x82477920 checked), so its declaration here is the whole class.

#ifndef SK8_COMMON_BESTATE_IDLE_H
#define SK8_COMMON_BESTATE_IDLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// The idle state: does nothing (all BackEndState defaults).
class BackEndState_Idle : public BackEndState
{
};

} // namespace Sk8

#endif // SK8_COMMON_BESTATE_IDLE_H
