// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptSoundIntegration: sound integration of the Apt front end.

#ifndef FE_APT_APTSOUNDINTEGRATION_H
#define FE_APT_APTSOUNDINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

/// Sound integration of the Apt front end; has no state, only a constructor and a virtual destructor.
class AptSoundIntegration
{
public:
    AptSoundIntegration();

    virtual ~AptSoundIntegration();
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTSOUNDINTEGRATION_H
