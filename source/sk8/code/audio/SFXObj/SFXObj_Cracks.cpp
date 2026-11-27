// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Cracks: the clacks of the skateboard wheels rolling over pavement cracks, slats
/// and seams. One Csis seam sound per wheel; the surface pattern under the board picks an aud_cracks
/// collection whose grid (square patterns) or slat width (slat patterns) says when a wheel crosses one.

#include "sfxobj_cracks.hpp"

#include <math.h>
#include <new>

#include "EASTL/algorithm.h"
#include "audio/audioassetmanager.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8_aems_skateboard.h"
#include "audio/States/state_player.hpp"
#include "presentation/presentation.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

// The asserts and prints sit on the lines the binary reports (#line before each).

/// Distance that keeps the rear wheels' slat countdown from firing (the front wheels re-arm it).
static const float SlatReset = 999.0f;

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;

enum
{
    // Input of this object's mixer preset: full for the update a seam is played in, else 0.
    kCracksMixInSeamPlayed = 0,

    // Outputs of the mixer preset (ProcessUpdate).
    kCracksMixOutAzimuth = 0,
    kCracksMixOutDryLevel = 1,
    kCracksMixOutPitch = 2,
    kCracksMixOutLowPass = 3,
    kCracksMixOutHighPass = 4,
    kCracksMixOutWetLevel = 5,
    kCracksMixOutDryLevelSoftWheels = 6,

    // Csis sound parameters.
    kCracksFullLevel = 0x7FFF,
    kCracksPitchUnity = 0x1000,             ///< pitch that leaves the sample unchanged
    kCracksLowPassOpen = 25000,             ///< open low-pass filter (Hz)
    kCracksSpeedScale = 10000,              ///< the seam speed parameter runs 0..10000
    kCracksTurnScale = 1000,                ///< turning parameter per unit of SFXCTL turn
    kCracksMaxTurnStep = 100,               ///< largest change of the turning parameter per update

    // Seam surface parameter: the eSeamType of the material (0..3), or 4 + its eTransitionType when
    // the wheel crosses into another material.
    kCracksTransitionSurfaceBase = 4,

    kCracksTriggerFirst = 1,                ///< seam_Trigger values: alternate per wheel, 0 = none
    kCracksTriggerSecond = 2,

    kCracksAemsWoodSidewalk = 10,           ///< AEMS_ID of the wood sidewalk pattern sounds

    kCracksTickWrap = 0x7FFF,               ///< mCurrentTick and mSeamTick restart past this

    // AudioAssetManager slot of the seams bank.
    kCracksBankType = 6,
    kCracksBankSeams = 0
};

/// The default collection of aud_cracks.
#define SFXOBJ_CRACKS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

/// Degrees to radians (GridAngle is in degrees).
#define SFXOBJ_CRACKS_DEG_TO_RAD 0.017453292f

/// Distance (cm) the rear wheels roll after the front wheels before they reach the same slat.
#define SFXOBJ_CRACKS_REAR_SLAT_OFFSET 50.0f

SndBase::TypeInfo SFXObj_Cracks::s_TypeInfo = { 65600, "SFXObj_Cracks", &SndBase::s_TypeInfo, SFXObj_Cracks::CreateObject };

// 0x829155F0
SndBase::TypeInfo *SFXObj_Cracks::GetTypeInfo() const
{
    return &SFXObj_Cracks::s_TypeInfo;
}

// 0x82915600
const char *SFXObj_Cracks::GetTypeName() const
{
    return SFXObj_Cracks::s_TypeInfo.typeName;
}

/**
  \brief Creates a cracks sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x8294D0E8
SndBase *SFXObj_Cracks::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Cracks *cracks = new (kMemCategory_Audio, "SFXObj_Cracks", EA::Allocator::MEM_PERM) SFXObj_Cracks;
        if (cracks != NULL)
            return cracks;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Cracks), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Cracks;
    }

    return NULL;
}

/**
  \brief Binds both aud_cracks instances to the default collection and loads the seams bank.
*/
// 0x829312C8
SFXObj_Cracks::SFXObj_Cracks()
    : mpPlayerState(NULL)
    , mCracksAttrib()
    , mDefaultCracksAttrib()
{
    mLastTurn = 0;

    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        mpSeam[wheel] = NULL;

    // No crack crossed yet.
    for (int direction = 0; direction < eDirection_MaxDirections; ++direction)
    {
        for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
            mLastCrackInDirection[direction][wheel] = 0x7FFFFFFF;
    }

    mCracksAttrib.Change(SFXOBJ_CRACKS_COLLECTION_DEFAULT);
    mDefaultCracksAttrib.Change(SFXOBJ_CRACKS_COLLECTION_DEFAULT);

    AudioAssetManagerSingleton::Get().SyncLoad("Seams_Bank.abk", kCracksBankType, kCracksBankSeams, eAssetType_AEMSBank, 0);

    // [0]: distance the front wheels rolled since the last slat; [1]: countdown to the rear wheels'.
    mDistanceSinceLastSlat[1] = SlatReset;
    mDistanceSinceLastSlat[0] = 0.0f;

    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        mPreviousWheelMaterial[wheel] = eAudioMaterialType_Max;

    mbValidPreviousData = false;
    mCurrentTick = 0;

    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        mSeamTick[wheel] = 0;
}

