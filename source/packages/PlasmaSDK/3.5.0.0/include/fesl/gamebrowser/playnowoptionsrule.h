// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowRule: the base interface of the filters and preferences of a Play Now request.

#ifndef FESL_GAMEBROWSER_PLAYNOWOPTIONSRULE_H
#define FESL_GAMEBROWSER_PLAYNOWOPTIONSRULE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// A named rule of the Play Now options (PlayNowFilter, PlayNowIntegerPreference, PlayNowStringPreference):
/// its name and the game attribute it is matched against. Implemented through PlayNowRuleImpl.
class PlayNowRule
{
public:
    // Initialized here: their symbols are COMDATs (0x8201AB78 and 0x8201AB7C, emitted by messagedefs.obj).
    static const unsigned int MAX_RULE_NAME_SIZE = 32;
    static const unsigned int MAX_RULE_MATCHING_ATTRIB_SIZE = 64;

    virtual const char *GetName() const = 0;

    virtual const char *GetMatchingGameAttrib() const = 0;

protected:
    // 0x832CAEB0
    PlayNowRule()
    {
    }

    // 0x832CAF40
    virtual ~PlayNowRule()
    {
    }
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_PLAYNOWOPTIONSRULE_H
