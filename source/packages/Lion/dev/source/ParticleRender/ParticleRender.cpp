// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleRender: renders the particles of each render group through the game's iParticleRender
/// (normal, clone, wrapped-cell and screen emitters; fog; multi-threaded build jobs).
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions). ParticleRender.obj also emitted the inline members of
/// particlerender.h, particlerendermaterial.h, lionfog.h, particlebucket.h, sparticle.h (Scale, Shrink),
/// particleemitter.h, particleemittermanager.h and particlesystem.h it uses.

#include "particlerender/particlerender.h"
#include "particlerender/particlerendermaterial.h"
#include "particleemitter.h"
#include "particleemittermanager.h"
#include "particlebucket.h"
#include "particlebucketmanager.h"
#include "particledescriptor.h"
#include "particlebehaviour.h"
#include "particlelocator.h"
#include "particlelocatormanager.h"
#include "particlestatsmanager.h"
#include "particletriggermanager.h"
#include "particlesystem.h"
#include "sparticle.h"
#include "lionbindings.h"
#include "lionfog.h"

#include <stddef.h>

// How much of a cell-render particle's alpha fades out at the edge of its cell (map: ParticleRender.obj).
float dPARTICLE_CUBE_ASCALE = 0.85f;

// The map puts the singleton in ParticleRender.obj.
cParticleRender cParticleRender::mSingleton;

/// Number of LOD distances (mLodDistances).
#define PARTICLE_RENDER_LOD_LIMIT 8

/// Size of a screen-render particle (x, y, z).
#define PARTICLE_SCREEN_SIZE_X 2.0f
#define PARTICLE_SCREEN_SIZE_Y 2.0f
#define PARTICLE_SCREEN_SIZE_Z 1.0f

/// GetEmitterToShow / GetMaxParticlesToShow value for "all".
#define PARTICLE_RENDER_SHOW_ALL (-1)

// The cycle counter of the profiling build (map: inline, never called here; its header is not known).
// 0x831F3890
inline unsigned int get_cycle_counter()
{
    return 0;
}

/**
  \brief Sets the allocator and the renderer (also the material registration's) and the default LOD
         distances, 100 down to 30.
  \param apAllocator  Allocator.
  \param apRenderer   The game's renderer.
*/
// 0x831F3BC0
void cParticleRender::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, iParticleRender *apRenderer)
{
    mpAllocator = apAllocator;
    mpRenderer = apRenderer;
    cParticleRenderMaterial::GetMe()->AppInit(apRenderer);
    mLodDistances[0] = 100.0f;
    mLodDistances[1] = 90.0f;
    mLodDistances[2] = 80.0f;
    mLodDistances[3] = 70.0f;
    mLodDistances[4] = 60.0f;
    mLodDistances[5] = 50.0f;
    mLodDistances[6] = 40.0f;
    mLodDistances[7] = 30.0f;
}

// 0x831F3C38
void cParticleRender::AppDeInit()
{
}

// 0x831F3C40
void cParticleRender::GameInit()
{
}

// 0x831F3C48
void cParticleRender::GameDeInit()
{
}

/**
  \brief Updates the emitters' visibility and the particle system of a render group (timed as the update
         stat).
  \param aTime   Current time.
  \param aGroup  Render group.
*/
// 0x831F3C50
void cParticleRender::Update(const cTime &aTime, const unsigned int aGroup)
{
    cParticleStatsManager::GetMe()->StatStart(cParticleStatsManager::eSTAT_CYCLES_UPDATE, 0, aGroup);
    cParticleEmitterManager::GetMe()->UpdateVisibility(mpRenderer, aGroup);
    cParticleSystem::GetMe()->Update(aTime, aGroup);
    cParticleStatsManager::GetMe()->StatStop(cParticleStatsManager::eSTAT_CYCLES_UPDATE, 0, aGroup);
}

