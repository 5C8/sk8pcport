// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECManager: Lion effect definitions and instances, Lion time and the LionRECRender jobs.

#include "lionrec/lionrecmanager.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "lionparticleeffect.h"  // cLionParticleEffect (Lion)

#include <stdio.h>
#include <string.h>
#include <xtl.h>

// The asserts pass __LINE__: the #line directives put each one on its line in the shipped source.

// 0x837ACEE0
void CParticleJob::DoWork()
{
}

enum { kMaxEffectDefinitions = 30 };   ///< Size of LionRECManager::mEffectDefinitions.
enum { kEmitterCountWarning = 230 };   ///< KillEffectInstance reports the emitter count above it.

/// Constructor: no effects, data path empty.
// 0x837B3000
LionRECManager::LionRECManager()
: mNumCurrentEmitters(0)
{
    mDataPath[0] = 0;
    mIndex0 = 0;
    mIndex1 = 0;
}

// 0x837B0510
LionRECManager::~LionRECManager()
{
}

/**
  \brief Starts the particle system: data paths, the renderer's buffers (one bucket group per
         render group) and cLionFX, with no effect definitions loaded.
*/
// 0x837B30A0
void LionRECManager::Init(cInstanceScope *pScope, xcore::FileLoader *pFileLoader, const char *pDataPath)
{
    unsigned int emitterCounts[LionRECRender::kMAX_RENDER_GROUPS] = { kMaxEmitters, 1, 1, 1 };
    unsigned int staticParticleCounts[LionRECRender::kMAX_RENDER_GROUPS] = { 512, 1, 1, 1 };
    unsigned int dynParticleCounts[LionRECRender::kMAX_RENDER_GROUPS] = { 256, 1, 1, 1 };
    SetFileLoader(pFileLoader);
    SetDataPath(pDataPath);
    mLionRenderer.SetScope(pScope);
    mLionRenderer.SetFileLoader(pFileLoader);
    mLionRenderer.SetAllocator(&mLionAllocator);
    mLionRenderer.SetTexturePath(pDataPath);
    mLionRenderer.CreateBuffers(LionRECRender::kMAX_RENDER_GROUPS, staticParticleCounts, dynParticleCounts);
    cLionFX::Init(&mLionAllocator, &mLionRenderer, NULL, LionRECRender::kMAX_RENDER_GROUPS, emitterCounts, staticParticleCounts, dynParticleCounts);
    mLionTimeMS = 0.0f;
    mLionTime.BuildZero();
    mNumEffectDefinitions = 0;
    for (int effectLoop = 0; effectLoop < kMaxEffectDefinitions; ++effectLoop)
    {
        mEffectDefinitions[effectLoop].mDefinition = NULL;
        mEffectDefinitions[effectLoop].mRefCount = 0;
    }
}

/// Shuts cLionFX down; every effect definition must have been unloaded.
// 0x837ACEE8
void LionRECManager::Purge()
{
    for (int effectLoop = 0; effectLoop < kMaxEffectDefinitions; ++effectLoop)
    {
#line 57
        XCORE_ASSERT(mEffectDefinitions[effectLoop].mDefinition == NULL);
        XCORE_ASSERT(mEffectDefinitions[effectLoop].mRefCount == 0);
    }
    cLionFX::DeInit();
}

// 0x837ACF68
void LionRECManager::SetDataPath(const char *pNewDataPath)
{
    strcpy(mDataPath, pNewDataPath);
}

// 0x837ACF90
void LionRECManager::SetFileLoader(xcore::FileLoader *pNewFileLoader)
{
    mpFileLoader = pNewFileLoader;
}

