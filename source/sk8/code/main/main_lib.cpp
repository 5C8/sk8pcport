// (c) Electronic Arts. All Rights Reserved.

/// \file
/// main_lib: the application manager, modules (boot flow, app init, install, debug FE, game, game load), profilers, print channels, pause/loading/splash managers and debug menus compiled as one translation unit.

// The original is sk8\code\main\main_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/main/sk8appman.cpp"
#include "sk8/code/main/skater_attribsys.cpp"
#include "sk8/code/main/modules/debugfe.cpp"
#include "sk8/code/main/modules/installmodule.cpp"
#include "sk8/code/main/modules/appinitmodule.cpp"
#include "sk8/code/main/modules/bootflowmodule.cpp"
#include "sk8/code/main/modules/gamemodule.cpp"
#include "sk8/code/main/modules/gameload.cpp"
#include "sk8/code/main/debugmenus/gamedebugmenu.cpp"
#include "sk8/code/main/debugmenus/aptfedebugmenu.cpp"
#include "sk8/code/main/debugmenus/cacdebugmenu.cpp"
#include "sk8/code/main/bigfileman.cpp"
#include "sk8/code/main/sk8printchannelman.cpp"
#include "sk8/code/main/sk8netprint.cpp"
#include "sk8/code/main/hdcacheman.cpp"
#include "sk8/code/main/splashman.cpp"
#include "sk8/code/main/baseprofiler.cpp"
#include "sk8/code/main/XMLProfiler.cpp"
#include "sk8/code/main/autoprofiler.cpp"
#include "sk8/code/main/InGameProfiler.cpp"
#include "sk8/code/main/debugmenus/livingworldanimviewermenu.cpp"
#include "sk8/code/main/pauseman.cpp"
#include "sk8/code/main/loadingman.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82BE9000: Sk8::Render::SimpleDraw::QuadListTextured::~QuadListTextured (compiler-generated)
// 0x82BEA320: Juice::Scripting::JuiceRails::JuiceRails (compiler-generated)
// 0x82BEA3A8: Juice::Scripting::JuiceEntities::JuiceEntities (compiler-generated)
// 0x82BEA408: Juice::Scripting::JuiceGeometryHoles::JuiceGeometryHoles (compiler-generated)
// 0x82BEA450: Sk8::Sk8AppMan::~Sk8AppMan (compiler-generated)
// 0x82BEA6E0: Sk8::CustomLaunchData::CustomLaunchData (compiler-generated)
// 0x82BEB8C8: Sk8::cDebugFEMenu::PartyPlayInfo::PartyPlayInfo (compiler-generated)
// 0x82BEB910: Sk8::cDebugFEMenu::PartyPlayInfo::~PartyPlayInfo (compiler-generated)
// 0x82BEC0A8: Sk8::InstallModule::~InstallModule (compiler-generated)
// 0x82BEC210: Sk8::AppInitModule::~AppInitModule (compiler-generated)
// 0x82BEC348: Sk8::BootFlowModule::~BootFlowModule (compiler-generated)
// 0x82BEC740: Sk8::GameModule::SyncErrorMenu::~SyncErrorMenu (compiler-generated)
// 0x82BECDB0: Sk8::LooseAssetHelper::tLooseAssetInfo::tLooseAssetInfo (compiler-generated)
// 0x82BECDE8: Sk8::cRibbonAssetsLoaded::~cRibbonAssetsLoaded (compiler-generated)
// 0x82BECE00: Sk8::cRibbonAssetHelper::tRibbonAssetInfo::tRibbonAssetInfo (compiler-generated)
// 0x82BECE38: Sk8::Net::AutoPtr<Sk8::Net::Message_GameRequest>::~AutoPtr (compiler-generated)
// 0x82BEDBD8: Sk8::Render::SimpleDraw::Draw_QuadList::~Draw_QuadList (compiler-generated)
// 0x82BEDBE0: Sk8::Render::SimpleDraw::Draw_QuadListTextured::~Draw_QuadListTextured (compiler-generated)
// 0x82BEDBE8: Profile::Analyzer::Analyzer (compiler-generated)
// 0x82BF0018: Attrib::IGarbageCollector::IGarbageCollector (compiler-generated)
// 0x82BF1530: eastl::fixed_vector_allocator<4,4,4,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<4,4,4,0,1,eastl::allocator> &) (compiler-generated)
// 0x82BF1570: eastl::ListNode<Sk8::Net::Ptr<Sk8::PrintRequest> >::~ListNode (compiler-generated)
// 0x82BF3378: Juice::Scripting::JuiceDebugLines::JuiceDebugLines (compiler-generated)
// 0x82BF3448: Juice::Scripting::JuiceDebugTexts::JuiceDebugTexts (compiler-generated)
// 0x82BF4898: Sk8::PrintRequest::PrintRequest (compiler-generated)
// 0x82BF62B0: Sk8::Internal::GarbageCollector::GarbageCollector (compiler-generated)
// 0x82BF84C0: Sk8::Flow::StateMessage_EnterOnline::~StateMessage_EnterOnline (compiler-generated)
// 0x82BF8528: Sk8::Flow::StateMessage_EnterBootFlow::~StateMessage_EnterBootFlow (compiler-generated)
// 0x82BF8590: Sk8::Flow::StateMessage_EnterMainFE::~StateMessage_EnterMainFE (compiler-generated)
// 0x82BF85F0: Sk8::Flow::StateMessage_EnterGame::~StateMessage_EnterGame (compiler-generated)
// 0x82BF8A10: eastl::list<Sk8::Render::Debug::DebugString *,eastl::allocator>::~list (compiler-generated)
// 0x82BF8E20: Sk8::MenuUtil::tCreateLocationEnumMenuData::~tCreateLocationEnumMenuData (compiler-generated)
// 0x82BFABE8: Sk8::XmlProfiler::~XmlProfiler (compiler-generated)
// 0x82BFDB48: xcore::xvector<Sk8::IAttributeChangedNotifiable *,5,0>::xvector (compiler-generated)
// 0x82BFDBA0: eastl::multimap<unsigned __int64,Sk8::IAttributeChangedNotifiable *,eastl::less<unsigned __int64>,xcore::eastl_allocator<5,0> >::~multimap (compiler-generated)
// 0x82BFDD50: eastl::fixed_vector<enum Sk8::ePauseState,44,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82BFDD78: Sk8::Debug::DebugTextManager::~DebugTextManager (compiler-generated)
// 0x82BFFA38: Sk8::LooseAssetHelper::~LooseAssetHelper (compiler-generated)
// 0x82BFFEB0: Sk8::cRibbonAssetHelper::~cRibbonAssetHelper (compiler-generated)
// 0x82C01430: Sk8::InGameProfiler::ProfileData::~ProfileData (compiler-generated)
// 0x82C01460: Sk8::InGameProfiler::BuildData::~BuildData (compiler-generated)
// 0x82C01AB0: Sk8::Debug::DebugTextManager::DebugTextManager (compiler-generated)
// 0x82C026E0: eastl::pair<Util::PooledString const ,unsigned int>::~pair (compiler-generated)
// 0x82C02CE8: xcore::xmultimap<unsigned __int64,Sk8::IAttributeChangedNotifiable *,5,0,eastl::less<unsigned __int64> >::xmultimap (compiler-generated)
// 0x82C03D60: xcore::xfixed_vector<Sk8::PrintChannelMan::Internal::tChannel *,50,18,0,0>::xfixed_vector (compiler-generated)
// 0x82C03D88: eastl::map<char const *,Sk8::PrintChannelMan::Internal::tChannel *,xcore::string_no_case_less,xcore::eastl_allocator<18,0> >::~map (compiler-generated)
// 0x82C05600: Sk8::InGameProfiler::ProfileData::ProfileData (compiler-generated)
// 0x82C05698: Sk8::InGameProfiler::BuildData::BuildData (compiler-generated)
// 0x82C05C50: Sk8::Debug::Manager::Manager (compiler-generated)
// 0x82C07668: Sk8::AttribSys::Monitor::Monitor (compiler-generated)
// 0x82C076B8: Sk8::AttribSys::Monitor::~Monitor (compiler-generated)
// 0x82C07818: Sk8::Flow::StateMessage_EnterOnlineGame::~StateMessage_EnterOnlineGame (compiler-generated)
// 0x82C091A0: xcore::xmap<char const *,Sk8::PrintChannelMan::Internal::tChannel *,18,0,xcore::string_no_case_less>::xmap (compiler-generated)
// 0x82C093F0: eastl::fixed_list<Sk8::Net::Ptr<Sk8::PrintRequest>,2048,1,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82C0BDC0: Sk8::InGameProfiler::~InGameProfiler (compiler-generated)
// 0x82C17408: Sk8::InGameProfiler::ProfileData::operator=(const Sk8::InGameProfiler::ProfileData &) (compiler-generated)
// 0x82C17508: Sk8::InGameProfiler::BuildData::operator=(const Sk8::InGameProfiler::BuildData &) (compiler-generated)
// 0x82C17EF8: Sk8::InGameProfiler::ProfileData::ProfileData(const Sk8::InGameProfiler::ProfileData &) (compiler-generated)
// 0x82C18010: Sk8::InGameProfiler::BuildData::BuildData(const Sk8::InGameProfiler::BuildData &) (compiler-generated)