/**
  \brief Renders a cell emitter (eDO_CELLRENDER): particles wrap around a cube of twice the cell size
         centred one cell size in front of the camera and fade out towards its edge.
  \param apEmitter  The emitter.
  \param aTime      Current time.
*/
// 0x831F3CD8
void cParticleRender::EmitterCubeRender(cParticleEmitter *apEmitter, const cTime &aTime)
{
    cParticleBucket *pBucket = apEmitter->mpBucket;
    const float cubeSize = apEmitter->mpDescriptor->mpBehaviour->mCellSize * 2.0f;
    const float minX = mCamDir.GetX() * apEmitter->mpDescriptor->mpBehaviour->mCellSize + mCamPos.GetX() - apEmitter->mpDescriptor->mpBehaviour->mCellSize;
    const float maxX = mCamDir.GetX() * apEmitter->mpDescriptor->mpBehaviour->mCellSize + mCamPos.GetX() + apEmitter->mpDescriptor->mpBehaviour->mCellSize;
    const float minY = mCamDir.GetY() * apEmitter->mpDescriptor->mpBehaviour->mCellSize + mCamPos.GetY() - apEmitter->mpDescriptor->mpBehaviour->mCellSize;
    const float maxY = mCamDir.GetY() * apEmitter->mpDescriptor->mpBehaviour->mCellSize + mCamPos.GetY() + apEmitter->mpDescriptor->mpBehaviour->mCellSize;
    const float minZ = mCamDir.GetZ() * apEmitter->mpDescriptor->mpBehaviour->mCellSize + mCamPos.GetZ() - apEmitter->mpDescriptor->mpBehaviour->mCellSize;
    const float maxZ = mCamDir.GetZ() * apEmitter->mpDescriptor->mpBehaviour->mCellSize + mCamPos.GetZ() + apEmitter->mpDescriptor->mpBehaviour->mCellSize;

    if (pBucket == NULL)
    {
        return;
    }

    do
    {
        sParticle particles[cParticleBucket::ePARTICLE_LIMIT];
        unsigned int count = 0;

        if (pBucket->GetFirst(particles, aTime, apEmitter->mpBindings->mWorldIndex))
        {
            sParticle *pParticle = particles;

            // Wrap each coordinate into [min, max] (the distance outside, modulo the cube size).
            do
            {
                float position = pParticle->mPos.GetX();

                if (position < minX)
                {
                    float outside = minX - position;

                    if (cubeSize != 0.0f)
                    {
                        outside = -((float)(int)(outside / cubeSize) * cubeSize - outside);
                    }

                    pParticle->mPos.SetX(maxX - outside);
                }
                else if (position > maxX)
                {
                    float outside = position - maxX;

                    if (cubeSize != 0.0f)
                    {
                        outside = -((float)(int)(outside / cubeSize) * cubeSize - outside);
                    }

                    pParticle->mPos.SetX(outside + minX);
                }

                position = pParticle->mPos.GetY();

                if (position < minY)
                {
                    float outside = minY - position;

                    if (cubeSize != 0.0f)
                    {
                        outside = -((float)(int)(outside / cubeSize) * cubeSize - outside);
                    }

                    pParticle->mPos.SetY(maxY - outside);
                }
                else if (position > maxY)
                {
                    float outside = position - maxY;

                    if (cubeSize != 0.0f)
                    {
                        outside = -((float)(int)(outside / cubeSize) * cubeSize - outside);
                    }

                    pParticle->mPos.SetY(outside + minY);
                }

                position = pParticle->mPos.GetZ();

                if (position < minZ)
                {
                    float outside = minZ - position;

                    if (cubeSize != 0.0f)
                    {
                        outside = -((float)(int)(outside / cubeSize) * cubeSize - outside);
                    }

                    pParticle->mPos.SetZ(maxZ - outside);
                }
                else if (position > maxZ)
                {
                    float outside = position - maxZ;

                    if (cubeSize != 0.0f)
                    {
                        outside = -((float)(int)(outside / cubeSize) * cubeSize - outside);
                    }

                    pParticle->mPos.SetZ(outside + minZ);
                }

                ++count;
                pParticle = &particles[count];
            }
            while (pBucket->GetNext(pParticle, apEmitter->mpBindings->mWorldIndex));

            if (count != 0)
            {
                const float camX = mCamPos.GetX();
                const float camY = mCamPos.GetY();
                const float camZ = mCamPos.GetZ();

                for (unsigned int index = 0; index < count; ++index)
                {
                    const float dx = particles[index].mPos.GetX() - camX;
                    const float dy = particles[index].mPos.GetY() - camY;
                    const float dz = particles[index].mPos.GetZ() - camZ;
                    float distance = (dx * dx + (dz * dz + dy * dy)) * (1.0f / (cubeSize * cubeSize));

                    if (distance > 1.0f)
                    {
                        distance = 1.0f;
                    }

                    const float alpha = (float)(particles[index].mRGBA >> 24);

                    // The alpha is the first byte of mRGBA (big-endian).
                    reinterpret_cast<unsigned char *>(&particles[index].mRGBA)[0] = 0;
                    particles[index].mRGBA |= (int)-(alpha * distance * dPARTICLE_CUBE_ASCALE - alpha) << 24;
                }

                mpRenderer->Render(particles, cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex), count, apEmitter);
            }

            mParticlesRenderedCount += count;
        }

        pBucket = pBucket->mpEmitterNext;
    }
    while (pBucket != NULL);
}

