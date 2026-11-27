// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8 presentation helpers: bone transform updates, bone remap tables and inverse bind pose buffers of model instances.

#ifndef PRESENTATION_PRESENTATIONHELPER_H
#define PRESENTATION_PRESENTATIONHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44.h"
#include "anim/animtree/clip.h"

namespace Anim {

struct HierarchyData;

} // namespace Anim

namespace pegasus {

struct tRModelData;

} // namespace pegasus

namespace Sk8 {
namespace Render {

class cModelInstance;

} // namespace Render

void UpdateBoneTransforms(Render::cModelInstance *mInstance, const unsigned int uiNumParts, const rw::math::vpu::Matrix44 *arrBoneTransforms, unsigned int **msBoneRemapTable, rw::math::vpu::Matrix44 &MatLtoW);

unsigned int *RemapBones(const pegasus::tRModelData *modelData, unsigned int &uiMaxBones, const Anim::HierarchyData *hierarchyHandle, const char *pDefaultBoneName);

void FillInvBPBuffer(const Render::cModelInstance modelData[], const unsigned int uiNumParts, const Anim::HierarchyData *hierarchy, rw::math::vpu::Matrix44 invBPBuffer[], const char *pDefaultBoneName);

} // namespace Sk8

#endif // PRESENTATION_PRESENTATIONHELPER_H
