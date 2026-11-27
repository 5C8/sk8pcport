// (c) Electronic Arts. All Rights Reserved.
/// \file skaterparticlemanager.cpp
/// Sk8::Particle::cSkaterParticleManager: the particle effects of one skater (wheel landing dust,
/// thrown dirt, power slide dust, foot brake dust and the X Games "fluffy fluff").
#include "skaterparticlemanager.h"

#include "particlepresentity.h"
#include "audio/audiosystem.h"
#include "lionrec/lionrecmanager.h"
#include "presentation/presentation.h"
#include "scaffold/core/math/math.h"

namespace Sk8 {
namespace Particle {

#line 7
static cVarBoolRef kSkateboardLandingDust("Particle_Skateboard", "kSkateboardLandingDust", "Enable Landing Dust", true, NULL);
static cVarBoolRef kSkateboardThrowStuff("Particle_Skateboard", "kSkateboardThrowStuff", "Enable Throw Stuff", true, NULL);
static cVarBoolRef kSkateboardPowerSlideDust("Particle_Skateboard", "kSkateboardPowerSlideDust", "Enable Power Slide Dust", true, NULL);

static cVarBoolRef kSkaterBrakeDust("Particle_Skater", "kSkaterBrakeDust", "Enable Braking Dust", true, NULL);
static cVarBoolRef kSkaterPushDust("Particle_Skater", "kSkaterPushDust", "Enable Push Dust", true, NULL);

typedef SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> > AudioSystemSingleton;

enum
{
    kNumWheels = 4,             ///< Wheels of a skateboard (the per wheel arrays).
    kNoSkater = 8,              ///< mSkaterId before SetSkaterId.
    kMaxLeafWaypoints = 52,     ///< Size of the waypoint search buffers.
};

/// No particle surface yet: GetSurfaceBase never returns this definition.
#define kNoParticleSurface kParticleDef_world_fire

/// Board speed above which a braking foot raises dust.
#define kMinFootBrakeSpeed 0.5f

/// Squared horizontal speed above which a wheel on the ground throws dirt.
#define kMinThrowSpeedSquared 4.0f

/// No particle effect yet; each wheel counts as on the ground (no landing dust on the first frame).
// 0x82E43168
#line 17
cSkaterParticleManager::cSkaterParticleManager()
    : mSkaterId(kNoSkater)
    , mfTime(0.0f)
    , mFootBrakePSEntity(NULL)
    , mFluffyFluffEntity(NULL)
    , mbSurfaceOverwrite(false)
{
    for (int i = 0; i < kNumWheels; ++i)
    {
        mWheelSlidingPSEntity[i] = NULL;
        mWheelThrowPSEntity[i] = NULL;
        mWheelLastSurface[i] = kNoParticleSurface;
        mWheelsWereOnGround[i] = true;
    }
}

// 0x82E423E8
#line 33
cSkaterParticleManager::~cSkaterParticleManager()
{
}

/// Deletes every particle entity and forgets the ones the skater kept.
// 0x82E3EAE0
#line 37
void cSkaterParticleManager::Purge()
{
    cParticleManager::Purge();
    mFluffyFluffEntity = NULL;
    mFootBrakePSEntity = NULL;

    for (int i = 0; i < kNumWheels; ++i)
    {
        mWheelSlidingPSEntity[i] = NULL;
        mWheelThrowPSEntity[i] = NULL;
        mWheelLastSurface[i] = kNoParticleSurface;
        mWheelsWereOnGround[i] = true;
    }
}

/**
  \brief The pegasus surface type of an audio material (the audio materials follow the surface types,
         one lower).
  \param surface  The audio material.
  \return         The surface type, or eAudioSurfaceType_Undefined for no or an unknown material.
*/
// 0x82E3C130
#line 51
pegasus::tAudioSurfaceType cSkaterParticleManager::GetPegasusMaterial(const Sk8::Audio::eAudioMaterialTypes surface)
{
    if (surface == Audio::eAudioMaterialType_Max)
        return pegasus::eAudioSurfaceType_Undefined;

    pegasus::tAudioSurfaceType pegasusSurface = static_cast<pegasus::tAudioSurfaceType>(surface + 1);
    if (pegasusSurface >= pegasus::kAudioSurfaceTypeCount || pegasusSurface < pegasus::eAudioSurfaceType_Undefined)
        return pegasus::eAudioSurfaceType_Undefined;
    return pegasusSurface;
}

/**
  \brief Takes the skater's state from the audio presentation, updates the fluffy fluff (only for
         the local skater, never in the X Games) and the board and skeleton particles, then the
         particle entities.
  \param dT  Frame time.
*/
// 0x82E46968
#line 62
void cSkaterParticleManager::Update(float dT)
{
    mfTime += dT;
    const AudioPresentation &audioPresentation = Presentation::Get()->GetAudioPresentation();
    if (audioPresentation.GetSkaterCount() > mSkaterId)
    {
        AudioPresentation::SkaterData skaterData = audioPresentation.GetInterpolatedSkater(mSkaterId);

        // The skater's state. The feet are at the back wheels.
        mSkaterPSData.footBreaking = skaterData.footBreaking;
        mSkaterPSData.isLeftFootOnDeck = skaterData.leftFootOnDeck;
        mSkaterPSData.mLeftFootPos = skaterData.wheelPos[2];
        mSkaterPSData.mRightFootPos = skaterData.wheelPos[3];
        mSkaterPSData.mWheelInContact[0] = skaterData.flLanded;
        mSkaterPSData.mWheelInContact[1] = skaterData.frLanded;
        mSkaterPSData.mWheelInContact[2] = skaterData.rlLanded;
        mSkaterPSData.mWheelInContact[3] = skaterData.rrLanded;
        mSkaterPSData.mVelocity = skaterData.skaterVel;
        mSkaterPSData.mSlideSpeed = skaterData.wheelSlide;
        mSkaterPSData.mBoardSpeed = skaterData.boardSpeed;

        for (int i = 0; i < kNumWheels; ++i)
        {
            mSkaterPSData.mWheelSurface[i] = GetPegasusMaterial(skaterData.wheelMaterial[i]);
            mSkaterPSData.mWheelSliding[i] = skaterData.wheelSlide != 0.0f && mSkaterPSData.mWheelInContact[i];
            mSkaterPSData.mWheelPos[i] = skaterData.wheelPos[i];

            // A wheel lands when it touches the ground again.
            mSkaterPSData.mWheelLanded[i] = !mWheelsWereOnGround[i] && mSkaterPSData.mWheelInContact[i];
            mWheelsWereOnGround[i] = mSkaterPSData.mWheelInContact[i];
        }

        // Near a leaves waypoint every surface makes leaves (GetSurfaceBase).
        unsigned int numWaypointsFound = 0;
        pegasus::tWayPoint *pWaypointList[kMaxLeafWaypoints];
        float distance[kMaxLeafWaypoints];
        rw::math::vpu::Vector2 skaterXZ(skaterData.boardPos.GetX(), skaterData.boardPos.GetZ());
        Presentation::Get()->GetParticlePresentation().GetWaypointManager().GetLeafWaypointsWithinRange(skaterXZ, mSettings.ps_leaf_distance(), 1, pWaypointList, distance, numWaypointsFound);
        mbSurfaceOverwrite = numWaypointsFound != 0;

        if (skaterData.local)
        {
            if (AudioSystemSingleton::Get().IsInXGames())
            {
                if (mFluffyFluffEntity != NULL)
                {
                    DestroyParticleEntity(mFluffyFluffEntity);
                    mFluffyFluffEntity = NULL;
                }
            }
            else
            {
                // The fluffy fluff floats ps_fluffyfluff_position along the velocity ahead of the skater, facing it.
                rw::math::vpu::Vector3 fluffypos = skaterData.skaterPos + skaterData.skaterVel * mSettings.ps_fluffyfluff_position();
                rw::math::vpu::Matrix44Affine particleTransform(rw::math::vpu::GetMatrix44Affine_Identity());
                particleTransform = Math::Matrix44AffineFromLookAtUpEyePos(skaterData.skaterPos - skaterData.skaterVel, rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), fluffypos);
                if (mFluffyFluffEntity == NULL)
                {
                    mFluffyFluffEntity = CreateParticleEntity(kParticleDef_skater_fluffyfluff, particleTransform);
                    if (mFluffyFluffEntity != NULL)
                    {
                        mFluffyFluffEntity->SetTimerEnable(false);
                    }
                }
                else
                {
                    mFluffyFluffEntity->SetTransform(particleTransform);
                }
            }
        }

        UpdateSkateboardParticles(dT);
        UpdateSkeletonParticles(dT);
        cParticleManager::Update(dT);
    }
}

/**
  \brief The first particle definition (the foot brake one) of the effects a surface makes; the
         effect offsets (eParticleDefOffset) select the others. Everything near a leaves waypoint
         makes leaves.
  \param audioSurfaceType  The surface.
  \return                  The base definition, or kParticleDef_Count for a surface without effects.
*/
// 0x82E3C160
#line 147
eParticleDef cSkaterParticleManager::GetSurfaceBase(pegasus::tAudioSurfaceType audioSurfaceType)
{
    if (mbSurfaceOverwrite)
        return kParticleDef_leaves_footbrake;
    switch (audioSurfaceType)
    {
        case pegasus::eAudioSurfaceType_Undefined:
        case pegasus::eAudioSurfaceType_AsphaltSmooth:
        case pegasus::eAudioSurfaceType_AsphaltRough:
        case pegasus::eAudioSurfaceType_Bush:
        case pegasus::eAudioSurfaceType_Pottery:
        case pegasus::eAudioSurfaceType_GarbageBag:
        case pegasus::eAudioSurfaceType_GarbageSpill:
        case pegasus::eAudioSurfaceType_BrickSmooth:
        case pegasus::eAudioSurfaceType_BrickCoarse:
        case pegasus::eAudioSurfaceType_DeepSnow:
        case pegasus::eAudioSurfaceType_PackedSnow:
        case pegasus::eAudioSurfaceType_Ice:
            return kParticleDef_asphaltsmooth_footbrake;
        case pegasus::eAudioSurfaceType_ConcretePolished:
        case pegasus::eAudioSurfaceType_ConcreteRough:
        case pegasus::eAudioSurfaceType_ConcreteAggregate:
        case pegasus::eAudioSurfaceType_ConcreteCurb:
        case pegasus::eAudioSurfaceType_ConcreteBench:
            return kParticleDef_concreterough_footbrake;
        case pegasus::eAudioSurfaceType_Dirt:
            return kParticleDef_dirt_footbrake;
        case pegasus::eAudioSurfaceType_Grass:
            return kParticleDef_grass_footbrake;
        case pegasus::eAudioSurfaceType_Leaves:
            return kParticleDef_leaves_footbrake;
        default:
            return kParticleDef_Count;
    }
}

/**
  \brief Per wheel on a surface with effects: landing dust when the wheel lands, thrown dirt while it
         rolls fast on the ground (none on dirt) and power slide dust while it slides.
  \param dT  Frame time.
*/
// 0x82E45470
#line 192
void cSkaterParticleManager::UpdateSkateboardParticles(float dT)
{
    for (unsigned int i = 0; i < kNumWheels; ++i)
    {
        eParticleDef surfaceBase = GetSurfaceBase(mSkaterPSData.mWheelSurface[i]);
        if (surfaceBase == kParticleDef_Count)
            continue;

        if (kSkateboardLandingDust)
        {
            if (mSkaterPSData.mWheelLanded[i])
            {
                // A one-shot effect at the wheel: it dies with its lifetime.
                rw::math::vpu::Matrix44Affine particleTransform(rw::math::vpu::GetMatrix44Affine_Identity());
                particleTransform.WAxis() = mSkaterPSData.mWheelPos[i];
                CreateParticleEntity(static_cast<eParticleDef>(surfaceBase + kPSDefOffset_wheelland), particleTransform);
            }
        }

        if (kSkateboardThrowStuff)
        {
            rw::math::vpu::Vector3 groundVelocity = mSkaterPSData.mVelocity;
            groundVelocity.SetY(0.0f);
            if (mSkaterPSData.mWheelInContact[i] && rw::math::vpu::MagnitudeSquared(groundVelocity) > kMinThrowSpeedSquared)
            {
                // Thrown backwards: the effect faces against the velocity.
                rw::math::vpu::Matrix44Affine particleTransform(rw::math::vpu::GetMatrix44Affine_Identity());
                particleTransform = Math::Matrix44AffineFromLookAtUpEyePos(mSkaterPSData.mWheelPos[i] - mSkaterPSData.mVelocity, rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), mSkaterPSData.mWheelPos[i]);
                if (mWheelLastSurface[i] != surfaceBase)
                {
                    // The surface changed: replace the effect.
                    mWheelLastSurface[i] = kNoParticleSurface;
                    if (mWheelThrowPSEntity[i] != NULL)
                    {
                        DestroyParticleEntity(mWheelThrowPSEntity[i]);
                        mWheelThrowPSEntity[i] = NULL;
                    }
                    if (mSkaterPSData.mWheelSurface[i] != pegasus::eAudioSurfaceType_Dirt)
                    {
                        eParticleDef throwDef = static_cast<eParticleDef>(surfaceBase + kPSDefOffset_wheelthrow);
                        mWheelThrowPSEntity[i] = CreateParticleEntity(throwDef, particleTransform);
                        if (mWheelThrowPSEntity[i] != NULL)
                        {
                            mWheelThrowPSEntity[i]->SetTimerEnable(false);
                            mWheelLastSurface[i] = surfaceBase;
                        }
                    }
                }
                else
                {
                    // Not NULL-checked: the effect exists whenever mWheelLastSurface is a surface
                    // (unless the manager's Update removed it after Lion lost its instance).
                    mWheelThrowPSEntity[i]->SetTransform(particleTransform);
                }
            }
            else if (mWheelThrowPSEntity[i] != NULL)
            {
                DestroyParticleEntity(mWheelThrowPSEntity[i]);
                mWheelThrowPSEntity[i] = NULL;
                mWheelLastSurface[i] = kNoParticleSurface;
            }
        }

        if (kSkateboardPowerSlideDust)
        {
            if (mSkaterPSData.mWheelSliding[i])
            {
                rw::math::vpu::Matrix44Affine particleTransform(rw::math::vpu::GetMatrix44Affine_Identity());
                particleTransform = Math::Matrix44AffineFromLookAtUpEyePos(mSkaterPSData.mWheelPos[i] - mSkaterPSData.mVelocity, rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), mSkaterPSData.mWheelPos[i]);
                if (mWheelSlidingPSEntity[i] == NULL)
                {
                    eParticleDef slideDef = static_cast<eParticleDef>(surfaceBase + kPSDefOffset_wheelpowerslide);
                    cParticlePresEntity *pParticleEntity = CreateParticleEntity(slideDef, particleTransform);
                    if (pParticleEntity != NULL)
                    {
                        pParticleEntity->SetTimerEnable(false);
                        mWheelSlidingPSEntity[i] = pParticleEntity;
                    }
                }
                else
                {
                    mWheelSlidingPSEntity[i]->SetTransform(particleTransform);
                }
            }
            else if (mWheelSlidingPSEntity[i] != NULL)
            {
                DestroyParticleEntity(mWheelSlidingPSEntity[i]);
                mWheelSlidingPSEntity[i] = NULL;
            }
        }
    }
}