// 0x829314F8
SFXObj_Cracks::~SFXObj_Cracks()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(kCracksBankType, kCracksBankSeams);
}

/**
  \brief Deletes the seam sounds of the four wheels.
*/
// 0x82925B08
void SFXObj_Cracks::Destroy()
{
    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
    {
        if (mpSeam[wheel] != NULL)
        {
            delete mpSeam[wheel];
            mpSeam[wheel] = NULL;
        }
    }
}

// 0x82915690
void SFXObj_Cracks::Detach()
{
    Destroy();
}

/**
  \brief The controller slot for Index: the player physics controller is slot 0.
*/
// 0x829156A8
int SFXObj_Cracks::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x829156B8
void SFXObj_Cracks::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

// 0x829156D8
void SFXObj_Cracks::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);
}

/**
  \brief The mixer's azimuth output enumval while the player state uses the mixer values or the skater
         bails, else 0 (straight ahead).
*/
// 0x82925B78
int SFXObj_Cracks::GetAzimuthFromMixer(int enumval)
{
    if (mpPlayerState != NULL && (mpPlayerState->UseMixerValues() || mpPhysicsCtrl->InBailState()))
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_AZIM);
    else
        return 0;
}

/**
  \brief The mixer's pitch output enumval; unit pitch when the player state does not use the mixer
         values, 0 without a player state.
*/
// 0x82915720
int SFXObj_Cracks::GetPitchFromMixer(int enumval)
{
    if (mpPlayerState == NULL)
        return 0;

    if (mpPlayerState->UseMixerValues())
        return GetDMixOutput(enumval, Nicotine::DMixIO::DMX_PITCH);

    return kCracksPitchUnity;
}

/**
  \brief Switches the mixer output on and creates one seam sound per wheel, set to the wheel's surface
         and the skater's wheel type.
*/
// 0x8294D238
void SFXObj_Cracks::InitSFX()
{
    SndBase::InitSFX();

    for (Sk8::Physics::eWheelIndex wheel = Sk8::Physics::WHEEL_FRONT_LEFT; wheel < Sk8::Physics::WHEEL_NUM; wheel = (Sk8::Physics::eWheelIndex)(wheel + 1))
    {
        int surface = GetCrackSurface(wheel, false);
        mpSeam[wheel] = new Csis::Class_Seams(0, kCracksFullLevel, 0, 0, kCracksPitchUnity, kCracksLowPassOpen, 0, 0, 0, 0,
                                              surface, mpPhysicsCtrl->GetWheelType(), 0, 0, wheel, 0, 0, 0, 0);
        mSeamFlipper[wheel] = true;
    }
}

/**
  \brief Clears the seam triggers and the mixer's seam input, plays the seams of surface changes or,
         above Speed_Minimum, of the cracks the wheels cross, then sends the seam parameters.
  \param t  Time since the last update (unused).
*/
// 0x82956C38
void SFXObj_Cracks::UpdateParams(float t)
{
    if (!m_pStateBase->IsAttached())
        return;

    Set3DMix_Input(kCracksMixInSeamPlayed, 0);

    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        mpSeam[wheel]->SetSeam_Trigger(0);

    if (!CheckForSurfaceChanges() && mpPhysicsCtrl->GetBoardSpeed() > mCracksAttrib.Speed_Minimum())
    {
        ProcessWheels(eDirection_X);
        ProcessWheels(eDirection_Z);
    }

    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        mpSeam[wheel]->CommitMemberData();
}

