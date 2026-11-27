// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateAptVariableIntegration: the game's Apt variable integration: owns the command translator manager
/// and publishes the platform, debug and overlay variables to the front end's ActionScript.

#include "sk8aptvariableintegration.h"

namespace Sk8 {
namespace FE {

// 0x837BE1C8
/**
  \brief Builds the command translators and registers the variables.
*/
SkateAptVariableIntegration::SkateAptVariableIntegration()
{
    Initialize();
}

// 0x837BE218
/**
  \brief Registers the base variables and the game's: Platform (XBOX2), Debug (1) and Overlay (0).
*/
void SkateAptVariableIntegration::Initialize()
{
    AptVariableIntegration::Initialize();

    RegisterExternVariable("Platform", "XBOX2");

    RegisterExternVariable("Debug", "1");

    RegisterExternVariable("Overlay", "0");
}

} // namespace FE
} // namespace Sk8
