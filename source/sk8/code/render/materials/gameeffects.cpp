// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The default render states of the game materials (depth-stencil, blend, rasterizer and sampler
/// definitions registered with the state manager by name) and the state set helpers.

#include "gameeffects.h"

#include "receffects/effectman.h"
#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/debugobjects.h"
#include "render/postprocessor.h"
#include "render/RenderView.h"

namespace States {


cDepthStencilStateHandle *ZTestEnable_ZWriteEnable_Stencil255;
cDepthStencilStateHandle *ZTestEnable_ZWriteEnable_Stencil128;
cDepthStencilStateHandle *ZTestDisable_ZWriteEnable;
cDepthStencilStateHandle *ZTestEnable_ZWriteDisable;
cDepthStencilStateHandle *ZTestDisable_ZWriteEnable_StencilTest255;
cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add_NoBloom;
cBlendStateHandle *CSrcSrcAlpha_CDestOne_Add;
cBlendStateHandle *CSrcZero_CDestOne_ASrcZero_ADestOne;
cBlendStateHandle *CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested;
cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested;
cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested_NoBloom;
cBlendStateHandle *CSrcSrcColor_CDestInvSrcColor_Add;
cBlendStateHandle *CSrcSrcColor_CDestOne_Add;
cBlendStateHandle *CSrcOne_CDestOne_Add;
cBlendStateHandle *CSrcZero_CDestOne_ASrcAlphaOne_ADestAlphaZero;
cBlendStateHandle *CSrcDestAlpha_CDestInvDestAlpha_ASrcAlphaOne_ADestAlphaZero;
cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_ASrcAlphaSrc_ADestAlphaDest_NoBloom_AlphaTest;
cBlendStateHandle *AlphaBlendDisabled_AlphaTestDisabled_Shadow;
cRasterizerStateHandle *RasterizerState_Solid;
cRasterizerStateHandle *RasterizerState_Wireframe;
cRasterizerStateHandle *RasterizerState_CullBack;
cRasterizerStateHandle *RasterizerState_CullFront;
cSamplerStateHandle *StandardBilinearFilteredWrap;
cSamplerStateHandle *StandardBilinearFilteredClamp;
cSamplerStateHandle *TrilinearFilteredWrap;
cSamplerStateHandle *TrilinearFilteredClamp;
cSamplerStateHandle *BilinearAniso2FilteredWrap;
cSamplerStateHandle *BilinearAniso4FilteredWrap;
cSamplerStateHandle *BilinearAniso8FilteredWrap;
cSamplerStateHandle *BilinearAniso16FilteredWrap;
cSamplerStateHandle *TrilinearAniso2FilteredWrap;
cSamplerStateHandle *TrilinearAniso4FilteredWrap;
cSamplerStateHandle *TrilinearAniso8FilteredWrap;
cSamplerStateHandle *TrilinearAniso16FilteredWrap;
cSamplerStateHandle *lightmapLUT;
cSamplerStateHandle *lightingTexture;
cSamplerStateHandle *NoFiltering;

/**
  \brief Sets a state on the device (through the state shadow) and makes it the current one.
  \param handle   The state (not NULL).
*/
// 0x82F0F360
void Set(cDepthStencilStateHandle *handle)
{
#line 66
    XCORE_ASSERT(handle);
    handle->Dispatch();
}

/**
  \brief Sets a state on the device (through the state shadow) and makes it the current one.
  \param handle   The state (not NULL).
*/
// 0x82F0F3D0
void Set(cBlendStateHandle *handle)
{
#line 71
    XCORE_ASSERT(handle);
    handle->Dispatch();
}

/**
  \brief Sets a state on the device (through the state shadow) and makes it the current one.
  \param handle   The state (not NULL).
*/
// 0x82EFD0F8
void Set(cRasterizerStateHandle *handle)
{
#line 76
    XCORE_ASSERT(handle);
    handle->Dispatch();
}

/**
  \brief Sets a state on the device (through the state shadow) and makes it the current one.
  \param handle   The state (not NULL).
  \param slot     The sampler slot.
*/
// 0x82EFD168
void Set(cSamplerStateHandle *handle, int slot)
{
#line 81
    XCORE_ASSERT(handle);
    handle->Dispatch(slot);
}

} // namespace States

