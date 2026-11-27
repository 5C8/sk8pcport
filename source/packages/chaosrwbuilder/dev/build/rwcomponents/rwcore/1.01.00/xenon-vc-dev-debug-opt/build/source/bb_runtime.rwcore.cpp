// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.rwcore: the RenderWare core sources (base, debug, memory, resources, strings,
/// hashing) compiled as one translation unit.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\rwcore\1.01.00\xenon-vc-dev-debug-opt\build\source\bb_runtime.rwcore.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/rwcore/1.01.00/source/core/rwguid.cpp"
#include "packages/rwcore/1.01.00/source/core/rwlinearalloc.cpp"
#include "packages/rwcore/1.01.00/source/core/rwstring.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/rwcore/1.01.00/source/core/debug/host/xbox2/rwdebugcriticalsection.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwcore/1.01.00/source/core/debug/host/win32/rwdebugcriticalsection.cpp"
#else
#error rwcore: no host/target sources for this platform
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/rwcore/1.01.00/source/core/debug/host/xbox2/rwhost.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwcore/1.01.00/source/core/debug/host/win32/rwhost.cpp"
#else
#error rwcore: no host/target sources for this platform
#endif
#include "packages/rwcore/1.01.00/source/core/debug/rwasserthandler.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwchannel.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwconsoledevice.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwdebug.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwdebugdevice.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwdebugfiledevice.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwdebugmanager.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwexception.cpp"
#include "packages/rwcore/1.01.00/source/core/debug/rwformatter.cpp"
#include "packages/rwcore/1.01.00/source/core/docmessage/rwdocexception.cpp"
#include "packages/rwcore/1.01.00/source/core/docmessage/rwdocmessage.cpp"
#include "packages/rwcore/1.01.00/source/core/hash/rwhash.cpp"
#include "packages/rwcore/1.01.00/source/core/hash/rwhashcontainer.cpp"
#include "packages/rwcore/1.01.00/source/core/memory/host/generic/rwhostmemoryinitializers.cpp"
#include "packages/rwcore/1.01.00/source/core/memory/rwfreelist.cpp"
#include "packages/rwcore/1.01.00/source/core/memory/rwlinkedlist.cpp"
#include "packages/rwcore/1.01.00/source/core/memory/rwmemoryalignedfunctions.cpp"
#include "packages/rwcore/1.01.00/source/core/memory/rwmemoryfunctions.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/rwcore/1.01.00/source/core/memory_drv/host/xbox2/rwdrvmemory.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwcore/1.01.00/source/core/memory_drv/host/win32/rwdrvmemory.cpp"
#else
#error rwcore: no host/target sources for this platform
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/rwcore/1.01.00/source/core/memory_drv/host/xbox2/rwdrvmemoryaligned.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwcore/1.01.00/source/core/memory_drv/host/win32/rwdrvmemoryaligned.cpp"
#else
#error rwcore: no host/target sources for this platform
#endif
#include "packages/rwcore/1.01.00/source/core/memory_drv/rwmemory.cpp"
#include "packages/rwcore/1.01.00/source/core/memory_drv/rwmemoryaligned.cpp"
#include "packages/rwcore/1.01.00/source/core/memory_drv/rwmemoryprofile.cpp"
#include "packages/rwcore/1.01.00/source/core/resource/rwlinearresourceallocator.cpp"
#include "packages/rwcore/1.01.00/source/core/resource/rwresourceallocatorregistry.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/rwcore/1.01.00/source/core/resource/target/xbox2/native/rwxbox2physicallycontiguousallocator.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwcore/1.01.00/source/core/resource/target/win32/native/rwxbox2physicallycontiguousallocator.cpp"
#else
#error rwcore: no host/target sources for this platform
#endif
#include "packages/rwcore/1.01.00/source/core/sharedglobals/eaosglobal.cpp"
#include "packages/rwcore/1.01.00/source/core/string/rwcstring.cpp"
#include "packages/rwcore/1.01.00/source/core/string/rwstringallocators.cpp"
#include "packages/rwcore/1.01.00/source/core/string/rwwcstring.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/rwcore/1.01.00/source/core/resource/target/xbox2/native/rwresourceallocatortarget.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/rwcore/1.01.00/source/core/resource/target/win32/native/rwresourceallocatortarget.cpp"
#else
#error rwcore: no host/target sources for this platform
#endif
#include "packages/rwcore/1.01.00/source/core/string/rwwstringallocators.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x833BC160: rw::DocException::~DocException (compiler-generated)
// 0x833BE280: rw::core::StringCoreAllocator::~StringCoreAllocator (compiler-generated)
// 0x833BE310: rw::core::StringRefAllocator::~StringRefAllocator (compiler-generated)
// 0x833BE3E0: rw::core::StringConstAllocator::~StringConstAllocator (compiler-generated)
// 0x833BE448: rw::core::StringFixedAllocator::~StringFixedAllocator (compiler-generated)
// 0x833BFDB0: rw::core::WStringCoreAllocator::~WStringCoreAllocator (compiler-generated)
// 0x833BFE40: rw::core::WStringRefAllocator::~WStringRefAllocator (compiler-generated)
// 0x833BFF10: rw::core::WStringConstAllocator::~WStringConstAllocator (compiler-generated)
// 0x833BFF78: rw::core::WStringFixedAllocator::~WStringFixedAllocator (compiler-generated)
// 0x833C2970: rw::IResourceAllocator::IResourceAllocator (compiler-generated)
