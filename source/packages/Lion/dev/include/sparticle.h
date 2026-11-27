// (c) Electronic Arts. All Rights Reserved.

/// \file
/// sParticle: state of one live Lion particle.

#ifndef SPARTICLE_H
#define SPARTICLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/vector.h"  // cVector
#include "particlebehaviour.h"  // cParticleBehaviour, eDO_ENDON_ACTIVE_SHIFT, eDO_ENDON_SPRITE_SHIFT
#include "particlebucket.h"  // cParticleBucket, ePARTICLE_LIMIT
#include "particledescriptor.h"  // cParticleDescriptor, eDO_CELLRENDER, eDO_FACECAMERA, eDO_SCREENRENDER
#include "particlematerial.h"  // cParticleMaterial, eFLAG_INTERFRAMEBLEND, eFLAG_MULTIFRAME
class cParticleEmitter;
class cVector;

/// One live particle (128 bytes) as cParticleEmitter::ParticleBuild fills it and iParticleRender draws it: position
/// (current and previous), locator velocity, size, rotation, colour, animation frame and timing,
/// mesh handle and emission number.
/// PC: 16-byte aligned (no layout change: every member offset and the size stay). The console code moves its
/// cVectors with lvx / stvx (which drop the low address bits) and LionRECBuilder reads them through
/// vpu::Vector3 references, so the particle arrays on the stack must be 16-aligned, as the console's frames
/// placed them. With cVector's 4-byte alignment an -O3 build put EmitterRender's lParticle at 4 mod 16 and
/// faulted on an aligned load (LionRECBuilder::DoWork, docs/perf_profile.md).
struct alignas(16) sParticle
{
    cVector mPos;
    cVector mPos1;
    cVector mLocatorVel;
    cVector mSize;
    cVector mRot;
    unsigned int mRGBA;
    float mWarpFactor;
    float mFrame;
    float mFrameNext;
    float mTimeScale;
    float mLifeScale;
    float mDeltaTime;
    float mUScale;
    unsigned int mMeshHandle;
    unsigned int mEmitNumber;
    unsigned char mUVOptions;
    float mBumpScale;

    /**
      \brief Copies a particle with its position, previous position, size and warp factor scaled (w of the
             vectors cleared; mLocatorVel is not copied).
      \param aSource  Particle to copy.
      \param aScale   Scale.
    */
    // 0x831F3928 (map: inline, emitted in ParticleRender.obj)
    void Scale(const sParticle &aSource, const float aScale)
    {
        mPos = aSource.mPos * aScale;
        mPos1 = aSource.mPos1 * aScale;
        mRGBA = aSource.mRGBA;
        // As shipped, mFrame is copied twice.
        mFrame = aSource.mFrame;
        mRot = aSource.mRot;
        mSize = aSource.mSize * aScale;
        mWarpFactor = aSource.mWarpFactor * aScale;
        mFrame = aSource.mFrame;
        mFrameNext = aSource.mFrameNext;
        mTimeScale = aSource.mTimeScale;
        mLifeScale = aSource.mLifeScale;
        mDeltaTime = aSource.mDeltaTime;
        mUScale = aSource.mUScale;
        mMeshHandle = aSource.mMeshHandle;
        mEmitNumber = aSource.mEmitNumber;
        mUVOptions = aSource.mUVOptions;
        mBumpScale = aSource.mBumpScale;
    }

    /**
      \brief Copies a particle with its alpha, size and warp factor scaled (mLocatorVel is not copied).
      \param aSource  Particle to copy.
      \param aScale   Scale.
    */
    // 0x831F3A38 (map: inline, emitted in ParticleRender.obj)
    void Shrink(const sParticle &aSource, const float aScale)
    {
        mPos = aSource.mPos;
        mPos1 = aSource.mPos1;
        mRGBA = aSource.mRGBA;
        // The alpha is the first byte of mRGBA (big-endian).
        reinterpret_cast<unsigned char *>(&mRGBA)[0] = 0;
        mRGBA |= (int)((float)(aSource.mRGBA >> 24) * aScale) << 24;
        // As shipped, mFrame is copied twice.
        mFrame = aSource.mFrame;
        mRot = aSource.mRot;
        mSize = aSource.mSize * aScale;
        mWarpFactor = aSource.mWarpFactor * aScale;
        mFrame = aSource.mFrame;
        mFrameNext = aSource.mFrameNext;
        mTimeScale = aSource.mTimeScale;
        mLifeScale = aSource.mLifeScale;
        mDeltaTime = aSource.mDeltaTime;
        mUScale = aSource.mUScale;
        mMeshHandle = aSource.mMeshHandle;
        mEmitNumber = aSource.mEmitNumber;
        mUVOptions = aSource.mUVOptions;
        mBumpScale = aSource.mBumpScale;
    }

    // 0x831EE3F8: leaves the particle unset.
    sParticle()
    {
    }
};

#endif // SPARTICLE_H
