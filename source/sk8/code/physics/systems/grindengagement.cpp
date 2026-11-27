// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::GrindEngagement: how the skater engages a grind (the velocity change onto the grind, how hard the
/// impact was) and the wipeouts that rule a grind out.
#include "grindengagement.h"

#include "generated/attribsys/classes/physics_grinds.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "physics/grindutils.h"
#include "physics/privatephysdata.h"
#include "physics/systems/physicswipeout.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

namespace Sk8 {
namespace Physics {

/**
  \brief Constructor.
  \param processedPhysIn  The processed physics input.
  \param wipeout          The wipeout system the grind wipeouts are requested from.
*/
// 0x82DCFCE8
#line 22
GrindEngagement::GrindEngagement(ProcessedPhysIn *processedPhysIn, Physics::Wipeout *wipeout)
: mProcessedPhysIn(processedPhysIn),
  mWipeout(wipeout),
  mTipslideGrabTimer(0)
{
}

/**
  \brief Updates the engagement of the grind being investigated: the tip slide grab, then, while the grind stays
         possible, the engagement velocity and the impact.
  \param grindInvestigation_outArg  The grind investigation; receives the results.
*/
// 0x82DE8CE8
#line 29
void GrindEngagement::Update(GrindInvestigation *grindInvestigation_outArg)
{
    grindInvestigation_outArg->mGrindImpactSpeed = 0.0f;
    ConsiderGrabbingTipslide(grindInvestigation_outArg);

    if (grindInvestigation_outArg->mIsGrindPossible)
    {
        const rw::math::vpu::Vector3 engagementDV = DecideEngagement(grindInvestigation_outArg);
        if (grindInvestigation_outArg->mIsGrindPossible)
        {
            MeasureImpact(grindInvestigation_outArg, engagementDV);
        }
    }
}

#line 52
static cVarFloatRef kMaxDropInSpeed("Physics_Grinds_Engagement", "kMaxDropInSpeed", "Max Drop In Speed", 1.45f, 0.0, 5.0, NULL);

/**
  \brief The fastest deck speed a drop-in onto a grind is taken at.
  \return kMaxDropInSpeed.
*/
// 0x82DD2E10
#line 54
float GrindEngagement::GetMaxDropInSpeed()
{
    return kMaxDropInSpeed;
}

/**
  \brief Whether the skater is dropping in: balancing at all and slower than kMaxDropInSpeed.
  \return True for a drop-in.
*/
// 0x82DD2E30
#line 61
bool GrindEngagement::DropCondition() const
{
    return mProcessedPhysIn->mBalance != 0.0f && mProcessedPhysIn->mDeckSpeed < kMaxDropInSpeed;
}

#line 69
static cVarFloatRef kGroundEngagement5050("Physics_States_5050", "kGroundEngagement5050", "Ground Engagement Stickyness", 0.2f, 0.0, 1.0, NULL);
static cVarFloatRef kGroundEngagementBoardslide("Physics_States_Boardslide", "kGroundEngagementBoardslide", "Ground Engagement Stickyness", 0.1f, 0.0, 1.0, NULL);
static cVarFloatRef kGroundEngagementTipslide("Physics_States_Tipslide", "kGroundEngagementTipslide", "Ground Engagement Stickyness", 0.4f, 0.0, 1.0, NULL);
static cVarFloatRef kGroundEngagement5_O("Physics_States_5_O", "kGroundEngagement5_O", "Ground Engagement Stickyness", 0.2f, 0.0, 1.0, NULL);
static cVarFloatRef kGroundEngagementBackslash("Physics_States_Backslash", "kGroundEngagementBackslash", "Ground Engagement Stickyness", 0.2f, 0.0, 1.0, NULL);

static cVarFloatRef kAirEngagement5050("Physics_States_5050", "kAirEngagement5050", "Air Engagement Stickyness", 0.4f, 0.0, 1.0, NULL);
static cVarFloatRef kAirEngagementBoardslide("Physics_States_Boardslide", "kAirEngagementBoardslide", "Air Engagement Stickyness", 0.2f, 0.0, 1.0, NULL);
static cVarFloatRef kAirEngagementTipslide("Physics_States_Tipslide", "kAirEngagementTipslide", "Air Engagement Stickyness", 0.8f, 0.0, 1.0, NULL);
static cVarFloatRef kAirEngagement5_O("Physics_States_5_O", "kAirEngagement5_O", "Air Engagement Stickyness", 0.4f, 0.0, 1.0, NULL);
static cVarFloatRef kAirEngagementBackslash("Physics_States_Backslash", "kAirEngagementBackslash", "Air Engagement Stickyness", 0.8f, 0.0, 1.0, NULL);

/**
  \brief Decides whether the grind state engages, from the ground or the air, and with what velocity: the velocity
         blends towards the grind by the grind type's stickiness (from the ground the deck velocity's part along the
         grind, more so the steeper the approach; from the air the centre of mass velocity without its part across
         the grind). Off balance across the grind it does not engage, and from the air that is a wipeout.
  \param grindInvestigation_outArg  The grind investigation; receives mShouldGrindStateEngage and
                                    mEngagementVelocity, and loses mIsGrindPossible when off balance.
  \return                           The velocity change of the engagement (zero when it does not engage).
*/
// 0x82DDCD00
#line 84
rw::math::vpu::Vector3 GrindEngagement::DecideEngagement(GrindInvestigation *grindInvestigation_outArg)
{
    const ProcessedPhysIn *processedPhysIn = mProcessedPhysIn;
    const ePhysicsCategory physicsCategory = processedPhysIn->mPhysicsCategory;
    grindInvestigation_outArg->mShouldGrindStateEngage = false;
    rw::math::vpu::Vector3 engagementDV = rw::math::vpu::GetVector3_Zero();
    const bool fromGround = physicsCategory == PHYSICS_CATEGORY_GROUND;

    if (fromGround || physicsCategory == PHYSICS_CATEGORY_AIR)
    {
        if (CheckForOffBalance(grindInvestigation_outArg))
        {
            if (!fromGround)
            {
                Wipeout(grindInvestigation_outArg, Physics::Wipeout::kWipeoutOffBalanceGrind);
            }
            grindInvestigation_outArg->mIsGrindPossible = false;
        }
        else
        {
            grindInvestigation_outArg->mShouldGrindStateEngage = true;
            const rw::math::vpu::Vector3 grindSide = rw::math::vpu::Cross(grindInvestigation_outArg->mGrindNormal, grindInvestigation_outArg->mGrindDir);

            if (fromGround)
            {
                float engagement;
                switch (grindInvestigation_outArg->mGrindType)
                {
                case GRIND_TYPE_5050: engagement = kGroundEngagement5050; break;
                case GRIND_TYPE_BOARDSLIDE: engagement = kGroundEngagementBoardslide; break;
                case GRIND_TYPE_5_O: engagement = kGroundEngagement5_O; break;
                case GRIND_TYPE_BACKSLASH: engagement = DropCondition() ? 1.0f : kGroundEngagementBackslash; break;
                case GRIND_TYPE_TIPSLIDE: engagement = DropCondition() ? 1.0f : kGroundEngagementTipslide; break;
                default:
                    engagement = 0.0f;
















                    XCORE_ASSERT(0); // a grind type without ground engagement
                    break;
                }

                // A steeper approach sticks more.
                const float verticalApproach = GrindUtils::CalcVerticalApproach(grindInvestigation_outArg->mGrindDir, processedPhysIn->mVelocity);
                const float verticalHelp = TheGlobalAttributeCollection::Get().physics_grinds_default->VertEngagementHelpVsVelY().Evaluate(verticalApproach);
                engagement = rw::math::vpu::Min(1.0f, verticalHelp * (1.0f - engagement) + engagement);

                grindInvestigation_outArg->mEngagementVelocity = grindInvestigation_outArg->mGrindDir * rw::math::vpu::Dot(processedPhysIn->mVelocity, grindInvestigation_outArg->mGrindDir) * engagement
                                                                 + processedPhysIn->mVelocity * (1.0f - engagement);
                engagementDV = grindInvestigation_outArg->mEngagementVelocity - processedPhysIn->mVelocity;
            }
            else
            {
                float engagement;
                switch (grindInvestigation_outArg->mGrindType)
                {
                case GRIND_TYPE_5050: engagement = kAirEngagement5050; break;
                case GRIND_TYPE_BOARDSLIDE: engagement = kAirEngagementBoardslide; break;
                case GRIND_TYPE_TIPSLIDE: engagement = kAirEngagementTipslide; break;
                case GRIND_TYPE_5_O: engagement = kAirEngagement5_O; break;
                case GRIND_TYPE_BACKSLASH: engagement = kAirEngagementBackslash; break;
                default:
                    engagement = 0.0f;
















                    XCORE_ASSERT(0); // a grind type without air engagement
                    break;
                }

                const rw::math::vpu::Vector3 &comVelocity = processedPhysIn->mCentreOfMassVelocity;
                grindInvestigation_outArg->mEngagementVelocity = (comVelocity - grindSide * rw::math::vpu::Dot(comVelocity, grindSide)) * engagement + comVelocity * (1.0f - engagement);
                engagementDV = grindInvestigation_outArg->mEngagementVelocity - comVelocity;
            }
        }
    }

    return engagementDV;
}

#line 193
static cVarFloatRef kGrindSkewWipeoutFraction("Physics_Grinds", "kGrindSkewWipeoutFraction", "Grind Skew Wipeout Fraction", 0.75, 0.0, 1.0, NULL);
static cVarFloatRef kHorizontalGrindWipeoutSpeed("Physics_Grinds", "kHorizontalGrindWipeoutSpeed", "Horizontal Grind Wipeout Speed", 7.0, 0.0, 10.0, NULL);

/**
  \brief Measures how hard the grind is hit: too hard an engagement, or hitting the grind too fast across it (on a
         thin rail, or towards the high side), is a wipeout.
  \param grindInvestigation_outArg  The grind investigation; receives mGrindImpactSpeed, and loses mIsGrindPossible
                                    on a wipeout.
  \param engagementDV               The velocity change of the engagement.
*/
// 0x82DDD2C0
#line 197
void GrindEngagement::MeasureImpact(GrindInvestigation *grindInvestigation_outArg, const rw::math::vpu::Vector3 &engagementDV)
{
    if (grindInvestigation_outArg->mShouldGrindStateEngage)
    {
        grindInvestigation_outArg->mGrindImpactSpeed = rw::math::vpu::Magnitude(engagementDV);
        if (grindInvestigation_outArg->mGrindImpactSpeed > TheGlobalAttributeCollection::Get().physics_wipeout_default->Wipeout_AirMaxSpeedIntoCollisionNearGrind())
        {
            Wipeout(grindInvestigation_outArg, Physics::Wipeout::kWipeoutHardGrindEngagement);
        }

        // The horizontal velocity across the grind.
        const rw::math::vpu::Vector3 velocity = mProcessedPhysIn->mVelocity;
        rw::math::vpu::Vector3 acrossVelocity = grindInvestigation_outArg->mGrindDir * rw::math::vpu::Dot(grindInvestigation_outArg->mGrindDir, velocity) - velocity;
        acrossVelocity.SetY(0.0f);
        if (static_cast<float>(rw::math::vpu::Dot(acrossVelocity, acrossVelocity)) > kHorizontalGrindWipeoutSpeed * kHorizontalGrindWipeoutSpeed)
        {
            if (grindInvestigation_outArg->mGrindGeometry.mGrindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL
                || rw::math::vpu::Dot(velocity, grindInvestigation_outArg->mGrindGeometry.mHighSideDir) > 0.0f)
            {
                Wipeout(grindInvestigation_outArg, Physics::Wipeout::kWipeoutHardHorizontalGrind);
            }
        }
    }
}

#line 232
static cVarIntRef kTipslideGrabFrames("Physics_Grinds", "kTipslideGrabFrames", "Tipslide Grab Frames", 8, 0, 60, NULL);
static cVarFloatRef kTipslideGrabSlow("Physics_Grinds", "kTipslideGrabSlow", "Tipslide Grab Slow", 1.8f, 0.0, 10.0, NULL);

/**
  \brief Grabs a tip slide entered fast from a non-specific state or a 5-0: the grab holds for kTipslideGrabFrames
         frames after the last such frame.
  \param grindInvestigation_outArg  The grind investigation; receives mGrabTipslide.
*/
// 0x82DD2E88
#line 236
void GrindEngagement::ConsiderGrabbingTipslide(GrindInvestigation *grindInvestigation_outArg)
{
    const bool grabTipslide = grindInvestigation_outArg->mIsGrindPossible && grindInvestigation_outArg->mGrindType == GRIND_TYPE_TIPSLIDE
                              && (mProcessedPhysIn->mPhysicsState == PHYSICS_STATE_NONSPECIFIC || mProcessedPhysIn->mPhysicsState == PHYSICS_STATE_GRIND_5_O)
                              && mProcessedPhysIn->mDeckSpeed > kTipslideGrabSlow;

    int grabTimer;
    if (grabTipslide)
    {
        grabTimer = kTipslideGrabFrames;
    }
    else
    {
        grabTimer = mTipslideGrabTimer - 1;
        if (grabTimer < 0)
        {
            grabTimer = 0;
        }
    }
    mTipslideGrabTimer = grabTimer;
    grindInvestigation_outArg->mGrabTipslide = grabTimer > 0;
}

#line 249
static cVarFloatRef kOffBalanceGrindThresh("Physics_Grinds", "kOffBalanceGrindThresh", "Off Balance Grind Thresh", 0.5, 0.0, 1.0, NULL);

/**
  \brief Whether the skater leans too far along the grind direction to take it.
  \param grindInvestigation_outArg  The grind investigation.
  \return                           True when off balance.
*/
// 0x82DD2F60
#line 251
bool GrindEngagement::CheckForOffBalance(const GrindInvestigation *grindInvestigation_outArg) const
{
    return static_cast<float>(rw::math::vpu::Abs(rw::math::vpu::Dot(mProcessedPhysIn->mUpVector, grindInvestigation_outArg->mGrindDir))) > kOffBalanceGrindThresh;
}

/**
  \brief Rules the grind out and requests a wipeout.
  \param grindInvestigation_outArg  The grind investigation; loses mIsGrindPossible.
  \param wipeoutType                The wipeout to request.
*/
// 0x82DCFD08
#line 262
void GrindEngagement::Wipeout(GrindInvestigation *grindInvestigation_outArg, Physics::Wipeout::WipeoutType wipeoutType)
{
    grindInvestigation_outArg->mIsGrindPossible = false;
    mProcessedPhysIn->mIsWipingOut = true;
    mWipeout->RegisterWipeoutRequest(wipeoutType);
}

} // namespace Physics
} // namespace Sk8
