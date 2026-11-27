// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA utility helpers of Lion's ext-include common headers (platform part in xenon/eautils.h).
/// The Lion library shipped without debug information and no reference source has Lion: the Skate 1 PDB
/// module file lists name this header (script_lib, entity_lib, livingworldentity_lib) but nothing records what it declared, and no Lion
/// code in the binary needs a declaration from it. Kept so the include structure matches those lists;
/// included from common.h (UNPROVEN).

#ifndef EXT_INCLUDE_COMMON_EAUTILS_H
#define EXT_INCLUDE_COMMON_EAUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/common/xenon/eautils.h"

#endif // EXT_INCLUDE_COMMON_EAUTILS_H
