// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TextureMan: binds the texture channels of pegasus materials to their texture assets.

#include "textureman.h"

#include "assman/asset.h"
#include "assman/assetregistry.h"
#include "pegasus/rmaterialdata.h"
#include "render/renderman.h"

/**
  \brief Points every texture channel (from channel 2 on) of the materials at its texture: the asset of
         the channel's GUID, or the missing texture when that asset is not registered.
  \param matData  The pegasus material data.
*/
// 0x82EFE5E8
void TextureMan::AddMaterial(pegasus::tRMaterialData *matData)
{
    pegasus::tRMaterial *material = matData->m_pMaterials;

    for (unsigned int i = 0; i < matData->m_uiNumMaterials; ++i, ++material)
    {
        // Channels 0 and 1 are not textures (channel 1 names the material).
        for (unsigned int k = 2; k < material->m_uiNumChannels; ++k)
        {
            const assman::cAssetID textureAssetID = material->m_pChannels[k].m_uiGuid;

            if (textureAssetID != assman::kInvalidAssetID)
            {
                assman::cAsset *texAsset = mAssetRegistry->GetAsset(textureAssetID);
                if (texAsset == NULL)
                {
#line 30
                    XCORE_PRINT("Render", " Missing texture %#I64x \n", textureAssetID);
                    texAsset = mAssetRegistry->GetAsset(Sk8::Render::GfxMan->GetMissingTexture());
                    XCORE_ASSERT(texAsset != NULL);
                }

                // The asset data of a texture asset starts with the texture pointer.
                void **textureData = static_cast<void **>(texAsset->AssetDataPtr());
                XCORE_ASSERT(material->m_pChannels[k].m_pStream == 0);
                material->m_pChannels[k].m_pStream = *textureData;
            }
        }
    }
}

/**
  \brief Clears the texture of every channel of the materials.
  \param matData  The pegasus material data.
*/
// 0x82EEA598
void TextureMan::RemMaterial(pegasus::tRMaterialData *matData)
{
    pegasus::tRMaterial *material = matData->m_pMaterials;

    for (unsigned int i = 0; i < matData->m_uiNumMaterials; ++i, ++material)
    {
        for (unsigned int k = 0; k < material->m_uiNumChannels; ++k)
            material->m_pChannels[k].m_pStream = NULL;
    }
}