/**
  \brief Loads a .lef effect from the data path, or adds a reference when it is loaded already.
  \param effectName  File name of the effect (also its name in mEffectDefinitions).
  \return            Index of the effect definition, -1 when every slot is in use.
*/
// 0x837ACFA0
int LionRECManager::LoadEffect(const char *effectName)
{
    // Look for the effect among the loaded ones, remembering a free slot on the way.
    int loadedCount = 0;
    int freeIndex = 0;
    for (int effectLoop = 0; effectLoop < kMaxEffectDefinitions; ++effectLoop)
    {
        if (loadedCount >= mNumEffectDefinitions)
        {
            break;
        }
        if (mEffectDefinitions[effectLoop].mDefinition != NULL)
        {
            ++loadedCount;
            if (strncmp(mEffectDefinitions[effectLoop].mName, effectName, sizeof(mEffectDefinitions[effectLoop].mName)) == 0)
            {
                ++mEffectDefinitions[effectLoop].mRefCount;
                return effectLoop;
            }
        }
        else
        {
            freeIndex = effectLoop;
        }
    }

    // Load it into the first free slot.
    for (int effectLoop = freeIndex; effectLoop < kMaxEffectDefinitions; ++effectLoop)
    {
        if (mEffectDefinitions[effectLoop].mDefinition == NULL)
        {
#line 103
            XCORE_ASSERT(mEffectDefinitions[effectLoop].mRefCount == 0);
            ++mNumEffectDefinitions;
            unsigned int lFileLen = 0;
            char lFileName[512];
            sprintf(lFileName, "%s%s", mDataPath, effectName);
            const char *pData = static_cast<const char *>(mpFileLoader->SyncLoad(lFileName, &lFileLen, EA::Allocator::MEM_PERM, 16, NULL));

#line 111
            XCORE_ASSERT_MSG(pData != NULL, "Error: LEF file not found %s\n", lFileName);
            mEffectDefinitions[effectLoop].mDefinition = cLionFX::TextLoad(pData, lFileLen);
            strncpy(mEffectDefinitions[effectLoop].mName, effectName, sizeof(mEffectDefinitions[effectLoop].mName));
            ++mEffectDefinitions[effectLoop].mRefCount;
            return effectLoop;
        }
    }

#line 124
    XCORE_ASSERT(0);
    return -1;
}

/// Drops a reference to an effect definition, unloading it with the last one.
// 0x837AD1A0
void LionRECManager::UnLoadEffect(int effectDefIndex)
{
#line 130
    XCORE_ASSERT(mEffectDefinitions[effectDefIndex].mRefCount > 0);
    XCORE_ASSERT(mEffectDefinitions[effectDefIndex].mDefinition);
    if (--mEffectDefinitions[effectDefIndex].mRefCount == 0)
    {
        cLionFX::UnLoad(mEffectDefinitions[effectDefIndex].mDefinition);
        mEffectDefinitions[effectDefIndex].mDefinition = NULL;
        mEffectDefinitions[effectDefIndex].mName[0] = 0;
        --mNumEffectDefinitions;
    }
}

/**
  \brief Steps the Lion time by dt and updates and builds every render group (flipping the
         renderer's double buffer).
  \param viewMat  The camera's view matrix.
  \param dt       Time step in seconds.
*/
// 0x837B0570
void LionRECManager::Update(const rw::math::vpu::Matrix44 &viewMat, float dt)
{
    PIXBeginNamedEvent(0xFFFFFFFF, "LionRec - Update\n");

    // The renderer keeps the view matrix with its rotation transposed.
    cMatrix view;
    *reinterpret_cast<rw::math::vpu::Matrix44 *>(&view) = viewMat;
    cMatrix cameraMatrix = view.Transpose3x3();
    mLionRenderer.SetCameraMatrix(&cameraMatrix);

    mLionTimeMS += dt * 1000.0f;
    mLionTime.SetTimeMilliSeconds(static_cast<int>(mLionTimeMS));
    mLionRenderer.BeginUpdate();

    // The last two arguments of Render and RenderAux are unused by cLionFX.
    for (unsigned int group = 0; group < LionRECRender::kMAX_RENDER_GROUPS; ++group)
    {
        mLionRenderer.BeginFrameUpdate(group);
        mJobs[group].mGroup = group;
        mJobs[group].mTime = mLionTime.GetTimeSeconds();
        cLionFX::Update(mLionTime, group);
        cLionFX::Render(mLionTime, group, 0, 0x3F);
        cLionFX::UpdateAux(mLionTime, group);
        cLionFX::RenderAux(mLionTime, group, 0, 0x3F);
        mLionRenderer.EndFrameUpdate(group);
    }

    PIXEndNamedEvent();
}

