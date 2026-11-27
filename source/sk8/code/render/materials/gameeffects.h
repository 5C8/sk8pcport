// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Default render states and effects of the game materials.

#ifndef RENDER_MATERIALS_GAMEEFFECTS_H
#define RENDER_MATERIALS_GAMEEFFECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"

class EffectMan;

namespace States {

void Set(cDepthStencilStateHandle *handle);

void Set(cBlendStateHandle *handle);

void Set(cRasterizerStateHandle *handle);

void Set(cSamplerStateHandle *handle, int slot);

} // namespace States

void AddDefaultDepthStates(StateFactory<cDepthStateDefinition,cDepthStencilStateHandle> &factory);

void AddDefaultBlendStates(StateFactory<cBlendStateDefinition,cBlendStateHandle> &factory);

void AddDefaultRasterizerStates(StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle> &factory);

void AddDefaultSamplerStates(StateFactory<cSamplerStateDefinition,cSamplerStateHandle> &factory);

void AddDefaultStates(StateMan &stateMan);

void AddGameEffects(EffectMan &effectMan);

void RemoveGameEffects(EffectMan &effectMan);

// Handles of the default render states (depth-stencil, blend, rasterizer and sampler) of the game materials,
// created by AddDefaultStates.
namespace States {

extern cDepthStencilStateHandle *ZTestEnable_ZWriteEnable_Stencil128;
extern cDepthStencilStateHandle *ZTestDisable_ZWriteEnable_StencilTest255;
extern cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add_NoBloom;
extern cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested_NoBloom;
extern cBlendStateHandle *CSrcSrcColor_CDestInvSrcColor_Add;
extern cBlendStateHandle *CSrcSrcColor_CDestOne_Add;
extern cBlendStateHandle *CSrcOne_CDestOne_Add;
extern cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_ASrcAlphaSrc_ADestAlphaDest_NoBloom_AlphaTest;
extern cSamplerStateHandle *lightmapLUT;
extern cSamplerStateHandle *lightingTexture;
extern cSamplerStateHandle *NoFiltering;
extern cDepthStencilStateHandle *ZTestEnable_ZWriteEnable_Stencil255;
extern cDepthStencilStateHandle *ZTestDisable_ZWriteEnable;
extern cDepthStencilStateHandle *ZTestEnable_ZWriteDisable;
extern cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested;
extern cBlendStateHandle *CSrcSrcAlpha_CDestOne_Add;
extern cBlendStateHandle *CSrcZero_CDestOne_ASrcZero_ADestOne;
extern cBlendStateHandle *CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested;
extern cBlendStateHandle *CSrcZero_CDestOne_ASrcAlphaOne_ADestAlphaZero;
extern cBlendStateHandle *CSrcDestAlpha_CDestInvDestAlpha_ASrcAlphaOne_ADestAlphaZero;
extern cBlendStateHandle *AlphaBlendDisabled_AlphaTestDisabled_Shadow;
extern cRasterizerStateHandle *RasterizerState_Solid;
extern cRasterizerStateHandle *RasterizerState_Wireframe;
extern cRasterizerStateHandle *RasterizerState_CullBack;
extern cRasterizerStateHandle *RasterizerState_CullFront;
extern cSamplerStateHandle *StandardBilinearFilteredWrap;
extern cSamplerStateHandle *StandardBilinearFilteredClamp;
extern cSamplerStateHandle *BilinearAniso2FilteredWrap;
extern cSamplerStateHandle *BilinearAniso4FilteredWrap;
extern cSamplerStateHandle *BilinearAniso8FilteredWrap;
extern cSamplerStateHandle *BilinearAniso16FilteredWrap;
extern cSamplerStateHandle *TrilinearFilteredWrap;
extern cSamplerStateHandle *TrilinearFilteredClamp;
extern cSamplerStateHandle *TrilinearAniso2FilteredWrap;
extern cSamplerStateHandle *TrilinearAniso4FilteredWrap;
extern cSamplerStateHandle *TrilinearAniso8FilteredWrap;
extern cSamplerStateHandle *TrilinearAniso16FilteredWrap;

} // namespace States

#endif // RENDER_MATERIALS_GAMEEFFECTS_H
