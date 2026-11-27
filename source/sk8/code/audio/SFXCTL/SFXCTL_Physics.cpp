// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_PlayerPhysics: the player physics sound controller. Each update it copies the
/// skater's audio presentation data (position, speeds, wheels, grinds, tricks, impacts, contact
/// materials, wipeouts) and drives the skater mixer inputs; plus the run-time type info of the
/// player and board 3D position controllers.

#include "sfxctl_physics.hpp"

#include <math.h>
#include <new>
#include <string.h>

#include "audio/audiosystem.h"
#include "audio/microphone.hpp"
#include "audio/music/musictasks.h"
#include "audio/States/state_player.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/presentation.h"
#include "presentation/visualdirector/vdpresentationstate.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature) so the assert reports the
// original line.

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;

enum
{
    // Controller slots of the player physics controller, by SFX id (SndBase::GetSFX_ID).
    kPlayerPosSFXID = 1,            ///< SFXCTL_3DPlayerPos (type id 65552 = 0x10010)
    kBoardPosSFXID = 2,             ///< SFXCTL_3DBoardPos (type id 65568 = 0x10020)
    kPlayerPhysicsNoController = -1,

    // Inputs of the skater mixer preset this controller drives.
    kPhysicsMixInSpeed5Kmh = 0,            ///< board speed, full scale at 5 km/h
    kPhysicsMixInSpeed30Kmh = 1,           ///< board speed, full scale at 30 km/h
    kPhysicsMixInAirborne = 2,             ///< full when no wheel is on the ground
    kPhysicsMixInAirTime = 3,              ///< time in the air, full scale at 2 s
    kPhysicsMixInJumpHeight = 4,           ///< jump height, full scale at 5 m
    kPhysicsMixInWheelOcclusion = 5,       ///< how far the wheels are turned away from the camera
    kPhysicsMixInFootBrake = 6,
    kPhysicsMixInManualBrake = 7,
    kPhysicsMixInPerformingTrick = 8,
    kPhysicsMixInSpeed50Kmh = 9,           ///< board speed, full scale at 50 km/h
    kPhysicsMixInSpeed70Kmh = 10,          ///< board speed, full scale at 70 km/h
    kPhysicsMixInRemoteSkater = 11,        ///< full for a skater other than the local one
    kPhysicsMixInWheelsOnGround = 12,      ///< a quarter of full scale per wheel on the ground
    kPhysicsMixInBail = 13,                ///< the visual director reports a bail
    kPhysicsMixInSoftWheels = 14,          ///< the wheel type in use is soft

    // Landing impact levels of the wheels (mImpactLevel).
    kPhysicsImpactLevel1 = 0,
    kPhysicsImpactLevel2 = 1,              ///< time in the air reached aud_contacts Land_MinValueForL2_Time
    kPhysicsImpactLevel3 = 2               ///< time in the air reached aud_contacts Land_MinValueForL3_Time
};

// Board speed (m/s) to a mixer input that is full at 5, 30, 50 and 70 km/h: 32767 * 3.6 / km/h,
// as the binary's float constants have it (rounded in float; the compiler folds the expression
// in double, one bit off, so the values are written out).
#define SFXCTL_PHYSICS_SPEED_SCALE_5KMH 23592.238f
#define SFXCTL_PHYSICS_SPEED_SCALE_30KMH 3932.0398f
#define SFXCTL_PHYSICS_SPEED_SCALE_50KMH 2359.2239f
#define SFXCTL_PHYSICS_SPEED_SCALE_70KMH 1685.1599f

/// Speed of sound in metres per second (no code in the binary reads it).
float SPEED_OF_SOUND = 343.0f;

