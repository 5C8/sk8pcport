// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PlasmaSDK game browser's bulk-build unit (BB_runtime): compiles the game browser sources as
/// one translation unit. Below: the compiler-generated functions the PDB attributes to it.

// The original is
// packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_gamebrowser.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/gamebrowser.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/gamebrowsergame.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/gamebrowsergamelist.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/gamebrowserlobby.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/gamebrowserpinger.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/gamebrowserplayer.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/playnowoptions.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/playnowoptionsfilter.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/playnowoptionspreference.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/playnowoptionsrule.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/playnowoptionsserializer.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/playnowoptionsthreshold.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/gamebrowser/upnp.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x832C7F20: Fesl::GameBrowser::GameBrowser (compiler-generated)
// 0x832C7F68: Fesl::HeapLinkedList<Fesl::GameBrowserGameImpl>::HeapLinkedList (compiler-generated)
// 0x832C80E8: Fesl::GameBrowserImpl::GamePool::~GamePool (compiler-generated)
// 0x832C8758: Fesl::TheaterGetGameDataResult::~TheaterGetGameDataResult (compiler-generated)
// 0x832C87B8: Fesl::TheaterGameDetailsResult::~TheaterGameDetailsResult (compiler-generated)
// 0x832C8818: Fesl::TheaterPlayerDataResult::~TheaterPlayerDataResult (compiler-generated)
// 0x832C88A8: plasma_eastl::fixed_string<char,512,1>::~fixed_string (compiler-generated)
// 0x832C9238: Fesl::ConstStringMapAttributeMap::~ConstStringMapAttributeMap (compiler-generated)
// 0x832C9270: plasma_eastl::vector_map<char const *,char const *,plasma_eastl::less<plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,char const *>,plasma_eastl::allocator> >::~vector_map (compiler-generated)
// 0x832C93A8: Fesl::GameBrowserGame::GameBrowserGame (compiler-generated)
// 0x832C9B28: Fesl::GameBrowserGameList::GameBrowserGameList (compiler-generated)
// 0x832C9C78: Fesl::GameBrowserLobby::GameBrowserLobby (compiler-generated)
// 0x832CA020: Fesl::GameBrowserPingSite::GameBrowserPingSite (compiler-generated)
// 0x832CA258: Fesl::GameBrowserPlayer::GameBrowserPlayer (compiler-generated)
// 0x832CA5F0: Fesl::PlayNowThresholdPairListImpl::~PlayNowThresholdPairListImpl (compiler-generated)
// 0x832CB188: Fesl::PlayNowRuleImpl::~PlayNowRuleImpl (compiler-generated)
// 0x832CB1C8: plasma_eastl::vector_set<char const *,Fesl::CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> >::~vector_set (compiler-generated)
// 0x832CB520: Fesl::PlayNowIntegerPreferenceImpl::~PlayNowIntegerPreferenceImpl (compiler-generated)
// 0x832CB980: plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,64,1>,8,1>::~fixed_vector (compiler-generated)
// 0x832CBC58: Fesl::PlayNowThresholdPairImpl::~PlayNowThresholdPairImpl (compiler-generated)
// 0x832CEEE8: Fesl::HeapLinkedListItemRef<Fesl::GameBrowserGameImpl>::HeapLinkedListItemRef (compiler-generated)
// 0x832CEF30: Fesl::HeapLinkedListItemStatic<Fesl::GameBrowserGameImpl>::HeapLinkedListItemStatic (compiler-generated)
// 0x832CF058: Fesl::HeapLinkedListItem<Fesl::GameBrowserGameImpl>::HeapLinkedListItem (compiler-generated)
// 0x832CF700: Fesl::GameBrowserGameImpl::operator=(const Fesl::GameBrowserGameImpl &) (compiler-generated)
// 0x832CFA10: Fesl::GameBrowserImpl::LookupGameTransaction::LookupGameTransaction (compiler-generated)
// 0x832CFA58: Fesl::GameBrowserImpl::LookupGameTransaction::operator=(const Fesl::GameBrowserImpl::LookupGameTransaction &) (compiler-generated)
// 0x832CFB18: Fesl::GameBrowserGame::operator=(const Fesl::GameBrowserGame &) (compiler-generated)
// 0x832CFB48: Fesl::ConstStringMapAttributeMap::operator=(const Fesl::ConstStringMapAttributeMap &) (compiler-generated)
// 0x832CFB98: Fesl::StringMapAttributeMapBase::operator=(const Fesl::StringMapAttributeMapBase &) (compiler-generated)
// 0x832CFBF8: Fesl::AttributeMap::operator=(const Fesl::AttributeMap &) (compiler-generated)
// 0x832CFC38: Fesl::Encodable::operator=(const Fesl::Encodable &) (compiler-generated)
// 0x832D4A10: plasma_eastl::fixed_vector_allocator<1,512,1,0,1>::fixed_vector_allocator(const plasma_eastl::fixed_vector_allocator<1,512,1,0,1> &) (compiler-generated)
// 0x832D4A60: Fesl::PlayNowThresholdPairImpl::PlayNowThresholdPairImpl(const Fesl::PlayNowThresholdPairImpl &) (compiler-generated)
// 0x832D4B20: Fesl::PlayNowThresholdPair::PlayNowThresholdPair(const Fesl::PlayNowThresholdPair &) (compiler-generated)
// 0x832DA2C0: Fesl::PlayNowThresholdPairImpl::operator=(const Fesl::PlayNowThresholdPairImpl &) (compiler-generated)
// 0x832DA4B0: Fesl::PlayNowThresholdPair::operator=(const Fesl::PlayNowThresholdPair &) (compiler-generated)
