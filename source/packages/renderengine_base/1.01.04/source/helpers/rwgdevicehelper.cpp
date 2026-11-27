// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::ShadowDevice helpers: clearing the shadow of the bound states and resources.

#include "renderengine/device.h"
#include "renderengine/states.h"

namespace renderengine {

/**
  \brief Forget every shadowed state and resource (the vertex program state is left as it is).
*/
// 0x834094E0
void ShadowDevice::StateBlockShadow::Reset()
{
    m_blendState = NULL;

    for (unsigned int i = 0; i < MaxNumSamplerStates; ++i)
    {
        m_textures[i] = NULL;
        m_samplerStates[i] = NULL;
    }

    for (unsigned int i = 0; i < MaxNumVertexBuffers; ++i)
    {
        m_vertexBuffers[i] = NULL;
        m_vertexBufferOffsets[i] = 0;
    }

    m_indexBuffers[0] = NULL;
    m_depthStencilState = NULL;
    m_rasterizerState = NULL;
    m_renderTargetState = NULL;
    m_pixelProgram = NULL;
}

} // namespace renderengine
