// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AdidasPromotionCmdTranslator: Apt command translator of the adidas promotion overlay (the promotion code
/// won in the Gonz follow or pro challenge, the overlay's title and message lines, whether the code is ready).

#include "adidaspromotioncmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_profile.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/online/bestate_adidaspromotion.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the adidas promotion state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *AdidasPromotionCmdTranslator::psMethod_GetPromotionCode;
AptNativeFunction *AdidasPromotionCmdTranslator::psMethod_GetTitle;
AptNativeFunction *AdidasPromotionCmdTranslator::psMethod_GetMessage;
AptNativeFunction *AdidasPromotionCmdTranslator::psMethod_GetCodeReady;

// 0x837F2FC0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void AdidasPromotionCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetPromotionCode);
    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetMessage);
    APT_REGISTER_METHOD(GetCodeReady);

}

// 0x837F30B0
/**
  \brief The promotion code the player won, chosen by the challenge the overlay was opened from.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The code as a string; undefined for any other challenge.
*/
#line 31
AptValue *AdidasPromotionCmdTranslator::sMethod_GetPromotionCode(AptValue *pThis, int nParams)
{

    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    Sk8::BackEndState_AdidasPromotion *pBEAdidas = static_cast<Sk8::BackEndState_AdidasPromotion *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_AdidasPromotion));
    Sk8::Challenge::eChallengeTypes chalType = pBEAdidas->GetCurrentChallengeType();

    switch (chalType)
    {
    case Sk8::Challenge::eChallengeTypes_Follow:
        {
            const char *code = profileBackEnd->GetGonzAdidasCode();
            XCORE_PRINT("FE", "The promotion code is %s.\n", code);
            return AptValueFactory::CreateString(code);
        }



    case Sk8::Challenge::eChallengeTypes_Pro:
        {
            const char *code = profileBackEnd->GetProAdidasCode();
            XCORE_PRINT("FE", "The promotion code is %s.\n", code);
            return AptValueFactory::CreateString(code);
        }

    default:
        // No code goes with any other challenge.
        return AptValueFactory::CreateUndefined();

    }
}

// 0x837F31D0
/**
  \brief The promotion overlay's title.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The title as a string.
*/
AptValue *AdidasPromotionCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_AdidasPromotion *beAdidas = static_cast<Sk8::BackEndState_AdidasPromotion *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_AdidasPromotion));
    return AptValueFactory::CreateString(beAdidas->GetTitle().c_str());
}

// 0x837F3228
/**
  \brief The promotion overlay's message, one string per line.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of the lines; undefined when the array could not be allocated.
*/
AptValue *AdidasPromotionCmdTranslator::sMethod_GetMessage(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_AdidasPromotion *beAdidas = static_cast<Sk8::BackEndState_AdidasPromotion *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_AdidasPromotion));
    eastl::vector<eastl::string> messages;

    messages.clear();
    beAdidas->GetMessage(messages);

    AptValue **valueArray = NULL;
    AptValue *retval = NULL;

    int size = messages.size();
    valueArray = new (kMemCategory_FE, "Screen-Texts", EA::Allocator::MEM_PERM) AptValue *[size];

    for (int i = 0; i < size; i++)
    {
        valueArray[i] = AptValueFactory::CreateString(messages[i].c_str());
    }

    if (valueArray == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(size, valueArray);
        delete[] valueArray;
    }

    return retval;
}

// 0x837F33A8
/**
  \brief Whether the promotion code has come back from the server.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *AdidasPromotionCmdTranslator::sMethod_GetCodeReady(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_AdidasPromotion *beAdidas = static_cast<Sk8::BackEndState_AdidasPromotion *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_AdidasPromotion));

    return AptValueFactory::CreateBoolean(beAdidas->GetCodeReady());
}

} // namespace FE
} // namespace Sk8