/**
  \brief Registers the default depth-stencil states.
         Only the setters that change a default are written: the definition constructor is inlined, so
         calls that set a default again leave no trace in the binary.
  \param factory  The depth-stencil state factory.
*/
// 0x82EFD1F0
void AddDefaultDepthStates(StateFactory<cDepthStateDefinition,cDepthStencilStateHandle> &factory)
{
    {
        cDepthStateDefinition def;

        States::ZTestEnable_ZWriteEnable = factory.UseState(&def, "ZTestEnable_ZWriteEnable");
        factory.AddPreDefinedState(States::ZTestEnable_ZWriteEnable);
    }

    {
        cDepthStateDefinition def;

        def.SetStencilRef(128);
        States::ZTestEnable_ZWriteEnable_Stencil128 = factory.UseState(&def, "ZTestEnable_ZWriteEnable_Stencil128");
        factory.AddPreDefinedState(States::ZTestEnable_ZWriteEnable_Stencil128);
    }

    {
        cDepthStateDefinition def;

        def.SetStencilRef(255);
        States::ZTestEnable_ZWriteEnable_Stencil255 = factory.UseState(&def, "ZTestEnable_ZWriteEnable_Stencil255");
        factory.AddPreDefinedState(States::ZTestEnable_ZWriteEnable_Stencil255);
    }

    {
        cDepthStateDefinition def;

        def.SetZTestEnable(false);
        def.SetZFunction(kStateGPUFunc_Always);
        def.SetStencilFunction(kStateGPUFunc_Not_Equal);
        def.SetStencilFunctionCCW(kStateGPUFunc_Not_Equal);
        def.SetStencilRef(255);
        def.SetStencilFailOp(kStencilOp_Replace);
        def.SetStencilFailOpCCW(kStencilOp_Replace);
        States::ZTestDisable_ZWriteEnable_StencilTest255 = factory.UseState(&def, "ZTestDisable_ZWriteEnable_StencilTest255");
        factory.AddPreDefinedState(States::ZTestDisable_ZWriteEnable_StencilTest255);
    }

    {
        cDepthStateDefinition def;

        def.SetZTestEnable(false);
        def.SetZWriteEnable(false);
        def.SetZFunction(kStateGPUFunc_Always);
        States::ZTestDisable_ZWriteDisable = factory.UseState(&def, "ZTestDisable_ZWriteDisable");
        factory.AddPreDefinedState(States::ZTestDisable_ZWriteDisable);
    }

    {
        // The z test stays enabled: it always passes.
        cDepthStateDefinition def;

        def.SetZFunction(kStateGPUFunc_Always);
        States::ZTestDisable_ZWriteEnable = factory.UseState(&def, "ZTestDisable_ZWriteEnable");
        factory.AddPreDefinedState(States::ZTestDisable_ZWriteEnable);
    }

    {
        cDepthStateDefinition def;

        def.SetZWriteEnable(false);
        def.SetStencilEnable(false);
        States::ZTestEnable_ZWriteDisable = factory.UseState(&def, "ZTestEnable_ZWriteDisable");
        factory.AddPreDefinedState(States::ZTestEnable_ZWriteDisable);
    }
}

