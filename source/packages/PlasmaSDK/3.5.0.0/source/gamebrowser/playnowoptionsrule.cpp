// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowRuleImpl: what the Play Now filters and preferences share (name, matched game attribute, error log).

#include "fesl/debug.h"
#include "fesl/internal/gamebrowser/playnowoptionsruleimpl.h"

namespace Fesl {

/**
  \brief Creates a rule; a NULL or empty name or a NULL attribute ("" means none) is logged and leaves it uninitialized.
*/
// 0x832C1F68
PlayNowRuleImpl::PlayNowRuleImpl(const char *name, const char *matchingGameAttribName, const char *interfaceName)
    : mInitialized(false), mInterfaceName(interfaceName)
{
    if (name == NULL || *name == '\0')
    {
        Debug::Instance()->Logf(128, "Cannot create a %s with a NULL or empty string for the name.\n", mInterfaceName);
    }
    else if (matchingGameAttribName == NULL)
    {
        Debug::Instance()->Logf(128, "Cannot create a %s with a NULL matchingGameAttrib (use \"\" instead).\n", mInterfaceName);
    }
    else
    {
        mName = name;
        mMatchingGameAttrib = matchingGameAttribName;
        mInitialized = true;
    }
}

/// Logs msg as an error of this rule (with its interface and name) and fails a Fesl assert.
// 0x832C20C0
void PlayNowRuleImpl::LogError(const char *msg) const
{
    plasma_eastl::fixed_string<char, 256> errorMsg("Error in ");
    errorMsg.append(mInterfaceName);
    errorMsg.append(" named '");
    errorMsg.append(mName.c_str());
    errorMsg.append("' :\n\t");
    errorMsg.append(msg);
    errorMsg.append("\n");
    Debug::Instance()->Log(errorMsg.c_str());
    FESL_ASSERT(false && "PlayNowOptions Error Logged.");
}

/// Logs msg as a warning of this rule (with its interface and name) and fails a Fesl verify.
// 0x832C2200
void PlayNowRuleImpl::LogWarning(const char *msg) const
{
    plasma_eastl::fixed_string<char, 256> warningMsg("Warning in ");
    warningMsg.append(mInterfaceName);
    warningMsg.append(" named '");
    warningMsg.append(mName.c_str());
    warningMsg.append("' :\n\t");
    warningMsg.append(msg);
    warningMsg.append("\n");
    Debug::Instance()->Log(warningMsg.c_str());
    FESL_VERIFY(false && "Warning Logged.");
}

} // namespace Fesl
