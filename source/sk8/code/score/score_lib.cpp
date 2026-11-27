// (c) Electronic Arts. All Rights Reserved.

/// \file
/// score_lib: the game's score sources (line and sequence scoring, the score manager, the trick
/// database, entries, lists, metrics, patterns and scoring settings) compiled as one translation unit.

// The original is sk8\code\score\score_lib.cpp (PDB). The include order is the one the binary shows
// (.rdata order of the sources' __FILE__ strings, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/score/linescorer.cpp"
#include "sk8/code/score/scoredebug.cpp"
#include "sk8/code/score/scoremanager.cpp"
#include "sk8/code/score/scoreoutdata.cpp"
#include "sk8/code/score/scoringinterface.cpp"
#include "sk8/code/score/sequencescorer.cpp"
#include "sk8/code/score/trickdatabase.cpp"
#include "sk8/code/score/trickentry.cpp"
#include "sk8/code/score/tricklist.cpp"
#include "sk8/code/score/trickmetric.cpp"
#include "sk8/code/score/trickpattern.cpp"
#include "sk8/code/score/trickscoringsettings.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82F86E20: eastl::hash_map<unsigned __int64,unsigned int,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,eastl::fixed_hashtable_allocator<3,24,256,8,0,0,xcore::eastl_allocator<34,1> >,0>::~hash_map (compiler-generated)
// 0x82F87C90: eastl::fixed_hash_map<unsigned __int64,unsigned int,256,2,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0,xcore::eastl_allocator<34,1> >::~fixed_hash_map (compiler-generated)
// 0x82F88A10: xcore::xfixed_hash_map<unsigned __int64,unsigned int,34,1,256,2,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0>::xfixed_hash_map (compiler-generated)
// 0x82F88A58: xcore::xfixed_hash_map<unsigned __int64,unsigned int,34,1,256,2,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0>::~xfixed_hash_map (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its headers define.
