// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptFontIntegration: the font hooks of the Apt front end integration (all empty in this build).

#include "aptfontintegration.h"

namespace Sk8 {
namespace FE {

// 0x837BD2F8
AptFontIntegration::AptFontIntegration()
{
}

// 0x837BD318
AptFontIntegration::~AptFontIntegration()
{
}

/**
  \brief Sets up the front end fonts (nothing to do).
*/
// 0x837BD330
void AptFontIntegration::Initialize()
{
}

/**
  \brief Releases the front end fonts (nothing to do).
*/
// 0x837BD338
void AptFontIntegration::DeInit()
{
}

/**
  \brief Installs the font callbacks in Apt's user functions (none are installed).
  \param pUserFunctions  Apt's user function table.
*/
// 0x837BD340
void AptFontIntegration::ApplyFontCallbacks(AptUserFunctions *pUserFunctions)
{
}

/**
  \brief Switches the fonts for a new screen (nothing to do).
  \param screenName  The screen's name.
*/
// 0x837BD350
void AptFontIntegration::ChangeScreen(eastl::basic_string<char,eastl::allocator> &screenName)
{
}

} // namespace FE
} // namespace Sk8
