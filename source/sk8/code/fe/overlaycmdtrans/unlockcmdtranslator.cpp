// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::UnlockCmdTranslator: Apt command translator of the unlock overlays (hero/anti-hero percentages before the
/// unlock, coverage path and moment, input lock).

#include "unlockcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_unlock.h"
#include "be/bestates/common/bestate_unlockcoverage.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *UnlockCmdTranslator::psMethod_PopState;
AptNativeFunction *UnlockCmdTranslator::psMethod_GetCoveragePath;
AptNativeFunction *UnlockCmdTranslator::psMethod_GetCoverageMomentIndex;
AptNativeFunction *UnlockCmdTranslator::psMethod_LockInput;
AptNativeFunction *UnlockCmdTranslator::psMethod_GetOldHeroPercentage;
AptNativeFunction *UnlockCmdTranslator::psMethod_GetOldAntiHeroPercentage;

// 0x837F3680
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void UnlockCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(PopState);
    APT_REGISTER_METHOD(GetCoveragePath);
    APT_REGISTER_METHOD(GetCoverageMomentIndex);
    APT_REGISTER_METHOD(LockInput);
    APT_REGISTER_METHOD(GetOldHeroPercentage);
    APT_REGISTER_METHOD(GetOldAntiHeroPercentage);
}

// 0x837F37D8
/**
  \brief Closes the overlay (pops the HUD state).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *UnlockCmdTranslator::sMethod_PopState(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    be.PopHUDState();

    return AptValueFactory::CreateUndefined();
}

// 0x837F3810
/**
  \brief The coverage path (magazine) of the unlock.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The eMapProgCategory as an integer.
*/
AptValue *UnlockCmdTranslator::sMethod_GetCoveragePath(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    const Sk8::BackEndState_UnlockCoverage *be_unlock = static_cast<const Sk8::BackEndState_UnlockCoverage *>(be.GetBackEndState(eSk8HUDState_UnlockCoverageOverlay));


    return AptValueFactory::CreateInteger(be_unlock->GetPath());
}

// 0x837F3858
/**
  \brief The coverage moment of the unlock.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *UnlockCmdTranslator::sMethod_GetCoverageMomentIndex(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    const Sk8::BackEndState_UnlockCoverage *be_unlock = static_cast<const Sk8::BackEndState_UnlockCoverage *>(be.GetBackEndState(eSk8HUDState_UnlockCoverageOverlay));

    return AptValueFactory::CreateInteger(be_unlock->GetMomentIndex());
}

// 0x837F38A0
/**
  \brief Locks or unlocks the overlay input.
  \param pThis    Unused.
  \param nParams  One: lock (parameter 0).
  \return         Undefined.
*/
AptValue *UnlockCmdTranslator::sMethod_LockInput(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    Sk8::BackEndState_Unlock *be_unlock = static_cast<Sk8::BackEndState_Unlock *>(be.GetBackEndState(eSk8HUDState_UnlockOverlay));

    bool lock = GetBoolParam(0);
    be_unlock->LockInput(lock);
    return AptValueFactory::CreateUndefined();
}

// 0x837F38F8
/**
  \brief The hero points percentage before the unlock.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The percentage as an integer.
*/
AptValue *UnlockCmdTranslator::sMethod_GetOldHeroPercentage(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    const Sk8::BackEndState_Unlock *be_unlock = static_cast<const Sk8::BackEndState_Unlock *>(be.GetBackEndState(eSk8HUDState_UnlockOverlay));

    return AptValueFactory::CreateInteger(be_unlock->GetOldHeroPointsPercentage());
}

// 0x837F3940
/**
  \brief The anti-hero points percentage before the unlock.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The percentage as an integer.
*/
AptValue *UnlockCmdTranslator::sMethod_GetOldAntiHeroPercentage(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    const Sk8::BackEndState_Unlock *be_unlock = static_cast<const Sk8::BackEndState_Unlock *>(be.GetBackEndState(eSk8HUDState_UnlockOverlay));

    return AptValueFactory::CreateInteger(be_unlock->GetOldAntiHeroPointsPercentage());
}

} // namespace FE
} // namespace Sk8
