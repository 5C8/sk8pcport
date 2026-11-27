// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game presentation library's bulk-build unit (gamepresentation_lib.obj): constants the PDB
/// gives no source line, and the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module gamepresentation_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in gamepresentation_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/presentation/skater/skaterpresentity.cpp"
#include "sk8/code/presentation/skater/skaterpresentation.cpp"
#include "sk8/code/presentation/challenge/challengepresentation.cpp"
#include "sk8/code/presentation/world/worldpresentation.cpp"
#include "sk8/code/presentation/world/worldpresentity.cpp"
#include "sk8/code/presentation/ribbon/ribbonpresentation.cpp"
#include "sk8/code/presentation/ribbon/ribbonpresentity.cpp"
#include "sk8/code/presentation/ribbon/ribbontypes.cpp"
#include "sk8/code/presentation/cac/cacpresentity.cpp"
#include "sk8/code/presentation/cac/cacpresentation.cpp"
#include "sk8/code/presentation/cac/cacringpresentity.cpp"
#include "sk8/code/presentation/cac/morph.cpp"
#include "sk8/code/presentation/unlockable/presunlockablelocationman.cpp"
#include "sk8/code/presentation/unlockable/presunlockablemanager.cpp"
#include "sk8/code/presentation/viewer/viewerpresentation.cpp"   // no code in the final build
#include "sk8/code/presentation/viewer/viewerpresentity.cpp"   // no code in the final build
#include "sk8/code/presentation/transition/transitionpresentation.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: WORLD_MAX_FRAME_DELTA
// and TOLERANCE to sk8/code/presentation/world/worldpresentation.cpp.

// Constants the PDB puts in this unit with no source line. Unreferenced: no code in the binary
// reads their .rdata copies (values checked).

