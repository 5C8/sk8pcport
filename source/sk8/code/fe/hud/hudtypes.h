// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HUD types of the front end: the increment operator of FE::eSk8HUDState that the back-end state loops use.

#ifndef FE_HUD_HUDTYPES_H
#define FE_HUD_HUDTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"    // FE::eSk8HUDState
#include "fe/fe_musicstates.h"
namespace Sk8 {
namespace FE {

/// Steps a state to the next one (for loops over all states). Postfix in signature only: it returns the new value.
// 0x838ECDC8
inline eSk8HUDState operator++(eSk8HUDState &rs, int)
{
    rs = (eSk8HUDState)(rs + 1);
    return rs;
}

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_HUDTYPES_H
