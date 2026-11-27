// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render model and vertex buffer helpers: model template and copy creation, vertex buffers, vertex format conversion.

#ifndef RENDER_RENDERHELPER_H
#define RENDER_RENDERHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RenderView.h"
#include "render/renderconversions.h"

namespace renderengine {

class VertexBuffer;

} // namespace renderengine

namespace rw {

class Resource;

} // namespace rw

namespace Sk8 {
namespace Render {

pegasus::tRModelData *CreateModelTemplate(const pegasus::tRModelData *pSrcModel);

pegasus::tRModelData *CopyModel(pegasus::tRModelData *pSrcModel);

renderengine::VertexBuffer *CreateVB(unsigned int uiBufferSize, rw::Resource &resource);

void DestroyVB(renderengine::VertexBuffer **buffer, rw::Resource &resource);

VFormat GetVFormatfromREVormat(renderengine::VertexFormat vFormat);

} // namespace Render
} // namespace Sk8

#endif // RENDER_RENDERHELPER_H
