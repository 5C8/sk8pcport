// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Animation: derives the animation part of the physics output (current and completed trick
/// names, animation turn, lean, quickness and holding, body tilt, deck acceleration in ground space).
#include "animconditioner.h"

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/output/data/physout_trick.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "util/debuggraphxy.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Physics {

#line 31
static cVarBoolRef kDrawCarveInfo("Physics_Animation", "kDrawCarveInfo", "Draw Carve Info", false, NULL);
static cVarBoolRef kDrawTiltInfo("Physics_Animation", "kDrawTiltInfo", "Draw Tilt Info", false, NULL);

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/**
  \brief Sets up the turn and lean filters from the animation attributes and the two debug graphs.
  \param physOut  The physics output it conditions.
*/
// 0x82D6C548
#line 36
PhysOutConditioner_Animation::PhysOutConditioner_Animation(PhysOut *physOut)
    : IPhysOutConditioner(physOut),
      mPreviousFrameAnimData(),
      mDirectionFilter(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnDirFilter(), 0.0f),
      mDirectionFilterSlow(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnDirFilterSlow(), 0.0f),
      mLeanFilter(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnLeanFilter(), 0.0f),
      mLeanFilterSlow(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnLeanFilterSlow(), 0.0f),
      mDebugGraph1(new (kMemCategory_Physics, "Debug Graph", EA::Allocator::MEM_PERM) Sk8::util::DebugGraphXY(880, 300, 320, 160, 160)),
      mDebugGraph2(new (kMemCategory_Physics, "Debug Graph", EA::Allocator::MEM_PERM) Sk8::util::DebugGraphXY(880, 500, 320, 160, 160))
{
    Reset();
}

/**
  \brief Frees the debug graphs.
*/
// 0x82D5A6C8
#line 50
PhysOutConditioner_Animation::~PhysOutConditioner_Animation()
{
    delete mDebugGraph1;
    delete mDebugGraph2;
}

/**
  \brief Forgets the history: nose along x, no tilt, lean, quickness or holding, filters at zero and no trick.
*/
// 0x82D66030
#line 58
void PhysOutConditioner_Animation::Reset()
{
    mLastNoseDir = rw::math::vpu::GetVector3_XAxis();
    mLastBodyTilt = rw::math::vpu::GetVector3_Zero();
    mLastAnimLean = 0.0f;
    mLastActualLean = 0.0f;
    mInputQuickness = 0.0f;
    mLastNormalizedQuickness = 0.0f;
    mLastHolding = 0.0f;
    mHoldingIntegral = 0.0f;
    mlastHoldingDelta = 0.0f;
    mLastOutputLean = 0.0f;
    mDirectionFilter.Reset(0.0f);
    mDirectionFilterSlow.Reset(0.0f);
    mLeanFilter.Reset(0.0f);
    mLeanFilterSlow.Reset(0.0f);
    mPreviousFrameAnimData.Reset();
}

/**
  \brief Updates the trick names, the animation turn and lean, the body tilt and the deck acceleration.
*/
// 0x82D6E850
#line 79
void PhysOutConditioner_Animation::Update(const PhysOutConditionerExternalInput &)
{
    PROFILE_SCOPE(PhysOutConditioner_Animation);

    UpdateCurrentTrick();
    UpdateCompletedTrick();
    UpdateAnimationTurn();
    UpdateBodyTilt();
    UpdateDeckGroundAcceleration();
}

/**
  \brief A trick has been completed when the previous frame played one and this frame plays another: then its name
         is the completed trick name of this frame (the invalid trick otherwise).
*/
// 0x82D6E5C8
#line 91
void PhysOutConditioner_Animation::UpdateCompletedTrick()
{



    bool hasCompletedTrick = false;
    Util::FastString<36> completedTrickName = AnimOutTrickData::kInvalidTrick;
    if (mPreviousFrameAnimData.mName != AnimOutTrickData::kInvalidTrick)
    {
        if (GetPhysOut()->GetTrick()->GetCurrentAnimData().mName != mPreviousFrameAnimData.mName)
        {
            completedTrickName = mPreviousFrameAnimData.mName;
            hasCompletedTrick = true;
        }
    }

    mPreviousFrameAnimData = GetPhysOut()->GetTrick()->GetCurrentAnimData();


    GetPhysOut()->GetTrick()->SetHasCompletedTrick(hasCompletedTrick);
    GetPhysOut()->GetTrick()->SetCompletedTrickName(completedTrickName);
}

