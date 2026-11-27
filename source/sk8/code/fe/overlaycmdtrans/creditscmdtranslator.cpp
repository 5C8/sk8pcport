// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CreditsCmdTranslator: Apt command translator of the credits screen (scroll settings and the credit
/// lines from the credits manager, movie restart).

#include "creditscmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/extras/bestate_credits.h"
#include "fe/fe_creditsman.h"
#include "Localizer/localizer.hpp"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *CreditsCmdTranslator::psMethod_GotoPrevious;
AptNativeFunction *CreditsCmdTranslator::psMethod_GetSettings;
AptNativeFunction *CreditsCmdTranslator::psMethod_GetLine;
AptNativeFunction *CreditsCmdTranslator::psMethod_RestartMovie;

// 0x837F1BA8
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void CreditsCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GotoPrevious);
    APT_REGISTER_METHOD(GetSettings);
    APT_REGISTER_METHOD(GetLine);
    APT_REGISTER_METHOD(RestartMovie);

}

// 0x837F1C98
/**
  \brief Leaves the credits: pops the HUD state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *CreditsCmdTranslator::sMethod_GotoPrevious(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();
    return AptValueFactory::CreateUndefined();
}

// 0x837F1CC8
/**
  \brief The credits scroll settings: entry count, start and end points and the three scroll speeds.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with NumberOfCredits, StartX, StartY, EndX, EndY, SpeedSlow, SpeedNormal and SpeedFast.
*/
#line 38
AptValue *CreditsCmdTranslator::sMethod_GetSettings(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Credits *credits = static_cast<Sk8::BackEndState_Credits *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Credits));
    cCreditsManager *creditsMan = credits->GetCreditsManager();


    int *kPoints = creditsMan->GetPoints();
    float *kSpeeds = creditsMan->GetSpeeds();
    int kNumOfCredits = creditsMan->GetNumberOfCreditEntries();

    XCORE_PRINT("FE", "%d , %d , %d , %d\n", kPoints[0], kPoints[1], kPoints[2], kPoints[3]);
    XCORE_PRINT("FE", "%f , %f , %f \n", kSpeeds[0], kSpeeds[1], kSpeeds[2]);


    AptValue *pReturn = AptExtObject::CreateNewAptObject(8);


    AddReturnParam(pReturn, "NumberOfCredits", kNumOfCredits);
    AddReturnParam(pReturn, "StartX", kPoints[0]);
    AddReturnParam(pReturn, "StartY", kPoints[1]);
    AddReturnParam(pReturn, "EndX", kPoints[2]);
    AddReturnParam(pReturn, "EndY", kPoints[3]);
    AddReturnParam(pReturn, "SpeedSlow", kSpeeds[0]);
    AddReturnParam(pReturn, "SpeedNormal", kSpeeds[1]);
    AddReturnParam(pReturn, "SpeedFast", kSpeeds[2]);











    return pReturn;

}

// 0x837F1ED0
/**
  \brief One credits line: font, size, spacing, line offset, text and its displayed length.
  \param pThis    Unused.
  \param nParams  One: the line index (parameter 0).
  \return         An object with Font, FontSize, LineSpacing, LineToShow, Text and Length.
*/
#line 78
AptValue *CreditsCmdTranslator::sMethod_GetLine(AptValue *pThis, int nParams)
{

    int lineIndex = GetIntParam(0);

    XCORE_PRINT("FE", "Getting line %d\n", lineIndex);

    Sk8::BackEndState_Credits *credits = static_cast<Sk8::BackEndState_Credits *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Credits));
    cCreditsManager *creditsMan = credits->GetCreditsManager();

    tCreditEntry *entry = creditsMan->GetEntry(lineIndex);
    // A leading '~' is a marker only; drop it before the text is shown.
    if (entry->m_strText[0] == '~')
    {
        entry->m_strText.erase(0, 1);
    }


    AptValue *pReturn = AptExtObject::CreateNewAptObject(5);


    AddReturnParam(pReturn, "Font", &entry->m_strFont);
    AddReturnParam(pReturn, "FontSize", entry->m_nFontSize);
    AddReturnParam(pReturn, "LineSpacing", entry->m_fLineSpacing);
    AddReturnParam(pReturn, "LineToShow", entry->m_nLineOffset);
    AddReturnParam(pReturn, "Text", &entry->m_strText);

    // Text starting with '#' is shown as it is; anything else is a string ID to localize.
    if (entry->m_strText.at(0) == '#')
    {
        int stringLen = rw::core::stdc::StringLength(entry->m_strText.c_str()) + 1;
        AddReturnParam(pReturn, "Length", stringLen);
    }
    else
    {
        char packedString[512];
        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(entry->m_strText.c_str());
        EA::Localizer::LocalizerManager::GetPackedString(packedString, sizeof(packedString), hash, true);


        int packedLength = rw::core::stdc::StringLength(packedString);


        AddReturnParam(pReturn, "Length", packedLength);
    }


    return pReturn;
}

// 0x837F20A8
/**
  \brief Restarts the credits movie.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *CreditsCmdTranslator::sMethod_RestartMovie(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_Credits *credits = static_cast<Sk8::BackEndState_Credits *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_Credits));
    credits->PlayMovie();
    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
