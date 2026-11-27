// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptFontIntegration: the font hooks of the Apt front end integration.

#ifndef FE_APT_APTFONTINTEGRATION_H
#define FE_APT_APTFONTINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"

struct AptUserFunctions;

namespace Sk8 {
namespace FE {

/// Font hooks of the Apt (ActionScript) front end integration (4 bytes, vtable only): Initialize, DeInit,
/// ApplyFontCallbacks and ChangeScreen are empty in this build.
class AptFontIntegration
{
public:
    AptFontIntegration();

    virtual ~AptFontIntegration();

    void Initialize();

    void DeInit();

    void ApplyFontCallbacks(AptUserFunctions *pUserFunctions);

    void ChangeScreen(eastl::basic_string<char,eastl::allocator> &screenName);
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTFONTINTEGRATION_H
