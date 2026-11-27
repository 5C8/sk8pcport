// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.renderengine_core: the render engine core sources (device, state buffers and
/// compiler, pixel, program, texture, index and vertex buffers, vertex formats and descriptors, GPU
/// profiler, memory management) compiled as one translation unit.

// The original is
// packages\chaosrwbuilder\dev\build\rwcomponents\renderengine_base\1.01.04\xenon-vc-dev-debug-opt\build\source\bb_runtime.renderengine_core.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/renderengine_base/1.01.04/source/core/target/generic/rwggpuprofiler.cpp"
#include "packages/renderengine_base/1.01.04/source/core/target/generic/rwgmemorymanagement.cpp"
#include "packages/renderengine_base/1.01.04/source/core/target/generic/rwgstatebuffer.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgdevicecommon.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgdevicecommon.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#include "packages/renderengine_base/1.01.04/source/core/target/generic/rwgstatecompilerdevice.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgindexbuffer.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgindexbuffer.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgpixelbuffer.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgpixelbuffer.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgpixelformat.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgpixelformat.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgprogrambuffer.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgprogrambuffer.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgprogramstates.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgprogramstates.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgstates.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgstates.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgtexture.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgtexture.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgvertexbuffer.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgvertexbuffer.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgvertexdescriptor.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgvertexdescriptor.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/rwgvertexformat.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/rwgvertexformat.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#if defined(EA_PLATFORM_XENON)
#include "packages/renderengine_base/1.01.04/source/core/target/xbox2/native/rwgdevice.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/renderengine_base/1.01.04/source/core/target/pc/native/rwgdevice.cpp"
#else
#error "renderengine_core: no device target for this platform"
#endif
#include "packages/renderengine_base/1.01.04/source/core/target/generic/rwgmetrics.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x833FA278: renderengine::StateBuffer::ViewportParameters::ViewportParameters (compiler-generated)
// 0x833FA2B0: renderengine::StateBuffer::ScissorRectParameters::ScissorRectParameters (compiler-generated)