/// Draws the particles of render group 0 at level 0.
// 0x837B35F8
void LionRECManager::Draw()
{
    PIXBeginNamedEvent(0xFFFFFFFF, "LionRec - Render\n");
    mLionRenderer.RenderBucketGroup(0, 0);
    PIXEndNamedEvent();
}

/**
  \brief Creates an instance of a loaded effect with its own locator, trigger and scaler, placed at
         posOri and triggered. Effects whose first particle descriptor has a render group alternate
         between two cLionFX groups of it (2 * group, 2 * group + 1), the others between 0 and 1.
  \param effectDefIndex  Index of the effect definition (LoadEffect).
  \param posOri          Position and orientation of the instance.
  \return                The instance, NULL when cLionFX ran out of emitters.
*/
// 0x837B0758
cLefInstance *LionRECManager::CreateEffectInstance(int effectDefIndex, const rw::math::vpu::Matrix44 &posOri)
{
#line 198
    XCORE_ASSERT(effectDefIndex >=0);
    XCORE_ASSERT(effectDefIndex < kMaxEffectDefinitions);
    XCORE_ASSERT(mEffectDefinitions[effectDefIndex].mRefCount > 0);
    XCORE_ASSERT(mEffectDefinitions[effectDefIndex].mDefinition);
    ++mEffectDefinitions[effectDefIndex].mRefCount;

    cLefInstance *lefInstance = new (kMemCategory_Particles, "cLefInstance", EA::Allocator::MEM_PERM) cLefInstance;
    lefInstance->mEffectDefIndex = effectDefIndex;
    lefInstance->mLocator = cLionFX::LocatorRegister(NULL);
    lefInstance->mTrigger = cLionFX::TriggerRegister(NULL);
    lefInstance->mScaler = cLionFX::ScalerRegister(NULL);

    // The first particle effect of the definition that has descriptors decides the group.
    cLionParticleEffect *pParticleEffect = mEffectDefinitions[effectDefIndex].mDefinition->mpParticles;
    if (pParticleEffect != NULL)
    {
        while (pParticleEffect->mpDescriptors == NULL && pParticleEffect->mpNext != NULL)
        {
            pParticleEffect = pParticleEffect->mpNext;
        }
    }
    unsigned int group;
    if (pParticleEffect != NULL && pParticleEffect->mpDescriptors != NULL && pParticleEffect->mpDescriptors->mRenderGroup != 0)
    {
        group = (mIndex1++ & 1) + 2 * pParticleEffect->mpDescriptors->mRenderGroup;
    }
    else
    {
        group = mIndex0++ & 1;
    }

    lefInstance->mIns = cLionFX::EffectCreate(mEffectDefinitions[effectDefIndex].mDefinition, lefInstance->mLocator, lefInstance->mScaler, lefInstance->mTrigger, group);
    if (lefInstance->mLocator != NULL && lefInstance->mTrigger != NULL && lefInstance->mScaler != NULL && lefInstance->mIns != NULL)
    {
        cMatrix lMat;
        lMat.SetAxisX(posOri.xAxis.GetX(), posOri.xAxis.GetY(), posOri.xAxis.GetZ(), posOri.xAxis.GetW());
        lMat.SetAxisY(posOri.yAxis.GetX(), posOri.yAxis.GetY(), posOri.yAxis.GetZ(), posOri.yAxis.GetW());
        lMat.SetAxisZ(posOri.zAxis.GetX(), posOri.zAxis.GetY(), posOri.zAxis.GetZ(), posOri.zAxis.GetW());
        lMat.SetAxisW(posOri.wAxis.GetX(), posOri.wAxis.GetY(), posOri.wAxis.GetZ(), posOri.wAxis.GetW());

        cLionFX::TriggerUpdate(lefInstance->mTrigger, 1, mLionTime);
        cLionFX::ScalerUpdate(lefInstance->mScaler, 0.0f, mLionTime);
        cLionFX::LocatorUpdate(lefInstance->mLocator, lMat, mLionTime);
        ++mNumCurrentEmitters;
        return lefInstance;
    }

#line 243
    XCORE_SPAM("kMaxEmitters is probably too small, or you've got some particles that aren't dying...");
    --mEffectDefinitions[effectDefIndex].mRefCount;
    delete lefInstance;
    return NULL;
}

