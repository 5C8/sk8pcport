// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAThread common source of the EAThread BB_runtime bulk-build unit. The PDB names this file in that
/// unit's file list, but no function, data or initializer of the binary comes from it (the assertion
/// hooks are in pc/eathread_pc.cpp). Contents otherwise unknown. It includes pc/eathread_pc.cpp: the
/// bulk unit compiles that file directly after this one and before eathread_barrier.cpp, and the
/// other pc implementations are included by their common sources.

#include "eathread/eathread.h"

// The Xbox 360 (Windows) implementation; EAThread compiles each platform implementation as part
// of its common source.
#include "pc/eathread_pc.cpp"
