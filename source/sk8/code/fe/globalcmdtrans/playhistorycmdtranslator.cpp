// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::PlayHistoryCmdTranslator: the "FEPlayHistory" Apt command translator, which gives the Sidekick play
/// history screen the Sidekick state's play history list (ready and shown flags, entry count, entries).

#include "playhistorycmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "fe/online/common/playhistorymanager.h"

// The #line directives put each function on its PDB lines, so the asserts pass the binary's __LINE__.

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the Sidekick state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *PlayHistoryCmdTranslator::psMethod_GetIsReady;
AptNativeFunction *PlayHistoryCmdTranslator::psMethod_GetIsShown;
AptNativeFunction *PlayHistoryCmdTranslator::psMethod_GetNumEntries;
AptNativeFunction *PlayHistoryCmdTranslator::psMethod_GetEntry;
AptNativeFunction *PlayHistoryCmdTranslator::psMethod_SetShown;

// 0x837C96C8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void PlayHistoryCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetIsReady);
    APT_REGISTER_METHOD(GetIsShown);
    APT_REGISTER_METHOD(GetNumEntries);
    APT_REGISTER_METHOD(GetEntry);
    APT_REGISTER_METHOD(SetShown);
}

// 0x837C97F0
/**
  \brief Whether the play history has been received.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The ready flag as a boolean.
*/
#line 32
AptValue *PlayHistoryCmdTranslator::sMethod_GetIsReady(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    PlayHistoryManager *historyman = be_sk->GetPlayHistoryManager();

    bool flag = historyman->GetIsReady();

    return AptValueFactory::CreateBoolean(flag);
}

// 0x837C9878
/**
  \brief Whether the play history has been shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The shown flag as a boolean.
*/
#line 45
AptValue *PlayHistoryCmdTranslator::sMethod_GetIsShown(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    PlayHistoryManager *historyman = be_sk->GetPlayHistoryManager();
    bool flag = historyman->GetIsShown();

    return AptValueFactory::CreateBoolean(flag);
}

// 0x837C9900
/**
  \brief The number of play history entries.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The entry count as an integer.
*/
#line 57
AptValue *PlayHistoryCmdTranslator::sMethod_GetNumEntries(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    PlayHistoryManager *historyman = be_sk->GetPlayHistoryManager();

    int numEntries = historyman->GetNumEntries();

    return AptValueFactory::CreateInteger(numEntries);
}

// 0x837C9988
/**
  \brief One play history entry.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the entry index.
  \return         An object with the entry's eventName, challengeType, locationString, placementString and
                  scoreString.
*/
#line 70
AptValue *PlayHistoryCmdTranslator::sMethod_GetEntry(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);

    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    PlayHistoryManager *historyman = be_sk->GetPlayHistoryManager();

    XCORE_ASSERT(index < historyman->GetNumEntries());

    sPlayHistoryEntry entry = historyman->GetEntry(index);

    AptValue *pReturn = NULL;
    pReturn = CreateNewAptObject(5);
    AddReturnParam(pReturn, "eventName", entry.mEventName.c_str());
    AddReturnParam(pReturn, "challengeType", entry.mChallengeType.c_str());
    AddReturnParam(pReturn, "locationString", entry.mLocation.c_str());
    AddReturnParam(pReturn, "placementString", entry.mPlacement.c_str());
    AddReturnParam(pReturn, "scoreString", entry.mScoreString.c_str());

    return pReturn;
}

// 0x837C9AF8
/**
  \brief Marks the play history as shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 95
AptValue *PlayHistoryCmdTranslator::sMethod_SetShown(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    BackEndState_Sidekick *be_sk = static_cast<BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
    XCORE_ASSERT(be_sk);

    PlayHistoryManager *historyman = be_sk->GetPlayHistoryManager();
    historyman->SetIsShown(true);

    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
