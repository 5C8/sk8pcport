// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shared physics data: the animation and score names, AnimOut and the grind description resets.

#include "physdata.h"

#include "physics/output/data/physout.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_intents.h"

#include <string.h>

namespace Sk8 {
namespace Physics {

Util::FastString<30> NULL_SKATINGGRINDNAME;

Util::FastString<36> ANIM_NAME_IDLE("ridingidle");
Util::FastString<36> ANIM_NAME_WIPEOUT("wipeout");
Util::FastString<36> ANIM_NAME_LAND("land");
Util::FastString<36> ANIM_NAME_SWITCHING("switching");
Util::FastString<36> ANIM_NAME_UP("up");
Util::FastString<36> ANIM_NAME_DOWN("down");
Util::FastString<36> ANIM_NAME_LEFT("left");
Util::FastString<36> ANIM_NAME_RIGHT("right");

// All zero: the binary has no initializer for it (constant-initialized .data).
const Util::FastString<36> AnimOutTrickData::kInvalidTrick;

Util::FastString<36> ScoreFSPowerslide("FSPowerslide");
Util::FastString<36> ScoreBSPowerslide("BSPowerslide");
Util::FastString<36> ScoreNosemanual("nosemanual");
Util::FastString<36> ScoreTailmanual("tailmanual");
Util::FastString<36> ScoreWipeout("wipeout");
Util::FastString<36> ScoreLand("Land");
Util::FastString<36> ScoreRidingidle("ridingidle");
Util::FastString<36> ScoreSwitching("switching");

/**
  \brief Clears the grind animation name and the animation flags.
*/
// 0x82D2FAA8
void AnimOut::Reset()
{
    mAnimGrindName = nullStringName;
    mGrindFacingForwards = 0;
    mNoInputAtt = 0;
    mNewAutoPumpAtt = 0;
    mIsKickturning = 0;
    mIsAnticipating = 0;
}

/**
  \brief Sets the chromosome to a frontside nose grind with no grind type.
*/
// 0x82D095D8
void GrindChromosome::Reset()
{
    mGrindApproach = GRIND_APPROACH_FRONTSIDE;
    mGrindLocation = GRIND_LOCATION_NOSE;
    mGrindTwist = GRIND_TWIST_YES;
    mGrindTilt = GRIND_TILT_ABOVE;
    mGrindOrientation = GRIND_ORIENTATION_FORWARDS;
    mGrindType = GRIND_TYPE_NONE;
}

/**
  \brief Compares every gene of two grind chromosomes.
  \param gc  The chromosome to compare with.
  \return    True when all six genes are equal.
*/
// 0x82D09608
bool GrindChromosome::operator==(const GrindChromosome &gc) const
{
    return mGrindApproach == gc.mGrindApproach
        && mGrindLocation == gc.mGrindLocation
        && mGrindTwist == gc.mGrindTwist
        && mGrindTilt == gc.mGrindTilt
        && mGrindOrientation == gc.mGrindOrientation
        && mGrindType == gc.mGrindType;
}

/**
  \brief Copies the animation output into the grinds and intents blocks of the physics output.
  \param physOut  The skater's physics output.
*/
// 0x82D2FB08
void AnimOut::FillPhysOut(PhysOut *physOut) const
{
    physOut->GetGrinds()->SetIsGrindFacingForwards(mGrindFacingForwards != 0);
    physOut->GetGrinds()->SetAnimGrindName(mAnimGrindName);
    physOut->GetIntents()->SetIsPlayerProvidingInput(!mNoInputAtt);
    physOut->GetIntents()->SetIsNewAutoPump(mNewAutoPumpAtt != 0);
    physOut->GetIntents()->SetIsKickturning(mIsKickturning != 0);
    physOut->GetIntents()->SetIsAnticipating(mIsAnticipating != 0);
}

/**
  \brief Zero-fills the grind geometry.
*/
// 0x82D09698
GrindGeometry::GrindGeometry()
{
    memset(this, 0, sizeof(GrindGeometry));
}

/**
  \brief Zero-fills the grind investigation.
*/
// 0x82D096C0
void GrindInvestigation::Reset()
{
    memset(this, 0, sizeof(GrindInvestigation));
}

} // namespace Physics
} // namespace Sk8
