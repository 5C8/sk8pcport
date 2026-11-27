// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime (Path): the Path interactive music library sources (author string, actions, banks,
/// control, debug, events, init, nodes, random numbers, service, tracks, volumes, and the RenderWare
/// file system and rwaudiocore implementations) compiled as one translation unit.

// The original is c:\sk82\branches\prepro\build\liveea\path\5.03.00-sk8\sk8-xbox2-na-opt-debug\build\source\bb_runtime.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv). The static
// data members the PDB gives no source line (IPathToReal::assertfilename, assertfileline, realimp,
// IPathToSnd::sndimp) are defined in pathinit.cpp.
#include "packages/path/5.03.00-sk8/source/cmn/author.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathaction.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathbank.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathcontrol.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathdebug.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathevent.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathinit.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathnode.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathrand.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathserv.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathtrack.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/pathvol.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/imps/pathrwfilesystem.cpp"
#include "packages/path/5.03.00-sk8/source/cmn/imps/pathrwaudiocore.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x8374E390: PathMutex::~PathMutex (compiler-generated)
// 0x8374FC38: Path::RWCoreAsyncOp::~RWCoreAsyncOp (compiler-generated)
// 0x8374FFE8: Path::RWAudioCoreTask::~RWAudioCoreTask (compiler-generated)
// The unit's other compiler output: the scalar deleting destructors of Path::ChannelSet,
// IPathToReal, IPathToSnd, PathMutex, IPathTrack, RWAudioCoreTask, PathToRWFileSystem,
// Pan2D1ChannelSet, PathToRWAudioCore, PathTrackRWAudioCore, PathTrackRWAudioCoreBank and
// PathTrackRWAudioCoreStream.
