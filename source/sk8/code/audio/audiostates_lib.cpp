// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The audio states library's bulk-build unit (audiostates_lib.obj): the global the PDB gives no
/// source line. The unit's other compiler output has no source either: the scalar/vector deleting
/// destructors of the CSTATE_* and CSTATEMGR_* classes and their buffers, and the atexit destructors
/// of the console variables its sources define and of the CSTATEMGR_Base class lists.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module audiostates_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in audiostates_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/audio/StateManager/statemgr_base.cpp"
#include "sk8/code/audio/StateManager/statemgr_collision.cpp"
#include "sk8/code/audio/StateManager/statemgr_dynattach.cpp"
#include "sk8/code/audio/StateManager/statemgr_environment.cpp"
#include "sk8/code/audio/StateManager/statemgr_main.cpp"
#include "sk8/code/audio/StateManager/statemgr_player.cpp"
#include "sk8/code/audio/StateManager/STATEMGR_TrafficCar.cpp"
#include "sk8/code/audio/StateManager/STATEMGR_Pedestrian.cpp"
#include "sk8/code/audio/StateManager/statemgr_emitters.cpp"
#include "sk8/code/audio/StateManager/STATEMGR_Crowd.cpp"
#include "sk8/code/audio/States/STATE_Base.cpp"
#include "sk8/code/audio/States/state_collision.cpp"
#include "sk8/code/audio/States/state_environment.cpp"
#include "sk8/code/audio/States/state_main.cpp"
#include "sk8/code/audio/States/state_player.cpp"
#include "sk8/code/audio/States/state_trafficcar.cpp"
#include "sk8/code/audio/States/state_pedestrian.cpp"
#include "sk8/code/audio/States/state_emitter.cpp"
#include "sk8/code/audio/States/state_crowd.cpp"
#include "sk8/code/audio/bufferutil.cpp"

// The definitions the PDB gives this unit without a source line are in their sources:
// DEBUGPRINT_MIXERCONNECT to sk8/code/audio/StateManager/statemgr_base.cpp.

