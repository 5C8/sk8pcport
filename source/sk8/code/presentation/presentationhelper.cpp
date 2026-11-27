// (c) Electronic Arts. All Rights Reserved.
/// \file presentationhelper.cpp
/// Skinning helpers of the presentation: bone matrices of model instances, bone remap tables and
/// inverse bind pose buffers.

#include "presentationhelper.h"

#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "render/modelinstance.h"
#include "renderengine/indexbuffer.h"

/// Bone matrices a mesh's skinning shader takes.
#define MAX_BONE_COUNT_PER_MESH 61

enum
{
    /// Models with more bones are not skinned by UpdateBoneTransforms.
    kMaxModelBones = 80,
};

namespace Sk8 {

/**
  \brief Fills the bone matrices of each part's model instance: per mesh, the model bones its
         remap table lists, mapped to the animation's bones by the part's remap table.
  \param mInstance          The model instances, one per part.
  \param uiNumParts         The number of parts.
  \param arrBoneTransforms  The animation's bone matrices.
  \param msBoneRemapTable   Per part, the animation bone of each model bone (RemapBones).
  \param MatLtoW            Unused.
*/
// 0x82E49218
#line 7
void UpdateBoneTransforms(Render::cModelInstance *mInstance, const unsigned int uiNumParts, const rw::math::vpu::Matrix44 *arrBoneTransforms, unsigned int **msBoneRemapTable, rw::math::vpu::Matrix44 &MatLtoW)
{
    XCORE_ASSERT(arrBoneTransforms != NULL);
    for (unsigned int part = 0; part < uiNumParts; ++part)
    {
        rw::math::vpu::Matrix44 *boneMatrices = mInstance[part].GetMatrices();
        const pegasus::tRModelData *model = mInstance[part].GetModel();

        if (model->m_iNumBones <= kMaxModelBones)
        {

            for (unsigned int mesh = 0; mesh < model->m_iNumMeshes; ++mesh)
            {
                pegasus::tRMeshData *meshData = model->m_pMeshTable[mesh].m_pMesh;
                unsigned int nBoneMats = meshData->m_uiNumBoneMats;
                XCORE_ASSERT(nBoneMats <= MAX_BONE_COUNT_PER_MESH);

                // The mesh's remap table lists, per matrix the mesh uses, its bone in the model.
                renderengine::IndexBuffer::Locked lLockBuffer;
                if (meshData->m_pRemapTable->Lock(renderengine::IndexBuffer::LOCK_READ, lLockBuffer))
                {
                    const unsigned short *modelBones = (const unsigned short *)lLockBuffer.indices;

                    for (unsigned int i = 0; i < nBoneMats; ++i)
                    {

                        *boneMatrices++ = arrBoneTransforms[msBoneRemapTable[part][*modelBones++]];
                    }


                    meshData->m_pRemapTable->Unlock(lLockBuffer);
                }
            }
        }
    }
}

/**
  \brief Builds a model's bone remap table: for each model bone, the hierarchy bone of the same
         name, or the default bone when there is none.
  \param modelData          The model.
  \param uiMaxBones         Receives the number of model bones.
  \param hierarchyHandle    The animation hierarchy.
  \param pDefaultBoneName   The bone unknown bones map to.
  \return                   The table (new[], one entry per model bone).
*/
// 0x82E59D20
#line 43
unsigned int *RemapBones(const pegasus::tRModelData *modelData, unsigned int &uiMaxBones, const Anim::HierarchyData *hierarchyHandle, const char *pDefaultBoneName)
{
    // Debug switch (set in the debugger) printing the remap.
    static bool s_bPrintRemappedBones = false;

    if (s_bPrintRemappedBones)
    {

        xcore::GetPrintManager()->AddChannel("Render", false);
        xcore::GetPrintManager()->EnableChannel("Render");
    }




    XCORE_ASSERT(hierarchyHandle);

    unsigned int *boneRemap = new (kMemCategory_Render, "boneRemap", EA::Allocator::MEM_PERM) unsigned int[modelData->m_iNumBones];

    for (unsigned int bone = 0; bone < modelData->m_iNumBones; ++bone)
    {
        const char *boneName = (const char *)modelData->m_pBoneNameTable[bone];
        boneRemap[bone] = hierarchyHandle->GetBone(Util::FastString<30>(boneName));

        if (boneRemap[bone] == -1)
        {
            XCORE_PRINT("Render", " -- ERROR -- bone not found: %s, mapping to default bone\n", boneName);

            boneRemap[bone] = hierarchyHandle->GetBone(Util::FastString<30>(pDefaultBoneName));
            XCORE_ASSERT_MSG(boneRemap[bone] != -1, "Cannot find default bone: %s", pDefaultBoneName);
        }

        if (s_bPrintRemappedBones)
        {
            XCORE_PRINT("Render", "Bone: %3i Bonename: %20s Remap: %3i\n", bone, boneName, boneRemap[bone]);
        }
    }

    uiMaxBones = modelData->m_iNumBones;

    return boneRemap;
}

/**
  \brief Fills an animation pose's inverse bind pose buffer: identity for every hierarchy bone,
         then each part's model bones' inverse bind poses at their hierarchy bones (unknown bones
         at the default bone).
  \param modelData        The model instances, one per part.
  \param uiNumParts       The number of parts.
  \param hierarchyHandle  The animation hierarchy.
  \param invBPBuffer      Receives one matrix per hierarchy bone.
  \param pDefaultBoneName The bone unknown bones map to.
*/
// 0x82E5B078
#line 91
void FillInvBPBuffer(const Render::cModelInstance modelData[], const unsigned int uiNumParts, const Anim::HierarchyData *hierarchyHandle, rw::math::vpu::Matrix44 invBPBuffer[], const char *pDefaultBoneName)
{
    // Debug switch (set in the debugger) printing the remap.
    static bool s_bPrintRemappedBones = false;

    if (s_bPrintRemappedBones)
    {

        xcore::GetPrintManager()->AddChannel("Render", false);
        xcore::GetPrintManager()->EnableChannel("Render");
    }


    XCORE_ASSERT(hierarchyHandle);

    for (int bone = 0; bone < hierarchyHandle->mNbBones; ++bone)
        invBPBuffer[bone].SetIdentity();



    for (unsigned int part = 0; part < uiNumParts; ++part)
    {
        for (unsigned int modelBone = 0; modelBone < modelData[part].GetModel()->m_iNumBones; ++modelBone)
        {
            const char *boneName = (const char *)modelData[part].GetModel()->m_pBoneNameTable[modelBone];
            int bone = hierarchyHandle->GetBone(Util::FastString<30>(boneName));

            if (bone == -1)
            {
                XCORE_PRINT("Render", " -- ERROR -- bone not found: %s, mapping to default bone\n", boneName);

                bone = hierarchyHandle->GetBone(Util::FastString<30>(pDefaultBoneName));
                XCORE_ASSERT_MSG(bone != -1, "Cannot find default bone: %s", pDefaultBoneName);
            }
            // Shipped as is: the bone is checked after the matrix is written.
            invBPBuffer[bone] = modelData[part].GetModel()->m_pIBPMatrices[modelBone];
            XCORE_ASSERT_MSG(bone < hierarchyHandle->mNbBones, "boneId exceeds numbones in animation pose buffer...\n");
            if (s_bPrintRemappedBones)
            {
                XCORE_PRINT("Render", "Bone: %3i Bonename: %20s Remap: %3i\n", modelBone, boneName, bone);
            }
        }
    }
}

} // namespace Sk8
