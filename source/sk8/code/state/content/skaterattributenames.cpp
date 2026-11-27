// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skater attribute names: the FastStrings of the animation tree attributes the skater reads.

#include "skaterattributenames.h"

// Each name is built by a dynamic initializer (the FastString constructor encodes the characters);
// the groups are as in the original file (initializers on lines 5-6, 8-10, 12, 15-20 and 23-26).
const Util::FastString<30> BOARD_TO_COG_SETName("BOARD_TO_COG_SET");
const Util::FastString<30> COG_DISTANCE_YName("COG_DISTANCE_Y");

const Util::FastString<30> Vel_EName("Vel_E");
const Util::FastString<30> HStr_Vel_BName("HStr_Vel_B");
const Util::FastString<30> LStr_Vel_BName("LStr_Vel_B");

const Util::FastString<30> DefaultAttributeName("DefaultAttribute");

const Util::FastString<30> SpinName("Spin");
const Util::FastString<30> AvgVelYName("AvgVelY");
const Util::FastString<30> GstrDistToCogName("GstrDistToCog");
const Util::FastString<30> FullExtensionName("FullExtension");
const Util::FastString<30> LeanName("Lean");
const Util::FastString<30> TwistName("Twist");

const Util::FastString<30> animboardbackwardName("animboardbackward");
const Util::FastString<30> physboardbackwardName("physboardbackward");
const Util::FastString<30> mirroredName("mirrored");
const Util::FastString<30> switchName("switch");
