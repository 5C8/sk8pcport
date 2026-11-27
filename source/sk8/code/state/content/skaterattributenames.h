// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skater attribute names: the names of the animation tree attributes the skater reads.

#ifndef STATE_CONTENT_SKATERATTRIBUTENAMES_H
#define STATE_CONTENT_SKATERATTRIBUTENAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"

// Names of the animation tree attributes the skater's motion graph reads (BOARD_TO_COG_SET, COG_DISTANCE_Y, Vel_E,
// HStr_Vel_B, LStr_Vel_B, DefaultAttribute, Spin, AvgVelY, GstrDistToCog, FullExtension, Lean, Twist,
// animboardbackward, physboardbackward, mirrored, switch) as FastStrings of 30 characters; const in the binary's
// symbols.
extern const Util::FastString<30> BOARD_TO_COG_SETName;
extern const Util::FastString<30> COG_DISTANCE_YName;
extern const Util::FastString<30> Vel_EName;
extern const Util::FastString<30> HStr_Vel_BName;
extern const Util::FastString<30> LStr_Vel_BName;
extern const Util::FastString<30> DefaultAttributeName;
extern const Util::FastString<30> SpinName;
extern const Util::FastString<30> AvgVelYName;
extern const Util::FastString<30> GstrDistToCogName;
extern const Util::FastString<30> FullExtensionName;
extern const Util::FastString<30> LeanName;
extern const Util::FastString<30> TwistName;
extern const Util::FastString<30> animboardbackwardName;
extern const Util::FastString<30> physboardbackwardName;
extern const Util::FastString<30> mirroredName;
extern const Util::FastString<30> switchName;

#endif // STATE_CONTENT_SKATERATTRIBUTENAMES_H
