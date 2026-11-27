// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::ExtrasCmdTranslator: the "FEExtras" Apt command translator, which gives the extras menu screen the
/// number of items and their texts from the extras back-end state.

#include "extrascmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/extras/bestate_extras.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the extras menu state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *ExtrasCmdTranslator::psMethod_GetNumOptions;
AptNativeFunction *ExtrasCmdTranslator::psMethod_GetOptionText;

// 0x837DE878
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void ExtrasCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumOptions);
    APT_REGISTER_METHOD(GetOptionText);
}

// 0x837DE900
/**
  \brief The number of items of the extras menu.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *ExtrasCmdTranslator::sMethod_GetNumOptions(AptValue *pThis, int nParams)
{
    const BackEndState_Extras *options = static_cast<const BackEndState_Extras *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_ExtrasMenu));
    int numOptions = options->GetNumOptions();
    return AptValueFactory::CreateInteger(numOptions);
}

// 0x837DE948
/**
  \brief The text of one item of the extras menu.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the item index.
  \return         The text as a string.
*/
AptValue *ExtrasCmdTranslator::sMethod_GetOptionText(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    const BackEndState_Extras *options = static_cast<const BackEndState_Extras *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_ExtrasMenu));
    const char *pOption = options->GetOptionText(index);
    return AptValueFactory::CreateString(pOption);
}

} // namespace FE
} // namespace Sk8
