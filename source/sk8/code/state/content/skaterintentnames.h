// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Skater intent names: the strings that name the skater's input intents.

#ifndef STATE_CONTENT_SKATERINTENTNAMES_H
#define STATE_CONTENT_SKATERINTENTNAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "state/content/skaterattributenames.h"

namespace Sk8 {
namespace Skater {

// Names of the skater's input intents (quick ollie, brake, wipeout, gestures, pushes, grabs, dismount, tweaks,
// turns, slides, manual, crouch, flips, tricks, auto pump, exit grind) as FastStrings of 36 characters; const in
// the binary's symbols.
extern const Util::FastString<36> QuickOllieIntent;
extern const Util::FastString<36> ForceBrakeIntent;
extern const Util::FastString<36> WipeOutRecoverIntent;
extern const Util::FastString<36> WipeOutRequestIntent;
extern const Util::FastString<36> GestureDownIntent;
extern const Util::FastString<36> GestureLeftIntent;
extern const Util::FastString<36> GestureRightIntent;
extern const Util::FastString<36> GestureUpIntent;
extern const Util::FastString<36> RightPushIntent;
extern const Util::FastString<36> LeftPushIntent;
extern const Util::FastString<36> NewPushIntent;
extern const Util::FastString<36> PushingIntent;
extern const Util::FastString<36> BodySpinIntent;
extern const Util::FastString<36> LeftGroundGrabIntent;
extern const Util::FastString<36> RightGroundGrabIntent;
extern const Util::FastString<36> NewLeftGroundGrabIntent;
extern const Util::FastString<36> NewRightGroundGrabIntent;
extern const Util::FastString<36> LeftAirGrabIntent;
extern const Util::FastString<36> RightAirGrabIntent;
extern const Util::FastString<36> NewLeftAirGrabIntent;
extern const Util::FastString<36> NewRightAirGrabIntent;
extern const Util::FastString<36> NewDismountIntent;
extern const Util::FastString<36> DismountIntent;
extern const Util::FastString<36> TweakXIntent;
extern const Util::FastString<36> TweakYIntent;
extern const Util::FastString<36> BoardAdjustAngleIntent;
extern const Util::FastString<36> BoardAdjustMagIntent;
extern const Util::FastString<36> AnticAngleIntent;
extern const Util::FastString<36> AnticMagIntent;
extern const Util::FastString<36> KickTurnIntent;
extern const Util::FastString<36> TurnIntent;
extern const Util::FastString<36> HardTurnIntent;
extern const Util::FastString<36> GrindBalanceXIntent;
extern const Util::FastString<36> BrakeIntent;
extern const Util::FastString<36> SlideIntent;
extern const Util::FastString<36> LeftSlideStartIntent;
extern const Util::FastString<36> RightSlideStartIntent;
extern const Util::FastString<36> LeftSlideIntent;
extern const Util::FastString<36> RightSlideIntent;
extern const Util::FastString<36> ManualIntent;
extern const Util::FastString<36> ManualBrakeIntent;
extern const Util::FastString<36> HardTurnCrouchIntent;
extern const Util::FastString<36> CrouchIntent;
extern const Util::FastString<36> HoldPatternIntent;
extern const Util::FastString<36> GestureSpeedIntent;
extern const Util::FastString<36> FrontFlipIntent;
extern const Util::FastString<36> BackFlipIntent;
extern const Util::FastString<36> NoInputIntent;
extern const Util::FastString<36> TrickIntent;
extern const Util::FastString<36> TrickHeightIntent;
extern const Util::FastString<36> DontMirrorTrickIntent;
extern const Util::FastString<36> SlideFs180Intent;
extern const Util::FastString<36> SlideBs180Intent;
extern const Util::FastString<36> AutoPumpAngleIntent;
extern const Util::FastString<36> AutoPumpMagIntent;
extern const Util::FastString<36> ExitGrindIntent;

} // namespace Skater
} // namespace Sk8

#endif // STATE_CONTENT_SKATERINTENTNAMES_H
