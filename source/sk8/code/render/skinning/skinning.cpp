// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render software skinning: a mesh skinned one vertex at a time in any vertex format
/// (scalar) or four at a time in the skate character format (VMX), its cloth particles' drivers,
/// and the EA job that runs it.

#include "skinning.h"

#include "vectorskinning_sk8vertexformats.h"
#include "job/jobloader.h"
#include "job/jobmanager.h"
#include "render/renderconversions.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "command/commanddata.h"
#include "EASTL/bitset.h"
#include "render/RenderView.h"

#include <string.h>

/// The loaded skinning job code (InitSkinningJob).
static Sk8::Job::cJobCodeHandle *m_pSkinningJobCode;

namespace Sk8 {
namespace Render {

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;

typedef vertex_quartet_sk8character<vec_converter_half, vec_converter_11_11_10> VertexQuartetFp16;
typedef vertex_quartet_sk8character<vec_converter_normfixed, vec_converter_11_11_10> VertexQuartetFixed;

#line 37
static cVarBoolRef kUseVectorizedSkinning("Render_Skinning", "kUseVectorizedSkinning", "Use vectorized skinning", true, NULL);
static cVarBoolRef kUseSkinningJob("Render_Skinning", "kUseSkinningJob", "Use skinning job", false, NULL);

/**
  \brief Skins a mesh one vertex at a time: each element is read in its own format, the position,
         normal, tangent and binormal are transformed by the blend of the vertex's (up to) four
         bone matrices, and written back in their formats. A vertex's cloth particle (the coord
         index, else the position's w) also gets its skinned position and normal in cloth space.
  \param Params          What to skin (see SkinParams).
  \param workbuffersize  Not used.
  \param workbuffer      Not used.
*/
// 0x82F1FAF8
#line 56
void DoSkinMesh_scalar(SkinParams *Params, unsigned int workbuffersize, char *workbuffer)
{
    const VFormat vCoordIndexFormat = Params->coordIndexFormat;
    const unsigned int nNumVerts = Params->nNumVerts;
    char *pSourceVertex = Params->pSourceVertex;
    char *pDestVertex = Params->pDestVertex;
    rw::math::vpu::Matrix44 *m = Params->m;
    unsigned short *puiMatIndexOffset = Params->puiMatIndexOffset;
    const unsigned int uiVertexStride = Params->uiVertexStride;
    const VFormat vPosFormat = Params->posFormat;
    const int uiPositionOffset = Params->uiPositionOffset;
    const int uiNormalOffset = Params->uiNormalOffset;
    const int uiTangentOffset = Params->uiTangentOffset;
    const int uiBinormalOffset = Params->uiBinormalOffset;
    const VFormat vIndicesFormat = Params->indicesFormat;
    const int uiIndicesOffset = Params->uiIndicesOffset;
    const int uiWeightsOffset = Params->uiWeightsOffset;
    char *pClothData = Params->pClothVertex;
    const unsigned int uiClothStride = Params->uiClothStride;
    const int uiCoordIndexOffset = Params->uiCoordIndexOffset;

    rw::math::vpu::Vector4 vSkinnedPos(0.0f, 0.0f, 0.0f, 1.0f);
    rw::math::vpu::Vector4 vSkinnedNorm(0.0f, 0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector4 vSkinnedTan(0.0f, 0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector4 vSkinnedBinorm(0.0f, 0.0f, 0.0f, 0.0f);

    // Positions are stored scaled by fOffset.w and offset by fOffset.xyz.
    const rw::math::vpu::VecFloat fInvPositionScale(1.0f / Params->fOffset.GetW());

    for (unsigned int i = 0; i < nNumVerts; ++i)
    {
        rw::math::vpu::Vector4 vBlendPos;
        rw::math::vpu::Vector4 vCoordIndex;
        GetUncompressedVector(vPosFormat, pSourceVertex + uiPositionOffset, vBlendPos);

        // Without a coord index element the cloth particle index is the position's w.
        if (vCoordIndexFormat != VF_UNKNOWN)
            GetUncompressedVector(vCoordIndexFormat, pSourceVertex + uiCoordIndexOffset, vCoordIndex);
        else
            vCoordIndex.SetX(vBlendPos.GetW());

        const int particleIndex = (int)vCoordIndex.GetX();
        vBlendPos = vBlendPos * Params->fOffset.GetW() + Params->fOffset;
        vBlendPos.SetW(1.0f);

        rw::math::vpu::Vector4 vBlendNorm;
        rw::math::vpu::Vector4 vBlendTangent;
        rw::math::vpu::Vector4 vBlendBinormal;
        rw::math::vpu::Vector4 vSkinWeights;
        rw::math::vpu::Vector4 vSkinIndices;
        GetUncompressedVector(Params->normFormat, pSourceVertex + uiNormalOffset, vBlendNorm);
        GetUncompressedVector(Params->tanFormat, pSourceVertex + uiTangentOffset, vBlendTangent);
        GetUncompressedVector(Params->binormFormat, pSourceVertex + uiBinormalOffset, vBlendBinormal);
        GetUncompressedVector(Params->weightsFormat, pSourceVertex + uiWeightsOffset, vSkinWeights);
        GetUncompressedVector(vIndicesFormat, pSourceVertex + uiIndicesOffset, vSkinIndices);
        rw::math::vpu::Matrix44 *aBoneMatrixPalette = &m[*puiMatIndexOffset];

        // Byte weights are 0..255. The fourth weight is what the first three leave of 1.
        vSkinWeights = vSkinWeights * ((Params->weightsFormat == VF_UBYTE4) ? (1.0f / 255.0f) : 1.0f);
        const float fWeightSum = vSkinWeights.GetX() + vSkinWeights.GetY() + vSkinWeights.GetZ();
        if (fWeightSum > 1.0f)
        {
            // Binary bug, kept: z becomes 1 - sum (negative here), not 1 - (x + y).
            vSkinWeights.Z() = 1.0f - fWeightSum;
            vSkinWeights.W() = 0.0f;
        }
        else if (fWeightSum < 0.0f)
        {
            // Binary bug, kept: the message prints the cloth particle index, not the weight sum.
#line 135
            XCORE_SPAM("Something is wrong with the CPU skin weight... it is negative [%4.0f] !!", (float)vCoordIndex.GetX());
            vSkinWeights.SetZero();
            vSkinWeights.SetX(1.0f);
        }
        else if (fWeightSum < 1.0f)
        {
            vSkinWeights.W() = 1.0f - fWeightSum;
        }

        // The blend of the four bone matrices. Packed indices (all position formats but FLOAT4 and
        // SHORT4N) hold the bones in the reverse order of the weights.
        rw::math::vpu::Matrix44 mBlend;
        if (vPosFormat == VF_FLOAT4 || vPosFormat == VF_SHORT4N)
        {
            mBlend = vSkinWeights.GetX() * aBoneMatrixPalette[(int)vSkinIndices.GetX()]
                   + vSkinWeights.GetY() * aBoneMatrixPalette[(int)vSkinIndices.GetY()]
                   + vSkinWeights.GetZ() * aBoneMatrixPalette[(int)vSkinIndices.GetZ()]
                   + vSkinWeights.GetW() * aBoneMatrixPalette[(int)vSkinIndices.GetW()];
        }
        else
        {
            mBlend = vSkinWeights.GetX() * aBoneMatrixPalette[(int)vSkinIndices.GetW()]
                   + vSkinWeights.GetY() * aBoneMatrixPalette[(int)vSkinIndices.GetZ()]
                   + vSkinWeights.GetZ() * aBoneMatrixPalette[(int)vSkinIndices.GetY()]
                   + vSkinWeights.GetW() * aBoneMatrixPalette[(int)vSkinIndices.GetX()];
        }

        vSkinnedPos = vBlendPos * mBlend;
        vSkinnedNorm = vBlendNorm * mBlend;
        vSkinnedTan = vBlendTangent * mBlend;
        vSkinnedBinorm = vBlendBinormal * mBlend;

        // The cloth particle's driver: position and normal in cloth space.
#line 164
        XCORE_ASSERT(particleIndex >=0);
        if (particleIndex >= 0)
        {
            rw::math::vpu::Vector3 *pParticle = reinterpret_cast<rw::math::vpu::Vector3 *>(pClothData + particleIndex * uiClothStride);
            pParticle[0] = rw::math::vpu::TransformPoint(rw::math::vpu::Vector3(vSkinnedPos), Params->pClothWorldMatrix);
            pParticle[1] = rw::math::vpu::TransformVector(rw::math::vpu::Vector3(vSkinnedNorm), Params->pClothWorldMatrix);
        }

        vSkinnedPos = (vSkinnedPos - Params->fOffset) * fInvPositionScale.GetFloat();
        vSkinnedPos.SetW(1.0f);
        SetUncompressedVector(vPosFormat, pDestVertex + uiPositionOffset, vSkinnedPos);
        SetUncompressedVector(Params->normFormat, pDestVertex + uiNormalOffset, vSkinnedNorm);
        SetUncompressedVector(Params->tanFormat, pDestVertex + uiTangentOffset, vSkinnedTan);
        SetUncompressedVector(Params->binormFormat, pDestVertex + uiBinormalOffset, vSkinnedBinorm);

        pSourceVertex += uiVertexStride;
        pDestVertex += uiVertexStride;
        ++puiMatIndexOffset;
    }
}

/**
  \brief Skins a mesh four vertices at a time with the VMX skinning loop (vec_skinmesh). Only the
         32-byte skate character vertex is supported; other strides go to DoSkinMesh_scalar.
  \param Params          What to skin. With a work buffer, its cloth drivers and bone palette
                         offsets are moved there.
  \param workbuffersize  Passed on (not used).
  \param workbuffer      Optional buffer for the cloth drivers, then (128-byte aligned) the bone
                         palette offsets.
*/
// 0x82F2F478
#line 188
void DoSkinMesh_vector(SkinParams *Params, unsigned int workbuffersize, char *workbuffer)
{
    if (Params->uiVertexStride != sizeof(VertexQuartetFp16::Vertex))
    {
        DoSkinMesh_scalar(Params, workbuffersize, workbuffer);
        return;
    }

    if (workbuffer != NULL)
    {
        Params->pClothVertex = workbuffer;
        Params->puiMatIndexOffset = reinterpret_cast<unsigned short *>(workbuffer + ((Params->nNumCloth * Params->uiClothStride + 255) & ~127));
    }

    ropa_quartet ropa(Params->uiClothStride != 0, Params->nNumCloth * Params->uiClothStride, &Params->pClothWorldMatrix);
    if (Params->posFormat == VF_FLOAT16_4)
    {
        VertexQuartetFp16 v_fp16(Params->fOffset.mV, Params->puiMatIndexOffset);
        vec_skinmesh(v_fp16, ropa, Params->nNumBoneMats, reinterpret_cast<const __vector4 *>(Params->m), Params->nNumVerts,
                     Params->pSourceVertex, Params->pDestVertex, Params->pClothVertex, workbuffersize, workbuffer);
    }
    else
    {
        VertexQuartetFixed v_fixed(Params->fOffset.mV, Params->puiMatIndexOffset);
        vec_skinmesh(v_fixed, ropa, Params->nNumBoneMats, reinterpret_cast<const __vector4 *>(Params->m), Params->nNumVerts,
                     Params->pSourceVertex, Params->pDestVertex, Params->pClothVertex, workbuffersize, workbuffer);
    }
}

/**
  \brief A job that runs the skinning job code (InitSkinningJob loads it); SkinModel gives it its
         parameters.
  \return The job.
*/
// 0x82EEB358
#line 247
EA::Jobs::Job *CreateSkinJob()
{
    XCORE_ASSERT(m_pSkinningJobCode != NULL);

    EA::Jobs::Job *skinningJob = new EA::Jobs::Job(NULL);

    XCORE_ASSERT(skinningJob != 0);
    skinningJob->SetEntryPoint(m_pSkinningJobCode->GetJobEntryPoint());
    skinningJob->SetAffinity(EA::Jobs::JOB_AFFINITY_2);
    return skinningJob;
}

/**
  \brief Deletes a job made by CreateSkinJob.
*/
// 0x82EFEE78
#line 260
void DeleteSkinJob(EA::Jobs::Job *pSkinJob)
{
    XCORE_ASSERT(pSkinJob != NULL);
    delete pSkinJob;
}

/**
  \brief Entry point of the skinning job code: data is the job's SkinParams.
*/
// 0x82F31850
#line 267
static void SkinningJobEntryPoint(unsigned int gId, unsigned int data, unsigned int datasize, unsigned int unused)
{
    if (kUseVectorizedSkinning)
        DoSkinMesh_vector(reinterpret_cast<SkinParams *>(data), 0, NULL);
    else
        DoSkinMesh_scalar(reinterpret_cast<SkinParams *>(data), 0, NULL);
}

/**
  \brief Skins a model: with kUseSkinningJob, gives the parameters to a skinning job (made if
         pSkinJob is NULL) for the caller to run; else skins it now and deletes pSkinJob.
  \param sParams   What to skin (copied into the job).
  \param pSkinJob  The model's skinning job, or NULL.
  \return          The job to run, or NULL when the model was skinned here.
*/
// 0x82F31888
#line 281
EA::Jobs::Job *SkinModel(SkinParams *sParams, EA::Jobs::Job *pSkinJob)
{
    XCORE_ASSERT(sParams != NULL);
    if (kUseSkinningJob)
    {
        if (pSkinJob == NULL)
            pSkinJob = CreateSkinJob();
        pSkinJob->SetData(sParams, sizeof(SkinParams));
        return pSkinJob;
    }

    if (kUseVectorizedSkinning)
        DoSkinMesh_vector(sParams, 0, NULL);
    else
        DoSkinMesh_scalar(sParams, 0, NULL);

    if (pSkinJob != NULL)
        DeleteSkinJob(pSkinJob);
    return NULL;
}

/**
  \brief Loads the skinning job code (once).
*/
// 0x82F31998
#line 308
void InitSkinningJob()
{
    if (m_pSkinningJobCode == NULL)
    {
        m_pSkinningJobCode = JobManagerHolder::Get().LoadJobCode(SkinningJobEntryPoint, "skinning");
#line 324
        XCORE_ASSERT(m_pSkinningJobCode != 0);
    }
}

/**
  \brief Unloads the skinning job code.
*/
// 0x82F10060
#line 328
void ShutdownSkinningJob()
{
    if (m_pSkinningJobCode != NULL)
    {
        JobManagerHolder::Get().UnLoadJobCode(m_pSkinningJobCode);
        m_pSkinningJobCode = NULL;
    }
}

} // namespace Render
} // namespace Sk8