/**
  \brief Registers the default blend states (render target 0; NoBloom states do not write alpha, which
         holds the bloom amount).
  \param factory  The blend state factory.
*/
// 0x82EFD6A0
void AddDefaultBlendStates(StateFactory<cBlendStateDefinition,cBlendStateHandle> &factory)
{
    {
        cBlendStateDefinition def;

        def.SetBlendEnable(false);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::AlphaBlendDisabled_AlphaTestDisabled = factory.UseState(&def, "AlphaBlendDisabled_AlphaTestDisabled");
        factory.AddPreDefinedState(States::AlphaBlendDisabled_AlphaTestDisabled);
    }

    {
        // No colour writes.
        cBlendStateDefinition def;

        def.SetBlendEnable(false);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, false, false, false, false);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::AlphaBlendDisabled_AlphaTestDisabled_Shadow = factory.UseState(&def, "AlphaBlendDisabled_AlphaTestDisabled_Shadow");
        factory.AddPreDefinedState(States::AlphaBlendDisabled_AlphaTestDisabled_Shadow);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetAlphaTestEnable(true);
        def.SetAlphaTestRef(1);
        def.SetAlphaTestFunc(kStateBlendFunc_GreaterEqual);
        States::CSrcSrcAlpha_CDestInvSrcAlpha_Add = factory.UseState(&def, "CSrcSrcAlpha_CDestInvSrcAlpha_Add");
        factory.AddPreDefinedState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, false);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetAlphaTestEnable(true);
        def.SetAlphaTestRef(1);
        def.SetAlphaTestFunc(kStateBlendFunc_GreaterEqual);
        States::CSrcSrcAlpha_CDestInvSrcAlpha_Add_NoBloom = factory.UseState(&def, "CSrcSrcAlpha_CDestInvSrcAlpha_Add_NoBloom");
        factory.AddPreDefinedState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add_NoBloom);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcSrcAlpha_CDestOne_Add = factory.UseState(&def, "CSrcSrcAlpha_CDestOne_Add");
        factory.AddPreDefinedState(States::CSrcSrcAlpha_CDestOne_Add);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, false, false, false, false);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcZero_CDestOne_ASrcZero_ADestOne = factory.UseState(&def, "CSrcZero_CDestOne_ASrcZero_ADestOne");
        factory.AddPreDefinedState(States::CSrcZero_CDestOne_ASrcZero_ADestOne);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(false);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetAlphaTestFunc(kStateBlendFunc_GreaterEqual);
        def.SetAlphaTestRef(80);
        def.SetAlphaTestEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, false);
        States::AlphaBlendDisabled_AlphaTestEnabled = factory.UseState(&def, "AlphaBlendDisabled_AlphaTestEnabled");
        factory.AddPreDefinedState(States::AlphaBlendDisabled_AlphaTestEnabled);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetAlphaTestEnable(true);
        def.SetAlphaTestFunc(kStateBlendFunc_GreaterEqual);
        def.SetAlphaTestRef(48);
        States::CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested = factory.UseState(&def, "CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested");
        factory.AddPreDefinedState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested);

        // Binary bug, kept: the AlphaTested state is added again, not this one.
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, false);
        States::CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested_NoBloom = factory.UseState(&def, "CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested_NoBloom");
        factory.AddPreDefinedState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add_AlphaTested);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, false, false, false, false);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetAlphaTestEnable(true);
        def.SetAlphaTestFunc(kStateBlendFunc_GreaterEqual);
        def.SetAlphaTestRef(48);
        States::CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested = factory.UseState(&def, "CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested");
        factory.AddPreDefinedState(States::CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested);
    }

    {
        // Binary bug, kept: the handle goes to States::CSrcSrcAlpha_CDestOne_Add and the (unset) handle of the
        // state's own handle is added (also in the next two).
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcColour);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcColour);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcColour);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcColour);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcSrcAlpha_CDestOne_Add = factory.UseState(&def, "CSrcSrcColor_CDestInvSrcColor_Add");
        factory.AddPreDefinedState(States::CSrcSrcColor_CDestInvSrcColor_Add);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcColour);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcColour);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcSrcAlpha_CDestOne_Add = factory.UseState(&def, "CSrcSrcColor_CDestOne_Add");
        factory.AddPreDefinedState(States::CSrcSrcColor_CDestOne_Add);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcSrcAlpha_CDestOne_Add = factory.UseState(&def, "CSrcOne_CDestOne_Add");
        factory.AddPreDefinedState(States::CSrcOne_CDestOne_Add);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcZero_CDestOne_ASrcAlphaOne_ADestAlphaZero = factory.UseState(&def, "CSrcZero_CDestOne_ASrcAlphaOne_ADestAlphaZero");
        factory.AddPreDefinedState(States::CSrcZero_CDestOne_ASrcAlphaOne_ADestAlphaZero);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, true);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_DestAlpha);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_InvDestAlpha);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_One);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_Zero);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        States::CSrcDestAlpha_CDestInvDestAlpha_ASrcAlphaOne_ADestAlphaZero = factory.UseState(&def, "CSrcDestAlpha_CDestInvDestAlpha_ASrcAlphaOne_ADestAlphaZero");
        factory.AddPreDefinedState(States::CSrcDestAlpha_CDestInvDestAlpha_ASrcAlphaOne_ADestAlphaZero);
    }

    {
        cBlendStateDefinition def;

        def.SetBlendEnable(true);
        def.SetRGBAEnable(kStateBlendRenderTarget_0, true, true, true, false);
        def.SetSourceColour(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestColour(kStateBlendRenderTarget_0, kStateBlendInput_InvSrcAlpha);
        def.SetOperationColour(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetSourceAlpha(kStateBlendRenderTarget_0, kStateBlendInput_SrcAlpha);
        def.SetDestAlpha(kStateBlendRenderTarget_0, kStateBlendInput_DestAlpha);
        def.SetOperationAlpha(kStateBlendRenderTarget_0, kStateBlendOp_Add);
        def.SetAlphaTestEnable(true);
        def.SetAlphaTestFunc(kStateBlendFunc_GreaterEqual);
        def.SetAlphaTestRef(1);
        States::CSrcSrcAlpha_CDestInvSrcAlpha_ASrcAlphaSrc_ADestAlphaDest_NoBloom_AlphaTest = factory.UseState(&def, "CSrcSrcAlpha_CDestInvSrcAlpha_ASrcAlphaSrc_ADestAlphaDest_NoBloom_AlphaTest");
        factory.AddPreDefinedState(States::CSrcSrcAlpha_CDestInvSrcAlpha_ASrcAlphaSrc_ADestAlphaDest_NoBloom_AlphaTest);
    }
}

/**
  \brief Registers the default rasterizer states.
         Only the setters that change a default are written: the definition constructor is inlined, so
         calls that set a default again leave no trace in the binary.
  \param factory  The rasterizer state factory.
*/
// 0x82EFDE10
void AddDefaultRasterizerStates(StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle> &factory)
{
    {
        cRasterizerStateDefinition def;

        States::RasterizerState_Solid = factory.UseState(&def, "RasterizerState_Solid");
        factory.AddPreDefinedState(States::RasterizerState_Solid);
    }

    {
        cRasterizerStateDefinition def;

        def.SetFillMode(kStateRasterizerFillMode_Wireframe);
        States::RasterizerState_Wireframe = factory.UseState(&def, "RasterizerState_Wireframe");
        factory.AddPreDefinedState(States::RasterizerState_Wireframe);
    }

    {
        cRasterizerStateDefinition def;

        def.SetCullMode(kStateRasterizerCullMode_Front);
        States::RasterizerState_CullFront = factory.UseState(&def, "RasterizerState_CullMode_Front");
        factory.AddPreDefinedState(States::RasterizerState_CullFront);
    }

    {
        cRasterizerStateDefinition def;

        def.SetCullMode(kStateRasterizerCullMode_Back);
        States::RasterizerState_CullBack = factory.UseState(&def, "RasterizerState_CullMode_Back");
        factory.AddPreDefinedState(States::RasterizerState_CullBack);
    }
}

/**
  \brief Registers the default sampler states.
         Only the setters that change a default are written: the definition constructor is inlined, so
         calls that set a default again leave no trace in the binary.
  \param factory  The sampler state factory.
*/
// 0x82EFE018
void AddDefaultSamplerStates(StateFactory<cSamplerStateDefinition,cSamplerStateHandle> &factory)
{
    {
        cSamplerStateDefinition def;

        States::StandardBilinearFilteredWrap = factory.UseState(&def, "StandardBilinearFilteredWrap");
        factory.AddPreDefinedState(States::StandardBilinearFilteredWrap);
    }

    {
        cSamplerStateDefinition def;

        def.SetMipFilter(renderengine::SamplerState::FILTERMODE_NA);
        States::NoFiltering = factory.UseState(&def, "NoFilteringWrap");
        factory.AddPreDefinedState(States::NoFiltering);
    }

    {
        cSamplerStateDefinition def;

        def.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        def.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        def.SetAddressW(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        States::StandardBilinearFilteredClamp = factory.UseState(&def, "StandardBilinearFilteredClamp");
        factory.AddPreDefinedState(States::StandardBilinearFilteredClamp);
    }

    {
        cSamplerStateDefinition def;

        def.SetMipFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
        States::TrilinearFilteredWrap = factory.UseState(&def, "TrilinearFilteredWrap");
        factory.AddPreDefinedState(States::TrilinearFilteredWrap);

        def.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        def.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        def.SetAddressW(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        States::TrilinearFilteredClamp = factory.UseState(&def, "TrilinearFilteredClamp");
        factory.AddPreDefinedState(States::TrilinearFilteredClamp);
    }

    {
        cSamplerStateDefinition def;

        def.SetMinFilter(renderengine::SamplerState::FILTERMODE_ANISOTROPIC);
        def.SetMagFilter(renderengine::SamplerState::FILTERMODE_ANISOTROPIC);
        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_2);
        States::BilinearAniso2FilteredWrap = factory.UseState(&def, "BilinearAniso2FilteredWrap");
        factory.AddPreDefinedState(States::BilinearAniso2FilteredWrap);

        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_4);
        States::BilinearAniso4FilteredWrap = factory.UseState(&def, "BilinearAniso4FilteredWrap");
        factory.AddPreDefinedState(States::BilinearAniso4FilteredWrap);

        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_8);
        States::BilinearAniso8FilteredWrap = factory.UseState(&def, "BilinearAniso8FilteredWrap");
        factory.AddPreDefinedState(States::BilinearAniso8FilteredWrap);

        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_16);
        States::BilinearAniso16FilteredWrap = factory.UseState(&def, "BilinearAniso16FilteredWrap");
        factory.AddPreDefinedState(States::BilinearAniso16FilteredWrap);

        def.SetMipFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_2);
        States::TrilinearAniso2FilteredWrap = factory.UseState(&def, "TrilinearAniso2FilteredWrap");
        factory.AddPreDefinedState(States::TrilinearAniso2FilteredWrap);

        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_4);
        States::TrilinearAniso4FilteredWrap = factory.UseState(&def, "TrilinearAniso4FilteredWrap");
        factory.AddPreDefinedState(States::TrilinearAniso4FilteredWrap);

        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_8);
        States::TrilinearAniso8FilteredWrap = factory.UseState(&def, "TrilinearAniso8FilteredWrap");
        factory.AddPreDefinedState(States::TrilinearAniso8FilteredWrap);

        def.SetMaxAnisotropy(kStateSamplerMaxAnisotropy_16);
        States::TrilinearAniso16FilteredWrap = factory.UseState(&def, "TrilinearAniso16FilteredWrap");
        factory.AddPreDefinedState(States::TrilinearAniso16FilteredWrap);
    }

    {
        cSamplerStateDefinition def;

        def.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_BORDER);
        def.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_BORDER);
        def.SetMipFilter(renderengine::SamplerState::FILTERMODE_NA);
        States::shadow = factory.UseState(&def, "ShadowTextureSampler");
        factory.AddPreDefinedState(States::shadow);
    }

    {
        cSamplerStateDefinition def;

        def.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        def.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_CLAMP);
        def.SetMipFilter(renderengine::SamplerState::FILTERMODE_NA);
        States::lightmapLUT = factory.UseState(&def, "lightmapLUTTextureSampler");
        factory.AddPreDefinedState(States::lightmapLUT);
    }

    {
        cSamplerStateDefinition def;

        def.SetMipFilter(renderengine::SamplerState::FILTERMODE_NA);
        States::lightingTexture = factory.UseState(&def, "lightingTextureSampler");
        factory.AddPreDefinedState(States::lightingTexture);
    }
}

