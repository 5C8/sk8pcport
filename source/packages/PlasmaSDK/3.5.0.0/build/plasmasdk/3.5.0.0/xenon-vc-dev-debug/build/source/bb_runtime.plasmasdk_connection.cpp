// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.PlasmaSDK_connection: the PlasmaSDK FESL connection sources (the connection, its data and lists,
/// the connection state machine, the shared, Windows and Xbox 360 connection states) compiled as one
/// translation unit.

// The original is packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_connection.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/connection/connection.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connection/connectiondata.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connection/connectionfsm.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connection/connectionlists.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connection/connectionstates.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connection/winconnectionstates.cpp"
#if defined(EA_PLATFORM_XENON)
#include "packages/PlasmaSDK/3.5.0.0/source/connection/xb360connection.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/connection/xb360connectionstates.cpp"
#elif defined(EA_PLATFORM_WINDOWS)
#include "packages/PlasmaSDK/3.5.0.0/source/connection/winconnection.cpp"
#else
#error "PlasmaSDK connection: no platform connection"
#endif

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x832A6AE8: Fesl::Connection::Connection (compiler-generated)
// 0x832A6D00: Fesl::ConnectionParameters::operator=(const Fesl::ConnectionParameters &) (compiler-generated)
// 0x832A6EF0: Fesl::CreateAccountCountryListImpl::CreateAccountCountryListImpl (compiler-generated)
// 0x832A6FB8: Fesl::CreateAccountSuggestedNameListImpl::CreateAccountSuggestedNameListImpl (compiler-generated)
// 0x832A7080: Fesl::SubAccountListImpl::SubAccountListImpl (compiler-generated)
// 0x832A71A0: Fesl::CreateAccountCountryList::CreateAccountCountryList (compiler-generated)
// 0x832A72B8: Fesl::CreateAccountSuggestedNameList::CreateAccountSuggestedNameList (compiler-generated)
// 0x832A73D0: Fesl::SubAccountList::SubAccountList (compiler-generated)
// 0x832A7490: Fesl::CreateAccountCountryListImpl::~CreateAccountCountryListImpl (compiler-generated)
// 0x832A74F0: Fesl::CreateAccountSuggestedNameListImpl::~CreateAccountSuggestedNameListImpl (compiler-generated)
// 0x832A7550: Fesl::SubAccountListImpl::~SubAccountListImpl (compiler-generated)
// 0x832A7638: plasma_eastl::fixed_hash_map<int,plasma_eastl::fixed_string<char,64,1>,64,65,1,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,0>::~fixed_hash_map (compiler-generated)
// 0x832A7660: plasma_eastl::hash_map<int,plasma_eastl::fixed_string<char,64,1>,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::fixed_hashtable_allocator<66,92,64,4,0,1>,0>::~hash_map (compiler-generated)
// 0x832A82C8: Fesl::ConnectionStates::ConnState::~ConnState (compiler-generated)
// 0x832A8348: Fesl::ConnectionStates::ConnectToFesl::~ConnectToFesl (compiler-generated)
// 0x832A83F8: Fesl::ConnectionStates::PromptLogin::~PromptLogin (compiler-generated)
// 0x832A86E0: Fesl::ConnectionStates::PromptLoginSubAccountParams::~PromptLoginSubAccountParams (compiler-generated)
// 0x832A8B50: Fesl::ConnectionStates::PromptSuggestedAccountNamesParams::~PromptSuggestedAccountNamesParams (compiler-generated)
// 0x832A8D00: Fesl::ConnectionStates::PromptCreateAccountParams::~PromptCreateAccountParams (compiler-generated)
// 0x832A8FC8: Fesl::ConnectionStates::PromptSuggestedSubAccountNamesParams::~PromptSuggestedSubAccountNamesParams (compiler-generated)
// 0x832A9138: Fesl::ConnectionStates::MakeAuxiliaryConnections::~MakeAuxiliaryConnections (compiler-generated)
// 0x832A9278: Fesl::ConnectionStates::ConnectToSubsystems::~ConnectToSubsystems (compiler-generated)
// 0x832A9358: Fesl::ConnectionStates::Idle::~Idle (compiler-generated)
// 0x832A93D8: Fesl::ConnectionStates::NonAuthIdle::~NonAuthIdle (compiler-generated)
// 0x832A9488: Fesl::ConnectionStates::DisconnectFromFesl::~DisconnectFromFesl (compiler-generated)
// 0x832A9658: Fesl::ConnectionStates::Init::~Init (compiler-generated)
// 0x832A9728: Fesl::ConnectionStates::Preconnect::~Preconnect (compiler-generated)
// 0x832A97F8: Fesl::ConnectionStates::PreconnectLAN::~PreconnectLAN (compiler-generated)
// 0x832A98C8: Fesl::ConnectionStates::ConnectToLAN::~ConnectToLAN (compiler-generated)
// 0x832A9A40: Fesl::ConnectionStates::Xb360State::~Xb360State (compiler-generated)
// 0x832A9AC0: Fesl::ConnectionStates::Xb360DirtyConnect::~Xb360DirtyConnect (compiler-generated)
// 0x832A9B90: Fesl::ConnectionStates::Xb360DirtyConnectLAN::~Xb360DirtyConnectLAN (compiler-generated)
// 0x832A9C80: Fesl::ConnectionStates::Xb360ShowSigninUI::~Xb360ShowSigninUI (compiler-generated)
// 0x832A9D50: Fesl::ConnectionStates::Xb360Login::~Xb360Login (compiler-generated)
// 0x832A9E58: Fesl::ConnectionStates::Xb360Idle::~Xb360Idle (compiler-generated)
// 0x832A9F58: Fesl::ConnectionStates::Xb360PromptCreateUser::~Xb360PromptCreateUser (compiler-generated)
// 0x832AC238: plasma_eastl::fixed_vector<Fesl::ConnectionListener *,8,1>::~fixed_vector (compiler-generated)
// 0x832AC2D8: plasma_eastl::pair<int const ,plasma_eastl::fixed_string<char,64,1> >::~pair (compiler-generated)
// 0x832B1B58: plasma_eastl::hash_node<plasma_eastl::pair<int const ,plasma_eastl::fixed_string<char,64,1> >,0>::~hash_node (compiler-generated)
