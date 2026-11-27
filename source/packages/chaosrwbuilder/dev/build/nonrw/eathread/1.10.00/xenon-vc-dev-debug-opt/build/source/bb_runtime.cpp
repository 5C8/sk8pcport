// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAThread BB_runtime: the EAThread 1.10.00 sources (common and pc/Xenon implementations: threads,
/// mutexes, semaphores, conditions, barriers, read-write mutexes, thread pool, thread local
/// storage, futex, version) compiled as one translation unit.

// The original is
// packages\chaosrwbuilder\dev\build\nonrw\eathread\1.10.00\xenon-vc-dev-debug-opt\build\source\bb_runtime.cpp
// (PDB). It lists the 11 common sources alphabetically; each of eathread.cpp, eathread_mutex.cpp,
// eathread_semaphore.cpp and eathread_thread.cpp includes its pc\ implementation before its own
// code (EAThread's layout). The binary shows that order: in the unit's first emission run (leaf
// functions in definition order) each pc implementation comes directly before its common source
// (eathread_pc.cpp first, eathread_mutex_pc.cpp between eathread_futex.cpp and eathread_mutex.cpp,
// the semaphore and thread pc files before theirs). Dynamic initializer order agrees
// (sDynamicThreadArray, sTLSAlloc, nLastProcessor). The PDB file list names the pc files too.
#include "packages/eathread/1.10.00/source/eathread.cpp"
#include "packages/eathread/1.10.00/source/eathread_barrier.cpp"
#include "packages/eathread/1.10.00/source/eathread_condition.cpp"
#include "packages/eathread/1.10.00/source/eathread_futex.cpp"
#include "packages/eathread/1.10.00/source/eathread_mutex.cpp"
#include "packages/eathread/1.10.00/source/eathread_pool.cpp"
#include "packages/eathread/1.10.00/source/eathread_rwmutex.cpp"
#include "packages/eathread/1.10.00/source/eathread_semaphore.cpp"
#include "packages/eathread/1.10.00/source/eathread_storage.cpp"
#include "packages/eathread/1.10.00/source/eathread_thread.cpp"
#include "packages/eathread/1.10.00/source/version.cpp"

