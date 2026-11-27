// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptStringIntegration: Apt string allocation callbacks of the front end.

#ifndef FE_APT_APTSTRINGINTEGRATION_H
#define FE_APT_APTSTRINGINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

struct AptAllocateStringParameters;
struct AptUserFunctions;

namespace Sk8 {
namespace FE {

/// Connects Apt (the Flash player of the front end) to the game's strings: ApplyStringCallbacks installs AllocateString
/// and DeallocateString as the string callbacks of the Apt user functions. AllocateString makes a SkateAptString (0x110
/// bytes, kMemCategory_FE) for the font Apt names, DeallocateString deletes it, ReallocateAllStrings has Apt drop all its
/// strings (AptDeallocateAllStrings) so that they are made again, ChangeScreen does nothing.
class AptStringIntegration
{
public:
    AptStringIntegration();

    virtual ~AptStringIntegration();

    void ApplyStringCallbacks(AptUserFunctions *pUserFunctions);

    void ChangeScreen(const char *screenName);

    static void *AllocateString(AptAllocateStringParameters *pASP);

    static void DeallocateString(void *asset, unsigned int flags);

    static void ReallocateAllStrings();
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTSTRINGINTEGRATION_H
