// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Particle::cSkaterParticleManager: the particle effects of one skater.

#ifndef PRESENTATION_PARTICLE_SKATERPARTICLEMANAGER_H
#define PRESENTATION_PARTICLE_SKATERPARTICLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "particlemanager.h"
#include "audio/materialtypes.h"
#include "pegasus/raindata.h"

namespace Sk8 {
namespace Particle {

/// The skater state cSkaterParticleManager feeds its particle systems each frame: wheel and foot
/// positions, velocity, board and slide speed, and per wheel the surface and the sliding, landed
/// and contact flags.
struct SkaterPSData
{
    rw::math::vpu::Vector3 mWheelPos[4];
    rw::math::vpu::Vector3 mRightFootPos;
    rw::math::vpu::Vector3 mLeftFootPos;
    rw::math::vpu::Vector3 mVelocity;
    float mBoardSpeed;
    float mSlideSpeed;
    pegasus::tAudioSurfaceType mWheelSurface[4];
    bool mWheelSliding[4];
    bool mWheelLanded[4];
    bool mWheelInContact[4];
    bool footBreaking;
    bool isLeftFootOnDeck;
};

} // namespace Particle
} // namespace Sk8

namespace Sk8 {

class cParticlePresEntity;

namespace Particle {

/// Particle manager of one skater (mSkaterId): wheel landing dust, thrown dirt and power slide dust
/// per wheel, foot brake dust and the X Games "fluffy fluff", from the skater's audio presentation
/// state (mSkaterPSData).
class cSkaterParticleManager : public cParticleManager
{
    SkaterPSData mSkaterPSData;
    unsigned int mWheelVelocityTraceParticleIDs[4];
    Sk8::cParticlePresEntity *mWheelSlidingPSEntity[4];
    Sk8::cParticlePresEntity *mWheelThrowPSEntity[4];
    eParticleDef mWheelLastSurface[4];
    bool mWheelsWereOnGround[4];
    Sk8::cParticlePresEntity *mFootBrakePSEntity;
    Sk8::cParticlePresEntity *mFluffyFluffEntity;
    float mfTime;
    bool mbSurfaceOverwrite;
    unsigned char mSkaterId;

public:
    cSkaterParticleManager();

    virtual ~cSkaterParticleManager();

    virtual void Update(float dT);

    virtual void Purge();

    void SetSkaterId(unsigned char id)
    {
        mSkaterId = id;
    }

    unsigned char GetSkaterId();

private:
    pegasus::tAudioSurfaceType GetPegasusMaterial(const Sk8::Audio::eAudioMaterialTypes surface);

    eParticleDef GetSurfaceBase(pegasus::tAudioSurfaceType audioSurfaceType);

    void UpdateSkateboardParticles(float dT);

    void UpdateSkeletonParticles(float dT);
};

} // namespace Particle
} // namespace Sk8

#endif // PRESENTATION_PARTICLE_SKATERPARTICLEMANAGER_H
