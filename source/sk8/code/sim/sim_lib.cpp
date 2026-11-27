// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The simulation library's bulk-build unit (sim_lib.obj, which compiled Sim.cpp, SimController.cpp,
/// RecordedGameProxy.cpp, nismanager.cpp, transitionmanager.cpp, SimUnlockableLocationMan.cpp and
/// simunlockablemanager.cpp, in that order): the list of the compiler-generated functions the PDB
/// attributes to the unit. (The constants AverageSetReplaceSQTNodesPerSkaterSim and
/// AverageOtherSQTNodesPerSkaterSim, .rdata 0x82226544/0x82226548, are Sim.cpp's: Init names them.)

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module sim_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in sim_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/sim/Sim.cpp"
#include "sk8/code/sim/SimController.cpp"
#include "sk8/code/sim/RecordedGameProxy.cpp"
#include "sk8/code/sim/nismanager.cpp"
#include "sk8/code/sim/transitionmanager.cpp"
#include "sk8/code/sim/unlockable/SimUnlockableLocationMan.cpp"
#include "sk8/code/sim/unlockable/simunlockablemanager.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82FC1FA0: Sk8::GameSimulationBroadcaster::~GameSimulationBroadcaster (compiler-generated)
// 0x82FC2248: WorldPainter::WorldPainterBroadcaster::~WorldPainterBroadcaster (compiler-generated)
// 0x82FC6280: Sk8::Flow::StateMessage_TransitionManagerLoading::~StateMessage_TransitionManagerLoading (compiler-generated)
// 0x82FCA498: eastl::fixed_vector<Sk8::Entity *,7,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82FCA4A0: eastl::fixed_vector<WorldPainter::TileHandle *,512,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82FCA4A8: eastl::list<WorldPainter::TileHandle *,eastl::fixed_node_pool<12,32,4,0,1,eastl::allocator> >::~list (compiler-generated)
// 0x82FCCDB8: Collector<Sk8::Entity,7>::Collector (compiler-generated)
// 0x82FCCDD8: Collector<Sk8::Entity,7>::~Collector (compiler-generated)
// 0x82FCCDE0: Sk8::EntityManager::~EntityManager (compiler-generated)
// 0x82FCCDE8: eastl::fixed_list<WorldPainter::TileHandle *,32,1,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82FCCDF0: eastl::map<unsigned int,WorldPainter::TileHandle *,eastl::less<unsigned int>,eastl::fixed_node_pool<24,128,4,0,0,eastl::allocator> >::~map (compiler-generated)
// 0x82FCD2C8: Sk8::EntityManager::EntityManager (compiler-generated)
// 0x82FCD338: eastl::fixed_map<unsigned int,WorldPainter::TileHandle *,128,0,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82FCD840: WorldPainter::LayerMan::~LayerMan (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources define.
