// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::UtilCmdTranslator: the "Util" Apt command translator: ActionScript asserts, the locale, currency, number
/// and time formatting, and the folder of the platform's button icons (with the FE_Icons console override).

#include "utilcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_fe.h"
#include "physics/phystypes.h"

// The #line directives put each function on its PDB lines, so the assert passes the binary's __LINE__.

/// Icon folder per eFEIconType.
static const char *kFEPlatformIconFolder[2] = { "XBOX2", "PS3" };
namespace Sk8 {
namespace FE {

AptNativeFunction *UtilCmdTranslator::psMethod_Assert;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocale;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalCurrency;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalNumber;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalTime;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalTimeWithMilliseconds;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalTimeFromTicks;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalTimeFromTicksWithMilliseconds;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalTimeFromMilliseconds;
AptNativeFunction *UtilCmdTranslator::psMethod_GetLocalTimeFromMillisecondsWithMilliseconds;
AptNativeFunction *UtilCmdTranslator::psMethod_GetIconPlatformFolder;

/// Console override of the icon set: XBOX2 and PS3 force that set; None (2, the same value as eFEIconType_Count)
/// leaves it to the front-end back end.
#line 35
static cVarEnumRef kPlatformIcons("FE_Icons", "kPlatformIcons", "Icon Override", 2, "XBOX2,PS3,None", NULL);

// 0x837C2778
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
#line 38
void UtilCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(Assert);
    APT_REGISTER_METHOD(GetLocale);
    APT_REGISTER_METHOD(GetLocalCurrency);
    APT_REGISTER_METHOD(GetLocalNumber);
    APT_REGISTER_METHOD(GetLocalTime);
    APT_REGISTER_METHOD(GetLocalTimeWithMilliseconds);
    APT_REGISTER_METHOD(GetLocalTimeFromTicks);
    APT_REGISTER_METHOD(GetLocalTimeFromTicksWithMilliseconds);
    APT_REGISTER_METHOD(GetLocalTimeFromMilliseconds);
    APT_REGISTER_METHOD(GetLocalTimeFromMillisecondsWithMilliseconds);
    APT_REGISTER_METHOD(GetIconPlatformFolder);
}

// 0x837C29D8
/**
  \brief Fails an assert with a message from ActionScript.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the message.
  \return         NULL.
*/
#line 60
AptValue *UtilCmdTranslator::sMethod_Assert(AptValue *pThis, int nParams)
{


    eastl::basic_string<char, eastl::allocator> assertString = GetStringParam(0);


    XCORE_ASSERT_MSG(false, "%s", assertString.c_str());



    return NULL;
}

// 0x837C2A60
/**
  \brief The front end's language.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The language as an integer.
*/
#line 81
AptValue *UtilCmdTranslator::sMethod_GetLocale(AptValue *pThis, int nParams)
{
    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
    return AptValueFactory::CreateInteger(feBackEnd->GetLanguage());
}

// 0x837C2AA0
/**
  \brief A currency amount as text (always dollars; not localized).
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the amount.
  \return         "$<amount>".
*/
#line 93
AptValue *UtilCmdTranslator::sMethod_GetLocalCurrency(AptValue *pThis, int nParams)
{

    int inputValue = GetIntParam(0);

    // The PDB lines skip from 96 to 106: the original had lines here that emitted no code.
    return AptValueFactory::CreateStringFormatted("$%d", inputValue);
}

// 0x837C2AE0
/**
  \brief A number as text (not localized).
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the number.
  \return         The number as a string.
*/
#line 116
AptValue *UtilCmdTranslator::sMethod_GetLocalNumber(AptValue *pThis, int nParams)
{
    int inputValue = GetIntParam(0);

    // The PDB lines skip from 118 to 128: the original had lines here that emitted no code.
    return AptValueFactory::CreateStringFormatted("%d", inputValue);
}

// 0x837C2B20
/**
  \brief A time in seconds as text.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the time in seconds.
  \return         "h:mm:ss".
*/
#line 137
AptValue *UtilCmdTranslator::sMethod_GetLocalTime(AptValue *pThis, int nParams)
{

    int inputValue = GetIntParam(0);

    int hr;
    int mn;
    int sec;

    sec = inputValue % 60;
    mn = ((inputValue - sec) / 60) % 60;
    hr = (inputValue - sec - mn * 60) / 3600;

    return AptValueFactory::CreateStringFormatted("%d:%02d:%02d", hr, mn, sec);
}

// 0x837C2BD0
/**
  \brief A time in seconds as text with a (always zero) fraction.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the time in seconds.
  \return         "h:mm:ss.0000".
*/
#line 160
AptValue *UtilCmdTranslator::sMethod_GetLocalTimeWithMilliseconds(AptValue *pThis, int nParams)
{

    int inputValue = GetIntParam(0);

    int hr;
    int mn;
    int sec;

    sec = inputValue % 60;
    mn = ((inputValue - sec) / 60) % 60;
    hr = (inputValue - sec - mn * 60) / 3600;

    return AptValueFactory::CreateStringFormatted("%d:%02d:%02d.0000", hr, mn, sec);
}

// 0x837C2C80
/**
  \brief A time in update ticks (frames of kUpdateTime seconds) as text.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the tick count.
  \return         "h:mm:ss".
*/
#line 182
AptValue *UtilCmdTranslator::sMethod_GetLocalTimeFromTicks(AptValue *pThis, int nParams)
{

    int inputValue = (int)(GetIntParam(0) * kUpdateTime);

    int hr;
    int mn;
    int sec;


    sec = inputValue % 60;
    mn = ((inputValue - sec) / 60) % 60;
    hr = (inputValue - sec - mn * 60) / 3600;

    return AptValueFactory::CreateStringFormatted("%d:%02d:%02d", hr, mn, sec);
}

// 0x837C2D60
/**
  \brief A time in update ticks (frames of kUpdateTime seconds) as text with a (always zero) fraction.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the tick count.
  \return         "h:mm:ss.0000".
*/
#line 205
AptValue *UtilCmdTranslator::sMethod_GetLocalTimeFromTicksWithMilliseconds(AptValue *pThis, int nParams)
{

    int inputValue = (int)(GetIntParam(0) * kUpdateTime);

    int hr;
    int mn;
    int sec;


    sec = inputValue % 60;
    mn = ((inputValue - sec) / 60) % 60;
    hr = (inputValue - sec - mn * 60) / 3600;

    return AptValueFactory::CreateStringFormatted("%d:%02d:%02d.0000", hr, mn, sec);
}

// 0x837C2E40
/**
  \brief A time in milliseconds as text, rounded to the second (more than 500 ms rounds up).
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the time in milliseconds.
  \return         "h:mm:ss".
*/
#line 223
AptValue *UtilCmdTranslator::sMethod_GetLocalTimeFromMilliseconds(AptValue *pThis, int nParams)
{

    int inputValue = GetIntParam(0);

    int hr;
    int mn;
    int sec;
    int tm;
    int msec;

    msec = inputValue % 1000;
    tm = (inputValue - msec) / 1000;
    if (msec > 500) tm++;
    sec = tm % 60;
    mn = ((tm - sec) / 60) % 60;
    hr = (tm - sec - mn * 60) / 3600;

    return AptValueFactory::CreateStringFormatted("%d:%02d:%02d", hr, mn, sec);
}

// 0x837C2F38
/**
  \brief A time in milliseconds as text with the milliseconds.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the time in milliseconds.
  \return         "h:mm:ss.mmmm" (the milliseconds printed with four digits).
*/
#line 249
AptValue *UtilCmdTranslator::sMethod_GetLocalTimeFromMillisecondsWithMilliseconds(AptValue *pThis, int nParams)
{

    int inputValue = GetIntParam(0);

    int hr;
    int mn;
    int sec;
    int tm;
    int msec;

    msec = inputValue % 1000;
    tm = (inputValue - msec) / 1000;
    sec = tm % 60;
    mn = ((tm - sec) / 60) % 60;
    hr = (tm - sec - mn * 60) / 3600;

    return AptValueFactory::CreateStringFormatted("%d:%02d:%02d.%04d", hr, mn, sec, msec);
}

// 0x837C3018
/**
  \brief The folder of the button icons to show: the FE_Icons console override when set, else the front-end back
         end's icon override, else XBOX2.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The folder name as a string.
*/
#line 272
AptValue *UtilCmdTranslator::sMethod_GetIconPlatformFolder(AptValue *pThis, int nParams)
{
    const char *iconFolder = "XBOX2";

    if (kPlatformIcons != BE::eFEIconType_Count)
    {
        iconFolder = kFEPlatformIconFolder[kPlatformIcons];
    }
    else
    {
        BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
        if (feBackEnd->GetFEIconOverride() != BE::eFEIconType_Count)
        {
            iconFolder = kFEPlatformIconFolder[feBackEnd->GetFEIconOverride()];
        }
        else
        {

            iconFolder = kFEPlatformIconFolder[0];
        }
    }

    // The PDB lines skip from 290 to 299: the original had lines here that emitted no code.
    return AptValueFactory::CreateString(iconFolder);
}

} // namespace FE
} // namespace Sk8
