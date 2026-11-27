// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealMemcard's thread header: the library runs its tasks on an EAThread worker thread.
///
/// Recreated: the PDB module file lists name this header (every realmemcard_xenon unit, and every game module
/// with realmemcard/interface.h and system.h), but the tree had no copy. No realmemcard type or symbol comes
/// from it; every list that names it also names eathread/eathread_thread.h (EA::Thread::Thread and
/// ThreadParameters, which the library's SystemInterface carries). Which realmemcard header included it is
/// not known (the game modules' lists only show it is one of interface.h, system.h, game_interface.h).

#ifndef REALMEMCARD_CORE_CORE_THREAD_H
#define REALMEMCARD_CORE_CORE_THREAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_thread.h"

#endif // REALMEMCARD_CORE_CORE_THREAD_H
