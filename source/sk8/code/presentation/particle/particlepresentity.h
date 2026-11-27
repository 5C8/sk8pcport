// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cParticlePresEntity: one particle effect instance of the presentation (a Lion effect with a lifetime).

#ifndef PRESENTATION_PARTICLE_PARTICLEPRESENTITY_H
#define PRESENTATION_PARTICLE_PARTICLEPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "particleenums.h"
#include "rw/math/vpu/matrix44affine.h"
#include "lionrec/lionrecmanager.h"
class LionRECManager;
class cLefInstance;

namespace Sk8 {

/// A particle effect of the presentation (144 bytes): its transform, GUID and emission base, the Lion
/// effect instance it created, its lifetime (counting down from the maximum when the timer is
/// enabled), the squared distance beyond which it is not drawn and its particle definition key.
class cParticlePresEntity
{
    rw::math::vpu::Matrix44Affine mTransform;
    unsigned __int64 mGUID;
    rw::math::vpu::VecFloat mEmissionBase;
    cLefInstance *mLefInstance;
    float mLifeTime;
    float mMaxLifeTime;
    float mMaxDistanceSquared;
    bool mTimerEnable;
    Particle::eParticleDef mParticleKeyIndex;

public:
    cParticlePresEntity();

    virtual ~cParticlePresEntity();

    void Update(LionRECManager &lionManager, float dT);

    void DestroyFromLion(LionRECManager &lionManager);

    void CreateInLion(LionRECManager &lionManager, int effectdef);

    // 0x82E3B668
    bool IsAlive()
    {
        return mLifeTime > 0.0f && mLifeTime <= mMaxLifeTime;
    }

    // 0x82E3B6A8
    void SetLifeTime(float time)
    {
        mMaxLifeTime = time;
        mLifeTime = time;
    }

    float GetLifeTime() const;

    // 0x82E3D8F0
    void SetTransform(rw::math::vpu::Matrix44Affine transform)
    {
        mTransform = transform;
    }

    // 0x82E3D938
    rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return mTransform;
    }

    // 0x82E3D980
    rw::math::vpu::Vector3 GetPosition() const
    {
        return mTransform.wAxis;
    }

    void SetPosition(rw::math::vpu::Vector3 &);

    // 0x82E3B6B8
    void SetTimerEnable(bool enable)
    {
        mTimerEnable = enable;
    }

    bool IsTimerEnable() const;

    // 0x82E3B6C8
    void SetKeyIndex(Particle::eParticleDef pskey)
    {
        mParticleKeyIndex = pskey;
    }

    // 0x82E3B6D8
    Particle::eParticleDef GetKeyIndex() const
    {
        return mParticleKeyIndex;
    }

    void SetLefInstance(cLefInstance *);

    // 0x82E3B6E8
    const cLefInstance *GetLefInstance() const
    {
        return mLefInstance;
    }

    // 0x82E3B6F8
    void SetMaxDistance(float distance)
    {
        mMaxDistanceSquared = distance * distance;
    }

    // 0x82E3B708
    float GetMaxDistanceSquared() const
    {
        return mMaxDistanceSquared;
    }

    // 0x82E3B718
    void SetGUID(unsigned __int64 guid)
    {
        mGUID = guid;
    }

    // 0x82E3B728
    unsigned __int64 GetGUID()
    {
        return mGUID;
    }
};

} // namespace Sk8

#endif // PRESENTATION_PARTICLE_PARTICLEPRESENTITY_H