// AverageFetchesPerSkaterPres, AverageSetReplaceSQTNodesPerSkaterPres and
// AverageOtherSQTNodesPerSkaterPres moved to skater/skaterpresentation.cpp (InitAnimation sizes
// the skater anim command system with them; game352).
// key_obstacleofinterest, key_pointofinterest and RIBBON_MAX_FRAME_DELTA moved to
// ribbon/ribbonpresentation.cpp (game351).

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82DEFA78: Sk8::Render::SimpleDraw::LineList::~LineList (compiler-generated)
// 0x82DF1858: Sk8::Render::SkinParams::SkinParams (compiler-generated)
// 0x82DF1C10: Sk8::Render::SimpleDraw::Draw_LineList::~Draw_LineList (compiler-generated)
// 0x82DF1EE8: Sk8::SkaterPresentation::Data::Data (compiler-generated)
// 0x82DF1FD8: Sk8::VisualDirector::VD_BoxInfo::VD_BoxInfo(const Sk8::VisualDirector::VD_BoxInfo &) (compiler-generated)
// 0x82DF2830: Schema::ISchemaDeletedListener::ISchemaDeletedListener (compiler-generated)
// 0x82DF2848: Schema::ISchemaModelsChangingListener::ISchemaModelsChangingListener (compiler-generated)
// 0x82DF2860: Sk8::CACPresentation::PendingUpdates::PendingUpdates (compiler-generated)
// 0x82DF2868: Sk8::CACPresentation::CACData::CACData (compiler-generated)
// 0x82DF2C58: Sk8::ViewerPresentation::DummyEntity::DummyEntity (compiler-generated)
// 0x82DF2D30: Sk8::ViewerPresentation::DummyEntity::~DummyEntity (compiler-generated)
// 0x82DF2DE8: PreviewMarqueeAssetsLoaded::~PreviewMarqueeAssetsLoaded (compiler-generated)
// 0x82DF2E00: Sk8::ViewerPresentation::PendingUpdates::PendingUpdates (compiler-generated)
// 0x82DF43B0: Sk8::CACPresentation::PendingUpdates::PendingUpdates(const Sk8::CACPresentation::PendingUpdates &) (compiler-generated)
// 0x82DF4480: pegasus::tAABB::tAABB(const pegasus::tAABB &) (compiler-generated)
// 0x82DF44A0: Sk8::ViewerPresentation::PendingUpdates::PendingUpdates(const Sk8::ViewerPresentation::PendingUpdates &) (compiler-generated)
// 0x82DF52D0: Sk8::CACPresentation::PendingUpdates::operator=(const Sk8::CACPresentation::PendingUpdates &) (compiler-generated)
// 0x82DF53A0: pegasus::tAABB::operator=(const pegasus::tAABB &) (compiler-generated)
// 0x82DF53C0: eastl::fixed_vector_allocator<4,16,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,16,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x82DF53E0: Sk8::ViewerPresentation::PendingUpdates::operator=(const Sk8::ViewerPresentation::PendingUpdates &) (compiler-generated)
// 0x82DF8CD0: Sk8::SkaterPresentation::DataPostBlend::DataPostBlend (compiler-generated)
// 0x82DF8CE0: Sk8::SkaterPresentation::DataPostBlend::~DataPostBlend (compiler-generated)
// 0x82DFA038: Sk8::VisualDirector::VD_RaceGate::VD_RaceGate(const Sk8::VisualDirector::VD_RaceGate &) (compiler-generated)
// 0x82DFA0D8: Sk8::VisualDirector::VD_Gate::VD_Gate(const Sk8::VisualDirector::VD_Gate &) (compiler-generated)
// 0x82DFB300: Sk8::tUnlockablesReplayData::tUnlockablesReplayData (compiler-generated)
// 0x82DFB310: Sk8::ViewerPresentation::ViewerAnim::ViewerAnim (compiler-generated)
// 0x82DFB380: Sk8::ViewerPresentation::ViewerAnim::~ViewerAnim (compiler-generated)
// 0x82DFF970: eastl::array<eastl::intrusive_ptr<Sk8::SkaterPresEntity>,7>::array (compiler-generated)
// 0x82E00F70: Sk8::VisualDirector::VD_RaceGatesInfo::VD_RaceGatesInfo(const Sk8::VisualDirector::VD_RaceGatesInfo &) (compiler-generated)
// 0x82E011B0: Sk8::VisualDirector::VD_SpotGatesInfo::VD_SpotGatesInfo(const Sk8::VisualDirector::VD_SpotGatesInfo &) (compiler-generated)
// 0x82E01998: Sk8::BlendVertexBuffers_t::BlendVertexBuffers_t (compiler-generated)
// 0x82E019D8: Sk8::BlendVertexBuffers_t::~BlendVertexBuffers_t (compiler-generated)
// 0x82E02068: eastl::map<assman::cAssetID,Sk8::SimplePresEntity *,eastl::less<assman::cAssetID>,eastl::allocator>::~map (compiler-generated)
// 0x82E03E08: eastl::pair<eastl::basic_string<char,eastl::allocator> const ,unsigned __int64>::~pair (compiler-generated)
// 0x82E04A00: eastl::hash_map<__int64,Schema::CharacterSchema *,eastl::hash<__int64>,eastl::equal_to<__int64>,eastl::allocator,0>::~hash_map (compiler-generated)
// 0x82E05368: xcore::xvector<pegasus::tAABB,37,0>::xvector (compiler-generated)
// 0x82E05620: eastl::fixed_vector<Sk8::cRibbonArrow *,16,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82E060C8: Sk8::BlendJob_t::BlendJob_t (compiler-generated)
// 0x82E06110: Sk8::BlendJob_t::~BlendJob_t (compiler-generated)
// 0x82E088A0: eastl::rbtree_node<eastl::pair<eastl::basic_string<char,eastl::allocator> const ,unsigned __int64> >::~rbtree_node (compiler-generated)
// 0x82E2C4C8: Sk8::BlendVertexBuffers_t::BlendVertexBuffers_t(const Sk8::BlendVertexBuffers_t &) (compiler-generated)
// 0x82E2D4C0: Sk8::BlendVertexBuffers_t::operator=(const Sk8::BlendVertexBuffers_t &) (compiler-generated)
// 0x82E2D548: eastl::hash_node<eastl::pair<pegasus::tInstance * const,eastl::vector<Sk8::BlendJob_t,eastl::allocator> >,0>::~hash_node (compiler-generated)
// 0x82E30B70: Sk8::BlendJob_t::BlendJob_t(const Sk8::BlendJob_t &) (compiler-generated)
// 0x82E30CC0: Sk8::BlendJob_t::operator=(const Sk8::BlendJob_t &) (compiler-generated)
// 0x82E37FD8: xcore::xmap<Util::PooledString,Schema::tComponent *,38,0,eastl::less<Util::PooledString> >::~xmap (compiler-generated)