/**
  \brief Foot brake dust under the braking foot (the one not on the deck) while the board is fast enough.
  \param dT  Frame time.
*/
// 0x82E45A20
#line 293
void cSkaterParticleManager::UpdateSkeletonParticles(float dT)
{
    if (kSkaterBrakeDust)
    {
        if (mSkaterPSData.footBreaking && mSkaterPSData.mBoardSpeed > kMinFootBrakeSpeed)
        {
            // The braking foot is over the back wheel on its side.
            eParticleDef footBrakeDef = GetSurfaceBase(mSkaterPSData.isLeftFootOnDeck ? mSkaterPSData.mWheelSurface[3] : mSkaterPSData.mWheelSurface[2]);
            rw::math::vpu::Vector3 footPos = mSkaterPSData.isLeftFootOnDeck ? mSkaterPSData.mRightFootPos : mSkaterPSData.mLeftFootPos;
            rw::math::vpu::Matrix44Affine particleTransform(rw::math::vpu::GetMatrix44Affine_Identity());
            particleTransform.WAxis() = footPos;
            if (mFootBrakePSEntity == NULL)
            {
                mFootBrakePSEntity = CreateParticleEntity(footBrakeDef, particleTransform);
                if (mFootBrakePSEntity != NULL)
                {
                    mFootBrakePSEntity->SetTimerEnable(false);
                }
            }
            else if (mFootBrakePSEntity->GetKeyIndex() != footBrakeDef)
            {
                // The surface changed: the old effect is stopped here and removed by the manager's Update.
                DestroyParticleEntity(mFootBrakePSEntity);
                mFootBrakePSEntity = CreateParticleEntity(footBrakeDef, particleTransform);
                if (mFootBrakePSEntity != NULL)
                {
                    mFootBrakePSEntity->SetTimerEnable(false);
                    mFootBrakePSEntity->SetTransform(particleTransform);
                }
            }
            else
            {
                mFootBrakePSEntity->SetTransform(particleTransform);
            }
        }
        else if (mFootBrakePSEntity != NULL)
        {
            DestroyParticleEntity(mFootBrakePSEntity);
            mFootBrakePSEntity = NULL;
        }
    }
}

} // namespace Particle
} // namespace Sk8
