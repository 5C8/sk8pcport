// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The trick scoring library's bulk-build unit (score2_lib.obj): the list of the compiler-generated
/// functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module score2_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in score2_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/score/score2/debugdraw.cpp"   // no code in the final build
#include "sk8/code/score/score2/types/scorable.cpp"
#include "sk8/code/score/score2/types/sequence.cpp"
#include "sk8/code/score/score2/types/timedarclengthscorable.cpp"   // no code in the final build
#include "sk8/code/score/score2/types/toolkit.cpp"
#include "sk8/code/score/score2/nursary/scoreholder.cpp"
#include "sk8/code/score/score2/nursary/globalmetrics.cpp"
#include "sk8/code/score/score2/nursary/aircollector.cpp"
#include "sk8/code/score/score2/nursary/grindcollector.cpp"
#include "sk8/code/score/score2/nursary/groundcollector.cpp"
#include "sk8/code/score/score2/nursary/othercollector.cpp"
#include "sk8/code/score/score2/nursary/nursary.cpp"
#include "sk8/code/score/score2/nursary/rotationtracker.cpp"
#include "sk8/code/score/score2/scoremodule.cpp"
#include "sk8/code/score/score2/types/publictypes.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82F8AB00: Sk8::FiniteHistoryEntry<Sk8::Score::Scorable>::~FiniteHistoryEntry (compiler-generated)
// 0x82F8B8A0: Sk8::Score::MomentumMeter::~MomentumMeter (compiler-generated)
// 0x82F8BB00: Sk8::Score::Sequence::~Sequence (compiler-generated)
// 0x82F8CD70: Sk8::FiniteHistory<Sk8::Score::Scorable,4>::~FiniteHistory (compiler-generated)
// 0x82F8CDF0: Sk8::Score::Score2DebugDraw::~Score2DebugDraw (compiler-generated)
// 0x82F8DB20: Sk8::Score::LineTimer::~LineTimer (compiler-generated)
// 0x82F93788: eastl::pair<Util::FastString<36> const ,enum Sk8::Score::EScorableID>::pair(const eastl::pair<Util::FastString<36> const ,enum Sk8::Score::EScorableID> &) (compiler-generated)
// 0x82F94FD8: eastl::hash_map<Util::FastString<36>,enum Sk8::Score::EScorableID,eastl::hash<Util::FastString<36> >,eastl::equal_to<Util::FastString<36> >,eastl::fixed_hashtable_allocator<141,32,139,4,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82F96890: eastl::fixed_hash_map<Util::FastString<36>,enum Sk8::Score::EScorableID,139,140,1,eastl::hash<Util::FastString<36> >,eastl::equal_to<Util::FastString<36> >,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables and globals its sources and headers define (the
// Score2 debug-draw settings of debugdraw.cpp, animNameToScorableIDHashtable of publictypes.cpp).
