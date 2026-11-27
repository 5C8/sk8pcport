// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ROPA::Effect: a loaded cloth effect (particles, constraint sets, drivers, volumes) and its integrator.

#ifndef ROPA_EFFECT_H
#define ROPA_EFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "constraintssets.h"
#include "data.h"
#include "xcore/impl/colour.h"
#include "rw/math/vpu/matrix44.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/xvectorallocator.h"

namespace ROPA {

/// The debug display data of one effect particle (Effect::mParticlesDebug, one per particle): the colour
/// the constraint sets mark the particle with and a length, both reset by each Effect::TCVIntegrate.
struct ParticleDebug
{
    xcore::tRGBA mColor;
    float mLength;
};

/// The transform of one of an effect's collision volumes and its inverse
/// (Effect::mVolumesTransform), used by the constraint sets to collide particles with the volume.
struct VolumeTransform
{
    rw::math::vpu::Matrix44 mTransform;
    rw::math::vpu::Matrix44 mInvTransform;
};

} // namespace ROPA
#line 19

namespace EA { namespace Jobs { class Job; } }
namespace Sk8 { namespace Job { class cJobCodeHandle; } }
namespace xcore { class ASyncLoadOp; }

namespace ROPA {
struct PosNormPair;

/// The integrator's state of one effect: the recent time steps, the step count and speed, and
/// whether the next update restarts the simulation.
struct IntegratorState
{
    enum { MAX_DTS = 30 };

    float mLastDTs[30];
    int mLastDTsIndex;
    int mNbIntegrationSteps;
    float mLastDT;
    float mLastFullDT;
    float mSpeed;
    bool mReset;

    IntegratorState() : mLastDTsIndex(0), mNbIntegrationSteps(1), mLastDT(1.0f), mLastFullDT(1.0f / 60.0f), mSpeed(0.0f), mReset(true)
    {
        for (int i = 0; i < MAX_DTS; ++i)
            mLastDTs[i] = 0.0f;
    }
};

/// A ROPA cloth effect loaded from a .ropa file: its particles and the vertices they drive, the
/// constraint sets, drivers and collision volumes, and the job that integrates and solves them.
class Effect
{
public:
    Effect();
    ~Effect();
    xcore::ASyncLoadOp *Load(const char *filename);
    bool ParseLoadedFile(xcore::ASyncLoadOp *asyncop);
    EA::Jobs::Job *Update(EA::Jobs::Job *inputjob, float dt, const rw::math::vpu::Matrix44 &systemPosition);

    void Reset() { mIntegratorState.mReset = true; }
    void SetNbIntegrationIteration(int n) { mIntegratorState.mNbIntegrationSteps = n; }
    void SetNbVertices(int n);
    void SetDestinationVertices(void *positions, unsigned int stride, EOutputVertexFormat vFormat, rw::math::vpu::Vector4 offset) { mDstPositions = positions; mDstStride = stride; mVFormat = vFormat; mVertexPositionPackingOffset = offset; }
    void SetSystemPosition(const rw::math::vpu::Matrix44 &systemPostion) { mSystemPosition = systemPostion; }

    bool CheckParticlesIndices() const;
    Particle *GetParticles() const { return mParticles.GetPtr(); }
    int GetNbParticles() const { return mNbParticles; }
    int GetNbVertices() const;
    void UpdateDistanceConstraints(const rw::math::vpu::Vector3 &scale, void *positions, unsigned int stride, EOutputVertexFormat vFormat);
    Effect &operator*=(float coef);
    bool Add(const Effect &rhs);
    bool SubAndMult(const Effect &effect, float coef);

    VolumeTransform *GetVolumesTransform(int index) const { return &mVolumesTransform[index]; }
    int GetNbVolumes() const { return mNbVolumes; }
    PosNormPair *GetDrivers() const { return mDrivers.GetPtr(); }
    ConstraintsSet *GetDriverConstraints() { return &mConstraintsSets[mDriverCSIndex]; }
    ConstraintsSet *GetDistanceConstraints();
    const short *GetVertexMappingArray() const { return mVertexMapping.GetPtr(); }

    /// Maps particle pIndex to vertex vIndex both ways and flags the particle as mapped.
    void SetVertexMapping(int pIndex, int vIndex)
    {
        XCORE_ASSERT(mReverseMapping.GetPtr() != NULL);
        mVertexMapping[pIndex] = vIndex;
        mReverseMapping[vIndex] = pIndex;
        mMappedVertices[pIndex >> 5] |= 1 << (pIndex & 0x1F);
    }

