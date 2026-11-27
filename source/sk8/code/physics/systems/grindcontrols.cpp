// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindControls: turns the analog sticks into the truck grind controls of 50-50 and 5-0 grinds.
#include "grindcontrols.h"

#include "physics/grindutils.h"
#include "physics/privatephysdata.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor.
  \param processedPhysIn  The processed physics input the controls are read from.
*/
// 0x82DCFE90
GrindControls::GrindControls(ProcessedPhysIn *processedPhysIn)
: mProcessedPhysIn(processedPhysIn),
      mTruckGrindControlLR(0.0),
      mTruckGrindControlUD(0.0)
{
}

/**
  \brief Updates the truck grind controls of the grind being investigated.
  \param grindInvestigation_outArg  The grind investigation; receives the controls.
*/
// 0x82DDFBF0
void GrindControls::Update(GrindInvestigation *grindInvestigation_outArg)
{
    UpdateControls(grindInvestigation_outArg);
}

static cVarBoolRef kFlipTruckGrindControl("Physics_Grinds_Control", "kFlipTruckGrindControl", "Truck Grind Control Flip", false, NULL);
static cVarFloatRef kBodyTwistLRDeckControl("Physics_Grinds_Control", "kBodyTwistLRDeckControl", "Body Twist LR Deck Control", 0.79f, 0.0, 1.0, NULL);
static cVarFloatRef kBoardControlLRDeckControl("Physics_Grinds_Control", "kBoardControlLRDeckControl", "Board Control LR Deck Control", 0.85f, 0.0, 1.0, NULL);
static cVarFloatRef kDeckControlLRDeadzone("Physics_Grinds_Control", "kDeckControlLRDeadzone", "Board Control LR Deadzone", 0.25, 0.0, 1.0, NULL);
static cVarFloatRef kTruckGrindControlSmoothness("Physics_Grinds_Control", "kTruckGrindControlSmoothness", "Truck Grind Control Smoothness", 0.91f, 0.0, 1.0, NULL);
static cVarFloatRef kTruckGrindControlClampedSmoothness("Physics_Grinds_Control", "kTruckGrindControlClampedSmoothness", "Truck Grind Control Clamped Smoothness", 0.76f, 0.0, 1.0, NULL);
static cVarFloatRef k5_OMaxDeckUp("Physics_Grinds_Control", "k5_OMaxDeckUp", "Deck Up Control Limit", 0.26f, 0.0, 5.0, NULL);
static cVarFloatRef k5_OMaxDeckDown("Physics_Grinds_Control", "k5_OMaxDeckDown", "Deck Down Control Limit", -0.25, -1.0, 0.0, NULL);
static cVarFloatRef k5_OGravity("Physics_Grinds_Control", "k5_OGravity", "Gravity Control Strength", 0.71f, 0.0, 1.0, NULL);
static cVarFloatRef k5_OPryOffOffset("Physics_Grinds_Control", "k5_OPryOffOffset", "5_O Pry Off Offset", 0.5, 0.0, 1.0, NULL);