/**
  \brief Renders a screen emitter (eDO_SCREENRENDER): every particle covers the screen (at the origin,
         size 2 x 2 x 1, no rotation).
  \param apEmitter  The emitter.
  \param aTime      Current time.
*/
// 0x831F40B8
void cParticleRender::EmitterScreenRender(cParticleEmitter *apEmitter, const cTime &aTime)
{
    mpRenderer->RenderGroupBegin(apEmitter->mpBindings->mWorldIndex, apEmitter);

    for (cParticleBucket *pBucket = apEmitter->mpBucket; pBucket != NULL; pBucket = pBucket->mpEmitterNext)
    {
        sParticle particles[cParticleBucket::ePARTICLE_LIMIT];
        unsigned int count = 0;

        if (pBucket->GetFirst(particles, aTime, apEmitter->mpBindings->mWorldIndex))
        {
            sParticle *pParticle = particles;

            do
            {
                pParticle->mPos.Set(0.0f, 0.0f, 0.0f, 0.0f);
                particles[count].mSize.Set(PARTICLE_SCREEN_SIZE_X, PARTICLE_SCREEN_SIZE_Y, PARTICLE_SCREEN_SIZE_Z, 0.0f);
                particles[count].mRot.SetX(0.0f);
                particles[count].mRot.SetY(0.0f);
                ++count;
                pParticle = &particles[count];
            }
            while (pBucket->GetNext(pParticle, apEmitter->mpBindings->mWorldIndex));

            if (count != 0)
            {
                mpRenderer->Render(particles, cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex), count, apEmitter);
            }

            mParticlesRenderedCount += count;
        }
    }

    mpRenderer->RenderGroupEnd(apEmitter->mpBindings->mWorldIndex, apEmitter);
}

/**
  \brief Default visibility test: everything is visible (the camera matrix is fetched and not used).
  \return true.
*/
// 0x831F4248
bool iParticleRender::IsVisible(const cVector &aPos, cParticleEmitter *apEmitter, const unsigned int aLodGroup)
{
    GetCameraMatrix();
    return true;
}

/**
  \brief Fogs the particles' colours by their distance from the camera.
  \param apParticles  The particles.
  \param appMatrices  Their matrices (the position is the translation).
  \param aCount       Number of particles.
*/
// 0x831F4280
void cParticleRender::FogApply(sParticle *apParticles, cMatrix **appMatrices, const unsigned int aCount)
{
    const cMatrix &camera = mpRenderer->GetCameraMatrix();
    const float camX = camera.GetAxisW().GetX();
    const float camY = camera.GetAxisW().GetY();
    const float camZ = camera.GetAxisW().GetZ();

    for (unsigned int index = 0; index < aCount; ++index)
    {
        const float dy = (*appMatrices)->GetAxisW().GetY() - camY;
        const float dz = (*appMatrices)->GetAxisW().GetZ() - camZ;
        const float dx = (*appMatrices)->GetAxisW().GetX() - camX;

        apParticles[index].mRGBA = cLionFog::GetMe()->GetFoggedRGBA(sqrtf(dx * dx + (dz * dz + dy * dy)), apParticles[index].mRGBA);
        ++appMatrices;
    }
}

