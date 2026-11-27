// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The create-a-character morph (blend shape) job: blends the morph target offsets of a mesh into its
/// vertices with VMX code, sixteen vertices per batch with the next batch's data prefetched.

#include "morph.h"

#include "render/renderconversions.h"

namespace Sk8 {

enum
{
    // Most morph targets a job blends (the blend offset streams it prefetches).
    kMaxMorphStreams = 8,
    // Vertices blended per batch.
    kVertsPerBatch = 16,
    // Byte offset of the next batch's data that is prefetched (dcbt) while a batch is blended.
    kPrefetchOffset = 128,
};

/**
  \brief Job entry point: blends the parameters param2 points at, without a work buffer.
  \param param2  The BlendJobParams_t of the job (the other parameters are unused).
*/
// 0x82E02388
#line 71
void MorphJob(int param1, int param2, int param3, int param4)
{
    MorphJob_vec(*reinterpret_cast<BlendJobParams_t *>(param2), NULL, 0);
}

/**
  \brief Blends the morph targets into blendParams.nNumVerts vertices: each target whose weight and
         per-vertex blend weight both exceed 0.001 adds its position and normal offsets scaled by
         the two weights; the normal is normalized again and the position keeps its w. The source,
         destination and blend offset pointers of blendParams are advanced past the vertices.
  \param blendParams  The vertices, formats, offsets and morph targets to blend.
*/
// 0x82DFAB50
#line 141
void Morph_VMX(BlendJobParams_t &blendParams)
{
    const unsigned int uiVNormalOffset = blendParams.uiVNormalOffset;
    const unsigned int uiBNormalOffset = blendParams.uiBNormalOffset;
    const unsigned int uiBWeightOffset = blendParams.uiBWeightOffset;
    const Render::VFormat posFormat = blendParams.posFormat;
    const Render::VFormat normFormat = blendParams.normFormat;

    rw::math::vpu::Vector4 vPosition;
    rw::math::vpu::Vector4 vNormal;
    rw::math::vpu::Vector4 vBTPosition;
    rw::math::vpu::Vector4 vBTNormal;
    rw::math::vpu::Vector4 vNormalizedNormal;

    for (unsigned int numVerts = blendParams.nNumVerts; numVerts != 0; --numVerts)
    {
        Render::GetUncompressedVector(posFormat, blendParams.vSourceVertex, vPosition);
        Render::GetUncompressedVector(normFormat, blendParams.vSourceVertex + uiVNormalOffset, vNormal);
        const float positionW = vPosition.GetW().GetFloat();

        for (unsigned int i = 0; i < blendParams.nNumMorphTargets; ++i)
        {
            const float weight = blendParams.vMorphMultipliers[i];
            const float blendWeight = *reinterpret_cast<float *>(blendParams.vBlendOffsets[i] + uiBWeightOffset);

            if (weight > 0.001f && blendWeight > 0.001f)
            {
                Render::GetUncompressedVector(posFormat, blendParams.vBlendOffsets[i], vBTPosition);
                Render::GetUncompressedVector(normFormat, blendParams.vBlendOffsets[i] + uiBNormalOffset, vBTNormal);

                vPosition += vBTPosition * weight * blendWeight;
                vNormal += vBTNormal * weight * blendWeight;
            }

            blendParams.vBlendOffsets[i] += blendParams.uiBlendStride;
        }

        vPosition.SetW(positionW);
        vNormalizedNormal = rw::math::vpu::Normalize(vNormal);
        Render::SetUncompressedVector(posFormat, blendParams.vDestVertex, vPosition);
        Render::SetUncompressedVector(normFormat, blendParams.vDestVertex + uiVNormalOffset, vNormalizedNormal);

        blendParams.vSourceVertex += blendParams.uiVertexStride;
        blendParams.vDestVertex += blendParams.uiVertexStride;
    }
}

/**
  \brief The blend job proper: blends the vertices in batches of 16 through Morph_VMX, prefetching
         the next batch of the source and of each blend offset stream.
  \param blendJobParams  The job's parameters (left unchanged; each batch gets a copy).
  \param workbuffer      Unused.
  \param workbuffersize  Unused.
*/
// 0x82DFAEC0
#line 209
void MorphJob_vec(BlendJobParams_t &blendJobParams, char *workbuffer, unsigned int workbuffersize)
{
    unsigned int numVerts = blendJobParams.nNumVerts;
    char *src = blendJobParams.vSourceVertex;
    char *dst = blendJobParams.vDestVertex;

    // Initialized by the first job only: every job is assumed to have the same vertex stride.
    static unsigned int uiVtxStride = blendJobParams.uiVertexStride;

    const unsigned int numtars = blendJobParams.nNumMorphTargets;
    const unsigned int blendStride = blendJobParams.uiBlendStride;

    // The blend offset streams; past the last target each repeats the previous one (the first
    // one reads blndData[-1] when there are no targets, as the binary does).
    char *blndData[kMaxMorphStreams];
    for (unsigned int i = 0; i < kMaxMorphStreams; ++i)
    {
        if (numtars > i)
            blndData[i] = blendJobParams.vBlendOffsets[i];
        else
            blndData[i] = blndData[i - 1];
    }

    const unsigned int srcBatchSize = uiVtxStride * kVertsPerBatch;
    // Counts bytes, not batches: once the vertices run out the remaining iterations blend nothing.
    const int numLoops = uiVtxStride * numVerts;
    __dcbt(0, src);

    const unsigned int blendBatchSize = blendStride * kVertsPerBatch;
    char *blnd0 = blndData[0];
    __dcbt(0, blnd0);
    char *blnd1 = blndData[1];
    __dcbt(0, blnd1);
    char *blnd2 = blndData[2];
    __dcbt(0, blnd2);
    char *blnd3 = blndData[3];
    __dcbt(0, blnd3);
    char *blnd4 = blndData[4];
    __dcbt(0, blnd4);
    char *blnd5 = blndData[5];
    __dcbt(0, blnd5);
    char *blnd6 = blndData[6];
    __dcbt(0, blnd6);
    char *blnd7 = blndData[7];
    __dcbt(0, blnd7);

    BlendJobParams_t perLoopParams;
    perLoopParams.uiBlendStride = blendStride;
    perLoopParams.nNumMorphTargets = numtars;
    perLoopParams.posFormat = blendJobParams.posFormat;
    perLoopParams.normFormat = blendJobParams.normFormat;
    perLoopParams.uiVNormalOffset = blendJobParams.uiVNormalOffset;
    perLoopParams.uiBNormalOffset = blendJobParams.uiBNormalOffset;
    perLoopParams.uiBWeightOffset = blendJobParams.uiBWeightOffset;
    perLoopParams.uiVertexStride = blendJobParams.uiVertexStride;
    perLoopParams.vMorphMultipliers = blendJobParams.vMorphMultipliers;

    for (int loop = numLoops; loop > 0; --loop)
    {
        perLoopParams.vSourceVertex = src;
        __dcbt(kPrefetchOffset, src);
        perLoopParams.vDestVertex = dst;

        // min(kVertsPerBatch, numVerts) without a branch.
        const __int64 surplus = (__int64)kVertsPerBatch - (unsigned __int64)numVerts;
        const unsigned int batchVerts = (unsigned int)(surplus & (surplus >> 31)) + numVerts;
        perLoopParams.nNumVerts = batchVerts;

        switch (numtars - 1)
        {
        case 7:
            perLoopParams.vBlendOffsets[7] = blnd7;
            __dcbt(kPrefetchOffset, blnd7);
        case 6:
            perLoopParams.vBlendOffsets[6] = blnd6;
            __dcbt(kPrefetchOffset, blnd6);
        case 5:
            perLoopParams.vBlendOffsets[5] = blnd5;
            __dcbt(kPrefetchOffset, blnd5);
        case 4:
            perLoopParams.vBlendOffsets[4] = blnd4;
            __dcbt(kPrefetchOffset, blnd4);
        case 3:
            perLoopParams.vBlendOffsets[3] = blnd3;
            __dcbt(kPrefetchOffset, blnd3);
        case 2:
            perLoopParams.vBlendOffsets[2] = blnd2;
            __dcbt(kPrefetchOffset, blnd2);
        case 1:
            perLoopParams.vBlendOffsets[1] = blnd1;
            __dcbt(kPrefetchOffset, blnd1);
        case 0:
            perLoopParams.vBlendOffsets[0] = blnd0;
            __dcbt(kPrefetchOffset, blnd0);
        default:
            break;
        }

        Morph_VMX(perLoopParams);

        switch (blendJobParams.nNumMorphTargets - 1)
        {
        case 7:
            blnd7 += blendBatchSize;
        case 6:
            blnd6 += blendBatchSize;
        case 5:
            blnd5 += blendBatchSize;
        case 4:
            blnd4 += blendBatchSize;
        case 3:
            blnd3 += blendBatchSize;
        case 2:
            blnd2 += blendBatchSize;
        case 1:
            blnd1 += blendBatchSize;
        case 0:
            blnd0 += blendBatchSize;
        default:
            break;
        }

        src += srcBatchSize;
        numVerts -= batchVerts;
        dst += batchVerts * uiVtxStride;
    }
}

} // namespace Sk8
