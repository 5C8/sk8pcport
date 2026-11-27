// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECRender: renderengine implementation of the Lion particle renderer (materials, the build
/// jobs that write the particle vertices and the bucketed drawing).

#include "sparticle.h"
#include "assman/assetid.h"
#include "lionrec/lionrecmaterial.h"
#include "lionrec/lionrecrender.h"
#include "lionrec/lionrecvertexformats.h"
#include "materialman/materialman.h"
#include "receffectmaterialresolver/receffectresolver.h"
#include "receffects/effectman.h"
#include "receffects/shaderman.h"
#include "renderengine/device.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/states.h"
#include "renderengine/vertexdescriptor.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <stdio.h>
#include <string.h>
#include <xtl.h>

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;

/// cParticleDescriptor::mShape values (Lion particle parser SHAPE names) the renderer tests.
#define kShapeRibbonQuad  5
#define kShapeRibbonTilt  6
#define kShapeRibbonAxis  7
#define kShapeMesh        8
#define kShapeMeshSprites 9

/// cParticleMaterial::mShader value of the warp (distortion) shader, whose buckets are not drawn here.
#define kShaderLionWarp 3

/// Most emitters one build job of each render group may hold (SubmitBuildJob asserts it).
unsigned int sEmitterCount[4] = { 1024, 1024, 512, 512 };

// The asserts and the allocation pass __LINE__: the #line directives put each one on its line in the
// shipped source.

/// Builds the job's vertices.
// 0x837AD450
void CParticleBuildJob::DoWork()
{
    mBuilder.DoWork();
}

/**
  \brief Constructor: identity view matrix, no allocator, scope or file loader yet, and the bucket
         list and bucket count of every render group's build jobs allocated (never freed).
*/
// 0x837B2B60
LionRECRender::LionRECRender()
{
    mTexturePath[0] = 0;
    mpFileLoader = NULL;
    mpScope = NULL;
    mViewMat.BuildIdentity();
    mpAllocator = NULL;
    mNearBias = 5.0f;
    mFarBias = 7.5f;

    for (unsigned int group = 0; group < kMAX_RENDER_GROUPS; ++group)
    {
        for (unsigned int job = 0; job < kMAX_JOBS_PER_GROUP; ++job)
        {
            mJobBucketCounts[group][job] = new (kMemCategory_Particles, "Lion Job Bucket Count", EA::Allocator::MEM_PERM) unsigned int[1];
            mJobBuckets[group][job] = new (kMemCategory_Particles, "LionRECBuckets", EA::Allocator::MEM_PERM) LionRECBucket[kMAX_BUCKETS_PER_GROUP];
            *mJobBucketCounts[group][job] = 0;
        }
    }

    mActiveBuffer = 0;
}

/// Destructor: only the members are destroyed; the job bucket arrays are not freed.
// 0x837AEE08
LionRECRender::~LionRECRender()
{
}

/// Sets the allocator the materials are allocated from.
// 0x837AD480
void LionRECRender::SetAllocator(EA::Allocator::ITaggedAllocator *pNewAllocator)
{
    mpAllocator = pNewAllocator;
}

/// Sets the material system instance scope the effect, programs and material scope come from.
// 0x837AD488
void LionRECRender::SetScope(cInstanceScope *pNewScope)
{
    mpScope = pNewScope;
}

/// Copies the texture path.
// 0x837AD490
void LionRECRender::SetTexturePath(const char *pNewTexturePath)
{
    strcpy(mTexturePath, pNewTexturePath);
}

/// Sets the file loader.
// 0x837AD4B8
void LionRECRender::SetFileLoader(xcore::FileLoader *pNewFileLoader)
{
    mpFileLoader = pNewFileLoader;
}

/// Unused: the particles are rendered through the build jobs (SubmitBuildJob).
// 0x837AD4C0
void LionRECRender::Render(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
}

/// Meshes are not supported: does nothing.
// 0x837AD4C8
void LionRECRender::MeshRegister(cParticleMaterial *apMaterial, char *apTextureName)
{
}

/// Meshes are not supported: does nothing.
// 0x837AD4D0
void LionRECRender::MeshUnRegister(cParticleMaterial *apMaterial)
{
}

