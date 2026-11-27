// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The challenge library's bulk-build unit (challenge_lib.obj): the list of the compiler-generated
/// functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module challenge_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in challenge_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/challenge/scoring/challengescoringsystem.cpp"
#include "sk8/code/challenge/pause/challengepausemanager.cpp"
#include "sk8/code/challenge/debugmenu/challengedebugmenu.cpp"
#include "sk8/code/challenge/hud/challengehudmanager.cpp"
#include "sk8/code/challenge/replay/photoreplaycontroller.cpp"
#include "sk8/code/challenge/replay/filmreplaycontroller.cpp"
#include "sk8/code/challenge/replay/challengereplaymanager.cpp"
#include "sk8/code/challenge/online/challengeonlinemanager.cpp"
#include "sk8/code/challenge/ai/challengeaimanager.cpp"
#include "sk8/code/challenge/audio/challengeaudiomanager.cpp"
#include "sk8/code/challenge/realtimestats/challengerealtimestatsmanager.cpp"
#include "sk8/code/challenge/realtimestats/actorseparationdistancemodule.cpp"
#include "sk8/code/challenge/boundary/challengeboundarymanager.cpp"
#include "sk8/code/challenge/boundary/challengeinvisibleboundary.cpp"
#include "sk8/code/challenge/progressionmanager.cpp"
#include "sk8/code/challenge/debugmenu/locationteleportdebugmenu.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x829E7548: Sk8::IgnoreInputTimeController::~IgnoreInputTimeController (compiler-generated)
// 0x829E7560: Sk8::ITimeController::ITimeController (compiler-generated)
// 0x829E75E0: Sk8::Net::IEventListener::IEventListener (compiler-generated)
// 0x829E7CA0: xcore::ASyncLoadCallback::ASyncLoadCallback (compiler-generated)
// 0x829E90F0: eastl::fixed_vector_allocator<24,2,8,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<24,2,8,0,1,eastl::allocator> &) (compiler-generated)
// 0x829EB020: Sk8::IgnoreInputTimeController::IgnoreInputTimeController (compiler-generated)
// 0x829EB168: Sk8::Challenge::FilmReplayController::~FilmReplayController (compiler-generated)
// 0x829EFD50: eastl::ListNode<eastl::intrusive_ptr<Sk8::Inventory::Resource> >::~ListNode (compiler-generated)
// 0x829F0540: Sk8::Flow::StateMessage::~StateMessage (compiler-generated)
// 0x829F05A8: Sk8::Flow::StateMessage_AdidasOffer::~StateMessage_AdidasOffer (compiler-generated)
// 0x829F0608: Sk8::Flow::StateMessage_EnterDebugFE::~StateMessage_EnterDebugFE (compiler-generated)
// 0x829F61C0: Sk8::MenuUtil::tCollectionEnumMenuData::~tCollectionEnumMenuData (compiler-generated)
// 0x829F7970: eastl::fixed_vector<rw::math::vpu::Vector2,32,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x829F79D0: Sk8::Challenge::InvisibleBoundaryManager::Info::~Info (compiler-generated)
// 0x829F7A40: Sk8::Challenge::InvisibleBoundaryManager::Info::Info(const Sk8::Challenge::InvisibleBoundaryManager::Info &) (compiler-generated)
// 0x829F7A98: eastl::pair<unsigned __int64,Sk8::Challenge::InvisibleBoundaryManager::Info>::~pair (compiler-generated)
// 0x829F7B78: Sk8::Challenge::Polygon::~Polygon (compiler-generated)
// 0x829FA1C0: eastl::rbtree_node<eastl::pair<unsigned __int64 const ,Sk8::Challenge::InvisibleBoundaryManager::Info> >::~rbtree_node (compiler-generated)
// 0x829FB6F0: eastl::queue<int,eastl::deque<int,eastl::allocator,64> >::~queue (compiler-generated)
// 0x829FEB08: Sk8::Challenge::PhotoReplayController::~PhotoReplayController (compiler-generated)
// 0x82A01288: eastl::list<eastl::intrusive_ptr<Sk8::Inventory::Resource>,eastl::allocator>::~list (compiler-generated)
// 0x82A055C0: eastl::map<unsigned __int64,Sk8::Challenge::InvisibleBoundaryManager::Info,eastl::less<unsigned __int64>,eastl::fixed_node_pool<40,4,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82A0AFD0: eastl::fixed_map<unsigned __int64,Sk8::Challenge::InvisibleBoundaryManager::Info,4,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82A0E4D0: Sk8::Challenge::tBoundary::operator=(const Sk8::Challenge::tBoundary &) (compiler-generated)
// 0x82A10940: eastl::fixed_string<char,128,1,eastl::allocator>::~fixed_string (compiler-generated)
// 0x82A11950: Sk8::Challenge::tBoundary::tBoundary(const Sk8::Challenge::tBoundary &) (compiler-generated)
