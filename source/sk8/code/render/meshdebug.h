// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render mesh debug dumps: bone remapping, buffers, vertex element types and textures on the Render print channel.

#ifndef RENDER_MESHDEBUG_H
#define RENDER_MESHDEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RenderView.h"
#include "presentation/visualdirector/vdpresentationstate.h"

namespace Sk8 {
namespace Render {

bool MeshElementTypePresent(pegasus::tRMeshData *pMesh, renderengine::VertexDescriptor::ElementType elemType);

void GetMeshBoneRemapping(pegasus::tRMeshData *pMesh);

void GetModelBoneRemapping(const pegasus::tRModelData *pModel);

void GetModelVB(const pegasus::tRModelData *pModel, const char *pszName);

void GetMeshIB(pegasus::tRMeshData *pMesh);

void GetMeshVB(pegasus::tRMeshData *pMesh);

const char *GetElementString(const renderengine::VertexDescriptor::ElementType elemType);

void GetMeshElementTypes(const pegasus::tRMeshData *pMesh);

void GetModelMaterials(const pegasus::tRModelData *pModel);

void GetModelElementTypes(const pegasus::tRModelData *pModel);

extern ELEM_TYPE aszElem[30];
extern ELEMFORMAT asFormat[19];

} // namespace Render
} // namespace Sk8

#endif // RENDER_MESHDEBUG_H