/**
  \brief Plays the seams of the cracks the wheels cross in one direction of the surface pattern.
         Square patterns: a seam for each wheel whose grid cell changed (left and right wheels at least
         MinFramesBetweenLeftRight apart, angled when only one wheel of the pair crosses); in a manual
         only the front wheels count. Slat patterns: front seams every Slat_Width of travel, rear seams
         SFXOBJ_CRACKS_REAR_SLAT_OFFSET later.
  \param direction  Pattern direction to test (slats only use eDirection_X).
*/
// 0x82954FD8
void SFXObj_Cracks::ProcessWheels(SFXObj_Cracks::eDirection direction)
{
    // A Test_Pattern of -1 means no test: the pattern under the front left wheel, or under the rear
    // right wheel in a manual whose front wheels are off the ground.
    pegasus::tSurfacePatternType pattern;
    int testPattern = mDefaultCracksAttrib.Test_Pattern();
    if (testPattern == -1)
    {
        pattern = mpPhysicsCtrl->GetSurfacePattern(Sk8::Physics::WHEEL_FRONT_LEFT);
        bool inManual = mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake();
        if (inManual && !mpPhysicsCtrl->GetLanded(Sk8::Physics::WHEEL_FRONT_LEFT))
            pattern = mpPhysicsCtrl->GetSurfacePattern(Sk8::Physics::WHEEL_REAR_RIGHT);
    }
    else
    {
        pattern = (pegasus::tSurfacePatternType)testPattern;
    }

    PrintPattern(pattern);

    if (pattern == pegasus::eSurfacePatternType_None)
    {
        for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
            mpSeam[wheel]->SetPatterns(0);
        return;
    }

    mCracksAttrib.Change(AudioSystemSingleton::Get().SurfacePatternToKey(pattern));

    eSurfacePatternStyle style = mCracksAttrib.Pattern_Style();
    if (style == eSurfacePatternStyle_None)
    {
        for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
            mpSeam[wheel]->SetPatterns(0);
        return;
    }

    if (++mCurrentTick > kCracksTickWrap)
    {
        mCurrentTick = 0;
        mSeamTick[Sk8::Physics::WHEEL_FRONT_LEFT] = 0;
        mSeamTick[Sk8::Physics::WHEEL_FRONT_RIGHT] = 0;
        mSeamTick[Sk8::Physics::WHEEL_REAR_LEFT] = 0;
        mSeamTick[Sk8::Physics::WHEEL_REAR_RIGHT] = 0;
    }

    if (style == eSurfacePatternStyle_Square)
    {
        bool frontLeft = InContactWithCrack(Sk8::Physics::WHEEL_FRONT_LEFT, direction);
        bool frontRight = InContactWithCrack(Sk8::Physics::WHEEL_FRONT_RIGHT, direction);

        bool inManual = mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake();
        bool rearLeft = false;
        bool rearRight = false;
        if (!inManual)
        {
            rearLeft = InContactWithCrack(Sk8::Physics::WHEEL_REAR_LEFT, direction);
            rearRight = InContactWithCrack(Sk8::Physics::WHEEL_REAR_RIGHT, direction);
        }

        // Both wheels of a pair on the crack: the board crosses it square, else at an angle.
        bool bothFront = frontLeft && frontRight;
        if (frontLeft)
        {
            if (mCurrentTick - mSeamTick[Sk8::Physics::WHEEL_FRONT_RIGHT] > mCracksAttrib.MinFramesBetweenLeftRight())
            {
                PlaySeam(Sk8::Physics::WHEEL_FRONT_LEFT, !bothFront, false);
                mSeamTick[Sk8::Physics::WHEEL_FRONT_LEFT] = mCurrentTick;
            }
        }
        else if (frontRight && mCurrentTick - mSeamTick[Sk8::Physics::WHEEL_FRONT_LEFT] > mCracksAttrib.MinFramesBetweenLeftRight())
        {
            PlaySeam(Sk8::Physics::WHEEL_FRONT_RIGHT, !bothFront, false);
            mSeamTick[Sk8::Physics::WHEEL_FRONT_RIGHT] = mCurrentTick;
        }

        bool bothRear = rearLeft && rearRight;
        if (rearLeft)
        {
            if (mCurrentTick - mSeamTick[Sk8::Physics::WHEEL_REAR_RIGHT] > mCracksAttrib.MinFramesBetweenLeftRight())
            {
                PlaySeam(Sk8::Physics::WHEEL_REAR_LEFT, !bothRear, false);
                mSeamTick[Sk8::Physics::WHEEL_REAR_LEFT] = mCurrentTick;
            }
        }
        else if (rearRight && mCurrentTick - mSeamTick[Sk8::Physics::WHEEL_REAR_LEFT] > mCracksAttrib.MinFramesBetweenLeftRight())
        {
            PlaySeam(Sk8::Physics::WHEEL_REAR_RIGHT, !bothRear, false);
            mSeamTick[Sk8::Physics::WHEEL_REAR_RIGHT] = mCurrentTick;
        }
    }
    else if (style == eSurfacePatternStyle_Slats)
    {
        if (!mpPhysicsCtrl->GetInAir() && direction == eDirection_X)
        {
            float gameSpeed = Sk8::Presentation::Get()->GetAudioPresentation().GetGameSpeed();
            if (gameSpeed > 2.0f)
                gameSpeed = 2.0f;

            // Board speed in m/s to cm travelled this update.
            float distance = gameSpeed * (mpPhysicsCtrl->GetBoardSpeed() * 100.0f) * m_pStateBase->GetDeltaTime();

            mDistanceSinceLastSlat[0] += distance;
            if (mDistanceSinceLastSlat[1] <= SFXOBJ_CRACKS_REAR_SLAT_OFFSET)
                mDistanceSinceLastSlat[1] -= distance;

            if (mDistanceSinceLastSlat[0] > mCracksAttrib.Slat_Width())
            {
                PlaySeam(Sk8::Physics::WHEEL_FRONT_LEFT, false, false);
                PlaySeam(Sk8::Physics::WHEEL_FRONT_RIGHT, false, false);
                mDistanceSinceLastSlat[0] = 0.0f;
                mDistanceSinceLastSlat[1] = SFXOBJ_CRACKS_REAR_SLAT_OFFSET;
            }

            if (mDistanceSinceLastSlat[1] <= 0.0f)
            {
                PlaySeam(Sk8::Physics::WHEEL_REAR_LEFT, false, false);
                PlaySeam(Sk8::Physics::WHEEL_REAR_RIGHT, false, false);
                mDistanceSinceLastSlat[1] = SlatReset;
            }
        }
    }
}

