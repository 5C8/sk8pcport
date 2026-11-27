// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealMemcard's string types: EASTL strings that allocate through the library's allocator.
///
/// Recreated: the PDB module file lists name this header (every realmemcard_xenon unit; Skate 2's
/// realmemcard_core BB_runtime too), but the tree had no copy. Those units' symbols carry the typedefs
/// wstring (eastl::basic_string<wchar_t,RealmcCore::allocator>) and string
/// (eastl::basic_string<char,RealmcCore::allocator>) (S_UDT records, Skate 1 and Skate 2 PDBs); their
/// namespace is not recorded (RealmcCore here, UNPROVEN).

#ifndef REALMEMCARD_CORE_CORE_STRING_H
#define REALMEMCARD_CORE_CORE_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard_core/memalloc.h"
#include "EASTL/string.h"

namespace RealmcCore {

/// Wide string (TRC and message texts).
typedef eastl::basic_string<wchar_t, allocator> wstring;

/// Narrow string.
typedef eastl::basic_string<char, allocator> string;

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_CORE_STRING_H
