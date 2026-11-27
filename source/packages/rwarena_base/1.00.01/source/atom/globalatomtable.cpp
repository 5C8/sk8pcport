// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Global atom table source of the BB_runtime.rwatom bulk-build unit. The PDB names this file and
/// rw/core/atom/globalatomtable.h in that unit's file list (the tree has neither header), but no function,
/// data or initializer of the binary can be tied to it: rw::core::atom::globalAtomTable (.bss, no
/// initializer) is defined in staticatomtable.cpp. Contents otherwise unknown.

#include "rw/core/atom/staticatomtable.h"
