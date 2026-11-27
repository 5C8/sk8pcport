// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Names of the skater physics attributes (Spin, BodySpin, Turn, Slide, ...) used by the physics skeleton and the motion graph behaviours.

#ifndef STATE_CONTENT_SKATERPHYSATTNAMES_H
#define STATE_CONTENT_SKATERPHYSATTNAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"

namespace Sk8 {

extern const Util::FastString<30> SpinAtt;
extern const Util::FastString<30> BodySpinAtt;
extern const Util::FastString<30> ManualBrakeAtt;
extern const Util::FastString<30> BrakeAtt;
extern const Util::FastString<30> TurnAtt;
extern const Util::FastString<30> HardTurnAtt;
extern const Util::FastString<30> SlideAtt;
extern const Util::FastString<30> BalanceAtt;
extern const Util::FastString<30> NoInputAtt;
extern const Util::FastString<30> WipeoutAtt;
extern const Util::FastString<30> MinJumpAtt;
extern const Util::FastString<30> TrickHeightAtt;
extern const Util::FastString<30> PrepareJumpAtt;
extern const Util::FastString<30> RevertAtt;
extern const Util::FastString<30> RevertDirAtt;
extern const Util::FastString<30> TrickCatchAtt;
extern const Util::FastString<30> FrontFlipAtt;
extern const Util::FastString<30> BackFlipAtt;
extern const Util::FastString<30> FlipTrickAtt;
extern const Util::FastString<30> WipeOutRecoverAtt;
extern const Util::FastString<30> WantsRightAirGrabAtt;
extern const Util::FastString<30> WantsLeftAirGrabAtt;
extern const Util::FastString<30> GrabbingAtt;
extern const Util::FastString<30> DangerZoneAtt;
extern const Util::FastString<30> NoDangerZoneAtt;
extern const Util::FastString<30> LateTrickAtt;
extern const Util::FastString<30> NewAutoPumpAtt;
extern const Util::FastString<30> EnteringCoffinAtt;
extern const Util::FastString<30> InCoffinAtt;
extern const Util::FastString<30> LeavingCoffinAtt;
extern const Util::FastString<30> KickTurnAtt;
extern const Util::FastString<30> AnticipatingAtt;
extern const Util::FastString<30> ChristAirAtt;
extern const Util::FastString<30> ExitGrindAtt;
extern const Util::FastString<30> PlayingLandingAtt;
extern const Util::FastString<30> RawTurnAtt;
extern const Util::FastString<30> SlideBoardAtt;
extern const Util::FastString<30> SlideNoseAtt;
extern const Util::FastString<30> SlideTailAtt;
extern const Util::FastString<30> Grind5050Att;
extern const Util::FastString<30> Grind5_OAtt;
extern const Util::FastString<30> GrindNoseAtt;
extern const Util::FastString<30> GrindFacingForwardsAtt;
extern const Util::FastString<30> GrindFacingBackwardsAtt;

} // namespace Sk8

#endif // STATE_CONTENT_SKATERPHYSATTNAMES_H
