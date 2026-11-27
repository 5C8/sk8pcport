// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::RumbleManager: the controller rumble of one skater, from its physics output: the
/// surface it rides, brakes or grinds on, and the impacts of its skeleton, deck, landings, pushes and
/// slides, sent to the controller as rumble messages.

#include "rumblemanager.h"

#include "debug/debugoverlay.h"
#include "generated/eventsys/messages/cmsgrumble.h"
#include "generated/eventsys/messages/cmsgrumblechannel.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/core/confman/consolevar.h"
#include "sim/sim.h"
#include "util/globalattributecollection.h"
#include "util/pointgraph.h"

namespace Sk8 {
namespace Input {

/// Debug: draws the rumble inputs and outputs and their graphs.
#line 25
static cVarBoolRef kRumbleDebug("Input_Hardware_Vibrataion", "kRumbleDebug", "Rumble Debug", false, NULL);

/// The global attribute collection, whose rumble_default holds the rumble tuning shared by every skater.
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributes;

/**
  \brief Creates the surface mapper and the debug graphs (impact, high and low frequency of each rumble).
*/
// 0x82A45D18
RumbleManager::RumbleManager()
    : mSigSkelImpact(400, 100, 150, 100, 3)
    , mSigSkelHigh(550, 100, 150, 100, 3)
    , mSigSkelLow(700, 100, 150, 100, 3)
    , mSigLandingImpact(400, 210, 150, 100, 3)
    , mSigLandingHigh(550, 210, 150, 100, 3)
    , mSigLandingLow(700, 210, 150, 100, 3)
    , mSigPushSpeed(850, 210, 150, 100, 3)
    , mSigDeckImpact(400, 320, 150, 100, 3)
    , mSigDeckHigh(550, 320, 150, 100, 3)
    , mSigDeckLow(700, 320, 150, 100, 3)
    , mSigSlideImpact(400, 430, 150, 100, 3)
    , mSigSlideHigh(550, 430, 150, 100, 3)
    , mSigSlideLow(700, 430, 150, 100, 3)
    , mSigSurfaceSpeed(400, 540, 150, 100, 3)
    , mSigSurfaceHigh(550, 540, 150, 100, 3)
    , mSigSurfaceLow(700, 540, 150, 100, 3)
    , mSigWobble(850, 540, 150, 100, 3)
#line 49
{
}

// 0x82A41C38
RumbleManager::~RumbleManager()
#line 52
{
}

/**
  \brief Sends this frame's rumble of the skater; with kRumbleDebug on, draws the graphs.
  \param physOut   The skater's physics output.
  \param playerId  The skater's player (the controller the rumble goes to).
*/
// 0x82A4AF60
void RumbleManager::Update(const Sk8::Physics::PhysOut *physOut, int playerId)
#line 56
{
    UpdateSurface(physOut, playerId);
    UpdateImpactStatus(physOut, playerId);

    if (kRumbleDebug)
    {
        Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
        debugOverlay.DrawText2D(400, 90, xcore::tRGBA::kWhite, true, "Impact");
        debugOverlay.DrawText2D(550, 90, xcore::tRGBA::kWhite, true, "High");
        debugOverlay.DrawText2D(700, 90, xcore::tRGBA::kWhite, true, "Low");

        mSigSkelImpact.Draw();
        mSigSkelHigh.Draw();
        mSigSkelLow.Draw();
        mSigLandingImpact.Draw();
        mSigLandingHigh.Draw();
        mSigLandingLow.Draw();
        mSigPushSpeed.Draw();
        mSigDeckImpact.Draw();
        mSigDeckHigh.Draw();
        mSigDeckLow.Draw();
        mSigSlideImpact.Draw();
        mSigSlideHigh.Draw();
        mSigSlideLow.Draw();
        mSigSurfaceSpeed.Draw();
        mSigSurfaceHigh.Draw();
        mSigSurfaceLow.Draw();
        mSigWobble.Draw();
    }
}

/**
  \brief The rumble of the surface: grinding (trucks, then deck), foot or manual braking, or riding
         on the ground, scaled by the surface speed between the situation's min_speed and max_speed,
         plus the speed wobble; sent as a rumble message when there is any.
  \param physOut   The skater's physics output.
  \param playerId  The skater's player.
*/
// 0x82A482F8
void RumbleManager::UpdateSurface(const Sk8::Physics::PhysOut *physOut, int playerId)
{
    tRumbleInfo rumbleInfo(0.0f, 0.0f, 0.0f);
    float maxSpeed = 0.0f;
    float minSpeed = 0.0f;

    const Physics::eFilteredPhysicsState filteredState = physOut->GetFiltered()->GetFilteredPhysicsState();
    if (filteredState == Physics::FILTERED_PHYSICS_STATE_GRIND)
    {
        // The trucks: the front one when it touches, else the back one.
        const Physics::PhysOut_Collision *collision = physOut->GetCollision();
        if (collision->GetIsFrontTruckInContact())
        {
            const Attrib::Gen::rumble &grindTruckAtts = mDataMapper.GetGrindTruckAtts();
            maxSpeed = grindTruckAtts.max_speed();
            minSpeed = grindTruckAtts.min_speed();
            rumbleInfo = mDataMapper.GetGrindSurfaceRumble(grindTruckAtts, collision->GetFrontTruckAudioSurfaceType());
        }
        else if (collision->GetIsBackTruckInContact())
        {
            const Attrib::Gen::rumble &grindTruckAtts = mDataMapper.GetGrindTruckAtts();
            maxSpeed = grindTruckAtts.max_speed();
            minSpeed = grindTruckAtts.min_speed();
            rumbleInfo = mDataMapper.GetGrindSurfaceRumble(grindTruckAtts, collision->GetBackTruckAudioSurfaceType());
        }

        // The deck, when it touches, wins over the trucks.
        if (physOut->GetCollision()->GetIsDeckInContact())
        {
            const Attrib::Gen::rumble &grindDeckAtts = mDataMapper.GetGrindDeckAtts();
            maxSpeed = grindDeckAtts.max_speed();
            minSpeed = grindDeckAtts.min_speed();
            rumbleInfo = mDataMapper.GetGrindSurfaceRumble(grindDeckAtts, physOut->GetCollision()->GetDeckAudioSurfaceType());
        }
    }
    else if (physOut->GetState()->GetIsFootBraking())
    {
        const Attrib::Gen::rumble &brakeFootAtts = mDataMapper.GetBrakeFootAtts();
        maxSpeed = brakeFootAtts.max_speed();
        minSpeed = brakeFootAtts.min_speed();
        rumbleInfo = mDataMapper.GetPhysSurfaceRumble(brakeFootAtts, physOut->GetCollision()->GetPhysicsSurfaceType());
    }
    else if (physOut->GetState()->GetIsManualBraking())
    {
        const Attrib::Gen::rumble &brakeDeckAtts = mDataMapper.GetBrakeDeckAtts();
        maxSpeed = brakeDeckAtts.max_speed();
        minSpeed = brakeDeckAtts.min_speed();
        rumbleInfo = mDataMapper.GetPhysSurfaceRumble(brakeDeckAtts, physOut->GetCollision()->GetPhysicsSurfaceType());
    }
    else if (filteredState == Physics::FILTERED_PHYSICS_STATE_GROUND)
    {
        // Riding: the surface under the front left wheel.
        const Attrib::Gen::rumble &ridingAtts = mDataMapper.GetRidingAtts();
        maxSpeed = ridingAtts.max_speed();
        minSpeed = ridingAtts.min_speed();
        rumbleInfo = mDataMapper.GetAudioSurfaceRumble(ridingAtts, physOut->GetCollision()->GetWheelAudioSurfaceType(Physics::WHEEL_FRONT_LEFT));
    }

    // Scale the strengths with the surface speed between min_speed and max_speed.
    const Physics::PhysOut_SkateboardMotion *skateboardMotion = physOut->GetSkateboardMotion();
    float speedScale = 0.0f;
    const float surfaceSpeed = skateboardMotion->GetSkateboardSurfaceSpeed();
    if (surfaceSpeed > minSpeed && maxSpeed > minSpeed)
    {
        speedScale = (surfaceSpeed - minSpeed) / (maxSpeed - minSpeed);
    }

    rumbleInfo.LowFreq *= speedScale;
    rumbleInfo.HighFreq *= speedScale;

    // The speed wobble adds its own rumble, from its tilt between wobble_min and wobble_max.
    float wobble = 0.0f;
    const float wobbleTilt = fabsf(skateboardMotion->GetSpeedWobbleTilt());
    const Attrib::Gen::rumble &rumbleDefault = (*TheGlobalAttributes::Get().rumble_default);
    const float wobbleMin = rumbleDefault.wobble_min();
    const float wobbleMax = rumbleDefault.wobble_max();
    if (wobbleTilt > wobbleMin && wobbleMax > wobbleMin)
    {
        wobble = (wobbleTilt - wobbleMin) / (wobbleMax - wobbleMin);

        rumbleInfo.HighFreq += rumbleDefault.wobble_high_freq().Evaluate(wobble);
        rumbleInfo.LowFreq += (*TheGlobalAttributes::Get().rumble_default).wobble_low_freq().Evaluate(wobble);
    }

    if (kRumbleDebug)
    {
        Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
        debugOverlay.DrawText2D(350, 560, xcore::tRGBA::kWhite, true, "Surface");
        debugOverlay.DrawText2D(350, 580, xcore::tRGBA::kWhite, true, "%.4f", surfaceSpeed);
        debugOverlay.DrawText2D(350, 600, xcore::tRGBA::kWhite, true, "%.4f", speedScale);
        debugOverlay.DrawText2D(570, 600, xcore::tRGBA::kWhite, true, "%.4f", rumbleInfo.HighFreq);
        debugOverlay.DrawText2D(720, 600, xcore::tRGBA::kWhite, true, "%.4f", rumbleInfo.LowFreq);
        debugOverlay.DrawText2D(870, 560, xcore::tRGBA::kWhite, true, "Wobble");
        debugOverlay.DrawText2D(870, 580, xcore::tRGBA::kWhite, true, "%.4f", wobbleTilt);
        debugOverlay.DrawText2D(870, 600, xcore::tRGBA::kWhite, true, "%.4f", wobble);
        mSigSurfaceSpeed.Update(speedScale);
        mSigSurfaceHigh.Update(rumbleInfo.HighFreq);
        mSigSurfaceLow.Update(rumbleInfo.LowFreq);
        mSigWobble.Update(wobble);
    }

    if (rumbleInfo != 0.0f && rumbleInfo.Decay != 0.0f)
    {
        cMsgRumble msg(rumbleInfo.LowFreq, rumbleInfo.HighFreq, rumbleInfo.Decay, playerId);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief The rumbles of the impacts, one per rumble channel: the skeleton's contacts (lessened by
         skeleton_bump_scale unless the skater wipes out), the landing (or, on the ground, the push),
         the deck's contact and the wheels' slide; each from its point graphs at the impact's position
         between its min and max, and sent when there is any. In the air the slide channel is sent
         even when empty, which stops it.
  \param physOut   The skater's physics output.
  \param playerId  The skater's player.
*/
// 0x82A489C0
void RumbleManager::UpdateImpactStatus(const Sk8::Physics::PhysOut *physOut, int playerId)
#line 242
{
    // The skeleton: the sum of the contact forces of its parts.
    float skeletonForce = 0.0f;
    const Physics::SkeletonCollisionInfoAudio &skeletonCollision = physOut->GetAudio()->GetAveragedSkeletonCollisionInfo();
    const Physics::eFilteredPhysicsState filteredState = physOut->GetFiltered()->GetFilteredPhysicsState();
    for (int part = 0; part < Physics::NUM_SKELETON_COLLISION_PARTS; ++part)
    {
        skeletonForce += skeletonCollision.GetContactForce(static_cast<Physics::SkeletonCollisionPart>(part));
    }

    const Attrib::Gen::rumble &rumbleDefault = (*TheGlobalAttributes::Get().rumble_default);
    float skeletonImpact = 0.0f;
    tRumbleInfo skeletonRumble(0.0f, 0.0f, 0.0f);
    const float skeletonMin = rumbleDefault.skeleton_min();
    const float skeletonMax = rumbleDefault.skeleton_max();
    if (skeletonForce > skeletonMin && skeletonMax > skeletonMin)
    {
        skeletonImpact = (skeletonForce - skeletonMin) / (skeletonMax - skeletonMin);
        skeletonRumble.Set((*TheGlobalAttributes::Get().rumble_default).skeleton_high_freq().Evaluate(skeletonImpact), rumbleDefault.skeleton_low_freq().Evaluate(skeletonImpact), rumbleDefault.skeleton_decay());

        // Bumps while riding rumble less than a wipe-out.
        if (filteredState != Physics::FILTERED_PHYSICS_STATE_WIPEOUT && !physOut->GetState()->GetPhysicsRequestsWipeout())
        {
            const float bumpScale = (*TheGlobalAttributes::Get().rumble_default).skeleton_bump_scale();
            skeletonRumble.LowFreq *= bumpScale;
            skeletonRumble.HighFreq *= bumpScale;
        }
    }

    // A landing (the speed along the ground's normal), or a push.
    tRumbleInfo landingRumble(0.0f, 0.0f, 0.0f);
    float landingSpeed = 0.0f;
    float landingImpact = 0.0f;
    float pushAcceleration = 0.0f;
    float pushImpact = 0.0f;
    if (filteredState == Physics::FILTERED_PHYSICS_STATE_GROUND && physOut->GetState()->GetPhysicsStateCategory() == Physics::PHYSICS_CATEGORY_AIR)
    {
        landingSpeed = rw::math::vpu::Abs(rw::math::vpu::Dot(physOut->GetSystemReckoning()->GetCentreOfMassVelocity(), physOut->GetGround()->GetGroundUpVector())).GetFloat();

        const Attrib::Gen::rumble &landingDefault = (*TheGlobalAttributes::Get().rumble_default);
        const float landingMin = landingDefault.landing_min();
        const float landingMax = landingDefault.landing_max();
        if (landingSpeed > landingMin && landingMax > landingMin)
        {
            landingImpact = (landingSpeed - landingMin) / (landingMax - landingMin);
            landingRumble.Set((*TheGlobalAttributes::Get().rumble_default).landing_high_freq().Evaluate(landingImpact), landingDefault.landing_low_freq().Evaluate(landingImpact), landingDefault.landing_decay());
        }
    }
    else if (physOut->GetSkateboardMotion()->GetIsPhysicallyPushing())
    {
        pushAcceleration = rw::math::vpu::Magnitude(physOut->GetSkateboardMotion()->GetEmpericalDeckAcceleration()).GetFloat();

        const Attrib::Gen::rumble &pushDefault = (*TheGlobalAttributes::Get().rumble_default);
        const float pushMin = pushDefault.push_min();
        const float pushMax = pushDefault.push_max();
        if (pushAcceleration > pushMin && pushMax > pushMin)
        {
            pushImpact = (pushAcceleration - pushMin) / (pushMax - pushMin);
            landingRumble.Set((*TheGlobalAttributes::Get().rumble_default).push_high_freq().Evaluate(pushImpact), pushDefault.push_low_freq().Evaluate(pushImpact), pushDefault.push_decay());
        }
    }

    // The deck's contact and the wheels' slide (not while grinding or wiping out).
    tRumbleInfo deckRumble(0.0f, 0.0f, 0.0f);
    float deckForce = 0.0f;
    bool stopSlide = false;
    float deckImpact = 0.0f;
    tRumbleInfo slideRumble(0.0f, 0.0f, 0.0f);
    float slideForce = 0.0f;
    float slideImpact = 0.0f;
    if (filteredState != Physics::FILTERED_PHYSICS_STATE_WIPEOUT && filteredState != Physics::FILTERED_PHYSICS_STATE_GRIND)
    {
        deckForce = physOut->GetAudio()->GetAveragedDeckContactForce();

        const Attrib::Gen::rumble &deckDefault = (*TheGlobalAttributes::Get().rumble_default);
        const float deckMin = deckDefault.deck_min();
        const float deckMax = deckDefault.deck_max();
        if (deckForce > deckMin && deckMax > deckMin)
        {
            deckImpact = (deckForce - deckMin) / (deckMax - deckMin);
            deckRumble.Set((*TheGlobalAttributes::Get().rumble_default).deck_high_freq().Evaluate(deckImpact), deckDefault.deck_low_freq().Evaluate(deckImpact), deckDefault.deck_decay());
        }

        if (filteredState == Physics::FILTERED_PHYSICS_STATE_AIR)
        {
            stopSlide = true;
        }
        else
        {
            slideForce = physOut->GetAudio()->GetWheelSlide();

            const Attrib::Gen::rumble &slideDefault = (*TheGlobalAttributes::Get().rumble_default);
            const float slideMin = slideDefault.slide_min();
            const float slideMax = slideDefault.slide_max();
            if (slideForce > slideMin && slideMax > slideMin)
            {
                slideImpact = (slideForce - slideMin) / (slideMax - slideMin);
                slideRumble.Set((*TheGlobalAttributes::Get().rumble_default).slide_high_freq().Evaluate(slideImpact), (*TheGlobalAttributes::Get().rumble_default).slide_low_freq().Evaluate(slideImpact), (*TheGlobalAttributes::Get().rumble_default).slide_decay());
            }
        }
    }

    if (skeletonRumble != 0.0f && skeletonRumble.Decay != 0.0f)
    {
        cMsgRumbleChannel msg(skeletonRumble.LowFreq, skeletonRumble.HighFreq, skeletonRumble.Decay, kSkeletonChannel, playerId);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    if (deckRumble != 0.0f && deckRumble.Decay != 0.0f)
    {
        cMsgRumbleChannel msg(deckRumble.LowFreq, deckRumble.HighFreq, deckRumble.Decay, kDeckChannel, playerId);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    if (landingRumble != 0.0f && landingRumble.Decay != 0.0f)
    {
        cMsgRumbleChannel msg(landingRumble.LowFreq, landingRumble.HighFreq, landingRumble.Decay, kLandingChannel, playerId);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    if ((slideRumble != 0.0f && slideRumble.Decay != 0.0f) || stopSlide)
    {
        cMsgRumbleChannel msg(slideRumble.LowFreq, slideRumble.HighFreq, slideRumble.Decay, kSlideChannel, playerId);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }

    if (kRumbleDebug)
    {
        Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
        debugOverlay.DrawText2D(350, 160, xcore::tRGBA::kWhite, true, "Skel Imp");
        debugOverlay.DrawText2D(350, 180, xcore::tRGBA::kWhite, true, "%.4f", skeletonForce);
        debugOverlay.DrawText2D(350, 200, xcore::tRGBA::kWhite, true, "%.4f", skeletonImpact);
        debugOverlay.DrawText2D(570, 200, xcore::tRGBA::kWhite, true, "%.4f", skeletonRumble.HighFreq);
        debugOverlay.DrawText2D(720, 200, xcore::tRGBA::kWhite, true, "%.4f", skeletonRumble.LowFreq);

        debugOverlay.DrawText2D(350, 270, xcore::tRGBA::kWhite, true, "Landing Imp");
        debugOverlay.DrawText2D(350, 290, xcore::tRGBA::kWhite, true, "%.4f", landingSpeed);
        debugOverlay.DrawText2D(350, 310, xcore::tRGBA::kWhite, true, "%.4f", landingImpact);
        debugOverlay.DrawText2D(570, 310, xcore::tRGBA::kWhite, true, "%.4f", landingRumble.HighFreq);
        debugOverlay.DrawText2D(720, 310, xcore::tRGBA::kWhite, true, "%.4f", landingRumble.LowFreq);

        debugOverlay.DrawText2D(870, 270, xcore::tRGBA::kWhite, true, "Push");
        debugOverlay.DrawText2D(870, 290, xcore::tRGBA::kWhite, true, "%.4f", pushAcceleration);
        debugOverlay.DrawText2D(870, 310, xcore::tRGBA::kWhite, true, "%.4f", pushImpact);

        debugOverlay.DrawText2D(350, 380, xcore::tRGBA::kWhite, true, "Deck Imp");
        debugOverlay.DrawText2D(350, 400, xcore::tRGBA::kWhite, true, "%.4f", deckForce);
        debugOverlay.DrawText2D(350, 420, xcore::tRGBA::kWhite, true, "%.4f", deckImpact);
        debugOverlay.DrawText2D(570, 420, xcore::tRGBA::kWhite, true, "%.4f", deckRumble.HighFreq);
        debugOverlay.DrawText2D(720, 420, xcore::tRGBA::kWhite, true, "%.4f", deckRumble.LowFreq);

        debugOverlay.DrawText2D(350, 490, xcore::tRGBA::kWhite, true, "Slide Force");
        debugOverlay.DrawText2D(350, 510, xcore::tRGBA::kWhite, true, "%.4f", slideForce);
        debugOverlay.DrawText2D(350, 530, xcore::tRGBA::kWhite, true, "%.4f", slideImpact);
        debugOverlay.DrawText2D(570, 530, xcore::tRGBA::kWhite, true, "%.4f", slideRumble.HighFreq);
        debugOverlay.DrawText2D(720, 530, xcore::tRGBA::kWhite, true, "%.4f", slideRumble.LowFreq);

        mSigSkelImpact.Update(skeletonImpact);
        mSigSkelHigh.Update(skeletonRumble.HighFreq);
        mSigSkelLow.Update(skeletonRumble.LowFreq);
        mSigDeckImpact.Update(deckImpact);
        mSigDeckHigh.Update(deckRumble.HighFreq);
        mSigDeckLow.Update(deckRumble.LowFreq);
        mSigLandingImpact.Update(landingImpact);
        mSigLandingHigh.Update(landingRumble.HighFreq);
        mSigLandingLow.Update(landingRumble.LowFreq);
        mSigPushSpeed.Update(pushImpact);
        mSigSlideImpact.Update(slideImpact);
        mSigSlideHigh.Update(slideRumble.HighFreq);
        mSigSlideLow.Update(slideRumble.LowFreq);
    }
}

} // namespace Input
} // namespace Sk8
