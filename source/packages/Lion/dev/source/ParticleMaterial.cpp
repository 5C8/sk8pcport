// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleMaterial: defaults, build (mesh count, frame count, renderer registration), copy and release
/// of a Lion particle material.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions). ParticleMaterial.obj also emitted
/// cParticleRenderMaterial::GetMe and cParticleMaterial's implicit operator=.

#include "particlematerial.h"
#include "particlerender/particlerendermaterial.h"
#include "lionsmallalloc.h"

#include <stddef.h>
#include <string.h>

/// Number of mesh slots of a material (mMeshHandle, mpMeshNames, mPercentages).
#define PARTICLE_MATERIAL_MESH_LIMIT 10

/// Default alpha test and z test modes (render-state compare functions; 6 and 4 as the binary sets them).
#define PARTICLE_MATERIAL_ALPHATEST_DEFAULT 6
#define PARTICLE_MATERIAL_ZTEST_DEFAULT 4

/**
  \brief Sets the defaults: alpha and z test on, one frame at 15 fps, blend mode 1, full key and image based
         light, bump scale 0.25, no texture, normal map, layer group or meshes.
*/
// 0x831E8188
void cParticleMaterial::Init()
{
    mFPS = 15.0f;
    mXFrames = 1;
    mAlphaTestMode = PARTICLE_MATERIAL_ALPHATEST_DEFAULT;
    mZBlendDistance = 1.0f;
    mKeyLightAmount = 1.0f;
    mYFrames = 1;
    mFPSVariance = 0.0f;
    mBlendMode = 1;
    mNormalBlend = 0.0f;
    mZTestMode = PARTICLE_MATERIAL_ZTEST_DEFAULT;
    mIBLAmount = 1.0f;
    mBumpScaleBase = 0.25f;
    mTextureHandle = 0;
    mFlags = eFLAG_ALPHATESTENABLE | eFLAG_ZTESTENABLE;
    mBumpScaleVariance = 0.0f;
    mMaterialHandle = 0;
    mFrameMask = 0;
    mFrameBase = 0;
    mFrameVariance = 0;
    mAnimTexOptions = 0;
    mShader = 0;
    mNormalOption = 0;
    mUCoordOption = 0;
    mVCoordOption = 0;
    mLayer = 0;
    mAlphaTestValue = 0;
    mpLayerGroupName = NULL;
    mWarpFactorBase.Zero();
    mWarpFactorVariance.Zero();
    mRibbonStretch = 1.0f;

    for (unsigned int mesh = 0; mesh < PARTICLE_MATERIAL_MESH_LIMIT; ++mesh)
    {
        mMeshHandle[mesh] = 0;
        mpMeshNames[mesh] = NULL;
        mPercentages[mesh] = 0;
    }

    mNumMeshes = 0;
    mpTextureName = NULL;
    mpNormalMapName = NULL;
}

/**
  \brief Unregisters the material from the renderer and frees its names.
*/
// 0x831E84C8
void cParticleMaterial::DeInit()
{
    cParticleRenderMaterial::GetMe()->UnRegister(this);

    if (mpTextureName != NULL)
    {
        LionSmallAlloc::DeAlloc(mpTextureName);
        mpTextureName = NULL;
    }

    if (mpLayerGroupName != NULL)
    {
        LionSmallAlloc::DeAlloc(mpLayerGroupName);
        mpLayerGroupName = NULL;
    }

    if (mpNormalMapName != NULL)
    {
        LionSmallAlloc::DeAlloc(mpNormalMapName);
        mpNormalMapName = NULL;
    }

    for (unsigned int mesh = 0; mesh < PARTICLE_MATERIAL_MESH_LIMIT; ++mesh)
    {
        if (mpMeshNames[mesh] != NULL)
        {
            LionSmallAlloc::DeAlloc(mpMeshNames[mesh]);
            mpMeshNames[mesh] = NULL;
        }
    }
}

/**
  \brief Counts the enabled meshes (eDO_MESH0..9), registers the texture and meshes with the renderer and
         derives the frame count; frame blending needs several frames.
*/
// 0x831E8560
void cParticleMaterial::Build()
{
    mNumMeshes = 0;

    if (mFlags & eDO_MESH0)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH1)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH2)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH3)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH4)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH5)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH6)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH7)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH8)
    {
        ++mNumMeshes;
    }

    if (mFlags & eDO_MESH9)
    {
        ++mNumMeshes;
    }

    if (mpTextureName != NULL)
    {
        cParticleRenderMaterial::GetMe()->Register(this);
    }

    mFrameCount = mYFrames * mXFrames;

    if (mFrameCount == 0)
    {
        mFrameCount = 1;
    }

    if ((mFlags & eFLAG_INTERFRAMEBLEND) && !(mFlags & eFLAG_MULTIFRAME))
    {
        mFlags &= ~eFLAG_INTERFRAMEBLEND;
    }
}

/**
  \brief Makes the material a copy of another, with its own copies of the names; without a source, the
         defaults.

         As shipped, each name is freed after the copy has taken the source's pointer, so the source's
         string is freed before it is duplicated.

  \param apSource  Material to copy, or NULL.
*/
// 0x831E86E0
void cParticleMaterial::CloneInit(const cParticleMaterial *apSource)
{
    if (apSource != NULL)
    {
        *this = *apSource;

        if (mpTextureName != NULL)
        {
            LionSmallAlloc::DeAlloc(mpTextureName);
            mpTextureName = static_cast<char *>(LionSmallAlloc::Alloc(strlen(apSource->mpTextureName) + 1));

            if (mpTextureName != NULL)
            {
                strcpy(mpTextureName, apSource->mpTextureName);
            }
        }

        if (mpLayerGroupName != NULL)
        {
            LionSmallAlloc::DeAlloc(mpLayerGroupName);
            mpLayerGroupName = static_cast<char *>(LionSmallAlloc::Alloc(strlen(apSource->mpLayerGroupName) + 1));

            if (mpLayerGroupName != NULL)
            {
                strcpy(mpLayerGroupName, apSource->mpLayerGroupName);
            }
        }

        if (mpNormalMapName != NULL)
        {
            LionSmallAlloc::DeAlloc(mpNormalMapName);
            mpNormalMapName = static_cast<char *>(LionSmallAlloc::Alloc(strlen(apSource->mpNormalMapName) + 1));

            if (mpNormalMapName != NULL)
            {
                strcpy(mpNormalMapName, apSource->mpNormalMapName);
            }
        }

        for (unsigned int mesh = 0; mesh < PARTICLE_MATERIAL_MESH_LIMIT; ++mesh)
        {
            if (mpMeshNames[mesh] != NULL)
            {
                LionSmallAlloc::DeAlloc(mpMeshNames[mesh]);
                mpMeshNames[mesh] = static_cast<char *>(LionSmallAlloc::Alloc(strlen(apSource->mpMeshNames[mesh]) + 1));

                if (mpMeshNames[mesh] != NULL)
                {
                    strcpy(mpMeshNames[mesh], apSource->mpMeshNames[mesh]);
                }
            }
        }
    }
    else
    {
        Init();
    }
}
