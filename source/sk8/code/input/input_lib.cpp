// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The input library's bulk-build unit (input_lib.obj): the list of the compiler-generated functions
/// the PDB attributes to the unit (its data definitions are in gameinputman.cpp).

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module input_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in input_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/input/vibration.cpp"
#include "sk8/code/input/gameinputman.cpp"
#include "sk8/code/input/Recognizer.cpp"
#include "sk8/code/input/inputman.cpp"
#include "sk8/code/input/tapdetector.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated), so they have no source; the classes no longer declare them.
// 0x82A7B6A0: Sk8::Input::GameInputBroadcaster::~GameInputBroadcaster (compiler-generated)
// 0x82A7C128: cVarRef::cVarRef(const cVarRef &) (compiler-generated)
// 0x82A7DF30: Recognizer::PatternNode::PatternNode(const PatternNode &) (compiler-generated)
// 0x82A7E1F0: Recognizer::PatternNode::operator= (compiler-generated)
// 0x82A7F718: cVarBoolRef::cVarBoolRef(const cVarBoolRef &) (compiler-generated)
// 0x82A7F790: Recognizer::Matcher::DebugDrawInfo::DebugDrawInfo (compiler-generated)
// 0x82A81268: Sk8::PlayerInputData::PlayerInputData (compiler-generated)
// 0x82A813D0: Sk8::ValueSyncTokenArray<bool>::~ValueSyncTokenArray (compiler-generated)
// 0x82A81CE0: eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> >::~ring_buffer (compiler-generated)
// 0x82A83620, 0x82A83720, 0x82A83C70: xcore::xvector<T,46,1>::xvector for T = Recognizer::Matcher *, Recognizer::KnownPatterns *, rw::math::vpu::Vector2 (compiler-generated)
// 0x82A83640, 0x82A83740, 0x82A83948: xcore::xvector<T,46,1>::~xvector for the same three (compiler-generated)
// 0x82A836F0: eastl::fixed_vector<Sk8::Input::GameInputManager::PlayerInput *,7,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A83980: eastl::fixed_vector<Recognizer::PatternNode,80,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82A84140, 0x82A84258: eastl::array<xcore::xvector<T,46,1>,2>::array for T = Recognizer::Matcher *, Recognizer::KnownPatterns * (compiler-generated)
// 0x82A84168, 0x82A84280: eastl::array<xcore::xvector<T,46,1>,2>::~array for the same two (compiler-generated)
// 0x82A84308: eastl::ring_buffer<rw::math::vpu::Vector2,xcore::xvector<rw::math::vpu::Vector2,46,1> >::~ring_buffer (compiler-generated)
// 0x82A85978: xcore::xring_buffer<rw::math::vpu::Vector2,46,1>::~xring_buffer (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of cInput, cVarRef,
// cVarVector2Ref, Vibration, GameInputBroadcaster, InputSK8, ValueSyncTokenArray<bool>,
// GameInputSK8, ring_buffer<Vector2,vector<Vector2> >, KnownPatterns, Matcher, Pattern and
// GameInputManager::PlayerInput, and the atexit destructors of 43 statics, the console variables
// the unit defines (0x84324810..0x84324D90).
