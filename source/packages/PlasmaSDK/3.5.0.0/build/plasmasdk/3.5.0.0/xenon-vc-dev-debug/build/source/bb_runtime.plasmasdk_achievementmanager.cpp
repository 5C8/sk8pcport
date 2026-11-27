// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BB_runtime.PlasmaSDK_achievementmanager: the PlasmaSDK achievement manager sources (awards,
/// award groups, levels, lists, the manager) compiled as one translation unit.

// The original is
// packages\plasmasdk\3.5.0.0\build\plasmasdk\3.5.0.0\xenon-vc-dev-debug\build\source\bb_runtime.plasmasdk_achievementmanager.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "packages/PlasmaSDK/3.5.0.0/source/achievementmanager/achievementaward.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/achievementmanager/achievementawardgroup.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/achievementmanager/achievementlevel.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/achievementmanager/achievementlist.cpp"
#include "packages/PlasmaSDK/3.5.0.0/source/achievementmanager/achievementmanager.cpp"

// AwardHistoryListImpl::mCompareFunc (0x84491548) and LevelHistoryListImpl::mCompareFunc (0x8449154C)
// are defined in achievementlist.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x832F1AA0: Fesl::AchievementAward::AchievementAward (compiler-generated)
// 0x832F1AE0: Fesl::AwardHistoryListImpl::AwardHistoryListImpl (compiler-generated)
// 0x832F1BD8: Fesl::AwardHistoryList::AwardHistoryList (compiler-generated)
// 0x832F1E68: Fesl::AwardHistoryEvent::~AwardHistoryEvent (compiler-generated)
// 0x832F1EA0: Fesl::GetAchievementHistoriesItem::~GetAchievementHistoriesItem (compiler-generated)
// 0x832F2070: Fesl::SetAchievementItem::~SetAchievementItem (compiler-generated)
// 0x832F2098: Fesl::GetOwnerAchievementsItem::~GetOwnerAchievementsItem (compiler-generated)
// 0x832F21E0: Fesl::AchievementAwardGroup::AchievementAwardGroup (compiler-generated)
// 0x832F2548: Fesl::GetAchievementHistoriesByGroupItem::~GetAchievementHistoriesByGroupItem (compiler-generated)
// 0x832F2700: Fesl::AchievementLevelSequence::AchievementLevelSequence (compiler-generated)
// 0x832F2740: Fesl::LevelHistoryListImpl::LevelHistoryListImpl (compiler-generated)
// 0x832F2838: Fesl::LevelHistoryList::LevelHistoryList (compiler-generated)
// 0x832F2960: Fesl::LevelHistoryEvent::~LevelHistoryEvent (compiler-generated)
// 0x832F2A68: Fesl::AchievementAwardList::AchievementAwardList (compiler-generated)
// 0x832F2AA8: plasma_eastl::list<Fesl::AchievementAwardImpl,plasma_eastl::allocator>::~list (compiler-generated)
// 0x832F3170: plasma_eastl::vector_map<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::less<plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator> >::~vector_map (compiler-generated)
// 0x832F3198: plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::basic_string<char,plasma_eastl::allocator> >::~pair (compiler-generated)
// 0x832F36E0: Fesl::AchievementManager::AchievementManager (compiler-generated)
// 0x832F3728: Fesl::AchievementAwardGroupListImpl::AchievementAwardGroupListImpl (compiler-generated)
// 0x832F3798: Fesl::AchievementLevelSequenceListImpl::AchievementLevelSequenceListImpl (compiler-generated)
// 0x832F3808: Fesl::AchievementAwardGroupList::AchievementAwardGroupList (compiler-generated)
// 0x832F3848: Fesl::AchievementLevelSequenceList::AchievementLevelSequenceList (compiler-generated)
// 0x832F3900: Fesl::Xb360AchievementGrantRequestManager::~Xb360AchievementGrantRequestManager (compiler-generated)
// 0x832F3B38: Fesl::GetAchievementGroupDefinitionsItem::~GetAchievementGroupDefinitionsItem (compiler-generated)
// 0x832F3C58: Fesl::GetAchievementDefinitionsByGroupItem::~GetAchievementDefinitionsByGroupItem (compiler-generated)
// 0x832F3C80: Fesl::GetAchievementDefinitionsItem::~GetAchievementDefinitionsItem (compiler-generated)
// 0x832F3D10: Fesl::GetOwnerAchievementsByGroupItem::~GetOwnerAchievementsByGroupItem (compiler-generated)
// 0x832F40F0: plasma_eastl::fixed_map<Fesl::AchievementAwardImpl *,int,50,1,plasma_eastl::less<Fesl::AchievementAwardImpl *> >::~fixed_map (compiler-generated)
// 0x832F4118: plasma_eastl::map<Fesl::AchievementAwardImpl *,int,plasma_eastl::less<Fesl::AchievementAwardImpl *>,plasma_eastl::fixed_node_pool<24,50,4,0,1> >::~map (compiler-generated)
// 0x832F4188: Fesl::AwardErrorMapImpl::AwardErrorMapImpl (compiler-generated)
// 0x832F41D8: Fesl::AwardErrorMap::AwardErrorMap (compiler-generated)
// 0x832F4250: Fesl::UnsetAchievementItem::~UnsetAchievementItem (compiler-generated)
// 0x832F44A8: Fesl::AchievementStatusChangeResultItem::~AchievementStatusChangeResultItem (compiler-generated)
// 0x832F44D8: Fesl::SequenceErrorMapImpl::SequenceErrorMapImpl (compiler-generated)
// 0x832F4528: Fesl::SequenceErrorMap::SequenceErrorMap (compiler-generated)
// 0x832F4568: Fesl::AwardErrorMapImpl::operator=(const Fesl::AwardErrorMapImpl &) (compiler-generated)
// 0x832F45B8: Fesl::AwardErrorMap::operator=(const Fesl::AwardErrorMap &) (compiler-generated)
// 0x832F4A50: plasma_eastl::fixed_vector<Fesl::AchievementManagerListener *,8,1>::~fixed_vector (compiler-generated)
// 0x832F87B8: Fesl::AchievementAwardImpl::AchievementAwardImpl(const Fesl::AchievementAwardImpl &) (compiler-generated)
// 0x832F8968: Fesl::AchievementAwardImpl::operator=(const Fesl::AchievementAwardImpl &) (compiler-generated)
// 0x832F8AC0: Fesl::AchievementAwardGroupImpl::AchievementAwardGroupImpl(const Fesl::AchievementAwardGroupImpl &) (compiler-generated)
// 0x832F8B98: Fesl::AchievementAwardGroupImpl::operator=(const Fesl::AchievementAwardGroupImpl &) (compiler-generated)
// 0x832F8C40: Fesl::AchievementLevelSequenceImpl::AchievementLevelSequenceImpl(const Fesl::AchievementLevelSequenceImpl &) (compiler-generated)
// 0x832F8E38: Fesl::AchievementLevelSequenceImpl::operator=(const Fesl::AchievementLevelSequenceImpl &) (compiler-generated)
// 0x832F8FC8: Fesl::AwardHistoryEvent::AwardHistoryEvent(const Fesl::AwardHistoryEvent &) (compiler-generated)
// 0x832F9158: Fesl::AwardHistoryEvent::operator=(const Fesl::AwardHistoryEvent &) (compiler-generated)
// 0x832F9298: Fesl::LevelHistoryEvent::LevelHistoryEvent(const Fesl::LevelHistoryEvent &) (compiler-generated)
// 0x832F9418: Fesl::LevelHistoryEvent::operator=(const Fesl::LevelHistoryEvent &) (compiler-generated)
// 0x832F9548: Fesl::AchievementAward::AchievementAward(const Fesl::AchievementAward &) (compiler-generated)
// 0x832F9588: Fesl::AwardHistoryListImpl::AwardHistoryListImpl(const Fesl::AwardHistoryListImpl &) (compiler-generated)
// 0x832F95E8: Fesl::AchievementAward::operator=(const Fesl::AchievementAward &) (compiler-generated)
// 0x832F9618: Fesl::AwardHistoryListImpl::operator=(const Fesl::AwardHistoryListImpl &) (compiler-generated)
// 0x832F9668: Fesl::AchievementAwardGroup::AchievementAwardGroup(const Fesl::AchievementAwardGroup &) (compiler-generated)
// 0x832F96A8: Fesl::AchievementAwardListImpl::AchievementAwardListImpl(const Fesl::AchievementAwardListImpl &) (compiler-generated)
// 0x832F9708: Fesl::AchievementAwardGroup::operator=(const Fesl::AchievementAwardGroup &) (compiler-generated)
// 0x832F9738: Fesl::AchievementAwardListImpl::operator=(const Fesl::AchievementAwardListImpl &) (compiler-generated)
// 0x832F9788: Fesl::AchievementLevelSequence::AchievementLevelSequence(const Fesl::AchievementLevelSequence &) (compiler-generated)
// 0x832F97C8: Fesl::LevelHistoryListImpl::LevelHistoryListImpl(const Fesl::LevelHistoryListImpl &) (compiler-generated)
// 0x832F9828: Fesl::AchievementLevelSequence::operator=(const Fesl::AchievementLevelSequence &) (compiler-generated)
// 0x832F9858: Fesl::LevelHistoryListImpl::operator=(const Fesl::LevelHistoryListImpl &) (compiler-generated)
// 0x832F98A8: Fesl::AwardHistoryList::AwardHistoryList(const Fesl::AwardHistoryList &) (compiler-generated)
// 0x832F98E8: Fesl::AwardHistoryList::operator=(const Fesl::AwardHistoryList &) (compiler-generated)
// 0x832F9918: Fesl::AchievementAwardList::AchievementAwardList(const Fesl::AchievementAwardList &) (compiler-generated)
// 0x832F9958: Fesl::AchievementAwardList::operator=(const Fesl::AchievementAwardList &) (compiler-generated)
// 0x832F9988: Fesl::LevelHistoryList::LevelHistoryList(const Fesl::LevelHistoryList &) (compiler-generated)
// 0x832F99C8: Fesl::LevelHistoryList::operator=(const Fesl::LevelHistoryList &) (compiler-generated)
// 0x832FDFC0: plasma_eastl::ListNode<Fesl::AwardHistoryEvent>::~ListNode (compiler-generated)