// The type infos and their three functions came from one macro line each in the original.
#line 24
SndBase::TypeInfo SFXCTL_3DPlayerPos::s_TypeInfo = { 65552, "SFXCTL_3DPlayerPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DPlayerPos::CreateObject };

// 0x8290CD78
#line 24
SndBase::TypeInfo *SFXCTL_3DPlayerPos::GetTypeInfo() const
{
    return &SFXCTL_3DPlayerPos::s_TypeInfo;
}

// 0x8290CD88
#line 24
const char *SFXCTL_3DPlayerPos::GetTypeName() const
{
    return SFXCTL_3DPlayerPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a player 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x8292AB58
#line 24
SndBase *SFXCTL_3DPlayerPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DPlayerPos *controller = new (kMemCategory_Audio, "SFXCTL_3DPlayerPos", EA::Allocator::MEM_PERM) SFXCTL_3DPlayerPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DPlayerPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DPlayerPos;
    }

    return NULL;
}

#line 25
SndBase::TypeInfo SFXCTL_3DBoardPos::s_TypeInfo = { 65568, "SFXCTL_3DBoardPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DBoardPos::CreateObject };

// 0x8290CDA0
#line 25
SndBase::TypeInfo *SFXCTL_3DBoardPos::GetTypeInfo() const
{
    return &SFXCTL_3DBoardPos::s_TypeInfo;
}

// 0x8290CDB0
#line 25
const char *SFXCTL_3DBoardPos::GetTypeName() const
{
    return SFXCTL_3DBoardPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a board 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x8292AC70
#line 25
SndBase *SFXCTL_3DBoardPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DBoardPos *controller = new (kMemCategory_Audio, "SFXCTL_3DBoardPos", EA::Allocator::MEM_PERM) SFXCTL_3DBoardPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DBoardPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DBoardPos;
    }

    return NULL;
}

#line 29
SndBase::TypeInfo SFXCTL_PlayerPhysics::s_TypeInfo = { 65536, "SFXCTL_PlayerPhysics", &SFXCTL::s_TypeInfo, SFXCTL_PlayerPhysics::CreateObject };

// 0x8290CDC8
#line 29
SndBase::TypeInfo *SFXCTL_PlayerPhysics::GetTypeInfo() const
{
    return &SFXCTL_PlayerPhysics::s_TypeInfo;
}

// 0x8290CDD8
#line 29
const char *SFXCTL_PlayerPhysics::GetTypeName() const
{
    return SFXCTL_PlayerPhysics::s_TypeInfo.typeName;
}

/**
  \brief Creates a player physics controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x8292AD88
#line 29
SndBase *SFXCTL_PlayerPhysics::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_PlayerPhysics *controller = new (kMemCategory_Audio, "SFXCTL_PlayerPhysics", EA::Allocator::MEM_PERM) SFXCTL_PlayerPhysics;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_PlayerPhysics), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_PlayerPhysics;
    }

    return NULL;
}

// 0x82922F18
#line 31
SFXCTL_PlayerPhysics::SFXCTL_PlayerPhysics()
    : mpPlayerState(NULL)
{
    Reset();
}

/**
  \brief Clears the sampled physics state (speeds, flags, wheel levels and materials).
*/
// 0x8290CDF0
#line 38
void SFXCTL_PlayerPhysics::Reset()
{
    mTurn = 0.0f;
    mBoardSpeed = 0.0f;
    mPlayerSpeed = 0.0f;
    mDeckTilt = 0.0f;
    mRightFootYSpeed = 0.0f;
    mLeftFootYSpeed = 0.0f;
    mRightFootAngularSpeed = 0.0f;
    mLeftFootAngularSpeed = 0.0f;
    mDistance = 0.0f;

    mInAir = false;
    mbIsPushing = false;
    mbIsFootBraking = false;
    mbIsManualBraking = false;
    mbIsManual = false;
    mbIsRailGrind = false;
    mbWasRailGrind = false;
    mbIsGenerallyPushing = false;
    mLeftFootOnDeck = false;
    mRightFootOnDeck = false;

    for (int wheel = 0; wheel < Physics::WHEEL_NUM; ++wheel)
    {
        mLanded[wheel] = true;
        mImpactLevel[wheel] = kPhysicsImpactLevel1;
        mPrevTimeInAir[wheel] = 0.0f;
    }

    mJumpFraction = 0.0f;
    mTrickType = -1;

    for (int wheel = 0; wheel < Physics::WHEEL_NUM; ++wheel)
    {
        mWheelMaterial[wheel] = eAudioMaterialType_Max;
        mSurfacePattern[wheel] = pegasus::eSurfacePatternType_None;
    }

    mDeckSlideSpeed = 0.0f;
    mDeckContactForce = 0.0f;
    mFrontTruckMaterial = eAudioMaterialType_Max;
    mBackTruckMaterial = eAudioMaterialType_Max;
    mDeckMaterial = eAudioMaterialType_Max;
    mTimeToLand = 0.0f;
    mTorsoAngVel = 0.0f;
    mWheelOcclusion = 0.0f;
    mbIsWipingOut = false;
    mbIsWipeOutOver = false;
    mGameSpeed = 1.0f;
    mWheelHardness = eWheelType_Hard;
    mIsRewinding = false;
    mbIsGrabbingLeft = false;
    mbIsGrabbingRight = false;
    mbIsReverting = false;
    mIsAvoidingByBraking = false;
    mIsAvoidingByTurning = false;
    mIsCelebrating = false;
    mWipeoutSeen = false;
    mRespawnSeen = false;
    mBigTrickSeen = false;
    mBigTrickCompleted = false;
    mCanSeePlayer = false;
    mCharacterType = eSk8Character_Max;
    mScore = 0;
    mLineScore = 0;
}

