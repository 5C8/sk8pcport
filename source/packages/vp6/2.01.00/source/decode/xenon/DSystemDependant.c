// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The decoder's machine-specific configuration on Xenon: installs the quantizer index builder.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (Skate 2's obj names
/// the file DSystemDependant.c, built as C++ like the rest of the library; VP6_DMachineSpecificConfig starts on Skate
/// 2's line; VP6_IssueWarning's parameter name is a reconstruction).

#include "vp6/type_aliases.h"

#include "../cmn/pbdll.h"






























































/**
  \brief Installs the decoder's machine-specific functions: on Xenon only the generic quantizer index builder.
*/
// 0x83CD3F70
void VP6_DMachineSpecificConfig(void)
{
    VP6_BuildQuantIndex = VP6_BuildQuantIndex_Generic;
}

/**
  \brief Reports a warning: does nothing in this build.
  \param WarningString  The warning.
*/
// 0x83CD3F88
void VP6_IssueWarning(char *WarningString)
{
}
