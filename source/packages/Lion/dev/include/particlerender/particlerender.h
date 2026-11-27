// (c) Electronic Arts. All Rights Reserved.

/// \file
/// iParticleRender: the renderer interface the Lion particle system draws through; cParticleRender, the
/// singleton that holds it, and cParticleJob, the build jobs it is handed.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include <xtl.h>  // sqrtf
#include "ext-include/coreallocator/itaggedallocator.h"  // ITaggedAllocator
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/vector.h"  // cVector
#include "lioneffect.h"  // cLionEffectDefinition, cLionEffectInstance
#include "lionfx.h"  // cLionFX
#include "particlecurve.h"  // cParticleCurve
class cLionParticleEffect;
class cParticleEmitter;
class cParticleLocator;
class cParticleMaterial;
class cParticleScaler;
class cParticleTrigger;
class cVector;

#ifndef PARTICLERENDER_PARTICLERENDER_H
#define PARTICLERENDER_PARTICLERENDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/c/matrix_c.inl"

class cLionLightBehaviour; // only ever used through pointers (no PDB layout)
struct sParticle;

/// One particle build job handed to iParticleRender::SubmitBuildJob (emitters, group, time).
struct cParticleJob
{
    unsigned int mEmitterCount;
    void *mpEmitter;
    unsigned int mGroup;
    cTime mTime;

    // 0x831F3CC8 (map: inline, emitted in ParticleRender.obj)
    cParticleJob()
    {
    }

    // 0x831F3CD0 (map: inline)
    ~cParticleJob()
    {
    }
};

/// Interface of a particle renderer (the game's is LionRECRender): Render and the texture registration
/// are pure; every other hook has an empty default (no meshes, curves, lights or profiling, an identity
/// camera, no limits on the emitters and particles shown, single-threaded build).
class iParticleRender
{
public:
    // 0x837ACD68
    virtual ~iParticleRender()
    {
    }

    virtual void Render(sParticle *, cMatrix **, const unsigned int, cParticleEmitter *) = 0;

    // 0x837ACD78
    virtual void MeshRegister(cParticleMaterial *apMaterial, char *apTextureName, int aIndex)
    {
    }

    // 0x837ACD80
    virtual void MeshUnRegister(cParticleMaterial *apMaterial, int aIndex)
    {
    }

    virtual void TextureRegister(cParticleMaterial *, char *, char *) = 0;

    virtual void TextureUnRegister(cParticleMaterial *) = 0;

    // 0x837ACD88
    virtual void CurveRegister(cParticleCurve *apCurve, char *apCurveName)
    {
    }

    // 0x837ACD90
    virtual void CurveUnRegister(cParticleCurve *apCurve)
    {
    }

    // 0x837ACD98
    virtual void RenderGroupBegin(const unsigned int aIndex, cParticleEmitter *apEmitter)
    {
    }

    // 0x837ACDA0
    virtual void RenderGroupEnd(const unsigned int aIndex, cParticleEmitter *apEmitter)
    {
    }

    virtual bool IsVisible(const cVector &, cParticleEmitter *, const unsigned int);

    /**
      \brief Gives the camera matrix the particles are faced to.
      \return  The identity matrix (cMatrix::BuildIdentity, inlined).
    */
    // 0x837ACDA8
    virtual cMatrix GetCameraMatrix()
    {
        cMatrix camera;
        camera.BuildIdentity();
        return camera;
    }

    // 0x837ACE00
    virtual unsigned int LightRegister(const unsigned int aType, const float aIntensity, cLionLightBehaviour *apLight, const cMatrix &aMat)
    {
        return 0;
    }

    // 0x837ACE08
    virtual void LightUnRegister(const unsigned int aHandle, const unsigned int aType)
    {
    }

    // 0x837ACE10
    virtual void LightUpdate(const unsigned int aHandle, const unsigned int aType, cLionLightBehaviour *apLight, const cMatrix &aMat)
    {
    }

    // 0x837ACE18
    virtual int GetEmitterToShow()
    {
        return -1;
    }

    // 0x837ACE20
    virtual int GetMaxParticlesToShow()
    {
        return -1;
    }

    // 0x837ACE28
    virtual bool MultiThreadBuild() const
    {
        return false;
    }

    // 0x837ACE30
    virtual void SubmitBuildJob(const cParticleJob &aJob)
    {
    }

    // 0x837ACE38
    virtual void StartProfile(char *aName, unsigned int aMarker)
    {
    }

    // 0x837ACE40
    virtual void EndProfile(unsigned int aMarker)
    {
    }
};

/// Singleton between the particle system and its iParticleRender: camera, fog, LOD distances, counts.
class cParticleRender
{
public:
    enum
    {
        eLODGROUP_LIMIT = 8,
    };

private:
    static cParticleRender mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;
    iParticleRender *mpRenderer;
    unsigned int mParticlesRenderedCount;
    unsigned int mFogEnabledFlag;
    float mFogNear;
    float mFogFar;
    cVector mCamPos;
    cVector mCamDir;
    float mLodDistances[8];
    float mFogAlphas[256];

public:
    // 0x831F3898 (map: inline, emitted in ParticleRender.obj)
    virtual ~cParticleRender()
    {
    }

    void AppInit(EA::Allocator::ITaggedAllocator *, iParticleRender *);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    void Update(const cTime &, const unsigned int);

    void Render(const cTime &, const unsigned int);

    void FogEnable();

    void FogDisable();

    void FogSetNear(const float);

    void FogSetFar(const float);

    void FogApply(sParticle *, cMatrix **, const unsigned int);

    void FogSetAlpha(const unsigned int, const float);

    void SetLodDistance(const unsigned int, float);

    float GetLodDistance(const unsigned int);

    iParticleRender *GetpRenderer();

    static cParticleRender *GetMe();

private:
    void EmitterRender(cParticleEmitter *, const cTime &, unsigned int);

    void EmitterCubeRender(cParticleEmitter *, const cTime &);

    void EmitterScreenRender(cParticleEmitter *, const cTime &);

public:
    // 0x831F3BB0 (map: inline, emitted in ParticleRender.obj)
    cParticleRender()
    {
    }
};

// cParticleRender's inline members.
// The Lion library shipped without debug information; these bodies were rebuilt from the copies the
// compiler emitted (map: inline).

// 0x831D6368
inline iParticleRender *cParticleRender::GetpRenderer()
{
    return mpRenderer;
}

// 0x831D6370
inline cParticleRender *cParticleRender::GetMe()
{
    return &mSingleton;
}

// 0x83A44388
inline void cParticleRender::FogEnable()
{
    mFogEnabledFlag = 1;
}

// 0x83A44398
inline void cParticleRender::FogDisable()
{
    mFogEnabledFlag = 0;
}

// 0x83A443A8: the fog distances are kept squared (compared with squared camera distances).
inline void cParticleRender::FogSetNear(const float aNear)
{
    mFogNear = aNear * aNear;
}

// 0x83A443B8
inline void cParticleRender::FogSetFar(const float aFar)
{
    mFogFar = aFar * aFar;
}

// 0x83A443C8: out-of-range groups are ignored.
inline void cParticleRender::SetLodDistance(const unsigned int aGroup, float aDistance)
{
    if (aGroup < eLODGROUP_LIMIT)
    {
        mLodDistances[aGroup] = aDistance;
    }
}

#endif // PARTICLERENDER_PARTICLERENDER_H
