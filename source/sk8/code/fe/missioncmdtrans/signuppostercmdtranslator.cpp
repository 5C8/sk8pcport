// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SignUpPosterCmdTranslator: Apt command translator of the mission sign-up poster (title, subtitle, body
/// and time; every one still returns a "#TODO" placeholder in this build).

#include "signuppostercmdtranslator.h"

#include "aptvaluefactory.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *SignUpPosterCmdTranslator::psMethod_GetTitle;
AptNativeFunction *SignUpPosterCmdTranslator::psMethod_GetSubTitle;
AptNativeFunction *SignUpPosterCmdTranslator::psMethod_GetBody;
AptNativeFunction *SignUpPosterCmdTranslator::psMethod_GetTime;

// 0x837F6CB0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void SignUpPosterCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetTitle);
    APT_REGISTER_METHOD(GetSubTitle);
    APT_REGISTER_METHOD(GetBody);
    APT_REGISTER_METHOD(GetTime);
}

// 0x837F6DA0
/**
  \brief The poster's title: an unfinished placeholder in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder text as a string.
*/
AptValue *SignUpPosterCmdTranslator::sMethod_GetTitle(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#TODO Title");
}

// 0x837F6DD0
/**
  \brief The poster's subtitle: an unfinished placeholder in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder text as a string.
*/
AptValue *SignUpPosterCmdTranslator::sMethod_GetSubTitle(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#TODO Subtitle");
}

// 0x837F6E00
/**
  \brief The poster's body text: an unfinished placeholder in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder text as a string.
*/
AptValue *SignUpPosterCmdTranslator::sMethod_GetBody(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#TODO Body");
}

// 0x837F6E30
/**
  \brief The poster's time: an unfinished placeholder in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The placeholder text as a string.
*/
AptValue *SignUpPosterCmdTranslator::sMethod_GetTime(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateString("#TODO Time");
}

} // namespace FE
} // namespace Sk8
