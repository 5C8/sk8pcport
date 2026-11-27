// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateAptVariableIntegration: the game's Apt variable integration.

#ifndef FE_SK8APTVARIABLEINTEGRATION_H
#define FE_SK8APTVARIABLEINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8cmdtranslatorman.h"
#include "fe/apt/aptvariableintegration.h"

namespace Sk8 {
namespace FE {

/// The game's Apt variable integration: owns the command translator manager (SkateCmdTranslatorMan) and registers
/// the game's ActionScript variables.
class SkateAptVariableIntegration : public AptVariableIntegration
{
    SkateCmdTranslatorMan skateCmdTransMan;

public:
    SkateAptVariableIntegration();

    virtual ~SkateAptVariableIntegration()
    {
    }

    virtual void Initialize();
};

} // namespace FE
} // namespace Sk8

#endif // FE_SK8APTVARIABLEINTEGRATION_H