// 0x8290CF70
#line 122
SFXCTL_PlayerPhysics::~SFXCTL_PlayerPhysics()
{
}

/**
  \brief Switches the mixer output on, clears the tracked vectors and points the player and board
         position controllers at them.
*/
// 0x8290CF88
#line 126
void SFXCTL_PlayerPhysics::InitSFX()
{
    SndBase::InitSFX();

    mvPosition = mvForward = mvVelocity = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

    if (mpSFXCTLPlayerPosition != NULL)
    {
        mpSFXCTLPlayerPosition->AssignPositionVector(&mvPosition);
        mpSFXCTLPlayerPosition->AssignDirectionVector(&mvForward);
        mpSFXCTLPlayerPosition->AssignVelocityVector(&mvVelocity);
    }

    if (mpSFXCTLBoardPosition != NULL)
    {
        mpSFXCTLBoardPosition->AssignPositionVector(&mvBoardPosition);
        mpSFXCTLBoardPosition->AssignDirectionVector(&mvBoardForward);
        mpSFXCTLBoardPosition->AssignVelocityVector(&mvBoardVelocity);
    }

    for (int wheel = 0; wheel < Physics::WHEEL_NUM; ++wheel)
        mWheelPos[wheel] = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

/**
  \brief Binds the controller to its state object, which is a player state.
*/
// 0x8290D140
#line 150
void SFXCTL_PlayerPhysics::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = (CSTATE_Player *)m_pStateBase;
}

// 0x8290D188
#line 156
void SFXCTL_PlayerPhysics::Detach()
{
    Reset();
}

