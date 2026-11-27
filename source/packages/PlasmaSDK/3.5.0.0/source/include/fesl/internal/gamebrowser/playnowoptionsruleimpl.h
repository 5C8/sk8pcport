// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowRuleImpl: the shared implementation of the Play Now filters and preferences (name, matched game attribute).

#ifndef FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSRULEIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSRULEIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/fixed_string.h"
#include "eastl/string.h"
#include "fesl/gamebrowser/playnowoptionsrule.h"

#include <string.h>

namespace Fesl {

/// Case-sensitive ordering of C strings (strcmp), the comparison of the filters' and preferences' value
/// sets (plasma_eastl::vector_set<const char *, CaseSensitiveString_less>).
struct CaseSensitiveString_less
{
    // 0x832D2658
    bool operator()(const char *lhs, const char *rhs) const
    {
        return strcmp(lhs, rhs) < 0;
    }
};

/// The part every Play Now rule implementation shares (PlayNowFilterImpl, PlayNowIntegerPreferenceImpl,
/// PlayNowStringPreferenceImpl derive from it next to their interface): the rule's name and matched game
/// attribute, whether construction validated them, and the interface name used in log messages.
class PlayNowRuleImpl : public PlayNowRule
{
protected:
    plasma_eastl::fixed_string<char,32,1> mName;
    plasma_eastl::fixed_string<char,64,1> mMatchingGameAttrib;
private:
    bool mInitialized;
    const char *mInterfaceName;

public:
    PlayNowRuleImpl(const char *name, const char *matchingGameAttribName, const char *interfaceName);

    // 0x832CB058
    virtual const char *GetName() const
    {
        return mName.c_str();
    }

    // 0x832CB0C0
    virtual const char *GetMatchingGameAttrib() const
    {
        return mMatchingGameAttrib.c_str();
    }

protected:
    // 0x832CAFF8
    bool IsInitialized() const
    {
        return mInitialized;
    }

    void LogError(const char *msg) const;

    void LogWarning(const char *msg) const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSRULEIMPL_H