/**
  \brief Renders an emitter's particles; with eDO_CLONE, renders them again at each clone binding's
         locator, scaled in while the clone's trigger is on and shrunk out after it went off.
  \param apEmitter  The emitter.
  \param aTime      Current time.
  \param aIndex     The emitter's index (iParticleRender::GetEmitterToShow).
*/
// 0x831F4340
void cParticleRender::EmitterRender(cParticleEmitter *apEmitter, const cTime &aTime, unsigned int aIndex)
{
    /// How a clone draws the particles.
    enum
    {
        kCLONE_NONE = 0,    ///< Not drawn.
        kCLONE_FULL = 1,    ///< As they are.
        kCLONE_SHRINK = 2,  ///< Shrinking out (trigger off).
        kCLONE_SCALE = 3    ///< Scaling in (trigger on).
    };

    mpRenderer->RenderGroupBegin(apEmitter->mpBindings->mWorldIndex, apEmitter);

    if (apEmitter->mpDescriptor->mpBehaviour != NULL)
    {
        cParticleBucket *pBucket = apEmitter->mpBucket;

        if (pBucket != NULL)
        {
            apEmitter->Blend();

            do
            {
                sParticle scaled[cParticleBucket::ePARTICLE_LIMIT];
                sParticle particles[2 * cParticleBucket::ePARTICLE_LIMIT];
                unsigned int count = 0;

                if (pBucket->GetFirst(particles, aTime, apEmitter->mpBindings->mWorldIndex))
                {
                    sParticle *pParticle = particles;

                    do
                    {
                        ++pParticle;
                        ++count;
                    }
                    while (pBucket->GetNext(pParticle, apEmitter->mpBindings->mWorldIndex));

                    if (count != 0)
                    {
                        if (cLionFog::GetMe()->IsEnabled())
                        {
                            FogApply(particles, cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex), count);
                        }

                        if (mpRenderer->GetEmitterToShow() == (int)aIndex || mpRenderer->GetEmitterToShow() == PARTICLE_RENDER_SHOW_ALL)
                        {
                            if (mpRenderer->GetMaxParticlesToShow() != PARTICLE_RENDER_SHOW_ALL && count > (unsigned int)mpRenderer->GetMaxParticlesToShow())
                            {
                                count = mpRenderer->GetMaxParticlesToShow();
                            }

                            mpRenderer->Render(particles, cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex), count, apEmitter);
                        }

                        mParticlesRenderedCount += count;

                        if (apEmitter->mpDescriptor->mpBehaviour->mFlags & (1 << cParticleBehaviour::eDO_CLONE_SHIFT))
                        {
                            for (cLionBindings *pClone = apEmitter->mpBindings->mpNext; pClone != NULL; pClone = pClone->mpNext)
                            {
                                cMatrix *pMatrix = &pClone->mpLocator->GetMat();
                                unsigned int mode = kCLONE_NONE;

                                if (!mpRenderer->IsVisible(pMatrix->GetAxisW(), apEmitter, apEmitter->mpDescriptor->mLodGroup))
                                {
                                    continue;
                                }

                                cParticleTrigger *pTrigger = pClone->mpTrigger;

                                if (pTrigger->mValue == 0 && pTrigger->mUpdateTime.GetTimeMilliSeconds() == 0)
                                {
                                    continue;
                                }

                                float scale = 1.0f;
                                const float scaleInTime = apEmitter->mpDescriptor->mpBehaviour->mCloneScaleInTime;

                                if (pTrigger->mValue != 0)
                                {
                                    const float onTime = aTime.GetTimeDiffSeconds(pTrigger->mStartTime);

                                    if (onTime >= scaleInTime || onTime < 0.0f)
                                    {
                                        mode = kCLONE_FULL;
                                    }
                                    else
                                    {
                                        mode = kCLONE_SCALE;
                                        scale = onTime / apEmitter->mpDescriptor->mpBehaviour->mCloneScaleInTime;
                                    }
                                }
                                else if (scaleInTime != 0.0f)
                                {
                                    const float remaining = -(aTime.GetTimeDiffSeconds(pTrigger->mUpdateTime) - apEmitter->mpDescriptor->mpBehaviour->mCloneScaleInTime);

                                    if (remaining >= 0.0f && remaining < scaleInTime)
                                    {
                                        mode = kCLONE_SHRINK;
                                        scale = remaining / apEmitter->mpDescriptor->mpBehaviour->mCloneScaleInTime;
                                    }
                                }

                                cMatrix **ppMatrices = cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex);

                                for (unsigned int index = 0; index < count; ++index)
                                {
                                    ppMatrices[index] = pMatrix;
                                }

                                switch (mode)
                                {
                                case kCLONE_FULL:
                                    mpRenderer->Render(particles, ppMatrices, count, apEmitter);
                                    break;

                                case kCLONE_SHRINK:
                                    for (unsigned int index = 0; index < count; ++index)
                                    {
                                        scaled[index].Shrink(particles[index], scale);
                                    }

                                    mpRenderer->Render(scaled, ppMatrices, count, apEmitter);
                                    break;

                                case kCLONE_SCALE:
                                    for (unsigned int index = 0; index < count; ++index)
                                    {
                                        scaled[index].Scale(particles[index], scale);
                                    }

                                    mpRenderer->Render(scaled, ppMatrices, count, apEmitter);
                                    break;
                                }
                            }
                        }
                    }
                }

                pBucket = pBucket->mpEmitterNext;
            }
            while (pBucket != NULL);
        }
    }

    mpRenderer->RenderGroupEnd(apEmitter->mpBindings->mWorldIndex, apEmitter);
}