/**
  \brief Registers every default state with the state manager.
  \param stateMan The state manager.
*/
// 0x82EFE538
void AddDefaultStates(StateMan &stateMan)
{
    AddDefaultDepthStates(stateMan.mDepthStencilFactory);
    AddDefaultBlendStates(stateMan.mBlendFactory);
    AddDefaultRasterizerStates(stateMan.mRasterizerFactory);
    AddDefaultSamplerStates(stateMan.mSamplerFactory);
}

/**
  \brief Registers the game's states and effects (the default states).
  \param effectMan The effect manager.
*/
// 0x82EFE590
void AddGameEffects(EffectMan &effectMan)
{
    AddDefaultStates(effectMan);
}

/**
  \brief Removes the states the game registered.
  \param effectMan The effect manager.
*/
// 0x82EEA2C8
void RemoveGameEffects(EffectMan &effectMan)
{
    effectMan.mDepthStencilFactory.RemovePreCompiledStates();
    effectMan.mBlendFactory.RemovePreCompiledStates();
    effectMan.mRasterizerFactory.RemovePreCompiledStates();
    effectMan.mSamplerFactory.RemovePreCompiledStates();
}

// No PDB source line; formerly in the generator's copy of the unit file (render_lib.cpp).
class cBlendStateHandle;

namespace States {

/// Blend state that keeps the destination colour and alpha (source factor zero, destination factor
/// one), alpha tested, without bloom. No code or data in the binary refers to it (0x8458852C).
cBlendStateHandle *CSrcZero_CDestOne_ASrcZero_ADestOne_AlphaTested_NoBloom;

} // namespace States
