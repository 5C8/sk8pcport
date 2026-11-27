// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.JuiceConsole: the Juice console sources (core, RPC, scripting, threading) compiled
/// as one translation unit.

// The original is
// c:\sk82\branches\prepro\build\prebuilt\juiceconsole\1.7.6a\sk8-xbox2-na-opt-debug\build\source\bb_runtime.juiceconsole.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/JuiceConsole/1.7.6a/src/MemMetrics/JuiceMemMetrics.cpp"
#include "packages/JuiceConsole/1.7.6a/src/jobmanager/jobmanager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Threading/juicethreadinfonode.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Threading/JuiceThreadManager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/fe/juicefemanager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Scripting/juicedefaultscripting.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Scripting/JuiceRPCManager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Scripting/juicescripting.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Replay/JuiceReplayManager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Online/JuiceOnlinePlayMgr.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Monitoring/JuiceMonitoring.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicepad/juicepadconfigmanager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicecom.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicecomstreamreader.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicecore.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicedebugsystem.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juiceextension.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicemonkey.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicemsgreader.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicemsgwriter.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicemutex.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicenetwork.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicepad.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicepaddata.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juiceprocessor.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicerandom.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juiceutil.cpp"
#include "packages/JuiceConsole/1.7.6a/src/System/JuiceSystemManager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/fileio/juiceremotefilemanager.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Logging/JuiceLogging.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Screenshot/JuiceScreenshotMgr.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Error/JuiceErrorManager.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/JuiceConsole/1.7.6a/src/Error/juiceexceptionxenon.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/JuiceConsole/1.7.6a/src/Error/juiceexceptionpc.cpp"
#else
#error JuiceConsole: no crash reporter for this platform
#endif
#include "packages/JuiceConsole/1.7.6a/src/Coverage/JuiceCoverage.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juicemgraccess.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Threading/schedulertraceps3.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Threading/threadtraceps3.cpp"
#include "packages/JuiceConsole/1.7.6a/src/Threading/tracereaderps3.cpp"
#include "packages/JuiceConsole/1.7.6a/src/juicecore/juiceselfcheck.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit virtual destructors of the default RPC namespaces of src\Scripting\juicedefaultscripting.h
// (their bases IController and ICommands declare virtual destructors).
// 0x8371B980: Juice::Scripting::Controller::~Controller (compiler-generated)
// 0x8371B9F0: Juice::Scripting::Controller2::~Controller2 (compiler-generated)
// 0x8371BA60: Juice::Scripting::Commands::~Commands (compiler-generated)
// The unit's other compiler output: the scalar and vector deleting destructors of the Juice classes
// (0x8371B6A0-0x8371C4B8) and the atexit destructors of the function-local static instances of the
// singletons and RPC objects (0x84332DE8-0x84333108).
