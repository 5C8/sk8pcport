// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore's bulk-build unit (xcore_lib.obj: the build compiled every xcore source file as one
/// unit): the heap header size, a data definition the PDB gives no source line, and the list of
/// the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives module
// xcore_lib.obj (xcore.lib) the sources below (DBI module source list). Order: the address of each
// member's first function in the module's line table (a bulk unit emits its members' code in
// include order); members with no code there sit at their alphabetical place. On the Xbox these
// sources were one translation unit: file statics are shared and the dynamic initializers run in
// this order.
#include "packages/xcore/dev/source/assert.cpp"   // no code in the final build
#include "packages/xcore/dev/source/bigfile.cpp"
#include "packages/xcore/dev/source/memory.cpp"
#include "packages/xcore/dev/source/xallocator.cpp"
#include "packages/xcore/dev/source/xvectorallocator.cpp"
#include "packages/xcore/dev/source/cacheharddrive.cpp"
#include "packages/xcore/dev/source/fileloader.cpp"
#include "packages/xcore/dev/source/util.cpp"
#include "packages/xcore/dev/source/compress.cpp"
#include "packages/xcore/dev/source/memlog.cpp"
#include "packages/xcore/dev/source/cheap.cpp"
#include "packages/xcore/dev/source/dynamicsoa.cpp"
#include "packages/xcore/dev/source/nonlocalallocator.cpp"
#include "packages/xcore/dev/source/print.cpp"   // no code in the final build
#include "packages/xcore/dev/source/colour.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: IHeap::mHeaderSize to
// packages/xcore/dev/source/cheap.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83911100: xcore::Allocator::~Allocator (compiler-generated)
// 0x83911110: xcore::XAllocator::Internal::CategoryAllocator::~CategoryAllocator (compiler-generated)
// 0x839112F0: xcore::XAllocator::Internal::tCategorySetupData::~tCategorySetupData (compiler-generated)
// 0x83911318: xcore::tCategoryInfo::tCategoryInfo (compiler-generated)
// 0x83912068: eastl::array<xcore::ASyncLoadOp,128>::array (compiler-generated)
// 0x839140E8: EA::Allocator::ICoreAllocator::ICoreAllocator(const EA::Allocator::ICoreAllocator &) (compiler-generated)
// 0x83914188: eastl::fixed_vector_allocator<40,16,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<40,16,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x83914230: EA::Allocator::ICoreAllocator::operator=(const EA::Allocator::ICoreAllocator &) (compiler-generated)
// 0x83915610: xcore::Allocator::Allocator (compiler-generated)
// 0x83918328: xcore::Allocator::Allocator(const xcore::Allocator &) (compiler-generated)
// 0x83918338: rw::IResourceAllocator::IResourceAllocator(const rw::IResourceAllocator &) (compiler-generated)
// 0x839184E0: xcore::Allocator::operator=(const xcore::Allocator &) (compiler-generated)
// 0x839184E8: rw::IResourceAllocator::operator=(const rw::IResourceAllocator &) (compiler-generated)
// 0x839197A8: xcore::XAllocator::Internal::tCategorySetupData::tCategorySetupData (compiler-generated)
// 0x8391AEB8: xcore::XAllocator::Internal::CategoryAllocator::CategoryAllocator(const xcore::XAllocator::Internal::CategoryAllocator &) (compiler-generated)
// 0x8391AFB8: xcore::XAllocator::Internal::CategoryAllocator::operator=(const xcore::XAllocator::Internal::CategoryAllocator &) (compiler-generated)
// 0x8391BE60: xcore::XAllocator::Internal::tCategorySetupData::tCategorySetupData(const xcore::XAllocator::Internal::tCategorySetupData &) (compiler-generated)
// 0x8391BF40: xcore::XAllocator::Internal::tCategorySetupData::operator=(const xcore::XAllocator::Internal::tCategorySetupData &) (compiler-generated)
// 0x8391C2A0: eastl::fixed_vector<xcore::XAllocator::Internal::tHeapSetupData,16,1,eastl::allocator>::~fixed_vector (compiler-generated)
