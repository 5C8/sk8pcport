// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECMaterial: renderengine texture, programs and render states of one Lion particle material.

#ifndef LIONREC_LIONRECMATERIAL_H
#define LIONREC_LIONRECMATERIAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "rw/core/resource/resourcetarget.h"

namespace renderengine
{
class Texture2D;
class VertexProgramState;
class ProgramBuffer;
class DepthStencilState;
class BlendState;
class RasterizerState;
class SamplerState;
}

class cMaterialScope;
class cParticleMaterial;

/// Device objects of one Lion particle material (cParticleMaterial), created by Init: its texture,
/// vertex and pixel programs, and depth-stencil, blend, rasterizer and sampler states; Dispatch sets
/// them all on the renderengine device and binds the texture to the material scope's
/// "textureSampler" parameter.
class LionRECMaterial
{
public:
    renderengine::Texture2D *mpTexture2D;
    assman::cAssetID mTextureAssetID;
    renderengine::VertexProgramState *mpVertexProgramState;
    renderengine::ProgramBuffer *mpVertexProgram;
    renderengine::ProgramBuffer *mpPixelProgram;
    renderengine::DepthStencilState *mpDepthStencilState;
    renderengine::BlendState *mpBlendState;
    renderengine::RasterizerState *mpRasterizerState;
    renderengine::SamplerState *mpSamplerState;
    rw::Resource mpDepthStencilRes;
    rw::Resource mpBlendRes;
    rw::Resource mpRasterizerRes;
    rw::Resource mpSamplerRes;
    cMaterialScope *mpScope;

    LionRECMaterial();

    virtual ~LionRECMaterial();

    void Init(cParticleMaterial *apMaterial);

    void Deinit();

    void Dispatch();
};

#endif // LIONREC_LIONRECMATERIAL_H
