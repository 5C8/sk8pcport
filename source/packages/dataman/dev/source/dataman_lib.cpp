// (c) Electronic Arts. All Rights Reserved.

/// \file
/// dataman_lib: the data manager sources (the data system, its providers and their manager, the data
/// buffers and the frame data trackers) compiled as one translation unit.

// The original is packages\dataman\dev\source\dataman_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/dataman/dev/source/dataman.cpp"
#include "packages/dataman/dev/source/dataprovider.cpp"
#include "packages/dataman/dev/source/dataprovidermanager.cpp"
#include "packages/dataman/dev/source/datatracking/databuffer.cpp"
#include "packages/dataman/dev/source/datatracking/databuffermanager.cpp"
#include "packages/dataman/dev/source/datatracking/datatracker.cpp"
#include "packages/dataman/dev/source/datatracking/frameheader.cpp"
#include "packages/dataman/dev/source/datatracking/staticdatatracker.cpp"
#include "packages/dataman/dev/source/datatracking/subframe.cpp"
#include "packages/dataman/dev/source/datatracking/util/datatracking_memory.cpp"
#include "packages/dataman/dev/source/datatracking/util/datatracking_util.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit copy operations of the restore data records (StaticFrameRestoreData copies its
// FrameRestoreData base and the IsDataDifferent bit), the implicit destructors of RestoreData, the
// static data tracker's implementation and its containers (the per-provider hash_map, the header
// ring_buffer, the frame restore fixed_vector), and the implicit virtual destructor of the
// compression codec's allocator.
// 0x8391F3A8: DataSystem::IRestoreable::RestoreData::StaticFrameRestoreData::operator=(const DataSystem::IRestoreable::RestoreData::StaticFrameRestoreData &) (compiler-generated)
// 0x8391F9C0: DataSystem::IRestoreable::RestoreData::StaticFrameRestoreData::StaticFrameRestoreData(const DataSystem::IRestoreable::RestoreData::StaticFrameRestoreData &) (compiler-generated)
// 0x83924128: DataSystem::DataSystemFixedAllocatorForCompressionCodec::~DataSystemFixedAllocatorForCompressionCodec (compiler-generated)
// 0x839255A0: eastl::ring_buffer<DataSystem::StaticDataTracker::Implementation::StaticDataHeader,eastl::vector<DataSystem::StaticDataTracker::Implementation::StaticDataHeader,eastl::allocator> >::~ring_buffer (compiler-generated)
// 0x83925D98: eastl::fixed_vector<DataSystem::IRestoreable::RestoreData::FrameRestoreData,2,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x83926390: DataSystem::IRestoreable::RestoreData::~RestoreData (compiler-generated)
// 0x83928D38: DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo::PerProviderStaticDataInfo(const DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo &) (compiler-generated)
// 0x839291A8: eastl::pair<unsigned int const ,DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo>::~pair (compiler-generated)
// 0x83929500: eastl::pair<unsigned int const ,DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo>::pair(const eastl::pair<unsigned int const ,DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo> &) (compiler-generated)
// 0x83929550: eastl::hash_node<eastl::pair<unsigned int const ,DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo>,0>::~hash_node (compiler-generated)
// 0x8392B558: eastl::hash_map<unsigned int,DataSystem::StaticDataTracker::Implementation::PerProviderStaticDataInfo,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x8392B5A8: DataSystem::StaticDataTracker::Implementation::~Implementation (compiler-generated)
// The unit's other compiler output: the scalar and vector deleting destructors of the data system
// classes (DataBuffer, DataProvider, DataProviderManager, DataTracker and StaticDataTracker with their
// serializers, deserializers and implementations, the codec allocator, one hash_node instance) and
// the atexit destructor of kbDataManagerDoDataCompression.