/**
  \brief The current trick name is the animation's trick, or the invalid trick while the animation plays one of the
         states that are no trick (riding idle, wipeout, landing, manuals, switching).
*/
// 0x82D66120
#line 116
void PhysOutConditioner_Animation::UpdateCurrentTrick()
{
    const Util::FastString<36> &animTrickName = GetPhysOut()->GetTrick()->GetCurrentAnimData().mName;

    static const Util::FastString<36> idle("ridingidle");
    static const Util::FastString<36> wipeout("wipeout");
    static const Util::FastString<36> land("land");
    static const Util::FastString<36> tail("tailmanual");
    static const Util::FastString<36> nose("nosemanual");
    static const Util::FastString<36> switching("switching");





    // The states the animation plays between tricks carry no trick name.
    const bool isNoTrick = animTrickName.StringCompare(idle) == 0 || animTrickName.StringCompare(wipeout) == 0 || animTrickName.StringCompare(land) == 0 || animTrickName.StringCompare(tail) == 0 || animTrickName.StringCompare(nose) == 0 || animTrickName.StringCompare(switching) == 0;

    GetPhysOut()->GetTrick()->SetCurrentTrickName(isNoTrick ? AnimOutTrickData::kInvalidTrick : animTrickName);
}

/**
  \brief Turns the ground turn and the physics lean into the animation's turn and lean: a target lean blended from
         the speed-scaled input turn and the physics lean, fast and slow lean and direction filters mixed by a
         quickness that follows how fast the lean changes, and a holding value that rises while the lean stays put.
*/
// 0x82D610C8
#line 138
void PhysOutConditioner_Animation::UpdateAnimationTurn()
{
    const Attrib::Gen::physics_animation &animAttribs = *TheGlobalAttributeCollection::Get().physics_animation_default;
    const PhysOut *physOut = GetPhysOut();
    const float quicknessBlend = animAttribs.InputQuicknessBlendVal();
    const float quicknessMax = animAttribs.InputQuicknessMax();

    // The physics lean as a fraction of the largest animated lean.
    const float physLeanRaw = GetPhysOutVar(physOut, SystemReckoning, TargetLeanAngle) / animAttribs.AnimationTurnMaxLean();
    const float physLean = rw::math::vpu::Clamp(physLeanRaw, -1.0f, 1.0f);
    const float groundTurn = GetPhysOutVar(physOut, Ground, Turn);
    const float speedScalar = animAttribs.AnimationTurnSpeedGraph().Evaluate(rw::math::vpu::Clamp(GetPhysOutVar(physOut, SkateboardMotion, DeckSpeed) / animAttribs.AnimationTurnGraphX(), 0.0f, 1.0f));
    const float inputLean = speedScalar * groundTurn;

    // Speed wobble takes over part of the physics lean.
    const Attrib::Gen::physics_animation &leanAttribs = *TheGlobalAttributeCollection::Get().physics_animation_default;
    const float physicsWeight = leanAttribs.AnimationTurnPhysicsWeight();
    const float wobbleScale = 1.0f - (1.0f - leanAttribs.AnimationTurnWobbleScalar()) * GetPhysOutVar(GetPhysOut(), SkateboardMotion, SpeedWobbleEffect);
    mLeanFilter.SetControlData(leanAttribs.AnimationTurnLeanFilter());
    const float targetLean = (1.0f - physicsWeight) * inputLean + wobbleScale * physicsWeight * physLean;
    mLeanFilterSlow.SetControlData(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnLeanFilterSlow());

    float lean = mLeanFilter.Update(targetLean);
    float leanSlow = mLeanFilterSlow.Update(targetLean);
    if (fabsf(leanSlow) <= 0.01f)
    {
        leanSlow = 0.0f;
    }
    if (fabsf(lean) <= 0.01f)
    {
        lean = 0.0f;
    }

    // The direction: how far the filtered lean still is from the target.
    mDirectionFilter.SetControlData(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnDirFilter());
    mDirectionFilterSlow.SetControlData(TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnDirFilterSlow());
    const float direction = (targetLean - lean) / TheGlobalAttributeCollection::Get().physics_animation_default->AnimationTurnDirMax();
    const float directionFast = mDirectionFilter.Update(direction);
    const float directionSlow = mDirectionFilterSlow.Update(direction);

    // Quickness: how fast the animation's input lean changes, normalized and squared, its change per frame limited by
    // how fast the actual lean changes.
    const float actualLeanDelta = fabsf(lean - mLastActualLean);
    const float animLeanDelta = fabsf(groundTurn - mLastAnimLean);
    mLastActualLean = lean;
    const Attrib::Gen::physics_animation &quicknessAttribs = *TheGlobalAttributeCollection::Get().physics_animation_default;
    const float quicknessMaxDelta = quicknessAttribs.QuicknessMaxDelta();
    const float maxQuicknessDelta = quicknessAttribs.QuicknessMaxDeltaVsLeanDelta().Evaluate(actualLeanDelta / quicknessAttribs.QuicknessMaxLeanDelta()) * quicknessMaxDelta;
    mLastAnimLean = groundTurn;
    mInputQuickness = (1.0f - quicknessBlend) * mInputQuickness + animLeanDelta * quicknessBlend;
    const float normalizedQuickness = mInputQuickness / quicknessMax;
    const float limitedQuickness = rw::math::vpu::Clamp(rw::math::vpu::Min(normalizedQuickness * normalizedQuickness, 1.0f), mLastNormalizedQuickness - maxQuicknessDelta, mLastNormalizedQuickness + maxQuicknessDelta);
    mLastNormalizedQuickness = limitedQuickness;
    const float quickness = rw::math::vpu::Clamp(TheGlobalAttributeCollection::Get().physics_animation_default->QuicknessVsQuickness().Evaluate(limitedQuickness), 0.0f, 1.0f);
    const float blendedDirection = directionFast * quickness + (1.0f - quickness) * directionSlow;

    // Holding: rises towards 1 while the actual lean barely changes, falls towards 0 otherwise; the change of its
    // rate per frame is limited.
    const float holdingIntegralBlend = TheGlobalAttributeCollection::Get().physics_animation_default->HoldingIntegralBlend();
    mHoldingIntegral = (1.0f - holdingIntegralBlend) * mHoldingIntegral + holdingIntegralBlend * actualLeanDelta;
    const Attrib::Gen::physics_animation &holdingAttribs = *TheGlobalAttributeCollection::Get().physics_animation_default;
    const float holdingTarget = (mHoldingIntegral < holdingAttribs.HoldingMinVal()) ? 1.0f : 0.0f;
    const float holdingBlend = (1.0f - holdingTarget) * holdingAttribs.HoldingBlendDown() + holdingAttribs.HoldingBlendUp() * holdingTarget;
    const float holdingDelta = ((1.0f - holdingBlend) * mLastHolding + holdingBlend * holdingTarget) - mLastHolding;
    mlastHoldingDelta = rw::math::vpu::Clamp(holdingDelta, mlastHoldingDelta - holdingAttribs.HoldingMaxAcceleration(), mlastHoldingDelta + holdingAttribs.HoldingMaxAcceleration());
    mLastHolding = mLastHolding + mlastHoldingDelta;

    // Speed wobble blends the output lean in more slowly.
    const float speedWobble = GetPhysOutVar(GetPhysOut(), SkateboardMotion, SpeedWobbleEffect);
    const float speedWobbleBlend = TheGlobalAttributeCollection::Get().physics_animation_default->SpeedWobbleTurnBlend().Evaluate(speedWobble);
    const float outputLeanTarget = (1.0f - quickness) * leanSlow + quickness * lean;
    if (kDrawCarveInfo)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2D(880, 291, xcore::tRGBA(1.0f, 0.7f, 0.5f, 0.9f), true, "speedWobble=%f, speedWobbleBlend=%f", speedWobble, speedWobbleBlend);
    }

    const float leanDirection = rw::math::vpu::Clamp(blendedDirection, -1.0f, 1.0f);
    const float outputLean = (1.0f - speedWobbleBlend) * mLastOutputLean + outputLeanTarget * speedWobbleBlend;
    mLastOutputLean = outputLean;
    const float clampedTargetLean = rw::math::vpu::Clamp(targetLean, -1.0f, 1.0f);
    const float nextAnimTurn = rw::math::vpu::Clamp(outputLean, -1.0f, 1.0f);
    mLastHolding = rw::math::vpu::Clamp(mLastHolding, 0.0f, 1.0f);

    PhysOut_Animation *animation = GetPhysOut()->GetAnimation();
    animation->SetAnimationTurn(nextAnimTurn);
    GetPhysOut()->GetAnimation()->SetAnimationTargetLean(clampedTargetLean);
    GetPhysOut()->GetAnimation()->SetAnimationInputLean(inputLean);
    GetPhysOut()->GetAnimation()->SetAnimationLeanQuickness(quickness);
    GetPhysOut()->GetAnimation()->SetAnimationLeanDirection(leanDirection);
    GetPhysOut()->GetAnimation()->SetAnimationHolding(mLastHolding);

    if (kDrawCarveInfo)
    {
        // Both graphs plot against the turn, mapped from [-1, 1] to [1, 0].
        mDebugGraph1->AddPoint((-nextAnimTurn + 1.0f) * 0.5f, 1.0f - quickness);
        mDebugGraph2->AddPoint((-nextAnimTurn + 1.0f) * 0.5f, (leanDirection + 1.0f) * 0.5f);

        DebugDrawLean(physLean, physLeanRaw, clampedTargetLean, nextAnimTurn, inputLean, quickness, mLastHolding);

        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2D(880, 291, xcore::tRGBA(1.0f, 0.7f, 0.5f, 0.9f), true, "Lean(X) Vs Quickness(Y)");
        overlay.DrawText2D(880, 491, xcore::tRGBA(1.0f, 0.7f, 0.5f, 0.9f), true, "Lean(X) Vs Direction(Y)");

        mDebugGraph1->Draw();
        mDebugGraph2->Draw();
    }
}

