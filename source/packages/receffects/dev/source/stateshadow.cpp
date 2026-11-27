// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateShadow: remembers the programs, render states, textures and sampler states last set on the device,
/// so that setting the same one again does nothing.

#include "receffects/stateshadow.h"
#include "renderengine/device.h"
#include "renderengine/programbuffer.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

#include <d3d9.h>
#include <xtl.h>

/// Number of texture and sampler slots the shadow tracks.
#define MAX_TEXTURE_STATE_ID 16

namespace StateShadow {

renderengine::ProgramBuffer *curVertexProgramBuffer;
renderengine::ProgramBuffer *curPixelProgramBuffer;
renderengine::RasterizerState *curRasterizerState;
renderengine::DepthStencilState *curDepthStencilState;
renderengine::BlendState *curBlendState;
renderengine::RenderTargetState *curRenderTargetState;
renderengine::Texture *curTexture[MAX_TEXTURE_STATE_ID];
renderengine::SamplerState *curSamplerState[MAX_TEXTURE_STATE_ID];
Sk8ProgramStateFactory *stateFactory;
rw::Resource lastVertexProgramStateRes;

/**
  \brief Returns the program state factory, creating it on first use (in the receffects memory category).
  \return  The factory.
*/
// 0x8395BBD0
Sk8ProgramStateFactory *GetStateFactoryInstance()
{
    if (stateFactory == NULL)
        stateFactory = new (Sk8::Render::RecEffectsUserInit::mMemCategory, "Sk8ProgramStateFactory", EA::Allocator::MEM_PERM) Sk8ProgramStateFactory;
    return stateFactory;
}

/**
  \brief Forgets every remembered program and state, so that the next ones are all set on the device.
*/
// 0x83958430
void FlushStates()
{
    curVertexProgramBuffer = NULL;
    curPixelProgramBuffer = NULL;
    curRasterizerState = NULL;
    curDepthStencilState = NULL;
    curBlendState = NULL;
    curRenderTargetState = NULL;

    for (int samplerIndex = 0; samplerIndex < MAX_TEXTURE_STATE_ID; ++samplerIndex)
        curSamplerState[samplerIndex] = NULL;

    for (int textureIndex = 0; textureIndex < MAX_TEXTURE_STATE_ID; ++textureIndex)
        curTexture[textureIndex] = NULL;
}

/**
  \brief Starts with nothing remembered.
*/
// 0x839584A8
void InitStateShadow()
{
    FlushStates();
}

// 0x83958520
void DeInitStateShadow()
{
}

/**
  \brief Prints the state change metrics (compiled out: does nothing).
*/
// 0x83958528
void PrintStateShadowMetrics()
{
}

/**
  \brief Remembers the vertex program (the device gets it with the vertex program state).
  \param vProg  The vertex program.
*/
// 0x83958530
void SetVertexProgram(renderengine::ProgramBuffer *vProg)
{
    if (vProg != curVertexProgramBuffer)
        curVertexProgramBuffer = vProg;
}

/**
  \brief Sets a pixel program on the device unless it is the current one (NULL is only remembered).
  \param pProg  The pixel program, or NULL.
*/
// 0x83958548
void SetPixelProgram(renderengine::ProgramBuffer *pProg)
{
    if (pProg != curPixelProgramBuffer)
    {
        if (pProg != NULL)
            renderengine::Device::SetPixelProgram(pProg);
        curPixelProgramBuffer = pProg;
    }
}

/**
  \brief Sets program variables on the device (not shadowed).
  \param programVariables  The program variable state.
*/
// 0x839585A8
void SetState(renderengine::ProgramVariableState *state)
{
    renderengine::Device::SetState(state);
}

/**
  \brief Sets a rasterizer state on the device unless it is the current one.
  \param state  The state.
*/
// 0x839585B0
void SetState(renderengine::RasterizerState *state)
{
    if (state != curRasterizerState)
    {
        renderengine::Device::SetState(state);
        curRasterizerState = state;
    }
}

/**
  \brief Sets a depth/stencil state on the device unless it is the current one.
  \param state  The state.
*/
// 0x839585F8
void SetState(renderengine::DepthStencilState *state)
{
    if (state != curDepthStencilState)
    {
        renderengine::Device::SetState(state);
        curDepthStencilState = state;
    }
}

/**
  \brief Sets a blend state on the device unless it is the current one.
  \param state  The state.
*/
// 0x83958640
void SetState(renderengine::BlendState *state)
{
    if (state != curBlendState)
    {
        renderengine::Device::SetState(state);
        curBlendState = state;
    }
}

/**
  \brief Sets a render target state on the device unless it is the current one.
  \param state  The state.
*/
// 0x83958688
void SetState(renderengine::RenderTargetState *state)
{
    if (state != curRenderTargetState)
    {
        renderengine::Device::SetState(state);
        curRenderTargetState = state;
    }
}

/**
  \brief Sets a texture on a texture slot unless it is the slot's current one.
  \param state  The texture.
  \param id     The slot (less than MAX_TEXTURE_STATE_ID).
*/
// 0x839586D0
void SetState(renderengine::Texture *state, unsigned int id)
{
#line 256
    XCORE_ASSERT(id < MAX_TEXTURE_STATE_ID);
    if (curTexture[id] != state)
    {
        renderengine::Device::SetResource(state, id);
        curTexture[id] = state;
    }
}

/**
  \brief Sets a sampler state on a sampler slot unless it is the slot's current one.
  \param state  The sampler state.
  \param id     The slot (less than MAX_TEXTURE_STATE_ID).
*/
// 0x83958738
void SetState(renderengine::SamplerState *state, unsigned int id)
{
#line 279
    XCORE_ASSERT(id < MAX_TEXTURE_STATE_ID);
    if (curSamplerState[id] != state)
    {
        renderengine::Device::SetState(state, id);
        curSamplerState[id] = state;
    }
}

/**
  \brief Sets a vertex program state on the device (not shadowed).
  \param vertexProgramState  The state.
*/
// 0x839587A0
void SetVertexProgramState(const renderengine::VertexProgramState *vpState)
{
    renderengine::Device::SetState(vpState);
}

} // namespace StateShadow