/**
  \brief Works out the truck grind controls. A 50-50 takes the right stick's up/down as it is. A 5-0 limits it to
         the deck's pitch range (gravity pulls the deck down when the stick is let go), pries the loose end up
         when it must rise, and steers left/right from both sticks. Both controls are cubed, smoothed over the
         frames (less smoothing on up/down while it is limited) and snapped to zero when tiny.
  \param grindInvestigation_outArg  The grind investigation; receives mTruckGrindControlLR and mTruckGrindControlUD.
*/
// 0x82DD34C8
void GrindControls::UpdateControls(GrindInvestigation *grindInvestigation_outArg)
{
    bool isLimited = false;
    const eGrindType grindType = grindInvestigation_outArg->mGrindType;
    const bool is5050 = grindType == GRIND_TYPE_5050;
    float controlUD = mProcessedPhysIn->mRightAnalogUD;
    const float rightAnalogLR = mProcessedPhysIn->mRightAnalogLR;
    const float leftAnalogLR = mProcessedPhysIn->mLeftAnalogLR;
    float truckControlLR;
    float truckControlUD;

    if (grindInvestigation_outArg->mIsGrindPossible && (is5050 || grindType == GRIND_TYPE_5_O))
    {
        float controlLR;
        if (is5050)
        {
            controlLR = 0.0f;
        }
        else
        {
            const bool isFlipped = mProcessedPhysIn->mSkateboardFlipped;
            const bool isGrindOnFront = grindInvestigation_outArg->mGrindOnFront;
            // Whether the grinding truck is the tail as the deck lies (the front truck of a flipped board).
            const bool isTailSide = isFlipped ? !isGrindOnFront : isGrindOnFront;

            const float deckNormalDot = rw::math::vpu::Dot(grindInvestigation_outArg->mGrindNormal, mProcessedPhysIn->mDeckTransform.zAxis);
            const float tailDeckNormalDot = isTailSide ? -deckNormalDot : deckNormalDot;
            const float deckPitch = (isFlipped ? -1.0f : 1.0f) * tailDeckNormalDot;

            // Stick let go with the deck pitched down but not past the limit: gravity pulls it on down.
            float stickUD = controlUD;
            if (deckPitch > 0.0f && rw::math::vpu::Abs(controlUD) <= 0.01f && deckPitch > k5_OMaxDeckDown)
            {
                stickUD = k5_OGravity;
                if (isTailSide)
                {
                    stickUD = -stickUD;
                }
            }

            float limitedUD = stickUD;
            const float absDeckNormalDot = rw::math::vpu::Abs(deckNormalDot);
            if (isTailSide)
            {
                if (absDeckNormalDot > k5_OMaxDeckUp)
                {
                    limitedUD = rw::math::vpu::Min(0.0f, stickUD);
                }
            }
            else if (absDeckNormalDot > k5_OMaxDeckUp)
            {
                limitedUD = rw::math::vpu::Max(0.0f, stickUD);
            }

            if (deckPitch < k5_OMaxDeckDown)
            {
                if (isTailSide)
                {
                    limitedUD = rw::math::vpu::Max(0.0f, stickUD);
                }
                else
                {
                    limitedUD = rw::math::vpu::Min(0.0f, stickUD);
                }
            }

            if (grindInvestigation_outArg->mLooseEndMustRise)
            {
                const float flipSign = isFlipped ? -1.0f : 1.0f;
                const float frontSign = isGrindOnFront ? 1.0f : -1.0f;
                if (frontSign * flipSign > 0.0f)
                {
                    limitedUD = rw::math::vpu::Min(1.0f, k5_OPryOffOffset + limitedUD);
                }
                else
                {
                    limitedUD = rw::math::vpu::Max(-1.0f, limitedUD - k5_OPryOffOffset);
                }
            }

            isLimited = limitedUD != stickUD;

            // Left/right: the body twist (left stick) plus the board control (right stick, mirrored with the deck).
            const float bodyTwistLR = GrindUtils::AdjustControlForDeadZone(leftAnalogLR, kDeckControlLRDeadzone) * kBodyTwistLRDeckControl;
            const float boardSign = (isFlipped ? isGrindOnFront : !isGrindOnFront) ? -1.0f : 1.0f;
            const float boardLR = GrindUtils::AdjustControlForDeadZone(rightAnalogLR, kDeckControlLRDeadzone) * kBoardControlLRDeckControl * boardSign;
            controlUD = limitedUD;
            controlLR = rw::math::vpu::Clamp(boardLR + bodyTwistLR, -kBoardControlLRDeckControl, kBoardControlLRDeckControl);
        }

        controlLR = controlLR * controlLR * controlLR;
        truckControlUD = controlUD * controlUD * controlUD;
        truckControlLR = (kFlipTruckGrindControl ? -1.0f : 1.0f) * controlLR;
    }
    else
    {
        truckControlLR = 0.0f;
        truckControlUD = 0.0f;
    }

    cVarFloatRef &smoothnessUD = isLimited ? kTruckGrindControlClampedSmoothness : kTruckGrindControlSmoothness;
    mTruckGrindControlLR = (1.0f - kTruckGrindControlSmoothness) * truckControlLR + kTruckGrindControlSmoothness * mTruckGrindControlLR;
    mTruckGrindControlUD = (1.0f - smoothnessUD) * truckControlUD + smoothnessUD * mTruckGrindControlUD;

    const float smoothedLR = mTruckGrindControlLR;
    const float smoothedUD = mTruckGrindControlUD;
    mTruckGrindControlLR = rw::math::vpu::Abs(smoothedLR) < 0.0001f ? 0.0f : smoothedLR;
    mTruckGrindControlUD = rw::math::vpu::Abs(smoothedUD) < 0.0001f ? 0.0f : smoothedUD;

    grindInvestigation_outArg->mTruckGrindControlLR = mTruckGrindControlLR;
    grindInvestigation_outArg->mTruckGrindControlUD = mTruckGrindControlUD;
}

} // namespace Physics
} // namespace Sk8