/**
  \brief Draws the lean gauge: a bar with marks for the raw (*) and clamped (P) physics lean, the target (T), input
         (i) and output (O) lean, a legend, and the quickness and holding values.
  \param physLean      The physics lean, clamped to [-1, 1].
  \param physLeanRaw   The physics lean as a fraction of the largest animated lean.
  \param targetLean    The target lean.
  \param nextAnimTurn  The animation turn output this frame.
  \param inputLean     The speed-scaled input turn.
  \param quickness     The lean quickness.
  \param holding       The holding value.
*/
// 0x82D5DC10
#line 291
void PhysOutConditioner_Animation::DebugDrawLean(float physLean, float physLeanRaw, float targetLean, float nextAnimTurn, float inputLean, float quickness, float holding)
{
    // The gauge is centred on x = 620, one unit of lean is 120 pixels (positive lean to the left).
    const int rawPhysLeanX = 620 - (int)(physLeanRaw * 120.0f);
    const int targetLeanX = 620 - (int)(targetLean * 120.0f);
    const int physLeanX = 620 - (int)(physLean * 120.0f);
    const int inputLeanX = 620 - (int)(inputLean * 120.0f);
    const int outputLeanX = 620 - (int)(nextAnimTurn * 120.0f);

    const rw::math::vpu::Vector2 topLeft(475.0f, 84.0f);
    const rw::math::vpu::Vector2 bottomRight(765.0f, 108.0f);
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    overlay.DrawRectangle(topLeft, bottomRight, xcore::tRGBA(0.9f, 0.9f, 0.9f, 0.8f), xcore::tRGBA(0.5f, 0.5f, 0.5f, 0.5f), 1);
    overlay.DrawText2D(740, 100, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.6f), true, ".");
    overlay.DrawText2D(500, 100, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.6f), true, ".");
    overlay.DrawText2D(620, 100, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.6f), true, ".");
    overlay.DrawText2D(rawPhysLeanX, 100, xcore::tRGBA(0.5f, 0.5f, 1.0f, 0.6f), true, "*");
    overlay.DrawText2D(physLeanX, 100, xcore::tRGBA(1.0f, 0.5f, 0.5f, 0.6f), true, "P");
    overlay.DrawText2D(targetLeanX, 100, xcore::tRGBA(0.5f, 1.0f, 0.5f, 0.6f), true, "T");
    overlay.DrawText2D(inputLeanX, 100, xcore::tRGBA(0.8f, 0.7f, 0.1f, 0.6f), true, "i");
    overlay.DrawText2D(outputLeanX, 100, xcore::tRGBA(0.5f, 0.5f, 0.5f, 0.6f), true, "O");

    overlay.DrawText2D(500, 125, xcore::tRGBA(1.0f, 0.5f, 0.5f, 0.6f), true, "P - Physics");
    overlay.DrawText2D(500, 137, xcore::tRGBA(0.5f, 1.0f, 0.5f, 0.6f), true, "T - Target lean");
    overlay.DrawText2D(500, 149, xcore::tRGBA(0.8f, 0.7f, 0.1f, 0.6f), true, "i - Input Lean");
    overlay.DrawText2D(500, 161, xcore::tRGBA(0.5f, 0.5f, 0.5f, 0.6f), true, "O - Actual Lean (%1.2f)", nextAnimTurn);

    // Each value is drawn twice: a dark copy one pixel down and right as its shadow, then the white text.
    overlay.DrawText2D(501, 174, xcore::tRGBA(0.0f, 0.0f, 0.5f, 0.6f), true, "Quickness = %1.2f", quickness);
    overlay.DrawText2D(500, 173, xcore::tRGBA(1.0f, 1.0f, 1.0f, 0.6f), true, "Quickness = %1.2f", quickness);

    overlay.DrawText2D(501, 186, xcore::tRGBA(0.0f, 0.0f, 0.5f, 0.6f), true, "Holding = %1.2f", holding);
    overlay.DrawText2D(500, 185, xcore::tRGBA(1.0f, 1.0f, 1.0f, 0.6f), true, "Holding = %1.2f", holding);
}

