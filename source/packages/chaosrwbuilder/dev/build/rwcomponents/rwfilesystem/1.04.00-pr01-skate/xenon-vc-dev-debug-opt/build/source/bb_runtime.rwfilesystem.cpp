// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Bulk build of BB_runtime.rwfilesystem: compiles the rwfilesystem sources (file devices, streams,
/// handles, async operations and the Xenon driver) as one translation unit. Below: the
/// compiler-generated functions the PDB attributes to it.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwfilesystem\1.04.00-pr01-skate\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwfilesystem.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwasync.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwdefaultfilestream.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwdelete.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwdirectory.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwfiledevice.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwfilesysmanager.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwhandle.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwmove.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwnulldriver.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwquery.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwresize.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwsave.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwscatterload.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwstream.cpp"
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/rwstreamtrace.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/xenon/rwxenondriver.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwfilesystem/1.04.00-pr01-skate/source/pc/rwpcdriver.cpp"
#else
#error rwfilesystem: no file device driver for this platform
#endif

// The function below was emitted by the compiler from the class declaration (PDB: compiler
// generated, no source line), so it has no source and IFileStream does not declare it.
// 0x833D6028: rw::core::filesys::IFileStream::IFileStream (compiler-generated)