/**
  \brief Rotates a wheel position about the vertical axis into the pattern grid's frame.
  \param pos    The wheel position.
  \param angle  The grid angle in degrees.
  \return       pos with X and Z rotated by angle.
*/
// 0x82925C30
rw::math::vpu::Vector3 SFXObj_Cracks::GetRotatedWheelPos(rw::math::vpu::Vector3 pos, int angle)
{
    float radians = (float)angle * SFXOBJ_CRACKS_DEG_TO_RAD;

    float x = pos.X();
    float z = pos.Z();

    pos.X() = x * cos(radians) - sin(radians) * z;
    pos.Z() = sin(radians) * x + cos(radians) * z;
    return pos;
}

/**
  \brief Whether a wheel on the ground moved into another cell of the crack grid in direction since
         the last test (cells Grid_Length long along X, Grid_Width along Z; the wood sidewalk scales
         both by Wood_Sidewalk_Mult on wood).
*/
// 0x8294D4A8
bool SFXObj_Cracks::InContactWithCrack(Sk8::Physics::eWheelIndex wheel, SFXObj_Cracks::eDirection direction)
{
    if (mpPhysicsCtrl->GetInAir() || mpPhysicsCtrl->IsRailGrind())
        return false;

#line 403
    XCORE_ASSERT(wheel > -1 && wheel < Sk8::Physics::WHEEL_NUM);

    rw::math::vpu::Vector3 gridPos = GetRotatedWheelPos(mpPhysicsCtrl->GetWheelPos(wheel), mCracksAttrib.GridAngle());

    float gridScale = 1.0f;
    if (GetCrackSurface(wheel, false) == eSeamType_Wood && mCracksAttrib.AEMS_ID() == kCracksAemsWoodSidewalk)
        gridScale = mDefaultCracksAttrib.Wood_Sidewalk_Mult();

    float position = gridPos.GetX();
    float cellSize = mCracksAttrib.Grid_Length() * gridScale;
    if (direction == eDirection_Z)
    {
        cellSize = mCracksAttrib.Grid_Width() * gridScale;
        position = gridPos.GetZ();
    }

    int closestCrack = (int)floor(position / cellSize);
    if (mLastCrackInDirection[direction][wheel] == closestCrack)
        return false;

    mLastCrackInDirection[direction][wheel] = closestCrack;
    return true;
}

