// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleRenderMaterial: registers and unregisters particle materials' textures and meshes with the
/// renderer.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particlerender/particlerendermaterial.h"
#include "particlerender/particlerender.h"
#include "particlematerial.h"

#include <stddef.h>

// The map puts the singleton in ParticleRenderMaterial.obj.
cParticleRenderMaterial cParticleRenderMaterial::mSingleton;

/**
  \brief Registers a material's texture (with its normal map) and each of its named meshes with the
         renderer; nothing without a renderer.
  \param apMaterial  The material.
*/
// 0x831F4F80
void cParticleRenderMaterial::Register(cParticleMaterial *apMaterial)
{
    if (mpRenderer != NULL)
    {
        if (apMaterial->mpTextureName != NULL)
        {
            mpRenderer->TextureRegister(apMaterial, apMaterial->mpTextureName, apMaterial->mpNormalMapName);
        }

        for (unsigned int mesh = 0; mesh < apMaterial->mNumMeshes; ++mesh)
        {
            if (apMaterial->mpMeshNames[mesh] != NULL)
            {
                mpRenderer->MeshRegister(apMaterial, apMaterial->mpMeshNames[mesh], mesh);
            }
        }
    }
}

/**
  \brief Unregisters a material's texture and named meshes from the renderer; nothing without a renderer.
  \param apMaterial  The material.
*/
// 0x831F5018
void cParticleRenderMaterial::UnRegister(cParticleMaterial *apMaterial)
{
    if (mpRenderer != NULL)
    {
        if (apMaterial->mpTextureName != NULL)
        {
            mpRenderer->TextureUnRegister(apMaterial);
        }

        for (unsigned int mesh = 0; mesh < apMaterial->mNumMeshes; ++mesh)
        {
            if (apMaterial->mpMeshNames[mesh] != NULL)
            {
                mpRenderer->MeshUnRegister(apMaterial, mesh);
            }
        }
    }
}