/**
  \brief Creates the LionRECMaterial of a particle material and stores it as the material's handle.
  \param apMaterial     The particle material.
  \param apTextureName  Texture name; the asset is "<lower-case name>.Texture".
  \param apNormalMap    Normal map name (unused).
*/
// 0x837B1618
void LionRECRender::TextureRegister(cParticleMaterial *apMaterial, char *apTextureName, char *apNormalMap)
{
    // Raw memory: the LionRECMaterial constructor is not run, Init sets the members up.
#line 106
    LionRECMaterial *pMaterial = static_cast<LionRECMaterial *>(mpAllocator->Alloc(sizeof(LionRECMaterial), __FILE__, __LINE__));

    char temp[128];
    char lFileName[512];
    strcpy(temp, apTextureName);
    strlwr(temp);
    sprintf(lFileName, "%s.Texture", temp);
    pMaterial->mTextureAssetID = assman::cAssetID(lFileName);

    // The texture is bound in the instance's material scope; the programs are the vertex and pixel
    // shaders of the current pass of the scope's effect.
    pMaterial->mpScope = mpScope->GetMaterialScope();
    pMaterial->mpVertexProgram = mpScope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetCurrentPass()->mVertexShaderHandle->GetProgramBuffer();

    // The vertex program state's resource stays a local: it is never freed.
    renderengine::VertexProgramState::Parameters vpsParams;
    vpsParams.SetVertexDescriptor(mpVertexDescriptors[0]);
    vpsParams.SetVertexProgram(pMaterial->mpVertexProgram);
    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);
    rw::ResourceDescriptor vpsResDesc = renderengine::VertexProgramState::GetResourceDescriptor(vpsParams);
    rw::Resource vpsResource = resourceAllocator.Allocate(vpsResDesc);
    pMaterial->mpVertexProgramState = renderengine::VertexProgramState::Initialize(vpsResource, vpsParams);

    pMaterial->mpPixelProgram = mpScope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetCurrentPass()->mPixelShaderHandle->GetProgramBuffer();
    pMaterial->Init(apMaterial);
    apMaterial->mMaterialHandle = reinterpret_cast<unsigned int>(pMaterial);
}

/**
  \brief Releases the device objects of a particle material's LionRECMaterial (the LionRECMaterial
         itself is not freed and the handle is left set).
  \param apMaterial  The particle material.
*/
// 0x837B17A8
void LionRECRender::TextureUnRegister(cParticleMaterial *apMaterial)
{
    LionRECMaterial *pMaterial = reinterpret_cast<LionRECMaterial *>(apMaterial->mMaterialHandle);
    if (pMaterial != NULL)
        pMaterial->Deinit();
}

/// Does nothing.
// 0x837AD4D8
void LionRECRender::RenderGroupBegin(const unsigned int aIndex)
{
}

/// Does nothing.
// 0x837AD4E0
void LionRECRender::RenderGroupEnd(const unsigned int aIndex)
{
}

/// No culling: every emitter is visible.
// 0x837AD4E8
bool LionRECRender::IsVisible(const cVector &aPos, const float aRadius, const unsigned int aLodGroup)
{
    return true;
}

/// Returns the camera (view) matrix.
// 0x837AD4F0
cMatrix LionRECRender::GetCameraMatrix()
{
    return mViewMat;
}

/// Lights are not supported: no handle.
// 0x837AD528
unsigned int LionRECRender::LightRegister(const unsigned int aType)
{
    return 0;
}

/// Lights are not supported: does nothing.
// 0x837AD530
void LionRECRender::LightUnRegister(const unsigned int aHandle, const unsigned int aType)
{
}

/// Lights are not supported: does nothing.
// 0x837AD538
void LionRECRender::LightUpdate(const unsigned int aHandle, const unsigned int aType, cLionLightBehaviour *apLight, const cMatrix &aMat)
{
}

/// Sets the camera (view) matrix.
// 0x837AD540
void LionRECRender::SetCameraMatrix(cMatrix *apMat)
{
    mViewMat = *apMat;
}

/**
  \brief Creates the vertex descriptor of the particle vertices (LionRECVertexFormat1) in particle
         memory.
*/
// 0x837B17C0
void LionRECRender::CreateVertexDescriptors()
{
    renderengine::VertexDescriptor::Parameters lParams;
    LionRECVertexFormat1::GetVertexDescriptorParameters(lParams);
    rw::IResourceAllocator &resourceAllocator = XAllocatorHolder::Get().GetResourceAllocator(kMemCategory_Particles);
    rw::ResourceDescriptor lResDes = renderengine::VertexDescriptor::GetResourceDescriptor(lParams);
    mpResVertexDescriptors[0] = resourceAllocator.Allocate(lResDes);
    mpVertexDescriptors[0] = renderengine::VertexDescriptor::Initialize(mpResVertexDescriptors[0], lParams);
}

