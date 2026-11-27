// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI library's bulk-build unit (ai_lib.obj): the compiler-generated functions the PDB
/// attributes to it.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module ai_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in ai_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/ai/perception.cpp"
#include "sk8/code/ai/pathcontroller.cpp"
#include "sk8/code/ai/aipaths/aipathbranch.cpp"
#include "sk8/code/ai/aipaths/aipatheditor.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/aipathnode.cpp"
#include "sk8/code/ai/aipaths/aipathpreprocessor.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/aipathrecording.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/aipathstatistics.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/aipath.cpp"
#include "sk8/code/ai/aipaths/aipathalias.cpp"
#include "sk8/code/ai/aipaths/aipathid.cpp"
#include "sk8/code/ai/aipaths/aipathfilter.cpp"
#include "sk8/code/ai/aipaths/aipathmanager.cpp"
#include "sk8/code/ai/aipaths/aipathxmlreader.cpp"
#include "sk8/code/ai/aipaths/compressedtypes.cpp"
#include "sk8/code/ai/aipaths/debugmenus/aipathbrowsingmenu.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/debugmenus/aipatheditmenu.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/debugmenus/aipathfiltermenu.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/debugmenus/aipathloadmenu.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/debugmenus/aipathmainmenu.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/extendednodedata.cpp"
#include "sk8/code/ai/aipaths/interpolatednode.cpp"
#include "sk8/code/ai/aipaths/debugmenus/aipathoptionsmenu.cpp"
#include "sk8/code/ai/aipaths/debugmenus/aipathrecordingmenu.cpp"   // no code in the final build
#include "sk8/code/ai/aipaths/debugmenus/aipathskatermenu.cpp"
#include "sk8/code/ai/aipaths/debugmenus/aipathtestmenu.cpp"
#include "sk8/code/ai/aipaths/debugmenus/aipathtestscenariosmenu.cpp"
#include "sk8/code/ai/skater/AIController.cpp"
#include "sk8/code/ai/skater/aiprocess.cpp"
#include "sk8/code/ai/skater/behavior.cpp"
#include "sk8/code/ai/skater/SkaterProfile.cpp"
#include "sk8/code/ai/skater/tests/MatchPatternTestScenario.cpp"   // no code in the final build
#include "sk8/code/ai/skater/tests/RaceTestScenario.cpp"   // no code in the final build
#include "sk8/code/ai/skater/asset/skaterasset.cpp"
#include "sk8/code/ai/skater/asset/skaterassetmanager.cpp"
#include "sk8/code/ai/skater/avoidance/navigablewidthratios.cpp"
#include "sk8/code/ai/skater/avoidance/obstacle.cpp"
#include "sk8/code/ai/skater/avoidance/obstacleavoider.cpp"
#include "sk8/code/ai/skater/avoidance/testobstaclemanager.cpp"   // no code in the final build
#include "sk8/code/ai/skater/AISkaterManager.cpp"
#include "sk8/code/ai/skater/behaviors/custombehavior.cpp"
#include "sk8/code/ai/skater/behaviors/FollowPathBehavior.cpp"
#include "sk8/code/ai/skater/behaviors/WanderBehavior.cpp"
#include "sk8/code/ai/skater/behaviors/RaceBehavior.cpp"
#include "sk8/code/ai/skater/moves/FollowPathMove.cpp"
#include "sk8/code/ai/skater/moves/StopMove.cpp"
#include "sk8/code/ai/skater/moves/teleportmove.cpp"
#include "sk8/code/ai/skater/output/data/aiout.cpp"
#include "sk8/code/ai/skater/pathfollowing/influence.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x827EE6A8: cAssetActivationManager::cArenaLoadedCallback::~cArenaLoadedCallback (compiler-generated)
// 0x827EE6C0: cAssetActivationManager::cArenaUnloadedCallback::~cArenaUnloadedCallback (compiler-generated)
// 0x827EE6D8: cAssetActivationManager::cRegArenaCallback::~cRegArenaCallback (compiler-generated)
// 0x827EE6F0: cAssetActivationManager::cDRegArenaCallback::~cDRegArenaCallback (compiler-generated)
// 0x827F2040: pegasus::tAABB::tAABB (compiler-generated)
// 0x827F2D38: AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>::AABBoxTemplate(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &) (compiler-generated)
// 0x827F4530: renderengine::RGBA32::operator=(const renderengine::RGBA32 &) (compiler-generated)
// 0x827F4540: renderengine::RGBA32::RGBA32(const renderengine::RGBA32 &) (compiler-generated)
// 0x827F5200: Sk8::AIPath::IFilter::IFilter (compiler-generated)
// 0x827F5400: Sk8::AI::Behavior::~Behavior (compiler-generated)
// 0x827F5450: Sk8::AI::TestScenario::~TestScenario (compiler-generated)
// 0x827F5948: Sk8::XmlParser::~XmlParser (compiler-generated)
// 0x827F60D8: rw::core::xml::ICallback::ICallback (compiler-generated)
// 0x827F7128: cNullMenuItem::~cNullMenuItem (compiler-generated)
// 0x827F7130: cSpaceMenuItem::~cSpaceMenuItem (compiler-generated)
// 0x827F7138: cSubMenuItem::~cSubMenuItem (compiler-generated)
// 0x827F7140: cCommandMenuItem::~cCommandMenuItem (compiler-generated)
// 0x827F7148: cDynamicEnumMenuItem::~cDynamicEnumMenuItem (compiler-generated)
// 0x827F7150: cBoolMenuItem::~cBoolMenuItem (compiler-generated)
// 0x827F7158: cIntMenuItem::~cIntMenuItem (compiler-generated)
// 0x827F7170: cEnumMenuItem::~cEnumMenuItem (compiler-generated)
// 0x827F7178: cTextMenuItem::~cTextMenuItem (compiler-generated)
// 0x827F7BE0: Sk8::AI::Move::~Move (compiler-generated)
// 0x827F9658: Sk8::AI::TestObstacle::TestObstacle(const Sk8::AI::TestObstacle &) (compiler-generated)
// 0x827FAA18: Sk8::AI::CustomBehavior::~CustomBehavior (compiler-generated)
// 0x827FAA90: Sk8::AI::WanderBehavior::~WanderBehavior (compiler-generated)
// 0x827FABF0: Sk8::AI::FollowPathMove::~FollowPathMove (compiler-generated)
// 0x827FB180: Sk8::AI::TeleportMove::~TeleportMove (compiler-generated)
// 0x827FB540: Sk8::AI::MatchPatternTestScenario::~MatchPatternTestScenario (compiler-generated)
// 0x827FCC40: Sk8::AIPath::Branch::Branch(const Sk8::AIPath::Branch &) (compiler-generated)
// 0x827FD7F0: eastl::pair<Sk8::AIPath::AIPathID const ,Sk8::AIPath::AIPathAlias *>::pair(const eastl::pair<Sk8::AIPath::AIPathID const ,Sk8::AIPath::AIPathAlias *> &) (compiler-generated)
// 0x827FDF08: Sk8::Physics::tTrajectory::operator=(const Sk8::Physics::tTrajectory &) (compiler-generated)
// 0x827FDFA8: xcore::tRGBA::tRGBA(const xcore::tRGBA &) (compiler-generated)
// 0x827FDFB8: xcore::tRGBA::operator=(const xcore::tRGBA &) (compiler-generated)
// 0x827FEF60: rw::BaseResourceDescriptors<5>::~BaseResourceDescriptors (compiler-generated)
// 0x827FEF68: rw::ResourceDescriptor::~ResourceDescriptor (compiler-generated)
// 0x828038A0: Sk8::AIPath::XmlReader::~XmlReader (compiler-generated)
// 0x828038B8: Sk8::AIPath::AIPathData::AIPathData (compiler-generated)
// 0x828044A8: Sk8::XmlParser::XmlParser (compiler-generated)
// 0x828052B0: Sk8::AI::SkaterProfile::~SkaterProfile (compiler-generated)
// 0x82807AA0: Sk8::AI::TestObstacleManager::TestObstacleManager(const Sk8::AI::TestObstacleManager &) (compiler-generated)
// 0x82808C58: Sk8::AI::StopMove::~StopMove (compiler-generated)
// 0x8280C5D8: rw::core::arena::Arena::~Arena (compiler-generated)
// 0x8280C5E0: cAssetActivationManager::tActiveRequest::~tActiveRequest (compiler-generated)
// 0x82819E08: Sk8::AI::FollowPathBehavior::~FollowPathBehavior (compiler-generated)
// 0x82819F78: Sk8::AI::RaceBehavior::~RaceBehavior (compiler-generated)
// 0x8281A0C8: Sk8::AI::RaceTestScenario::~RaceTestScenario (compiler-generated)
// 0x8281B720: eastl::array<cAssetActivationManager::tActiveRequest,8>::~array (compiler-generated)
// 0x82820AF8: eastl::fixed_vector<Sk8::AI::Move *,5,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82824720: Sk8::AIPath::BranchGroup::BranchGroup(const Sk8::AIPath::BranchGroup &) (compiler-generated)
// 0x82830C80: eastl::hash_map<assman::cAssetID,unsigned int,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,eastl::fixed_hashtable_allocator<513,24,1024,8,0,1,eastl::allocator>,0>::~hash_map (compiler-generated)
// 0x82832698: eastl::fixed_hash_map<assman::cAssetID,unsigned int,1024,512,1,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator>::~fixed_hash_map (compiler-generated)
// 0x82834FB8: xcore::xfixed_hash_map<Sk8::AIPath::AIPathID,Sk8::AIPath::AIPathAlias *,1,1,512,4,1,Sk8::AIPath::AIPathID_hash,eastl::equal_to<Sk8::AIPath::AIPathID>,0>::xfixed_hash_map (compiler-generated)
