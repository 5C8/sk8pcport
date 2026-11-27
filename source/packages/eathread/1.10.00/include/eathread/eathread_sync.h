// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAThread sync header of eathread (1.10.00\include\eathread).
///
/// Recreated (files1): the PDB names it in the file lists of 54 modules (AnimCommandSystem_lib.obj,
/// asset_lib.obj, ...), but no function or line record of the binary comes from it, so no code from it
/// survives. Its declarations and includes are unknown (the PDB keeps no type source lines). A newer version
/// is in the references: Burnout Headers\SDKs\Packages\EAThread\1.09.00\include\eathread\eathread_sync.h.

#ifndef EATHREAD_EATHREAD_SYNC_H
#define EATHREAD_EATHREAD_SYNC_H

#if defined _MSC_VER
    #pragma once
#endif

#include <eabase/eabase.h>
#if defined(EA_PROCESSOR_POWERPC)
    #include "eathread/powerpc/eathread_sync_powerpc.h"
#elif defined(EA_PROCESSOR_X86) || defined(EA_PROCESSOR_X86_64)
    #include "eathread/x86/eathread_sync_x86.h"
#endif

#endif // EATHREAD_EATHREAD_SYNC_H
