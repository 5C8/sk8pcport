// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECBuilder: builds the vertex data of the Lion particle emitters for the renderengine renderer.

#ifndef LIONREC_LIONRECBUILDER_H
#define LIONREC_LIONRECBUILDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/c/matrix_c.inl"
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "renderengine/vertexiterator.h"

/// The data of one particle render job (116 bytes, LionRECBuilder::mData; filled per job in
/// LionRECRender.cpp): camera matrix and time, the emitter count and group, the per-emitter particle
/// sizes and vertex buffers, emitters and depth buckets, the job and emitter render indices and the
/// far and near depth bias.
struct tParticleRenderJobData
{
    cMatrix mCameraMatrix;
    cTime mTime;
    unsigned int mEmitterCount;
    unsigned int mGroup;
    unsigned int mParticleSizes[1];
    void *mpVertexPositions[1];
    void *mpVertexIterators[1];
    void *mpEmitters;
    void *mpBuckets;
    void *mpNumBuckets;
    unsigned int mJob;
    unsigned int mEmitterRender;
    float mFarBias;
    float mNearBias;
};

struct LionRECVertexFormat1;

#include "ext-include/gamestructs/ctime.h"  // cTime
class cParticleEmitter;
class cParticleMaterial;
class cVector;
struct sParticle;

/// Lion particle system types (LionREC.lib).
struct LionRECBucket
{
    cParticleEmitter *mpEmitter;
    float mDepth;
    unsigned int mIndex;
    unsigned int mNumParticles;
    unsigned int mShader;
    unsigned int mGroup;
    unsigned int mJob;
    unsigned int mpad;
};

/// Vertex builder of one LionRECRender job (CParticleBuildJob): for each emitter of its render group
/// writes the particles as sprites, quads, tilted quads or ribbons (LionRECVertexFormat1 vertices)
/// through the job's vertex iterator, and records each run of vertices as a LionRECBucket (emitter,
/// depth, first index, particle count, shader) for LionRECRender to draw.
class LionRECBuilder
{
public:
    tParticleRenderJobData mData;
private:
    unsigned int mNumPrevEmitters;
    unsigned int mNumParticles;
    float mNearBias;
    float mFarBias;
    float mAlpha;
    renderengine::VertexIterator4<renderengine::VertexTypeFloat3,renderengine::VertexTypeUByte4N,renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat2> *mpVertexFmt1Iterator;
    LionRECVertexFormat1 *mCurrentVertexFmt1Pos;
    unsigned int mNumCurrentVertexFmt1;
    unsigned int *mpNumBuckets;
    LionRECBucket *mpBuckets;

public:
    // 0x837AE080
    virtual ~LionRECBuilder()
    {
    }

    virtual void DoWork();

private:
    void Render(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderGroupBegin(const unsigned int aIndex, cParticleEmitter *apEmitter);

    void RenderGroupEnd(const unsigned int aIndex, cParticleEmitter *apEmitter);

    void RenderSprite(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderQuad(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderTilt(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderRibbonTilt(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderMesh(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderMeshSprites(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void BuildCameraOrientatedLocator(cMatrix &aLocator, cParticleEmitter *apEmitter);

    void Render_2(sParticle *apParticles, cMatrix **ppMatrices, rw::math::vpu::Matrix44 *pParticlePoints, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderSprite_2(sParticle *apParticles, rw::math::vpu::Matrix44 **ppMatrices, rw::math::vpu::Matrix44 *pParticlePoints, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void RenderQuad_2(sParticle *apParticles, rw::math::vpu::Matrix44 **ppMatrices, rw::math::vpu::Matrix44 *pParticlePoints, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void BuildCameraOrientatedLocator_2(rw::math::vpu::Matrix44 &aLocator, cParticleEmitter *apEmitter);

    void BuildQuadFmt1_2(rw::math::vpu::Matrix44 *pPoints, cParticleMaterial *pMaterial, cParticleEmitter *pEmitter, sParticle *pParticles, const unsigned int aParticleCount);

    void BuildUVFmt1_2(LionRECVertexFormat1 **ppVertices, cParticleMaterial *pMaterial, const float aCurrFrame, const float aNextFrame, const unsigned int aUVOptions);

    void BuildMultiFrameUV(cParticleMaterial *pMaterial, const float aFrame, const float aXFrames, const float aYFrames, float &aU0, float &aV0, float &aU1, float &aV1);

    void BuildQuadFmt1(cVector *pPoints, cParticleMaterial *pMaterial, cParticleEmitter *pEmitter, sParticle *pParticle);

    void BuildRibbonPointFmt1(cVector *pPoints, cParticleMaterial *pMaterial, cParticleEmitter *pEmitter, sParticle *pParticle);

    void BuildUVFmt1(LionRECVertexFormat1 *pVertices, cParticleMaterial *pMaterial, const float aCurrFrame, const float aNextFrame, const unsigned int aUVOptions);

    void AddQuadVertFmt1(LionRECVertexFormat1 *pVertices, const unsigned int aGroup);

    void AddRibbonPointFmt1(LionRECVertexFormat1 *pVertices, const unsigned int aGroup);

    void AddBucket(float z, cParticleEmitter *pEmitter, unsigned int index, unsigned int numParticles, unsigned int aGroup);

    void EmitterRender(cParticleEmitter *apEmitter, const cTime &aTime, unsigned int aEmitterIndex);

    void EmitterScreenRender(cParticleEmitter *apEmitter, const cTime &aTime, unsigned int aEmitterIndex);

    void EmitterCubeRender(cParticleEmitter *apEmitter, const cTime &aTime);
};

#endif // LIONREC_LIONRECBUILDER_H
