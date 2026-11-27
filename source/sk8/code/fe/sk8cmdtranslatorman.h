// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::SkateCmdTranslatorMan: owner of the game's Apt command translators.

#ifndef FE_SK8CMDTRANSLATORMAN_H
#define FE_SK8CMDTRANSLATORMAN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

/// Creates the game's Apt command translators and registers them as Apt extension objects (one per ActionScript
/// object: Flow, Input, Game, Map, Sidekick, ...).
class SkateCmdTranslatorMan
{
public:
    SkateCmdTranslatorMan();

    virtual ~SkateCmdTranslatorMan()
    {
    }
};

} // namespace FE
} // namespace Sk8

#endif // FE_SK8CMDTRANSLATORMAN_H