/**
  \brief Creates the vertex descriptor and the vertex buffers of every render group's build jobs.
  \param numGroups          Number of render groups (unused: all kMAX_RENDER_GROUPS are created).
  \param pParticleCount     Static particle count of each render group.
  \param pDynParticleCount  Dynamic particle count of each render group.
*/
// 0x837B2D28
void LionRECRender::CreateBuffers(unsigned int numGroups, const unsigned int *pParticleCount, const unsigned int *pDynParticleCount)
{
    CreateVertexDescriptors();

    for (unsigned int group = 0; group < kMAX_RENDER_GROUPS; ++group)
    {
        for (unsigned int job = 0; job < kMAX_JOBS_PER_GROUP; ++job)
        {
            // Each job gets half the group's particles, four vertices per particle.
            mMaxParticleCounts[group][job][0] = (pParticleCount[group] + pDynParticleCount[group]) / 2;
            mVertexBufferCounts[group][job][0] = 4 * mMaxParticleCounts[group][job][0];
            mBuffers[group][job][0].Init(mpAllocator, mpVertexDescriptors[0], mVertexBufferCounts[group][job][0], 2);
        }
    }
}

/// Flips mActiveBuffer to the other vertex buffer of each job.
// 0x837AD5C8
void LionRECRender::BeginUpdate()
{
    mActiveBuffer = (mActiveBuffer - 1) % LionRECBuffers::kMAX_BUFFERS;
}

/// Does nothing.
// 0x837AD5E0
void LionRECRender::EndUpdate()
{
}

/**
  \brief Starts a render group's frame: empties its buckets and the jobs' bucket lists and locks the
         jobs' active vertex buffers for writing.
  \param aGroup  The render group.
*/
// 0x837AEE98
void LionRECRender::BeginFrameUpdate(const unsigned int aGroup)
{
    ResetBuckets(aGroup);

    for (unsigned int job = 0; job < kMAX_JOBS_PER_GROUP; ++job)
    {
        *mJobBucketCounts[aGroup][job] = 0;
        mpCurrentVertexPositions[aGroup][job][0] = mBuffers[aGroup][job][0].Lock(mActiveBuffer, mVertexIterators[aGroup][job][0]);
    }
}

/**
  \brief Ends a render group's frame: gathers the jobs' buckets and unlocks the jobs' vertex buffers.
  \param aGroup  The render group.
*/
// 0x837AEF38
void LionRECRender::EndFrameUpdate(const unsigned int aGroup)
{
    WaitOnGroup(aGroup);

    for (unsigned int job = 0; job < kMAX_JOBS_PER_GROUP; ++job)
    {
        mBuffers[aGroup][job][0].Unlock(mActiveBuffer, mVertexIterators[aGroup][job][0]);
        mpCurrentVertexPositions[aGroup][job][0] = NULL;
    }
}

/**
  \brief Gathers the buckets the render group's jobs wrote into the group's bucket list, in job
         order (the jobs ran synchronously in SubmitBuildJob, so there is nothing to wait for).
  \param aGroup  The render group.
*/
// 0x837AD5E8
void LionRECRender::WaitOnGroup(const unsigned int aGroup)
{
    mNumBuckets[aGroup] = 0;
    LionRECBucket *pDestBucket = mBuckets[aGroup];

    for (unsigned int i = 0; i < kMAX_JOBS_PER_GROUP; ++i)
    {
#line 279
        XCORE_ASSERT(*mJobBucketCounts[aGroup][i] < kMAX_BUCKETS_PER_GROUP);
        mNumBuckets[aGroup] += *mJobBucketCounts[aGroup][i];
        if (*mJobBucketCounts[aGroup][i] != 0)
        {
            memcpy(pDestBucket, mJobBuckets[aGroup][i], *mJobBucketCounts[aGroup][i] * sizeof(LionRECBucket));
            pDestBucket += *mJobBucketCounts[aGroup][i];
        }
    }
}

/// Draws the buckets of render groups 0 and 1 at LOD level 0.
// 0x837B31C8
void LionRECRender::RenderFrame()
{
    RenderBucketGroup(0, 0);
}