/**
  \brief Passes the animation's body tilt of the last frame on as the last tilt, and plots the tilt (x against z).
*/
// 0x82D5E378
#line 334
void PhysOutConditioner_Animation::UpdateBodyTilt()
{
    const rw::math::vpu::Vector3 tilt = GetPhysOutVar(GetPhysOut(), Animation, AnimTilt);
    GetPhysOut()->GetAnimation()->SetLastAnimTilt(mLastBodyTilt);
    mLastBodyTilt = tilt;

    if (kDrawTiltInfo)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

        // Tilt components mapped from [-1, 1] to [0, 1] (as the binary does it: the scaled component is converted to
        // float before the offset is added, the sum converted back to a VecFloat).
        mDebugGraph1->AddPoint(rw::math::vpu::VecFloat(static_cast<float>(tilt.GetX() * 0.5f) + 0.5f), rw::math::vpu::VecFloat(static_cast<float>(tilt.GetZ() * 0.5f) + 0.5f));
        mDebugGraph1->Draw();
        overlay.DrawText2D(880, 291, xcore::tRGBA(1.0f, 0.7f, 0.5f, 0.9f), true, "Body Tilt: %f", static_cast<float>(tilt.GetX()));
    }
}

/**
  \brief The deck acceleration in ground space for the animation: the deck's acceleration without its component
         along the deck's up axis, then without the component along the ground's up axis.
*/
// 0x82D5A768
#line 353
void PhysOutConditioner_Animation::UpdateDeckGroundAcceleration()
{
    const rw::math::vpu::Matrix44Affine &deckTransform = GetPhysOutVar(GetPhysOut(), SkateboardReckoning, Transform);
    rw::math::vpu::Vector3 acceleration = rw::math::vpu::TransformVector(GetPhysOutVar(GetPhysOut(), SkateboardMotion, DeckAcceleration), rw::math::vpu::InverseOrthonormal(deckTransform));
    acceleration.SetY(0.0f);

    // Back to world space, then into ground space.
    acceleration = rw::math::vpu::TransformVector(rw::math::vpu::TransformVector(acceleration, deckTransform), rw::math::vpu::InverseOrthonormal(GetPhysOutVar(GetPhysOut(), Ground, GroundTransform)));
    acceleration.SetY(0.0f);
    GetPhysOut()->GetAnimation()->SetDeckGroundAcceleration(acceleration);
}

} // namespace Physics
} // namespace Sk8
