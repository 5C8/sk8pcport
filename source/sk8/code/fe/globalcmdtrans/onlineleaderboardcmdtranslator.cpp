// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::OnlineLeaderboardCmdTranslator: the "OnlineLeaderboard" Apt command translator, which lets the
/// leaderboard screen read the Sidekick back-end state's LeaderboardManager (type, mode, entries, local user).

#include "onlineleaderboardcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/online/common/leaderboardmanager.h"
#include "scaffold/util/singletonholder.h"

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the Sidekick state and its leaderboard).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetType;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetMode;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetIsReady;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetNumEntries;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetEntry;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetLocalUserEntry;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_SetDirty;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_SetReady;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_IsLocalUserInList;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetIsFirstTimeSinceDataUpdate;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetMyScoreStartingIndex;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetSpotName;
AptNativeFunction *OnlineLeaderboardCmdTranslator::psMethod_GetIsOTSFromCareer;

// 0x837C8B80
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void OnlineLeaderboardCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetType);
    APT_REGISTER_METHOD(GetMode);
    APT_REGISTER_METHOD(GetIsReady);
    APT_REGISTER_METHOD(GetNumEntries);
    APT_REGISTER_METHOD(GetEntry);
    APT_REGISTER_METHOD(GetLocalUserEntry);
    APT_REGISTER_METHOD(SetDirty);
    APT_REGISTER_METHOD(SetReady);
    APT_REGISTER_METHOD(IsLocalUserInList);
    APT_REGISTER_METHOD(GetIsFirstTimeSinceDataUpdate);
    APT_REGISTER_METHOD(GetMyScoreStartingIndex);
    APT_REGISTER_METHOD(GetSpotName);
    APT_REGISTER_METHOD(GetIsOTSFromCareer);
}

// Every method below reads the leaderboard of the Sidekick back-end state, which must exist while the
// leaderboard screen is up.

// 0x837C8E48
/**
  \brief The leaderboard type being viewed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The eLeaderboardType as an integer.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetType(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 50
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    eLeaderboardType type = leadman->GetType();
    return AptValueFactory::CreateInteger(type);
}

// 0x837C8ED0
/**
  \brief The leaderboard filter (mode) being viewed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The eLeaderboardFilter as an integer.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetMode(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 62
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    eLeaderboardFilter mode = leadman->GetMode();
    return AptValueFactory::CreateInteger(mode);
}

// 0x837C8F58
/**
  \brief Whether the leaderboard data has arrived.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The ready flag as a boolean.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetIsReady(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 75
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    bool flag = leadman->GetIsReady();
    return AptValueFactory::CreateBoolean(flag);
}

// 0x837C8FE0
/**
  \brief Number of entries in the leaderboard.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetNumEntries(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 87
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    int numEntries = leadman->GetNumEntries();
    return AptValueFactory::CreateInteger(numEntries);
}

// 0x837C9068
/**
  \brief One leaderboard entry.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the entry index.
  \return         An object with rank, skatername, score, comment and ppg.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetEntry(AptValue *pThis, int nParams)
{
    unsigned int index = GetIntParam(0);
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 101
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    const sLeaderboardEntry entry = leadman->GetEntry(index);
    AptValue *pReturn = NULL;
    pReturn = AptExtObject::CreateNewAptObject(5);
    AddReturnParam(pReturn, "rank", entry.mRankString.c_str());
    AddReturnParam(pReturn, "skatername", entry.mSkaterName.c_str());
    AddReturnParam(pReturn, "score", entry.mScoreString.c_str());
    AddReturnParam(pReturn, "comment", entry.mComment.c_str());
    AddReturnParam(pReturn, "ppg", entry.mPPG.c_str());
    return pReturn;
}

// 0x837C91A8
/**
  \brief The local user's own leaderboard stats.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with rank, skatername, score, comment and ppg.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetLocalUserEntry(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 121
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    const sLeaderboardEntry entry = leadman->GetLocalUserStats();
    AptValue *pReturn = NULL;
    pReturn = AptExtObject::CreateNewAptObject(5);
    AddReturnParam(pReturn, "rank", entry.mRankString.c_str());
    AddReturnParam(pReturn, "skatername", entry.mSkaterName.c_str());
    AddReturnParam(pReturn, "score", entry.mScoreString.c_str());
    AddReturnParam(pReturn, "comment", entry.mComment.c_str());
    AddReturnParam(pReturn, "ppg", entry.mPPG.c_str());
    return pReturn;
}

// 0x837C92D8
/**
  \brief Marks the leaderboard data stale (not ready, and no longer the first look since the last update).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_SetDirty(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 142
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    leadman->SetIsReady(false);
    leadman->SetIsFirstTime(false);
    return AptValueFactory::CreateUndefined();
}

// 0x837C9368
/**
  \brief Marks the leaderboard data ready.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_SetReady(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 155
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    leadman->SetIsReady(true);
    return AptValueFactory::CreateUndefined();
}

// 0x837C93E8
/**
  \brief Whether the local user's entry is among the visible rows.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the first visible row, param 1 the number of visible rows.
  \return         The answer as a boolean.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_IsLocalUserInList(AptValue *pThis, int nParams)
{
    int firstRowIndex = GetIntParam(0);
    int maxRowsVisible = GetIntParam(1);
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 169
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    return AptValueFactory::CreateBoolean(leadman->IsLocalUserInList(firstRowIndex, maxRowsVisible));
}

// 0x837C9488
/**
  \brief Whether this is the first look at the leaderboard since its data was updated.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetIsFirstTimeSinceDataUpdate(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 179
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    return AptValueFactory::CreateBoolean(leadman->GetIsFirstTime());
}

// 0x837C9508
/**
  \brief Index of the first row to show so that the local user's score is in view.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetMyScoreStartingIndex(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 189
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    int index = leadman->GetMyScoreStartingIndex();
    return AptValueFactory::CreateInteger(index);
}

// 0x837C9590
/**
  \brief Name of the spot the (Own the Spot) leaderboard is for.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetSpotName(AptValue *pThis, int nParams)
{
    eastl::basic_string<char, eastl::allocator> spotName;
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 201
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    leadman->GetSpotName(spotName);
    return AptValueFactory::CreateString(spotName.c_str());
}

// 0x837C9648
/**
  \brief Whether the Own the Spot leaderboard was opened from the career.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
AptValue *OnlineLeaderboardCmdTranslator::sMethod_GetIsOTSFromCareer(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be->GetBackEndState(eSk8HUDState_Sidekick));
#line 212
    XCORE_ASSERT(be_sk);
    LeaderboardManager *leadman = &be_sk->GetLeaderboardManager();
    return AptValueFactory::CreateBoolean(leadman->GetOTSFromCareer());
}

} // namespace FE
} // namespace Sk8