/**
  \brief Splits a Lion job's emitters over the render group's build jobs, about the same number of
         particles each, and runs the jobs.
  \param aJob  The emitters (an array of mEmitterCount cParticleEmitter), render group and time.
*/
// 0x837AD6D0
void LionRECRender::SubmitBuildJob(const cParticleJob &aJob)
{
#line 300
    XCORE_ASSERT_MSG(aJob.mEmitterCount < sEmitterCount[aJob.mGroup], "Particle Error: Too many emitters");

    cParticleEmitter *pEmitters = static_cast<cParticleEmitter *>(aJob.mpEmitter);
    unsigned int totalParticles = 0;
    unsigned int bufferParticles = 0;

    for (unsigned int i = 0; i < aJob.mEmitterCount; ++i)
    {
        if (pEmitters[i].GetUsedFlag())
            totalParticles += pEmitters[i].GetParticleCount();
    }

    const unsigned int particlesPerJob = (totalParticles < kMAX_JOBS_PER_GROUP) ? 1 : totalParticles / kMAX_JOBS_PER_GROUP;

    // A job takes consecutive emitters until it holds more than particlesPerJob particles. Of its
    // emitters only the first emitter2Render are rendered: those whose particles still fit in the
    // job's vertex buffer.
    unsigned int emitterCount[kMAX_JOBS_PER_GROUP] = { 0 };
    cParticleEmitter *emitterPtr[kMAX_JOBS_PER_GROUP] = { NULL };
    unsigned int emitter2Render[kMAX_JOBS_PER_GROUP] = { 0 };
    cParticleEmitter *pJobEmitters = pEmitters;
    unsigned int jobEmitters = 0;
    unsigned int jobRenderEmitters = 0;
    unsigned int jobParticles = 0;
    unsigned int job = 0;

    for (unsigned int i = 0; i < aJob.mEmitterCount; ++i)
    {
        ++jobEmitters;
        if (pEmitters[i].GetUsedFlag())
        {
            const unsigned int particleCount = pEmitters[i].GetParticleCount();
            jobParticles += particleCount;
            bufferParticles += particleCount;
        }

        if (bufferParticles < mVertexBufferCounts[aJob.mGroup][0][0] / 4)
            ++jobRenderEmitters;

        if (jobParticles > particlesPerJob)
        {
            emitter2Render[job] = jobRenderEmitters;
            emitterCount[job] = jobEmitters;
            emitterPtr[job] = pJobEmitters;
            pJobEmitters += jobEmitters;
            jobRenderEmitters = 0;
            jobEmitters = 0;
            jobParticles = 0;
            ++job;
            bufferParticles = 0;
        }
    }

    emitter2Render[job] = jobRenderEmitters;
    emitterCount[job] = jobEmitters;
    emitterPtr[job] = pJobEmitters;

    for (unsigned int j = 0; j < kMAX_JOBS_PER_GROUP; ++j)
    {
        tParticleRenderJobData &data = mJobs[aJob.mGroup * kMAX_JOBS_PER_GROUP + j].mBuilder.mData;
        if (emitterCount[j] != 0)
        {
            data.mEmitterCount = emitterCount[j];
            data.mGroup = aJob.mGroup;
            data.mpEmitters = emitterPtr[j];
            data.mTime = aJob.mTime;
            data.mParticleSizes[0] = 4 * sizeof(LionRECVertexFormat1);   // four vertices per particle
            data.mCameraMatrix = GetCameraMatrix();
            data.mEmitterRender = emitter2Render[j];
            data.mpBuckets = mJobBuckets[aJob.mGroup][j];
            data.mpNumBuckets = mJobBucketCounts[aJob.mGroup][j];
            data.mFarBias = mFarBias;
            data.mJob = j;
            data.mNearBias = mNearBias;
            data.mpVertexPositions[0] = mpCurrentVertexPositions[aJob.mGroup][j][0];
            data.mpVertexIterators[0] = &mVertexIterators[aJob.mGroup][j][0];
        }
        else
        {
            data.mEmitterCount = 0;
        }

        // The jobs run here, synchronously (WaitOnGroup has nothing to wait for).
        mJobs[aJob.mGroup * kMAX_JOBS_PER_GROUP + j].DoWork();
    }
}

/**
  \brief Empties a render group's bucket list.
  \param aGroup  The render group.
*/
// 0x837ADAA8
void LionRECRender::ResetBuckets(const unsigned int aGroup)
{
    mNumBuckets[aGroup] = 0;
    memset(mBuckets[aGroup], 0, sizeof(mBuckets[aGroup]));
}

