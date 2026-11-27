// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The job library's bulk-build unit (job_lib.obj): compiles jobloader.cpp, jobmanager.cpp and
/// jobmanagerprofile.cpp as one translation unit (against the game's precompiled header,
/// sk8\code\pch.h, which the tree does not have). Below: the compiler-generated functions the PDB
/// attributes to the unit.

// The original is sk8\code\job\job_lib.cpp (PDB). The include order is the one the binary shows
// (function addresses and dynamic initializer order; Rewrite\bulkunits.tsv).
#include "sk8/code/job/jobloader.cpp"
#include "sk8/code/job/jobmanager.cpp"
#include "sk8/code/job/jobmanagerprofile.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82A8ACB8: eastl::fixed_vector_allocator<80,1000,8,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<80,1000,8,0,1,eastl::allocator> &) (compiler-generated)
// 0x82A8BD00: eastl::fixed_vector<EA::Jobs::JobMetrics,1000,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A8C590: Sk8::Job::cJobManager::EventInfo::operator=(const Sk8::Job::cJobManager::EventInfo &) (compiler-generated)
// 0x82A8C8E8: eastl::map<unsigned __int64,char const *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,10,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82A8C9C8: Sk8::Job::cJobManager::EventInfo::EventInfo (compiler-generated)
// 0x82A8CA50: Sk8::Job::cJobManager::EventInfo::~EventInfo (compiler-generated)
// 0x82A8CB08: Sk8::Job::cJobManager::EventInfo::EventInfo(const Sk8::Job::cJobManager::EventInfo &) (compiler-generated)
// 0x82A8D680: eastl::fixed_map<unsigned __int64,char const *,10,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