/// Destroys an effect instance and releases its locator, trigger, scaler and definition reference.
// 0x837AD258
void LionRECManager::KillEffectInstance(cLefInstance *lefInstance)
{
#line 270
    XCORE_ASSERT(lefInstance);
    XCORE_ASSERT(lefInstance->mIns);
    int effectDefIndex = lefInstance->mEffectDefIndex;

#line 275
    XCORE_ASSERT(effectDefIndex >=0);
    XCORE_ASSERT(effectDefIndex < kMaxEffectDefinitions);
    XCORE_ASSERT(mEffectDefinitions[effectDefIndex].mRefCount > 0);
    XCORE_ASSERT(mEffectDefinitions[effectDefIndex].mDefinition);
    cLionFX::LocatorUnRegister(lefInstance->mLocator);
    cLionFX::TriggerUnRegister(lefInstance->mTrigger);
    cLionFX::ScalerUnRegister(lefInstance->mScaler);
    --mEffectDefinitions[lefInstance->mEffectDefIndex].mRefCount;
    --mNumCurrentEmitters;
    if (mNumCurrentEmitters > kEmitterCountWarning)
    {
        printf("Number of Emitters %d / %d\n", mNumCurrentEmitters, kMaxEmitters);
    }
    cLionFX::EffectDestroy(lefInstance->mIns);
    delete lefInstance;
}

/// Moves an effect instance (its locator) to posOri.
// 0x837B0B40
void LionRECManager::SetEffectInstancePosOri(cLefInstance *lefInstance, const rw::math::vpu::Matrix44 &posOri)
{
#line 295
    XCORE_ASSERT(lefInstance);
    XCORE_ASSERT(lefInstance->mIns);
    cMatrix lMat;
    lMat.SetAxisX(posOri.xAxis.GetX(), posOri.xAxis.GetY(), posOri.xAxis.GetZ(), posOri.xAxis.GetW());
    lMat.SetAxisY(posOri.yAxis.GetX(), posOri.yAxis.GetY(), posOri.yAxis.GetZ(), posOri.yAxis.GetW());
    lMat.SetAxisZ(posOri.zAxis.GetX(), posOri.zAxis.GetY(), posOri.zAxis.GetZ(), posOri.zAxis.GetW());
    lMat.SetAxisW(posOri.wAxis.GetX(), posOri.wAxis.GetY(), posOri.wAxis.GetZ(), posOri.wAxis.GetW());
    cLionFX::LocatorUpdate(lefInstance->mLocator, lMat, mLionTime);
}

/// Sets the emission base of an effect instance: only checks the instance in this build.
// 0x837AD3C8
void LionRECManager::SetEffectInstanceEmissionBase(cLefInstance *lefInstance, const rw::math::vpu::VecFloat &emissionBase)
{
#line 310
    XCORE_ASSERT(lefInstance);
    XCORE_ASSERT(lefInstance->mIns);
}
