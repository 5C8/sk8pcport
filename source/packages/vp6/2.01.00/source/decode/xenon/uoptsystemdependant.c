// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The decoder utilities' machine-specific configuration on Xenon: installs the C versions of the vputil.c function
/// pointers (the VMX paths are called directly by criticalpath.c).
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (Skate 2's obj is
/// uoptsystemdependant.c.obj, built as C++ like the rest of the library; UtilMachineSpecificConfig starts on Skate 2's
/// line 120, fillidctconstants on Skate It's line 72).

#include "vp6/type_aliases.h"

#include "../cmn/pbdll.h"






















































/**
  \brief Sets up the constants of a vector IDCT; nothing to do on Xenon (xenonidct.inl's constants are static data).
*/
// 0x83CD3F90
void fillidctconstants(void)
{
}









































/**
  \brief Installs the machine-specific utility functions: the C versions on Xenon.
*/
// 0x83CD3F98
void UtilMachineSpecificConfig(void)
{
    ClearSysState = ClearSysState_C;
    FilterBlockBil_8 = FilterBlockBil_8_C;
    SubtractBlock = SubtractBlock_C;
}