/**
  \brief Samples the skater's audio presentation data into the controller and updates the mixer.
  \param t  Frame time (passed on to the wheel impact levels).
*/
// 0x82949A88
#line 165
void SFXCTL_PlayerPhysics::UpdateParams(float t)
{
    if (mpPlayerState == NULL)
        return;

    const int skaterId = mpPlayerState->GetSkaterId();
    const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();
    if (skaterId == -1 || skaterId >= (int)audio.GetSkaterCount())
        return;

    AudioPresentation::SkaterData physicsData = audio.GetSkater(skaterId);

    mvPrevPosition = mvPosition;
    mvPosition = physicsData.skaterPos;

    const AudioPresentation::SkaterData *localSkater = audio.GetLocalSkater();
    if (localSkater != NULL)
        mDistance = Magnitude(physicsData.skaterPos - localSkater->skaterPos).GetFloat();

    mvForward = physicsData.skaterLook;
    mvPrevVelocity = mvVelocity;
    mvVelocity = physicsData.skaterVel;
    mvAcceleration = mvVelocity - mvPrevVelocity;
    mvBoardPosition = physicsData.boardPos;
    mvBoardForward = physicsData.boardLook;
    mvBoardVelocity = physicsData.boardVel;

    mNumwheelsOnGround = physicsData.numWheelsOnGround;
    mbPushStarted = !mbIsPushing && physicsData.isPushing;
    mbIsPushing = physicsData.isPushing;
    mBoardSpeed = physicsData.boardSpeed;
    mPlayerSpeed = physicsData.playerSpeed;
    mGameSpeed = audio.GetGameSpeed();
    mIsRewinding = audio.IsRewinding();
    mbIsGenerallyPushing = physicsData.isGenerallyPushing;
    mTurn = physicsData.turn;
    mGrindImpact = physicsData.grindImpact;
    mbIsFootBraking = physicsData.footBreaking;
    mbIsManualBraking = physicsData.manualBreaking;
    mbIsManual = physicsData.isManual;
    mGrindType = physicsData.grindType;
    mInAir = physicsData.inAir;
    mbWasRailGrind = mbIsRailGrind;
    mbIsRailGrind = physicsData.isRailGrind;
    mWheelSlide = physicsData.wheelSlide;
    mTimeInAir = physicsData.timeInAir;
    mTimeToLand = physicsData.timeToLand;
    mJumpHeight = physicsData.jumpHeight;
    mDeckTilt = physicsData.deckTilt;
    mTorsoAngVel = physicsData.playerAngularVel;

    // -1 means no new value: the last jump fraction is kept.
    if (physicsData.jumpFraction != -1.0f)
        mJumpFraction = physicsData.jumpFraction;

    mbIsPerformingTrick = physicsData.isPerformingTrick;
    mbIsTrickWithScrape = physicsData.isTrickWithScrape;
    mTrickType = physicsData.trickType;
    memcpy(mWheelPos, physicsData.wheelPos, sizeof(mWheelPos));

    mLanded[Physics::WHEEL_FRONT_LEFT] = physicsData.flLanded;
    mLanded[Physics::WHEEL_FRONT_RIGHT] = physicsData.frLanded;
    mLanded[Physics::WHEEL_REAR_LEFT] = physicsData.rlLanded;
    mLanded[Physics::WHEEL_REAR_RIGHT] = physicsData.rrLanded;

    // Air time (full after 2 s) and jump height (full at 5 m) while airborne.
    float airTime = 0.0f;
    float airHeight = 0.0f;
    if (mInAir)
    {
        airTime = rw::math::fpu::Clamp(mTimeInAir * 0.5f, 0.0f, 1.0f);
        airHeight = rw::math::fpu::Clamp(mJumpHeight * 0.2f, 0.0f, 1.0f);
    }

    const int iHeight = (int)(airHeight * 32767.0f);
    SetDMIX_Input(kPhysicsMixInAirTime, (int)(airTime * 32767.0f));
    SetDMIX_Input(kPhysicsMixInJumpHeight, iHeight);

    if (GlobalAttributesSingleton::Get().aud_contacts_default->Land_Use_TimeInAir())
    {
        UpdateWheelLevelFromTime(Physics::WHEEL_FRONT_LEFT, airTime, t);
        UpdateWheelLevelFromTime(Physics::WHEEL_FRONT_RIGHT, airTime, t);
        UpdateWheelLevelFromTime(Physics::WHEEL_REAR_LEFT, airTime, t);
        UpdateWheelLevelFromTime(Physics::WHEEL_REAR_RIGHT, airTime, t);
    }
    else
    {
        mImpactLevel[Physics::WHEEL_FRONT_LEFT] = physicsData.flLevel;
        mImpactLevel[Physics::WHEEL_FRONT_RIGHT] = physicsData.frLevel;
        mImpactLevel[Physics::WHEEL_REAR_LEFT] = physicsData.rlLevel;
        mImpactLevel[Physics::WHEEL_REAR_RIGHT] = physicsData.rrLevel;
    }

    mDeckLocalXYZAngularSpeed = physicsData.deckLocalXYZAngularSpeed;
    mSkeletonCollisionInfo = physicsData.skeletonCollisionInfo;
    mbFrontTruckInContact = physicsData.frontTruckInContact;
    mbBackTruckInContact = physicsData.backTruckInContact;
    mbDeckInContact = physicsData.deckInContact;

    for (int wheel = 0; wheel < Physics::WHEEL_NUM; ++wheel)
    {
        mWheelMaterial[wheel] = physicsData.wheelMaterial[wheel];
        mSurfacePattern[wheel] = physicsData.surfacePattern[wheel];
    }

    mFrontTruckMaterial = physicsData.frontTruckMaterial;
    mBackTruckMaterial = physicsData.backTruckMaterial;
    mDeckMaterial = physicsData.deckMaterial;
    mDeckSlideSpeed = physicsData.deckSlideSpeed;
    mDeckContactForce = physicsData.deckContactForce;
    mLeftFootYSpeed = physicsData.leftFootYSpeed;
    mRightFootYSpeed = physicsData.rightFootYSpeed;
    mLeftFootAngularSpeed = physicsData.leftFootAngularSpeed;
    mRightFootAngularSpeed = physicsData.rightFootAngularSpeed;
    mLeftFootOnDeck = physicsData.leftFootOnDeck;
    mRightFootOnDeck = physicsData.rightFootOnDeck;
    mbIsWipingOut = physicsData.isWipingOut;
    mbIsWipeOutOver = physicsData.isWipeOutOver;

    CalculateWheelOcclusion(Normalize(physicsData.boardUp), Normalize(physicsData.boardLook));

    mWheelHardness = (eWheelType)physicsData.wheelHardness;
    static_cast<CSTATE_Player *>(m_pStateBase)->SetWheelType(mWheelHardness);
    if (GetWheelType() == eWheelType_Soft)
        SetDMIX_Input(kPhysicsMixInSoftWheels, kDMixInputMax);
    else
        SetDMIX_Input(kPhysicsMixInSoftWheels, 0);

    mbIsGrabbingLeft = physicsData.isGrabbingLeft;
    mbIsGrabbingRight = physicsData.isGrabbingRight;
    mbIsReverting = physicsData.isReverting;
    mGrindMaterial = physicsData.grindMaterial;
    mCompression = physicsData.absorptionCompression;
    mScore = physicsData.score;
    mLineScore = physicsData.linescore;
    mCharacterType = physicsData.character;
    mIsAvoidingByBraking = physicsData.isAvoidingByBraking;
    mIsAvoidingByTurning = physicsData.isAvoidingByTurning;
    mIsCelebrating = physicsData.isCelebrating;
    mWipeoutSeen = physicsData.wipeoutSeen;
    mRespawnSeen = physicsData.respawnSeen;
    mBigTrickSeen = physicsData.bigTrickSeen;
    mBigTrickCompleted = physicsData.bigTrickCompleted;
    mCanSeePlayer = physicsData.canSeePlayer;

    UpdateNicotine();
}

