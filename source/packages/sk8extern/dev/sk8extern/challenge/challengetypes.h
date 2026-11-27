// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Challenge types: stepping through eChallengeTypes.

#ifndef SK8EXTERN_CHALLENGE_CHALLENGETYPES_H
#define SK8EXTERN_CHALLENGE_CHALLENGETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/challengestatus.h"

namespace Sk8 {
namespace Challenge {

/**
  \brief Steps a challenge type to the next one (loops over all types).
  \param type  The type; advanced by one.
  \return      The new type: although this is the postfix operator, the binary returns the value
               after the increment.
*/
// 0x838E9378
inline eChallengeTypes operator++(eChallengeTypes &type, int)
{
    type = static_cast<eChallengeTypes>(type + 1);
    return type;
}

} // namespace Challenge
} // namespace Sk8

#endif // SK8EXTERN_CHALLENGE_CHALLENGETYPES_H
