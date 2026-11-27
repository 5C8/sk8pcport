// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TOSCmdTranslator: the "tos" Apt command translator, which lets the online terms of service screen read
/// the text from the TOS back-end state's TOSManager a range of words at a time, and close the screen.

#include "toscmdtranslator.h"

#include "aptvaluefactory.h"
#include "AptValue/aptinteger.h"
#include "be/be.h"
#include "be/be_online.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/online/bestate_tos.h"
#include "fe/online/common/tosmanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/util/singletonholder.h"

// The #line directives put each print on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the TOS state and its TOSManager).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *TOSCmdTranslator::psMethod_GetIsReady;
AptNativeFunction *TOSCmdTranslator::psMethod_GetWordRange;
AptNativeFunction *TOSCmdTranslator::psMethod_GetNumWords;
AptNativeFunction *TOSCmdTranslator::psMethod_GetTOSstate;
AptNativeFunction *TOSCmdTranslator::psMethod_SetTOSclosed;
AptNativeFunction *TOSCmdTranslator::psMethod_GetHeaderText;

// 0x837C86A0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void TOSCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetIsReady);
    APT_REGISTER_METHOD(GetWordRange);
    APT_REGISTER_METHOD(GetNumWords);
    APT_REGISTER_METHOD(GetTOSstate);
    APT_REGISTER_METHOD(SetTOSclosed);
    APT_REGISTER_METHOD(GetHeaderText);
}

// 0x837C87F8
/**
  \brief Whether the terms of service text is loaded (the TOS state has its TOSManager).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The answer as a boolean.
*/
AptValue *TOSCmdTranslator::sMethod_GetIsReady(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(be->GetBackEndState(eSk8HUDState_TermsOfService));
    TOSManager *tosman = be_tos->GetTOSMan();
    if (tosman != NULL)
    {
        return AptValueFactory::CreateBoolean(true);
    }
    return AptValueFactory::CreateBoolean(false);
}

// 0x837C8860
/**
  \brief A range of words of the terms of service text (the screen pages through the text this way).
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the first word, param 1 the number of words.
  \return         An object with numWords and word0 .. word<n-1>.
*/
AptValue *TOSCmdTranslator::sMethod_GetWordRange(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(be->GetBackEndState(eSk8HUDState_TermsOfService));
    TOSManager *tosman = be_tos->GetTOSMan();
    unsigned int startingword = GetIntParam(0);
    unsigned int numwords = GetIntParam(1);
    eastl::vector<eastl::basic_string<char, eastl::allocator>, eastl::allocator> myWords = tosman->GetWordRange(startingword, numwords);
    AptValue *pReturn = NULL;
    pReturn = AptExtObject::CreateNewAptObject(myWords.size() + 1);
    AddReturnParam(pReturn, "numWords", (int)myWords.size());
    if (myWords.empty())
    {
        return pReturn;
    }
    char buff[8];
    for (int i = 0; i < (int)myWords.size(); ++i)
    {
        rw::core::stdc::Snprintf(buff, sizeof(buff), "word%d", i);
        AddReturnParam(pReturn, buff, myWords[i].c_str());
    }
    return pReturn;
}

// 0x837C89B8
/**
  \brief Number of words in the terms of service text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an AptInteger.
*/
AptValue *TOSCmdTranslator::sMethod_GetNumWords(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(be->GetBackEndState(eSk8HUDState_TermsOfService));
    TOSManager *tosman = be_tos->GetTOSMan();
    int numEntries = tosman->GetNumWords();
#line 107
    XCORE_PRINT("FE", "[ TOS ]: %d entries\n", numEntries);
    return AptInteger::Create(numEntries);
}

// 0x837C8A58
/**
  \brief The online back end's terms of service state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The BE::eTOS_states value as an AptInteger.
*/
AptValue *TOSCmdTranslator::sMethod_GetTOSstate(AptValue *pThis, int nParams)
{
    BE::OnlineBackEnd *onlineBackEnd = static_cast<BE::OnlineBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_ONLINE));
    BE::eTOS_states tosState = onlineBackEnd->GetTOSState();
#line 123
    XCORE_PRINT("FE", "[ TOS ]: TOS state is: %d\n", tosState);
    return AptInteger::Create(tosState);
}

// 0x837C8AE0
/**
  \brief The terms of service screen closed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *TOSCmdTranslator::sMethod_SetTOSclosed(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(be->GetBackEndState(eSk8HUDState_TermsOfService));
    be_tos->SetTOSClosed();
    return AptValueFactory::CreateUndefined();
}

// 0x837C8B28
/**
  \brief The header text of the terms of service.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The text as a string.
*/
AptValue *TOSCmdTranslator::sMethod_GetHeaderText(AptValue *pThis, int nParams)
{
    StateManagerBackEnd *be = &TheStateManagerBackEnd::Instance();
    BackEndState_TOS *be_tos = static_cast<BackEndState_TOS *>(be->GetBackEndState(eSk8HUDState_TermsOfService));
    TOSManager *tosman = be_tos->GetTOSMan();
    return AptValueFactory::CreateString(tosman->GetHeaderText());
}

} // namespace FE
} // namespace Sk8
