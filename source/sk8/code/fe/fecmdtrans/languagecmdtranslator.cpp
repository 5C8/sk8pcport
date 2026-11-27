// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::LanguageCmdTranslator: the "FELanguage" Apt command translator, which gives the Flash front end the
/// current language, localized and formatted strings and times, and the language reload timeout.

#include "languagecmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_fe.h"
#include "fe/localize/languagemanager.h"

namespace Sk8 {
namespace FE {

int LanguageCmdTranslator::sTimerStart;
LanguageCmdTranslator::eLanguageState LanguageCmdTranslator::sState;
AptNativeFunction *LanguageCmdTranslator::psMethod_SetLanguage;
AptNativeFunction *LanguageCmdTranslator::psMethod_GetLanguage;
AptNativeFunction *LanguageCmdTranslator::psMethod_GetLocaleText;
AptNativeFunction *LanguageCmdTranslator::psMethod_GetLocalizedFormatString;
AptNativeFunction *LanguageCmdTranslator::psMethod_GetLocalizedTime;
AptNativeFunction *LanguageCmdTranslator::psMethod_QueryLanguageResetTimeout;
AptNativeFunction *LanguageCmdTranslator::psMethod_QueryLanguageTimeout;
AptNativeFunction *LanguageCmdTranslator::psMethod_IsNorthAmerica;

// 0x837CC608
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void LanguageCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(SetLanguage);
    APT_REGISTER_METHOD(GetLanguage);
    APT_REGISTER_METHOD(GetLocaleText);
    APT_REGISTER_METHOD(GetLocalizedTime);
    APT_REGISTER_METHOD(GetLocalizedFormatString);
    APT_REGISTER_METHOD(QueryLanguageTimeout);
    APT_REGISTER_METHOD(QueryLanguageResetTimeout);
    APT_REGISTER_METHOD(IsNorthAmerica);
}

// 0x837CC7C8
/**
  \brief Passes the chosen language to the front-end back end.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the language index.
  \return         Undefined.
*/
#line 46
AptValue *LanguageCmdTranslator::sMethod_SetLanguage(AptValue *pThis, int nParams)
{

    int language = GetIntParam(0);

    Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
    feBackEnd->SetLanguage(language);

    XCORE_PRINT("FE", "TODO: Implement LanguageCmdTranslator::SetLanguage once localization is available\n");

    return AptValueFactory::CreateUndefined();
}

// 0x837CC848
/**
  \brief The name of the current language.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The name as a string.
*/
AptValue *LanguageCmdTranslator::sMethod_GetLanguage(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString(LanguageManager::GetCurrentLanguageName());
}

// 0x837CC878
/**
  \brief Looks up a localized string by its label.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the string label.
  \return         The localized text as a string.
*/
AptValue *LanguageCmdTranslator::sMethod_GetLocaleText(AptValue *pThis, int nParams)
{
    eastl::string text = GetStringParam(0);
    unsigned int hash = EA::Localizer::LocalizerManager::StringHash(text.c_str());
    char localizedString[512];
    EA::Localizer::LocalizerManager::GetPackedString(localizedString, sizeof(localizedString), hash, true);
    return AptValueFactory::CreateString(localizedString);
}

// 0x837CC8F0
/**
  \brief Formats a localized string with up to five arguments. Numbers and booleans are formatted as
         localized numbers first; every argument is then passed to the localizer as a string.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the string label, param 1 the argument count, params 2.. the arguments.
  \return         The formatted text as a string.
*/
#line 99
AptValue *LanguageCmdTranslator::sMethod_GetLocalizedFormatString(AptValue *pThis, int nParams)
{
    eastl::string packedString = GetStringParam(0);
    int numParams = GetIntParam(1);

    const char *params[5];
    char tempBuffer[5][64];
    for (int i = 0; i < 5; ++i)
    {
        params[i] = 0;
    }

    XCORE_ASSERT_MSG(numParams >= 0 && numParams <= 5, "# of params must be between 0-5");

    unsigned int bufLength;
    bufLength = 0;

    for (int i = 0; i < numParams; ++i)
    {
        AptValueType valueType = GetParamType(i + 2);
        switch (valueType)
        {
            case AptTypeBool:
                bufLength = EA::Localizer::LocalizerManager::FormatNumber(tempBuffer[i], GetBoolParam(i + 2), false);
                XCORE_ASSERT_MSG(bufLength < 64, "Formatted number is too long.");
                params[i] = tempBuffer[i];
                break;
            case AptTypeInt:
                bufLength = EA::Localizer::LocalizerManager::FormatNumber(tempBuffer[i], GetIntParam(i + 2), false);
                XCORE_ASSERT_MSG(bufLength < 64, "Formatted number is too long.");
                params[i] = tempBuffer[i];
                break;
            case AptTypeFloat:
                bufLength = EA::Localizer::LocalizerManager::FormatNumber(tempBuffer[i], GetFloatParam(i + 2), false, 2);
                XCORE_ASSERT_MSG(bufLength < 64, "Formatted number is too long.");
                params[i] = tempBuffer[i];
                break;
            case AptTypeString: // points into GetStringParam's one shared string: a later string argument replaces it
                params[i] = GetStringParam(i + 2).c_str();
                break;
            default:
                // Undefined and other types have no text.
                XCORE_ASSERT_MSG(false, "Undefined parameter type.");
                break;
        }
    }

    char localizedString[512];
    unsigned int hash;
    hash = EA::Localizer::LocalizerManager::StringHash(packedString.c_str());

    // Every argument is a string (numbers were formatted above). Binary bug, kept: six arguments are
    // passed, the last one, params[5], is read from one past the end of the array (the label's format
    // string decides whether the localizer uses it).

    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(true);
    unsigned int length = EA::Localizer::LocalizerManager::FormatString(localizedString, hash, params[0], params[1], params[2], params[3], params[4], params[5]);
    EA::Localizer::LocalizerManager::TreatArgumentsAsStrings(false);

    XCORE_ASSERT_MSG(length <= 511, "Length of localized cannot exceed 511 characters.");

    AptValue *ret = AptValueFactory::CreateString(localizedString);

    return ret;
}

// 0x837CCC98
/**
  \brief Formats a time in seconds as localized minutes, seconds and hundredths (whole hours are dropped
         from the text).
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the time in seconds.
  \return         The formatted time as a string.
*/
AptValue *LanguageCmdTranslator::sMethod_GetLocalizedTime(AptValue *pThis, int nParams)
{
    float time = GetFloatParam(0);
    if (time < 0.0f)
    {
        time = 0.0f;
    }

    int hours = (int)(time / 3600.0f);
    int minutes = (int)(time / 60.0f - hours * 60);
    int seconds = (int)(time - hours * 60 * 60 - minutes * 60);
    int milliseconds = (int)((time - (int)time) * 100.0f); // hundredths, despite the name

    char localizedTimeStr[16];
    EA::Localizer::LocalizerManager::FormatTime(localizedTimeStr, minutes, seconds, milliseconds, true, EA::Localizer::eTIMER_FORMAT_FLAG_NONE);
    return AptValueFactory::CreateString(localizedTimeStr);
}

// 0x837CCE38
/**
  \brief Restarts the language reload timeout (the next QueryLanguageTimeout starts a new reload).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *LanguageCmdTranslator::sMethod_QueryLanguageResetTimeout(AptValue *pThis, int nParams)
{
    sState = eLanguageState_Init;
    return AptValueFactory::CreateUndefined();
}

// 0x837CCE70
/**
  \brief Steps the language reload timeout: the first call starts it, later calls report whether it ran out.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         True when the language screen should be shown, as a boolean.
*/
AptValue *LanguageCmdTranslator::sMethod_QueryLanguageTimeout(AptValue *pThis, int nParams)
{
    bool showLanguage = false;

    switch (sState)
    {
        case eLanguageState_Init:
            sState = eLanguageState_LoadStart;
            sTimerStart = 0; // the timer source was stubbed out: always 0
            break;
        case eLanguageState_LoadStart:
        {
            // With the tick stubbed to 0 too, elapsedTime is always 0 and the timeout never runs out.
            int tick = 0;
            int elapsedTime = tick - sTimerStart;
            showLanguage = elapsedTime > 1000;
            break;
        }
        case eLanguageState_LoadComplete:
            showLanguage = true;
            sState = eLanguageState_Init;
            break;
    }

    return AptValueFactory::CreateBoolean(showLanguage);
}

// 0x837CCF70
/**
  \brief Whether the console's region is North America.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The flag as a boolean.
*/
AptValue *LanguageCmdTranslator::sMethod_IsNorthAmerica(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(LanguageManager::IsNorthAmerica());
}

} // namespace FE
} // namespace Sk8
