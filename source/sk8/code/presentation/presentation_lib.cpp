// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The presentation library's bulk-build unit (presentation_lib.obj): the list of the
/// compiler-generated functions the PDB attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module presentation_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in presentation_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/presentation/Presentation.cpp"
#include "sk8/code/presentation/PresentationObjects.cpp"
#include "sk8/code/presentation/presentationhelper.cpp"
#include "sk8/code/presentation/PresentationEntity.cpp"
#include "sk8/code/presentation/RenderPresentation.cpp"
#include "sk8/code/presentation/lightrig/lightrigpresentation.cpp"
#include "sk8/code/presentation/postfx/postfxpresentation.cpp"
#include "sk8/code/presentation/simplepresentity.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// (0x82E516B8: the PDB name is too long for the attribute lookup; EASTL 1.05 vector_map declares no
// destructor, so it is the implicit one, like 0x82E516D8.)
// 0x82E48170: Sk8::GamePresentationBroadcaster::~GamePresentationBroadcaster (compiler-generated)
// 0x82E487D0: Sk8::AudioPresentation::SkaterData::SkaterData (compiler-generated)
// 0x82E488C8: Sk8::tVehicleStateOut::tVehicleStateOut(const Sk8::tVehicleStateOut &) (compiler-generated)
// 0x82E48948: Sk8::AudioPresentation::SkaterData::operator=(const Sk8::AudioPresentation::SkaterData &) (compiler-generated)
// 0x82E497C8: Sk8::PostfxPresentation::GeneralPostFX_t::GeneralPostFX_t (compiler-generated)
// 0x82E497D0: Sk8::PostfxPresentation::PostFEPostFX_t::PostFEPostFX_t (compiler-generated)
// 0x82E497D8: Sk8::PostfxPresentation::GeneralPostFX_t::operator=(const Sk8::PostfxPresentation::GeneralPostFX_t &) (compiler-generated)
// 0x82E49800: Sk8::PostfxPresentation::PostFEPostFX_t::operator=(const Sk8::PostfxPresentation::PostFEPostFX_t &) (compiler-generated)
// 0x82E49810: Sk8::NisFX_t::NisFX_t (compiler-generated)
// 0x82E49818: Sk8::NisFX_t::operator=(const Sk8::NisFX_t &) (compiler-generated)
// 0x82E498D8: Sk8::Render::PostFX_Params::PostFX_Params (compiler-generated)
// 0x82E4A0F0: DataSystem::IProvideable::IProvideable (compiler-generated)
// 0x82E4A108: DataSystem::IRestoreable::IRestoreable (compiler-generated)
// 0x82E4A1F0: Sk8::AudioPresentation::~AudioPresentation (compiler-generated)
// 0x82E4A268: Sk8::SimPresentation::~SimPresentation (compiler-generated)
// 0x82E4D568: Sk8::PostfxPresentation::ICEPostFX_t::ICEPostFX_t (compiler-generated)
// 0x82E4D570: Sk8::PostfxPresentation::ICEPostFX_t::operator=(const Sk8::PostfxPresentation::ICEPostFX_t &) (compiler-generated)
// 0x82E516B0: Sk8::Flow::StateMessage_TeleportToPosition::~StateMessage_TeleportToPosition (compiler-generated)
// 0x82E516B8: eastl::vector_map<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *>,eastl::less<eastl::pair<Util::FastString<36>,int> >,eastl::allocator,eastl::vector<eastl::pair<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,Anim::AnimCmd::FetchSys *>,Anim::HierarchyData const *> >,eastl::allocator> >::~vector_map (compiler-generated)
// 0x82E516D8: eastl::vector_map<eastl::pair<Util::FastString<36>,int>,Anim::PlaybackData *,eastl::less<eastl::pair<Util::FastString<36>,int> >,eastl::allocator,eastl::vector<eastl::pair<eastl::pair<Util::FastString<36>,int>,Anim::PlaybackData *>,eastl::allocator> >::~vector_map (compiler-generated)
// 0x82E516F8: eastl::vector_map<unsigned __int64,ROPA::Effect *,eastl::less<unsigned __int64>,eastl::allocator,eastl::vector<eastl::pair<unsigned __int64,ROPA::Effect *>,eastl::allocator> >::~vector_map (compiler-generated)
// 0x82E549F0: Anim::PlaybackDataManager::PlaybackDataManager (compiler-generated)
// 0x82E54A28: Anim::AnimCmd::AnimCommandSystemManager::AnimCommandSystemManager (compiler-generated)
// 0x82E54A60: ROPA::Manager::Manager (compiler-generated)
// 0x82E56228: eastl::queue<pegasus::tInstance *,eastl::deque<pegasus::tInstance *,eastl::allocator,64> >::~queue (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes and the
// atexit destructors of the console variables its sources define.
