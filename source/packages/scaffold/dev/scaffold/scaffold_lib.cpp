// (c) Electronic Arts. All Rights Reserved.

/// \file
/// scaffold_lib: the scaffold game framework sources (application and module manager, console variables
/// and ini files, input mapping and pads, maths, memory, profiling, utilities) compiled as one
/// translation unit.

// The original is packages\scaffold\dev\scaffold\scaffold_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/scaffold/dev/scaffold/util/ucrc.cpp"
#include "packages/scaffold/dev/scaffold/util/stringhash.cpp"
#include "packages/scaffold/dev/scaffold/util/fixfilepath.cpp"
#include "packages/scaffold/dev/scaffold/util/UCOM.cpp"
#include "packages/scaffold/dev/scaffold/util/lualoadfile.cpp"
#include "packages/scaffold/dev/scaffold/attrib/attribsysutils.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/scaffold/dev/scaffold/profiling/impl/Xenon/Counter.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/scaffold/dev/scaffold/profiling/impl/PC/Counter.cpp"
#else
#error scaffold: no Counter.cpp for this platform
#endif
#include "packages/scaffold/dev/scaffold/core/appman/appman.cpp"
#include "packages/scaffold/dev/scaffold/core/appman/appmoduleselectormodule.cpp"
#include "packages/scaffold/dev/scaffold/core/memory/fixedallocmem.cpp"
#include "packages/scaffold/dev/scaffold/core/memory/scaffoldxallocator.cpp"
#include "packages/scaffold/dev/scaffold/core/string/string.cpp"
#include "packages/scaffold/dev/scaffold/core/confman/consolevar.cpp"
#include "packages/scaffold/dev/scaffold/core/confman/consolevarman.cpp"
#include "packages/scaffold/dev/scaffold/core/confman/inifile.cpp"
#include "packages/scaffold/dev/scaffold/core/confman/consolevarserializer.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/scaffold/dev/scaffold/core/appman/xbox2main.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/scaffold/dev/scaffold/core/appman/pcmain.cpp"
#else
#error scaffold: no pcmain.cpp for this platform
#endif
#include "packages/scaffold/dev/scaffold/core/input/inputpad.cpp"
#include "packages/scaffold/dev/scaffold/core/input/inputparse.cpp"
#include "packages/scaffold/dev/scaffold/core/input/inputmap.cpp"
#include "packages/scaffold/dev/scaffold/core/input/padcache.cpp"
#include "packages/scaffold/dev/scaffold/core/input/paddevice.cpp"
#include "packages/scaffold/dev/scaffold/core/input/inputdevicemgr.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/scaffold/dev/scaffold/core/input/xenonpad.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/scaffold/dev/scaffold/core/input/pcpad.cpp"
#else
#error scaffold: no pcpad.cpp for this platform
#endif
#include "packages/scaffold/dev/scaffold/core/math/bezierlite.cpp"
#include "packages/scaffold/dev/scaffold/core/math/hermite.cpp"
#include "packages/scaffold/dev/scaffold/core/math/twoBoneIK.cpp"
#include "packages/scaffold/dev/scaffold/core/math/math.cpp"
#include "packages/scaffold/dev/scaffold/core/math/Trig.cpp"
#include "packages/scaffold/dev/scaffold/core/appman/appmodulefactory.cpp"
#include "packages/scaffold/dev/scaffold/profiling/impl/profileimpl.cpp"
#include "packages/scaffold/dev/scaffold/util/stringpool.cpp"
#include "packages/scaffold/dev/scaffold/core/appman/consolehud.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/scaffold/dev/scaffold/profiling/impl/Xenon/trace.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/scaffold/dev/scaffold/profiling/impl/PC/trace.cpp"
#else
#error scaffold: no trace.cpp for this platform
#endif
#include "packages/scaffold/dev/scaffold/singletons/singletons.cpp"
#include "packages/scaffold/dev/scaffold/core/input/input.cpp"
#include "packages/scaffold/dev/scaffold/core/memory/memcategories.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83735910: XBox2ExecutionMan::~XBox2ExecutionMan (compiler-generated)
// 0x83739090: cPadDevice::cPadDevice (compiler-generated)
// 0x8373E470: cXenonPadDevice::~cXenonPadDevice (compiler-generated)
// 0x83744870: eastl::hash_map<unsigned int,unsigned int,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::fixed_hashtable_allocator<66,12,64,4,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x83746B08: eastl::hash_map<unsigned int,Util::PooledString::SharedString *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,xcore::eastl_allocator<19,0>,0>::~hash_map (compiler-generated)
// 0x83746B68: eastl::fixed_hash_map<unsigned int,unsigned int,64,65,1,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x837476D8: xcore::xhash_map<unsigned int,Util::PooledString::SharedString *,19,0,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,0>::xhash_map (compiler-generated)
// 0x83747778: MemCategoryMap::~MemCategoryMap (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the globals kMaxDtBeforeRenderDrop, __SerializeFn and __DeserializeFn and
// of the function-local statics sStrings (Util::PooledString::GetStrings) and memCategoryMap
// (MemCategoryMap::Get).
