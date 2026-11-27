// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Singletons source of scaffold (dev\scaffold\singletons).
///
/// Recreated (files1): the PDB names it in the file list of the scaffold_lib.obj bulk-build unit, but no
/// function, line record, __FILE__ string or initializer of the binary comes from it (empty in this build, or
/// all of it inlined into other files).
///
/// Its only known contents are the debug names of scaffold's three singletons (game178: SingletonHolder::sName,
/// .data of scaffold_lib.obj 0x8449F540..0x8449F548, in that order).

#include "scaffold/singletons/thecvarman.h"
#include "scaffold/singletons/thefileloader.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

// The singletons' debug names (their allocation names in DynamicMemorySingletonTypeTraits::Construct).
// 0x8449F540
template <>
const char *SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::sName = "TheFileLoader";
// 0x8449F544
template <>
const char *SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::sName = "TheXAllocator";
// 0x8449F548
template <>
const char *SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> >::sName = "TheCVarMan";