/**
  \brief Triggers a wheel's seam sound: alternates its trigger value so each crossing restarts it,
         sets the angle, surface and wheel type and pulses the mixer's seam input.
  \param bAngle       The board crosses the crack at an angle (one wheel of the pair).
  \param bTransition  The wheel crosses into another material (transition surface).
*/
// 0x8294D688
void SFXObj_Cracks::PlaySeam(Sk8::Physics::eWheelIndex wheel, bool bAngle, bool bTransition)
{
#line 441
    XCORE_ASSERT(mpSeam[wheel] != 0);

    mpSeam[wheel]->SetAngle(bAngle ? 1 : 0);
    mpSeam[wheel]->SetSeam_Trigger(mSeamFlipper[wheel] ? kCracksTriggerFirst : kCracksTriggerSecond);
    mSeamFlipper[wheel] = !mSeamFlipper[wheel];

    int surface = GetCrackSurface(wheel, bTransition);
    eWheelType wheelType = mpPhysicsCtrl->GetWheelType();
    mpSeam[wheel]->SetSurface(surface);
    mpSeam[wheel]->SetWheel_Type(wheelType);

    Set3DMix_Input(kCracksMixInSeamPlayed, kDMixInputMax);
}

/**
  \brief Updates every seam sound from the mixer (levels, filters, azimuth, pitch) and the board:
         speed, wheel type, turning (at most kCracksMaxTurnStep change per seam update), manual,
         pushing, the pattern's rattle and transition volumes and its AEMS pattern.
*/
// 0x8294D840
void SFXObj_Cracks::ProcessUpdate()
{
    if (!m_pStateBase->IsAttached())
        return;

    for (int i = 0; i < Sk8::Physics::WHEEL_NUM; ++i)
    {
#line 467
        XCORE_ASSERT(mpSeam[i]);

        int dryLevel = GetDMixOutput(kCracksMixOutDryLevel, Nicotine::DMixIO::DMX_VOL);
        if (mpPhysicsCtrl->GetWheelType() == eWheelType_Soft)
            dryLevel = GetDMixOutput(kCracksMixOutDryLevelSoftWheels, Nicotine::DMixIO::DMX_VOL);

        int azimuth = GetAzimuthFromMixer(kCracksMixOutAzimuth);
        int pitch = GetPitchFromMixer(kCracksMixOutPitch);
        int wetLevel = GetDMixOutput(kCracksMixOutWetLevel, Nicotine::DMixIO::DMX_VOL);
        int lowPass = GetDMixOutput(kCracksMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
        int highPass = GetDMixOutput(kCracksMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);

        // Seam speed: 0 up to 0.5 m/s, full at 13 m/s.
        float boardSpeed = mpPhysicsCtrl->GetBoardSpeed();
        float speedFraction = eastl::min_alt(1.0f, eastl::max_alt(0.0f, (boardSpeed - 0.5f) * 0.08f));
        int speed = (int)(speedFraction * (float)kCracksSpeedScale);

        if (mCracksAttrib.FadeOnSpeed())
        {
            dryLevel = (int)((float)dryLevel * boardSpeed * 0.1f);
            if (dryLevel > kCracksFullLevel)
                dryLevel = kCracksFullLevel;
        }

        mpSeam[i]->SetVolume(kCracksFullLevel);
        mpSeam[i]->SetDry_Level(dryLevel);
        mpSeam[i]->SetWet_Level(wetLevel);
        mpSeam[i]->SetLowPass(lowPass);
        mpSeam[i]->SetHighPass(highPass);
        mpSeam[i]->SetAzimuth(azimuth);
        mpSeam[i]->SetPitch(pitch);
        mpSeam[i]->SetSpeed(speed);
        mpSeam[i]->SetWheel_Type(mpPhysicsCtrl->GetWheelType());

        // mLastTurn is shared by the four seams, so the turn may move up to four steps per update.
        int turning = (int)(mpPhysicsCtrl->GetTurn() * (float)kCracksTurnScale);
        if (turning > mLastTurn)
        {
            if (turning - mLastTurn > kCracksMaxTurnStep)
                turning = mLastTurn + kCracksMaxTurnStep;
        }
        else if (turning < mLastTurn && mLastTurn - turning > kCracksMaxTurnStep)
        {
            turning = mLastTurn - kCracksMaxTurnStep;
        }
        mLastTurn = turning;

        if (turning < 0)
            turning = -turning;
        mpSeam[i]->SetTurning(turning);

        mpSeam[i]->SetRattle((int)(mCracksAttrib.RattleVol() * 32767.0f));
        mpSeam[i]->SetManual(mpPhysicsCtrl->IsManual() || mpPhysicsCtrl->IsManualBrake());
        mpSeam[i]->SetTransition((int)(mCracksAttrib.TransitionVol() * 32767.0f));
        mpSeam[i]->SetPushing(mpPhysicsCtrl->IsPushing());
        mpSeam[i]->SetPatterns(mCracksAttrib.AEMS_ID());
        mpSeam[i]->CommitMemberData();
    }
}

/**
  \brief The seam surface parameter of a wheel: the eSeamType of its material, or for a transition
         kCracksTransitionSurfaceBase + its eTransitionType; 0 on an untagged material.
*/
// 0x829315C0
int SFXObj_Cracks::GetCrackSurface(Sk8::Physics::eWheelIndex wheel, bool bTransition)
{
    int surface = eSeamType_Small;

    eAudioMaterialTypes material = mpPhysicsCtrl->GetWheelMaterial(wheel);
    if (material != eAudioMaterialType_Max)
    {
        if (!bTransition)
            surface = AudioSystemSingleton::Get().GetSeamType(material);
        else
            surface = AudioSystemSingleton::Get().GetTransitionType(material) + kCracksTransitionSurfaceBase;
    }

    return surface;
}

// 0x829316B8
int SFXObj_Cracks::GetWheelType()
{
    return mpPhysicsCtrl->GetWheelType();
}

/**
  \brief Plays a transition seam for every wheel whose material changed since the last update (not
         across a jump: the previous materials are forgotten in the air).
  \return  Whether a wheel changed material.
*/
// 0x8294DF90
bool SFXObj_Cracks::CheckForSurfaceChanges()
{
    bool changed = false;

    if (mpPhysicsCtrl->GetInAir())
        mbValidPreviousData = false;

    if (mbValidPreviousData)
    {
        for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        {
            if (mPreviousWheelMaterial[wheel] != mpPhysicsCtrl->GetWheelMaterial(wheel))
            {
                PlaySeam((Sk8::Physics::eWheelIndex)wheel, false, true);
                changed = true;
            }
        }
    }

    for (int wheel = 0; wheel < Sk8::Physics::WHEEL_NUM; ++wheel)
        mPreviousWheelMaterial[wheel] = mpPhysicsCtrl->GetWheelMaterial(wheel);

    mbValidPreviousData = true;
    return changed;
}

/**
  \brief Debug print of the surface pattern under the local skater (AudioSystem surface pattern debug
         output on).
*/
// 0x829316C8
void SFXObj_Cracks::PrintPattern(pegasus::tSurfacePatternType pattern)
{
    if (AudioSystemSingleton::Get().GetSurfacePatternDebugOutput() && static_cast<const CSTATE_Player *>(m_pStateBase)->IsLocalSkater())
    {
        switch (pattern)
        {
#line 608
            case pegasus::eSurfacePatternType_None:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_None\n");
                break;
            case pegasus::eSurfacePatternType_SpiderCrack:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_SpiderCrack\n");
                break;
            case pegasus::eSurfacePatternType_Square2x2:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Square2x2\n");
                break;
            case pegasus::eSurfacePatternType_Square4x4:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Square4x4\n");
                break;
            case pegasus::eSurfacePatternType_Square8x8:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Square8x8\n");
                break;
            case pegasus::eSurfacePatternType_Square12x12:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Square12x12\n");
                break;
            case pegasus::eSurfacePatternType_Square24x24:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Square24x24\n");
                break;
            case pegasus::eSurfacePatternType_IrregularSmall:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_IrregularSmall\n");
                break;
            case pegasus::eSurfacePatternType_IrregularMedium:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_IrregularMedium\n");
                break;
            case pegasus::eSurfacePatternType_IrregularLarge:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_IrregularLarge\n");
                break;
            case pegasus::eSurfacePatternType_Slats:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Slats\n");
                break;
            case pegasus::eSurfacePatternType_Sidewalk:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Sidewalk\n");
                break;
            case pegasus::eSurfacePatternType_BrickTileRandomSize:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_BrickTileRandomSize\n");
                break;
            case pegasus::eSurfacePatternType_MiniTile:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_MiniTile\n");
                break;
            case pegasus::eSurfacePatternType_Special1:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Special1\n");
                break;
            case pegasus::eSurfacePatternType_Special2:
                XCORE_PRINT("AudioSFX", "[SFX] Surface Pattern = eSurfacePatternType_Special2\n");
                break;
            default:
                break;
        }
    }
}

} // namespace Audio
} // namespace Sk8
