// (c) Electronic Arts. All Rights Reserved.
/// \file livingworldskinnedpresentity.cpp
/// Sk8::cLivingWorldSkinnedPresEntity: skins the meshes of a living world presentation entity with the
/// pose bone matrices its derived class supplies, through per-mesh bone remap tables.

#include "livingworldskinnedpresentity.h"

#include "presentation/presentationhelper.h"
#include "render/modelinstance.h"

#include <string.h>

namespace Sk8 {

/**
  \brief Creates the entity with no bone remap tables yet.
*/
// 0x82E91200
cLivingWorldSkinnedPresEntity::cLivingWorldSkinnedPresEntity(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, eEntityType entType)
    : cLivingWorldPresEntity(entityID, modelAttribKey, recipe, entType)
{
    memset(msBoneRemapTable, 0, sizeof(msBoneRemapTable));
}

/**
  \brief Frees the bone remap tables.
*/
// 0x82E8D7E0
cLivingWorldSkinnedPresEntity::~cLivingWorldSkinnedPresEntity()
{
    for (int meshIndex = 0; meshIndex < 64; ++meshIndex)
    {
        if (msBoneRemapTable[meshIndex] != NULL)
            delete[] msBoneRemapTable[meshIndex];
    }
}

// 0x82E8D878
void cLivingWorldSkinnedPresEntity::InitSkinning()
{
}

/**
  \brief Switches to another level of detail and sets the skinning up for its meshes.
  \param uiNewLOD  The new level of detail.
*/
// 0x82E8D880
void cLivingWorldSkinnedPresEntity::SwitchLOD(unsigned int uiNewLOD)
{
    PresentationEntity::SwitchLOD(uiNewLOD);
    InitSkinning();
}

/**
  \brief Transforms the bones of the current level of detail's meshes by the pose, then updates the
         opacity (cLivingWorldPresEntity::Update).
*/
// 0x82E9B188
void cLivingWorldSkinnedPresEntity::Update()
{
    if (m_uiLODNumParts[m_uiCurrLODLvl] != 0)
        UpdateBoneTransforms(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], GetPoseBoneMatrixBuffer(), msBoneRemapTable, m_MatLtoW);

    cLivingWorldPresEntity::Update();
}

/**
  \brief Packs each mesh's matrices of the current level of detail for upload, multiplied by the
         local-to-world matrix.
  \return  The material sort keys of the current level of detail.
*/
// 0x82E8D8D0
const xcore::xvector<SORT_KEY_TYPE,37,0> &cLivingWorldSkinnedPresEntity::GetMtlSrtKeyList()
{
    for (unsigned int partIndex = 0; partIndex < m_uiLODNumParts[m_uiCurrLODLvl]; ++partIndex)
        m_vLODMdlInstances[m_uiCurrLODLvl][partIndex].PackAndMultiplyMatricesForUpload(m_MatLtoW);

    return m_vLODMtlSortKeys[m_uiCurrLODLvl];
}

} // namespace Sk8