    const unsigned int *GetMappedVertexFlags() const;
    const unsigned short *GetReverseVertexMappingArray() const;
    const ConstraintTuningParameters &GetConstraintTuningParameters() const { return mTuningParameters; }
    IntegratorState &GetIntegratorState();
    float GetSpeed() const;
    int ProfilerMode() const;
    void DoUpdate(IntegratorState &iState) const;
    void *GetWorkBuffer() const;
    int GetWorkBufferSize() const { return mWorkBufferSize; }
    ParticleDebug *GetParticlesDebug() const { return mParticlesDebug; }
    void SetScale(float s) { mEffectScale = s; }
    float GetScale() const { return mBaseEffectScale * mEffectScale; }
    void SetBaseScale(float);
    float GetBaseScale() const;
    void WriteDestination() const;

    /// The counts in the header of a .ropa effect file.
    struct EFFECTSHEADER
    {
        int nNumParticles;
        int nNumPlaneVolumes;
        int nNumSphereVolumes;
        int nNumConstraints;
        int nNumConstraintsDistance;
        int nNumConstraintsSphere;
        int nNumConstraintsPlane;
        int nNumStaticForces;
        int nNumDynamicForces;
        int nNumDrivers;
    };

private:
    void TCVIntegrate(float dt, const rw::math::vpu::Matrix44 &accel) const;
    void TCVIntegrate_Vectorized(float dt, const rw::math::vpu::Matrix44 &accel) const;
    void UpdateTuningParameters();
    void SolveConstraints() const;
    bool LoadHeader(char *&effect);
    bool LoadGlobalParameters(char *&effect);
    bool LoadParticles(char *&effect);
    bool LoadCollisionVolumes(char *&effect);
    bool LoadPlaneVolumes(char *&effect);
    bool LoadSphereVolumes(char *&effect);
    bool LoadDrivers(char *&effect);
    bool LoadConstraints(char *&effect);
    bool LoadDistanceConstraints(char *&effect);
    bool LoadPlaneConstraints(char *&effect);
    bool LoadSphereConstraints(char *&effect);
    bool LoadForces(char *&effect);

    IntegratorState mIntegratorState;
    ConstraintTuningParameters mTuningParameters;
    rw::math::vpu::Vector4 mGravity;
    rw::math::vpu::Matrix44 mDeltaPos;
    rw::math::vpu::Vector4 mVertexPositionPackingOffset;
    float mDT;
    int mProfilerMode;
    int mNbParticles;
    int mNbVertices;
    int mNbVolumes;
    int mNumConstraintSets;
    int mDistanceCSIndex;
    int mDriverCSIndex;
    int mTcsIndex[2];
    Sk8::Job::cJobCodeHandle *mCode;
    EA::Jobs::Job *mJob;
    void *mWorkBuffer;
    int mWorkBufferSize;
    void *mDstPositions;
    unsigned int mDstStride;
    EOutputVertexFormat mVFormat;
    xcore::XVectorPtr<Particle> mParticles;
    xcore::XVectorPtr<short> mVertexMapping;
    xcore::XVectorPtr<unsigned int> mMappedVertices;
    xcore::XVectorPtr<unsigned short> mReverseMapping;
    ParticleDebug *mParticlesDebug;
    float mEffectScale;
    float mBaseEffectScale;
    xcore::XVectorPtr<VolumeTransform> mVolumesTransform;
    xcore::XVectorPtr<PosNormPair> mDrivers;
    xcore::XVectorPtr<ConstraintOctet> mArrays[16];
    rw::math::vpu::Matrix44 mSystemPosition;
    ConstraintsSet mConstraintsSets[16];
    Effect::EFFECTSHEADER mHeader;
};

/// A driver: a position and a normal the driver constraints pull particles to.
struct PosNormPair
{
    rw::math::vpu::Vector4 mPosition;
    rw::math::vpu::Vector4 mNormal;

    PosNormPair();
};

/// Writes four vectors as clamped signed 16-bit normalized quartets (the kOutputVertex_Short4N
/// vertex format), with the 0, 1 and -1 constants it clamps against.
struct vec_put_short4_clamped_quartet
{
    __vector4 zero;
    __vector4 one;
    __vector4 negone;

    vec_put_short4_clamped_quartet();

    void operator()(unsigned int count, __vector4 src0, __vector4 src1, __vector4 src2, __vector4 src3, void *dst0, void *dst1, void *dst2, void *dst3);
};

int mread(void *const dest, const unsigned int size, const unsigned int count, char *&binary);

void ToBigEndian(char *ptr);

} // namespace ROPA

#endif // ROPA_EFFECT_H