/**
  \brief Draws the buckets of render groups 2 * aGroup and 2 * aGroup + 1 merged by depth: of the
         two next buckets the one of the first group is drawn first when its depth is greater.
  \param aGroup  Index of the render group pair.
  \param aLevel  LOD level (cParticleDescriptor::mLodGroup) to draw.
*/
// 0x837B2DB8
void LionRECRender::RenderBucketGroup(unsigned int aGroup, unsigned int aLevel)
{
    if (mNumBuckets[2 * aGroup] > 0 || mNumBuckets[2 * aGroup + 1] > 0)
    {
        unsigned int bucket0 = 0;
        unsigned int bucket1 = 0;

        while (bucket0 < mNumBuckets[2 * aGroup] && bucket1 < mNumBuckets[2 * aGroup + 1])
        {
            if (mBuckets[2 * aGroup][bucket0].mDepth > mBuckets[2 * aGroup + 1][bucket1].mDepth)
                RenderBucket(2 * aGroup, bucket0++, aLevel);
            else
                RenderBucket(2 * aGroup + 1, bucket1++, aLevel);
        }

        for (; bucket0 < mNumBuckets[2 * aGroup]; ++bucket0)
            RenderBucket(2 * aGroup, bucket0, aLevel);

        for (; bucket1 < mNumBuckets[2 * aGroup + 1]; ++bucket1)
            RenderBucket(2 * aGroup + 1, bucket1, aLevel);
    }
}

/**
  \brief Draws one bucket with its material, unless it is a warp-shader bucket, a mesh emitter, a
         screen-space emitter or of another LOD level.
  \param aGroup   The render group.
  \param aBucket  Index of the bucket in the group.
  \param aLevel   LOD level (cParticleDescriptor::mLodGroup) to draw.
*/
// 0x837B18E8
void LionRECRender::RenderBucket(unsigned int aGroup, unsigned int aBucket, unsigned int aLevel)
{
    LionRECBucket *pCurrBucket = &mBuckets[aGroup][aBucket];
    if (pCurrBucket->mShader != kShaderLionWarp)
    {
        cParticleDescriptor *pDescriptor = pCurrBucket->mpEmitter->mpDescriptor;
        if (pDescriptor->mShape != kShapeMesh
            && pDescriptor->mShape != kShapeMeshSprites
            && (pDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) == 0
            && pDescriptor->mLodGroup == aLevel)
        {
            LionRECBuffers *pBuffer = &mBuffers[aGroup][pCurrBucket->mJob][0];
            reinterpret_cast<LionRECMaterial *>(pDescriptor->mpMaterial->mMaterialHandle)->Dispatch();
            RenderParticles(pCurrBucket, pBuffer);
        }
    }
}

/**
  \brief Draws a bucket's particles from the active buffers of its job: ribbons as a triangle strip
         (two vertices per particle, at least two particles), the other shapes as a quad list.
  \param pCurrBucket  The bucket.
  \param pBuffer      Buffers of the job that built the bucket.
*/
// 0x837ADAD8
void LionRECRender::RenderParticles(LionRECBucket *pCurrBucket, LionRECBuffers *pBuffer)
{
    renderengine::Device::SetResource(pBuffer->mpVertexBuffers[mActiveBuffer], 0, 0);
    renderengine::Device::SetResource(pBuffer->mpIndexBuffers[mActiveBuffer], 0);

    const unsigned int shape = pCurrBucket->mpEmitter->mpDescriptor->mShape;
    if (shape >= kShapeRibbonQuad && shape <= kShapeRibbonAxis)
    {
        if (pCurrBucket->mNumParticles > 1)
        {
            mDrawParams.SetStartVertex(pCurrBucket->mIndex);
            mDrawParams.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLESTRIPS);
            mDrawParams.SetVertexCount(2 * pCurrBucket->mNumParticles);
            renderengine::Device::Draw(mDrawParams);
        }
    }
    else if (pCurrBucket->mNumParticles != 0)
    {
        mDrawParams.SetStartVertex(pCurrBucket->mIndex);
        mDrawParams.SetPrimitiveType(renderengine::PRIMITIVETYPE_QUADS);
        mDrawParams.SetVertexCount(4 * pCurrBucket->mNumParticles);
        renderengine::Device::Draw(mDrawParams);
    }
}