/**
  \brief Writes the sampled state to the skater mixer inputs (wheels on the ground, brakes, board
         speed bands, trick, remote skater, bail).
*/
// 0x8292AEC0
#line 357
void SFXCTL_PlayerPhysics::UpdateNicotine()
{
    if (mNumwheelsOnGround == 0)
        SetDMIX_Input(kPhysicsMixInAirborne, kDMixInputMax);
    else
        SetDMIX_Input(kPhysicsMixInAirborne, 0);

    switch (mNumwheelsOnGround)
    {
    case 4:
        SetDMIX_Input(kPhysicsMixInWheelsOnGround, kDMixInputMax);
        break;
    case 3:
        SetDMIX_Input(kPhysicsMixInWheelsOnGround, 0x5FFF);
        break;
    case 2:
        SetDMIX_Input(kPhysicsMixInWheelsOnGround, 0x3FFF);
        break;
    case 1:
        SetDMIX_Input(kPhysicsMixInWheelsOnGround, 0x1FFF);
        break;
    default:
        SetDMIX_Input(kPhysicsMixInWheelsOnGround, 0);
        break;
    }

    if (mbIsFootBraking)
        SetDMIX_Input(kPhysicsMixInFootBrake, kDMixInputMax);
    else
        SetDMIX_Input(kPhysicsMixInFootBrake, 0);
    if (mbIsManualBraking)
        SetDMIX_Input(kPhysicsMixInManualBrake, kDMixInputMax);
    else
        SetDMIX_Input(kPhysicsMixInManualBrake, 0);

    SetDMIX_Input(kPhysicsMixInSpeed5Kmh, (int)rw::math::fpu::Clamp(mBoardSpeed * SFXCTL_PHYSICS_SPEED_SCALE_5KMH, 0.0f, 32767.0f));
    SetDMIX_Input(kPhysicsMixInSpeed30Kmh, (int)rw::math::fpu::Clamp(mBoardSpeed * SFXCTL_PHYSICS_SPEED_SCALE_30KMH, 0.0f, 32767.0f));
    SetDMIX_Input(kPhysicsMixInSpeed50Kmh, (int)rw::math::fpu::Clamp(mBoardSpeed * SFXCTL_PHYSICS_SPEED_SCALE_50KMH, 0.0f, 32767.0f));
    SetDMIX_Input(kPhysicsMixInSpeed70Kmh, (int)rw::math::fpu::Clamp(mBoardSpeed * SFXCTL_PHYSICS_SPEED_SCALE_70KMH, 0.0f, 32767.0f));

    if (mbIsPerformingTrick)
        SetDMIX_Input(kPhysicsMixInPerformingTrick, kDMixInputMax);
    else
        SetDMIX_Input(kPhysicsMixInPerformingTrick, 0);
    if (static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        SetDMIX_Input(kPhysicsMixInRemoteSkater, 0);
    else
        SetDMIX_Input(kPhysicsMixInRemoteSkater, kDMixInputMax);
    if (InBailState())
        SetDMIX_Input(kPhysicsMixInBail, kDMixInputMax);
    else
        SetDMIX_Input(kPhysicsMixInBail, 0);
}

/**
  \brief Computes how far the wheels are hidden from the camera: mostly from how far the board's up
         axis faces away from the camera, more when the board is upright or points at the camera.
  \param boardUp    The board's normalised up axis.
  \param boardLook  The board's normalised forward axis.
*/
// 0x8292B458
#line 424
void SFXCTL_PlayerPhysics::CalculateWheelOcclusion(rw::math::vpu::Vector3 boardUp, rw::math::vpu::Vector3 boardLook)
{
    const rw::math::vpu::Vector3 cameraDir = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dDirection();
    const float dot = Dot(boardUp, cameraDir).GetFloat();

#line 430
    XCORE_ASSERT(dot >= -1.f && dot <= 1.0f);

    // 1 with the board's underside towards the camera, 0 with its top towards it.
    const float facingAway = 1.0f - (dot + 1.0f) * 0.5f;
    mWheelOcclusion = facingAway;
    const rw::math::vpu::Vector3 yAxis(0.0f, 1.0f, 0.0f);
    mWheelOcclusion = facingAway * 0.7f;

    // The 0.3 factors are double literals in the binary (double multiply, then rounded to float).
    const float upright = (float)(Dot(boardUp, yAxis).GetFloat() * 0.3);
    mWheelOcclusion += upright * facingAway;
    const float towardsCamera = (float)(fabsf(Dot(boardLook, cameraDir).GetFloat()) * 0.3);
    mWheelOcclusion += towardsCamera * facingAway;

    mWheelOcclusion = rw::math::fpu::Clamp(mWheelOcclusion, 0.0f, 1.0f);
    SetDMIX_Input(kPhysicsMixInWheelOcclusion, (int)(mWheelOcclusion * 32767.0f));
}

/**
  \brief The controllers this one needs attached: the player and the board 3D position controllers.
  \param Index  Controller slot.
  \return       The SFX id of the controller wanted in that slot, or -1 for none.
*/
// 0x8290D190
#line 459
int SFXCTL_PlayerPhysics::GetController(int Index)
{
    switch (Index)
    {
    case 0:
        return kPlayerPosSFXID;
    case 1:
        return kBoardPosSFXID;
    default:
        return kPlayerPhysicsNoController;
    }
}

/**
  \brief Keeps the controller if it is the player or the board 3D position controller.
*/
// 0x8290D1C0
#line 470
void SFXCTL_PlayerPhysics::AttachController(SFXCTL *psfxctl)
{
    switch (psfxctl->GetSFX_ID())
    {
    case kPlayerPosSFXID:
        mpSFXCTLPlayerPosition = (SFXCTL_3DPlayerPos *)psfxctl;
        // Binary bug, kept: no break, so the player position controller is also stored as the board
        // position controller (until the board's own controller attaches).
    case kBoardPosSFXID:
        mpSFXCTLBoardPosition = (SFXCTL_3DBoardPos *)psfxctl;
        break;
    }
}

/**
  \brief The landing impact level for a time spent in the air.
  \param time  Time in the air.
  \return      kPhysicsImpactLevel3, kPhysicsImpactLevel2 or kPhysicsImpactLevel1 by the aud_contacts thresholds.
*/
// 0x8292B6A0
#line 483
int SFXCTL_PlayerPhysics::ConvertToImpactLevelFromTime(float time) const
{
    if (time >= GlobalAttributesSingleton::Get().aud_contacts_default->Land_MinValueForL3_Time())
        return kPhysicsImpactLevel3;
    return time >= GlobalAttributesSingleton::Get().aud_contacts_default->Land_MinValueForL2_Time() ? kPhysicsImpactLevel2 : kPhysicsImpactLevel1;
}

/**
  \brief Sets a wheel's impact level from the time it spent in the air before this update, and
         records the new air time (while airborne, landed or grinding on a rail).
  \param wheel  The wheel.
  \param time   Air time fraction this update.
  \param delta  Frame time (unused).
*/
// 0x8292B7F0
#line 496
void SFXCTL_PlayerPhysics::UpdateWheelLevelFromTime(Sk8::Physics::eWheelIndex wheel, float time, float delta)
{
    if (time > 0.0f || mLanded[wheel] || mbIsRailGrind)
    {
        mImpactLevel[wheel] = ConvertToImpactLevelFromTime(mPrevTimeInAir[wheel]);
        mPrevTimeInAir[wheel] = time;
    }
}

/**
  \brief The wheel type the rolling sounds use: the skater's own for the local skater, the NPC
         wheel type for the others.
*/
// 0x8292B888
#line 518
eWheelType SFXCTL_PlayerPhysics::GetWheelType()
{
    if (!static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
        return AudioSystemSingleton::Get().GetNPCWheelType();
    return mWheelHardness;
}

/**
  \brief Whether the visual director reports the skater bailing.
*/
// 0x82923558
#line 528
bool SFXCTL_PlayerPhysics::InBailState()
{
    return Presentation::Get()->GetVisualDirectorPresentation().GetPresState()->GetVDReaderData().bBail != 0;
}

} // namespace Audio
} // namespace Sk8
