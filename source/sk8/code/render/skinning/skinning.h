// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render skinning: scalar and vector mesh skinning and the EA job that runs it.

#ifndef RENDER_SKINNING_SKINNING_H
#define RENDER_SKINNING_SKINNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"
#include "rw/math/vpu/matrix44.h"

namespace EA {
namespace Jobs {

class Job;

} // namespace Jobs
} // namespace EA

namespace Sk8 {
namespace Render {

/// Parameters of a skinning job: bone matrices, source, destination and cloth vertex streams, and
/// the offset and format of each vertex element.
struct SkinParams
{
    rw::math::vpu::Matrix44 *m;
    char *pSourceVertex;
    char *pDestVertex;
    char *pClothVertex;
    unsigned int uiVertexStride;
    unsigned int uiClothStride;
    unsigned short *puiMatIndexOffset;
    unsigned int nNumVerts;
    unsigned int nNumCloth;
    unsigned int nNumBoneMats;
    rw::math::vpu::Vector4 fOffset;
    rw::math::vpu::Matrix44 pClothWorldMatrix;
    int uiPositionOffset;
    int uiNormalOffset;
    int uiTangentOffset;
    int uiBinormalOffset;
    int uiIndicesOffset;
    int uiWeightsOffset;
    int uiCoordIndexOffset;
    VFormat posFormat;
    VFormat normFormat;
    VFormat tanFormat;
    VFormat binormFormat;
    VFormat indicesFormat;
    VFormat weightsFormat;
    VFormat coordIndexFormat;
};

void DoSkinMesh_scalar(SkinParams *Params, unsigned int workbuffersize, char *workbuffer);

void DoSkinMesh_vector(SkinParams *Params, unsigned int workbuffersize, char *workbuffer);

EA::Jobs::Job *CreateSkinJob();

void DeleteSkinJob(EA::Jobs::Job *pSkinJob);

EA::Jobs::Job *SkinModel(SkinParams *sParams, EA::Jobs::Job *pSkinJob);

void InitSkinningJob();

void ShutdownSkinningJob();

} // namespace Render
} // namespace Sk8

#endif // RENDER_SKINNING_SKINNING_H
