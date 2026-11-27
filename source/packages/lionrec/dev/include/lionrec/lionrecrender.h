// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECRender: renderengine implementation of the Lion particle renderer (iParticleRender).

#ifndef LIONREC_LIONRECRENDER_H
#define LIONREC_LIONRECRENDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lionrecbuffers.h"
#include "lionrecbuilder.h"
#include "particlerender/particlerender.h"

namespace xcore { class FileLoader; }
class cInstanceScope;

/// Worker job that builds the vertices of one render group and job slot (runs its LionRECBuilder).
class CParticleBuildJob
{
public:
    LionRECBuilder mBuilder;

    // 0x837AECB8
    virtual ~CParticleBuildJob()
    {
    }

    virtual void DoWork();
};

/// Lion particle renderer on renderengine: registers materials, textures and lights, collects the
/// particles of each render group in buckets, builds their vertex buffers in CParticleBuildJob
/// jobs (double-buffered) and draws the buckets.
class LionRECRender : public iParticleRender
{
public:
    static const unsigned int kMAX_RENDER_GROUPS = 4;
    static const unsigned int kMAX_JOBS_PER_GROUP = 3;
    static const unsigned int kMAX_BUCKETS_PER_GROUP = 342;
private:
    cMatrix mViewMat;
    EA::Allocator::ITaggedAllocator *mpAllocator;
    char mTexturePath[512];
    xcore::FileLoader *mpFileLoader;
    cInstanceScope *mpScope;
    renderengine::VertexDescriptor *mpVertexDescriptors[1];
    rw::Resource mpResVertexDescriptors[1];
    LionRECBuffers mBuffers[4][3][1];
    unsigned int mActiveBuffer;
    renderengine::VertexIteratorBaseClass mVertexIterators[4][3][1];
    void *mpCurrentVertexPositions[4][3][1];
    unsigned int mVertexBufferCounts[4][3][1];
    unsigned int mMaxParticleCounts[4][3][1];
    LionRECBucket mBuckets[4][342];
    unsigned int mNumBuckets[4];
    LionRECBucket *mJobBuckets[4][3];
    unsigned int *mJobBucketCounts[4][3];
    renderengine::DrawIndexedParameters mDrawIndexedParams;
    renderengine::DrawParameters mDrawParams;
    CParticleBuildJob mJobs[12];
    float mNearBias;
    float mFarBias;

public:
    LionRECRender();

    virtual ~LionRECRender();

    virtual void Render(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter);

    void MeshRegister(cParticleMaterial *apMaterial, char *apTextureName);

    void MeshUnRegister(cParticleMaterial *apMaterial);

    virtual void TextureRegister(cParticleMaterial *apMaterial, char *apTextureName, char *apNormalMap);

    virtual void TextureUnRegister(cParticleMaterial *apMaterial);

    void RenderGroupBegin(const unsigned int aIndex);

    void RenderGroupEnd(const unsigned int aIndex);

    bool IsVisible(const cVector &aPos, const float aRadius, const unsigned int aLodGroup);

    virtual cMatrix GetCameraMatrix();

    unsigned int LightRegister(const unsigned int aType);

    virtual void LightUnRegister(const unsigned int aHandle, const unsigned int aType);

    virtual void LightUpdate(const unsigned int aHandle, const unsigned int aType, cLionLightBehaviour *apLight, const cMatrix &aMat);

    // 0x837AEE80
    virtual int GetEmitterToShow()
    {
        return -1;
    }

    // 0x837AEE88
    virtual int GetMaxParticlesToShow()
    {
        return -1;
    }

    // 0x837AEE90
    virtual bool MultiThreadBuild() const
    {
        return true;
    }

    virtual void SubmitBuildJob(const cParticleJob &aJob);

    void SetAllocator(EA::Allocator::ITaggedAllocator *pNewAllocator);

    void SetScope(cInstanceScope *pNewScope);

    void SetTexturePath(const char *pNewTexturePath);

    void SetFileLoader(xcore::FileLoader *pNewFileLoader);

    void SetCameraMatrix(cMatrix *apMat);

    void CreateVertexDescriptors();

    void CreateBuffers(unsigned int numGroups, const unsigned int *pParticleCount, const unsigned int *pDynParticleCount);

    void BeginUpdate();

    void BeginFrameUpdate(const unsigned int aGroup);

    void EndFrameUpdate(const unsigned int aGroup);

    void EndUpdate();

    void WaitOnGroup(const unsigned int aGroup);

    void RenderFrame();

    void ResetBuckets(const unsigned int aGroup);

    void RenderBucketGroup(unsigned int aGroup, unsigned int aLevel);

    void RenderBucket(unsigned int aGroup, unsigned int aBucket, unsigned int aLevel);

    void RenderParticles(LionRECBucket *pCurrBucket, LionRECBuffers *pBuffer);
};

#endif // LIONREC_LIONRECRENDER_H