/**
  \brief Renders a render group (timed as the render stat): records the camera, then either blends the
         visible emitters and hands the group to the renderer as a build job (multi-threaded build), or
         renders each used emitter by its kind; the buckets of invisible emitters only drop their dead
         particles (and empty buckets go back to the bucket manager).
  \param aTime   Current time.
  \param aGroup  Render group.
*/
// 0x831F4788
void cParticleRender::Render(const cTime &aTime, const unsigned int aGroup)
{
    const cMatrix &camera = mpRenderer->GetCameraMatrix();

    cParticleStatsManager::GetMe()->StatStart(cParticleStatsManager::eSTAT_CYCLES_RENDER, 0, aGroup);
    cParticleLocatorManager::GetMe()->Update(aTime);
    mParticlesRenderedCount = 0;
    mCamPos = camera.GetAxisW();
    mCamDir = camera.GetAxisZ();

    if (cParticleEmitterManager::GetMe()->GetUsedCount(aGroup) > 0)
    {
        if (mpRenderer->MultiThreadBuild())
        {
            for (unsigned int index = 0; index < cParticleEmitterManager::GetMe()->GetUsedCount(aGroup); ++index)
            {
                cParticleEmitter *pEmitter = cParticleEmitterManager::GetMe()->GetEmitter(index, aGroup);

                if (pEmitter->GetUsedFlag())
                {
                    if (!(pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_CELLRENDER) &&
                        !(pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) &&
                        pEmitter->GetpBucket() != NULL && pEmitter->mpDescriptor->mpBehaviour != NULL && pEmitter->GetVisibleFlag())
                    {
                        pEmitter->Blend();
                        pEmitter->mpBindings->mpLocator->GetMat();
                    }

                    if (!pEmitter->GetVisibleFlag())
                    {
                        cParticleBucket *pBucket = pEmitter->GetpBucket();

                        while (pBucket != NULL)
                        {
                            cParticleBucket *pNext = pBucket->mpEmitterNext;

                            pBucket->RemoveDead(aTime);

                            if (pBucket->mActiveBits == 0)
                            {
                                cParticleBucketManager::GetMe()->Free(pBucket, aGroup);
                            }

                            pBucket = pNext;
                        }
                    }
                }
            }

            cParticleJob job;

            job.mEmitterCount = cParticleEmitterManager::GetMe()->GetUsedCount(aGroup);
            job.mpEmitter = cParticleEmitterManager::GetMe()->GetEmitter(0, aGroup);
            job.mGroup = aGroup;
            job.mTime = aTime;
            mpRenderer->SubmitBuildJob(job);
        }
        else
        {
            for (unsigned int index = 0; index < cParticleEmitterManager::GetMe()->GetUsedCount(aGroup); ++index)
            {
                cParticleEmitter *pEmitter = cParticleEmitterManager::GetMe()->GetEmitter(index, aGroup);

                if (pEmitter->GetUsedFlag())
                {
                    if (pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_CELLRENDER)
                    {
                        EmitterCubeRender(pEmitter, aTime);
                    }
                    else if (pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER)
                    {
                        EmitterScreenRender(pEmitter, aTime);
                    }
                    else if (pEmitter->GetVisibleFlag())
                    {
                        EmitterRender(pEmitter, aTime, index);
                    }
                    else
                    {
                        cParticleBucket *pBucket = pEmitter->GetpBucket();

                        while (pBucket != NULL)
                        {
                            cParticleBucket *pNext = pBucket->mpEmitterNext;

                            pBucket->RemoveDead(aTime);

                            if (pBucket->mActiveBits == 0)
                            {
                                cParticleBucketManager::GetMe()->Free(pBucket, aGroup);
                            }

                            pBucket = pNext;
                        }
                    }
                }
            }
        }
    }

    cParticleStatsManager::GetMe()->StatStop(cParticleStatsManager::eSTAT_CYCLES_RENDER, 0, aGroup);
}
