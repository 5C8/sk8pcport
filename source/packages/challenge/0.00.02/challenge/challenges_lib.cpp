// (c) Electronic Arts. All Rights Reserved.

/// \file
/// challenges_lib: the challenge runtime sources of the challenge package (Lua bindings, state
/// manager, post office and attributes, activity state graph, message handlers, challenge system)
/// compiled as one translation unit.

// The original is packages\challenge\0.00.02\challenge\challenges_lib.cpp (PDB). The include order
// is the one the binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer
// order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/challenge/0.00.02/challenge/lua/luamessagedeliveryinfo.cpp"
#include "packages/challenge/0.00.02/challenge/lua/luabindutil.cpp"
#include "packages/challenge/0.00.02/challenge/lua/luastatemanager.cpp"
#include "packages/challenge/0.00.02/challenge/stategraph/activity.cpp"
#include "packages/challenge/0.00.02/challenge/stategraph/state.cpp"
#include "packages/challenge/0.00.02/challenge/stategraph/messagehandler.cpp"
#include "packages/challenge/0.00.02/challenge/lua/luaattributes.cpp"
#include "packages/challenge/0.00.02/challenge/stategraph/activitystatemanager.cpp"
#include "packages/challenge/0.00.02/challenge/lua/luapostoffice.cpp"
#include "packages/challenge/0.00.02/challenge/challengesystem.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// default constructor of cActivity::tSerializedHeader (it constructs StateNameHash, a UCrc32 set to
// 0) and the implicit destructors and copy constructors of the EASTL containers the challenge
// runtime keeps (state to message handler maps, activity vectors, Lua attribute accessor maps).
// 0x8377A160: ChallengeRuntime::cActivity::tSerializedHeader::tSerializedHeader (compiler-generated)
// 0x8377DC60: eastl::map<unsigned int,unsigned char *,eastl::less<unsigned int>,eastl::allocator>::~map (compiler-generated)
// 0x8377DC68: eastl::list<unsigned char *,eastl::allocator>::~list (compiler-generated)
// 0x8377EB90: eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8377EBB8: eastl::pair<ChallengeRuntime::cState * const,eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator> >::~pair (compiler-generated)
// 0x8377F0A8: eastl::rbtree_node<eastl::pair<ChallengeRuntime::cState * const,eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator> > >::~rbtree_node (compiler-generated)
// 0x8377F2E8: eastl::fixed_vector<Hermes::_h_HHANDLER__ *,256,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8377F310: eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8377FB48: eastl::pair<unsigned int const ,eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator> >::~pair (compiler-generated)
// 0x8377FC98: eastl::rbtree_node<eastl::pair<unsigned int const ,eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator> > >::~rbtree_node (compiler-generated)
// 0x83780028: eastl::list<ChallengeRuntime::IFlushedStateNotifier *,eastl::fixed_node_pool<12,16,4,0,1,eastl::allocator> >::~list (compiler-generated)
// 0x83780258: eastl::map<unsigned __int64,ChallengeRuntime::tLuaAttribAccessors,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,64,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x83780308: eastl::map<unsigned __int64,ChallengeRuntime::tActivityStateBlockHeader *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,256,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x83780398: eastl::map<unsigned __int64,ChallengeRuntime::cMessageHandler *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,512,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x837803A0: eastl::map<unsigned __int64,ChallengeRuntime::cState *,eastl::less<unsigned __int64>,eastl::fixed_node_pool<32,512,8,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x83780C50: eastl::fixed_list<ChallengeRuntime::IFlushedStateNotifier *,16,1,eastl::allocator>::~fixed_list (compiler-generated)
// 0x83780C58: eastl::fixed_map<unsigned __int64,ChallengeRuntime::tLuaAttribAccessors,64,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x83780EC8: eastl::fixed_map<unsigned __int64,ChallengeRuntime::tActivityStateBlockHeader *,256,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x83780F68: eastl::fixed_map<unsigned __int64,ChallengeRuntime::cMessageHandler *,512,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x83780F70: eastl::fixed_map<unsigned __int64,ChallengeRuntime::cState *,512,1,eastl::less<unsigned __int64>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x837830F8: eastl::map<ChallengeRuntime::cState *,eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator>,eastl::less<ChallengeRuntime::cState *>,eastl::fixed_node_pool<104,16,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x83783530: eastl::map<unsigned int,eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator>,eastl::less<unsigned int>,eastl::fixed_node_pool<168,32,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x83783648: eastl::fixed_map<ChallengeRuntime::cState *,eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator>,16,1,eastl::less<ChallengeRuntime::cState *>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x83783C50: eastl::fixed_map<unsigned int,eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator>,32,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x83784628: eastl::pair<unsigned int const ,eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator> >::pair(const eastl::pair<unsigned int const ,eastl::fixed_vector<ChallengeRuntime::cActivity *,32,1,eastl::allocator> > &) (compiler-generated)
// 0x83784698: eastl::pair<ChallengeRuntime::cState * const,eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator> >::pair(const eastl::pair<ChallengeRuntime::cState * const,eastl::fixed_vector<ChallengeRuntime::cMessageHandler *,16,1,eastl::allocator> > &) (compiler-generated)
// The unit's other compiler output: the scalar and vector deleting destructors of the challenge
// runtime classes (xcore::CompressionBase and RefPackCompression, cState, cActivity, cMessageHandler,
// cLuaMessageDeliveryInfo, cLuaAttributes, cLuaPostOffice, the activity state and Lua state managers,
// the runtime interfaces and two rbtree_node instances) and the atexit destructors of
// kLuaStateManagerVerbose, kLuaStateManagerTraceLuaIndex, kLuaStateManagerPrintGlobalsOnPanic,
// kActivityVerbose and kHandlerVerbosityLevel.
