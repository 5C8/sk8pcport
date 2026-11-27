// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::StateHelper: creation and release of the shared default render states, and the
/// default viewport and scissor rectangle sized to the back buffer.
///
/// The asserts carry the line numbers they had in the original source (the binary's __LINE__
/// values); a #line directive in front of each one sets them.

#include "renderengine/memorymanagement.h"
#include "renderengine/pixelbuffer.h"
#include "renderengine/stateparams.h"
#include "renderengine/statehelper.h"
#include "renderengine/states.h"
#include "rw/core/resource/resourceallocator.h"

#include <d3d9gpu.h>
#include <d3d9types.h>

namespace renderengine {

ViewportParameters StateHelper::m_defaultViewportParams;  // initialized data, not representable as an aggregate
BlendState *StateHelper::m_blendStates[4];
DepthStencilState *StateHelper::m_defaultDepthStencilState;
RasterizerState *StateHelper::m_defaultRasterizerState;
ScissorRectParameters StateHelper::m_defaultScissorRectParams;

/**
  \brief Create the shared default states: the blend states OPAQUE (blending off), ADDITIVE (one plus
  one), INVDESTCOLOR_ADD_ONE (inverse destination colour plus one) and DECAL (source alpha over
  inverse source alpha), and the default depth/stencil and rasterizer states; then size the default
  viewport and scissor rectangle to the back buffer.
  \return  true, or false when the device has not been started.
*/
// 0x8340AED0
bool StateHelper::Initialize()
{
    rw::ResourceDescriptor resourceDescriptor;

    for (unsigned int i = 0; i < BLENDSTATE_MAX; ++i)
    {
        m_blendStates[i] = NULL;
    }

    BlendState::Parameters opaqueParams;

    opaqueParams.SetBlendEnable(false);

    rw::ResourceDescriptor opaqueDescriptor = BlendState::GetResourceDescriptor(opaqueParams);
    rw::Resource opaqueResource = GetRenderEngineAllocator()->Allocate(opaqueDescriptor, __FUNCTION__);

    m_blendStates[BLENDSTATE_OPAQUE] = BlendState::Initialize(opaqueResource, opaqueParams);
#line 69
    rwASSERTM(m_blendStates[BLENDSTATE_OPAQUE] != 0, ("Could not initialize BlendState OPAQUE."));

    BlendState::Parameters additiveParams;

    additiveParams.SetBlendEnable(true);
    additiveParams.SetSource(RenderTargetState::TARGETID_COLOR0, BlendState::INPUT_ONE);
    additiveParams.SetOperation(RenderTargetState::TARGETID_COLOR0, BlendState::OPERATION_ADD);
    additiveParams.SetDestination(RenderTargetState::TARGETID_COLOR0, BlendState::INPUT_ONE);

    rw::ResourceDescriptor additiveDescriptor = BlendState::GetResourceDescriptor(additiveParams);
    rw::Resource additiveResource = GetRenderEngineAllocator()->Allocate(additiveDescriptor, __FUNCTION__);

    m_blendStates[BLENDSTATE_ADDITIVE] = BlendState::Initialize(additiveResource, additiveParams);
#line 81
    rwASSERTM(m_blendStates[BLENDSTATE_ADDITIVE] != 0, ("Could not initialize BlendState ADDITIVE."));

    BlendState::Parameters invDestColorParams;

    invDestColorParams.SetBlendEnable(true);
    invDestColorParams.SetSource(RenderTargetState::TARGETID_COLOR0, BlendState::INPUT_INVDESTCOLOR);
    invDestColorParams.SetOperation(RenderTargetState::TARGETID_COLOR0, BlendState::OPERATION_ADD);
    invDestColorParams.SetDestination(RenderTargetState::TARGETID_COLOR0, BlendState::INPUT_ONE);

    rw::ResourceDescriptor invDestColorDescriptor = BlendState::GetResourceDescriptor(invDestColorParams);
    rw::Resource invDestColorResource = GetRenderEngineAllocator()->Allocate(invDestColorDescriptor, __FUNCTION__);

    m_blendStates[BLENDSTATE_INVDESTCOLOR_ADD_ONE] = BlendState::Initialize(invDestColorResource, invDestColorParams);
#line 93
    rwASSERTM(m_blendStates[BLENDSTATE_INVDESTCOLOR_ADD_ONE] != 0, ("Could not initialize BlendState BLENDSTATE_INVDESTCOLOR_ADD_ONE."));

    // The default parameters with blending on: source alpha over inverse source alpha (allocated
    // without a name).
    BlendState::Parameters decalParams;

    decalParams.SetBlendEnable(true);

    rw::ResourceDescriptor decalDescriptor = BlendState::GetResourceDescriptor(decalParams);
    rw::Resource decalResource = GetRenderEngineAllocator()->Allocate(decalDescriptor);

    m_blendStates[BLENDSTATE_DECAL] = BlendState::Initialize(decalResource, decalParams);
#line 101
    rwASSERTM(m_blendStates[BLENDSTATE_DECAL] != 0, ("Could not initialize BlendState DECAL."));

    DepthStencilState::Parameters depthStencilParams;

    resourceDescriptor = DepthStencilState::GetResourceDescriptor(depthStencilParams);
    m_defaultDepthStencilState = DepthStencilState::Initialize(GetRenderEngineAllocator()->Allocate(resourceDescriptor, __FUNCTION__), depthStencilParams);
#line 107
    rwASSERTM(m_defaultDepthStencilState != 0, ("Could not initialize default DepthStencilState."));

    RasterizerState::Parameters rasterizerParams;

    resourceDescriptor = RasterizerState::GetResourceDescriptor(rasterizerParams);
    m_defaultRasterizerState = RasterizerState::Initialize(GetRenderEngineAllocator()->Allocate(resourceDescriptor, __FUNCTION__), rasterizerParams);
#line 113
    rwASSERTM(m_defaultRasterizerState != 0, ("Could not initialize default RasterizerState."));

#line 115
    rwASSERTM(Device::GetState() == Device::STATE_START, ("Device::Start() should be called before calling StateHelper::Initialize()"));
    rwASSERT(Device::GetBackBuffer() != NULL);

    if (Device::GetState() != Device::STATE_START)
    {
        return false;
    }

    ResizeDefaultScissorRectAndViewportParameters();
    return true;
}

/**
  \brief Size the default viewport (depth range 0 to 1) and scissor rectangle to the back buffer.
*/
// 0x83409780
void StateHelper::ResizeDefaultScissorRectAndViewportParameters()
{
    m_defaultViewportParams = ViewportParameters(*Device::GetBackBuffer(), 0.0f, 1.0f);
    m_defaultScissorRectParams = ScissorRectParameters(*Device::GetBackBuffer());
}

/**
  \brief Free the default states Initialize created.
*/
// 0x8340AAD8
void StateHelper::Release()
{
    GetRenderEngineAllocator()->Free(m_defaultRasterizerState);
    GetRenderEngineAllocator()->Free(m_defaultDepthStencilState);

    for (int i = BLENDSTATE_MAX - 1; i >= 0; --i)
    {
        if (m_blendStates[i] != NULL)
        {
            GetRenderEngineAllocator()->Free(m_blendStates[i]);
        }
    }
}

} // namespace renderengine
