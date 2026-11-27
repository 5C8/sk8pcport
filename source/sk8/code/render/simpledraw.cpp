// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Render::SimpleDraw: the debug renderer's scopes and vertex descriptors, and the submission of one
/// draw (direct draw, or indexed vertices written straight into the command buffer).
#include "simpledraw.h"

#include "renderman.h"
#include "materialman/materialman.h"
#include "receffects/stateshadow.h"
#include "renderengine/texture.h"
#include "renderengine/vertexdescriptor.h"
#include "renderengine/vertexiterator.h"
#include "scaffold/singletons/thexallocator.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"

#include <d3d9.h>
#include <d3d9types.h>
#include <xtl.h>

namespace Sk8 {
namespace Render {

typedef SingletonHolder<SimpleDraw, DynamicMemorySingletonTypeTraits<SimpleDraw> > TheSimpleDraw;

rw::math::vpu::Matrix44 SimpleDraw::DrawParameters::identityMat;

// 0x82EE9348
SimpleDraw::DrawParameters::~DrawParameters()
{
}

/**
  \brief Creates the instance scope of each SimpleDraw effect (with and without normals, per-vertex colours
         and UVs) and its vertex descriptor and vertex program state.
*/
// 0x82F2E318
SimpleDraw::SimpleDraw()
{
    DrawParameters::BuildIdentityMat();

    m_scope[0][0][0] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS0_CS0_UVS0");
    m_scope[0][1][0] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS0_CS1_UVS0");
    m_scope[1][0][0] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS1_CS0_UVS0");
    m_scope[1][1][0] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS1_CS1_UVS0");
    m_scope[0][0][1] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS0_CS0_UVS1");
    m_scope[0][1][1] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS0_CS1_UVS1");
    m_scope[1][0][1] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS1_CS0_UVS1");
    m_scope[1][1][1] = GfxMan->GetMaterialMan().Create("SimpleDraw_NS1_CS1_UVS1");

    SetupVertexProgramStatesAndDescriptors(0, 0, 0);
    SetupVertexProgramStatesAndDescriptors(0, 1, 0);
    SetupVertexProgramStatesAndDescriptors(1, 0, 0);
    SetupVertexProgramStatesAndDescriptors(1, 1, 0);
    SetupVertexProgramStatesAndDescriptors(0, 0, 1);
    SetupVertexProgramStatesAndDescriptors(0, 1, 1);
    SetupVertexProgramStatesAndDescriptors(1, 0, 1);
    SetupVertexProgramStatesAndDescriptors(1, 1, 1);
}

/// Releases the instance scopes.
// 0x82EE9350
SimpleDraw::~SimpleDraw()
{
    GfxMan->GetMaterialMan().Destroy(m_scope[0][0][0]);
    GfxMan->GetMaterialMan().Destroy(m_scope[0][1][0]);
    GfxMan->GetMaterialMan().Destroy(m_scope[1][0][0]);
    GfxMan->GetMaterialMan().Destroy(m_scope[1][1][0]);
    GfxMan->GetMaterialMan().Destroy(m_scope[0][0][1]);
    GfxMan->GetMaterialMan().Destroy(m_scope[0][1][1]);
    GfxMan->GetMaterialMan().Destroy(m_scope[1][0][1]);
    GfxMan->GetMaterialMan().Destroy(m_scope[1][1][1]);
}

// The vertex layouts SimpleDraw writes: position, then the normal, colour and UV elements in use.
typedef renderengine::VertexIterator<renderengine::VertexTypeFloat4> VertexIteratorP;
typedef renderengine::VertexIterator2<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4> VertexIteratorPN;
typedef renderengine::VertexIterator2<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat2> VertexIteratorPT;
typedef renderengine::VertexIterator3<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat2> VertexIteratorPNT;
typedef renderengine::VertexIterator2<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4> VertexIteratorPC;
typedef renderengine::VertexIterator3<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4> VertexIteratorPNC;
typedef renderengine::VertexIterator3<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat2> VertexIteratorPCT;
typedef renderengine::VertexIterator4<renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat4,renderengine::VertexTypeFloat2> VertexIteratorPNCT;

/**
  \brief Draws the primitives: dispatches the scope of the streams in use (or the custom scope) with the
         model matrix, shared colour, light position and textures, then writes the vertices through a direct
         draw batch, or for indexed draws the indices and vertices straight into the command buffer.
*/
// 0x82F1D568
void SimpleDraw::DrawParameters::Draw()
{
    static rw::math::vpu::Vector4 ConstantLightPosition(1.0f, 1.0f, 1.0f, 1.0f);

    SimpleDraw &simpleDraw = TheSimpleDraw::Get();
#line 92
    XCORE_ASSERT(primitiveType != PRIMTYPE_INVALID);
    XCORE_ASSERT(indexMode != INDEXMODE_INVALID);
    XCORE_ASSERT(vertexCount != 0);
    XCORE_ASSERT(vertices != 0);

    // Indexed draws need indices; non-indexed ones no index count.
    if (((indexMode == INDEXMODE_INDEXED16 || indexMode == INDEXMODE_INDEXED32) && indices == NULL)
        || (indexMode == INDEXMODE_NON_INDEXED && indexCount != 0))
    {
#line 100
        XCORE_ASSERT(0);
    }

    // UVs and a texture go together.
    if ((uvs != NULL && texture == NULL) || (uvs == NULL && texture != NULL))
    {
#line 106
        XCORE_ASSERT(0);
    }

    const int useUVs = (uvs != NULL);
    const int useColours = (colours != NULL);
    const int useNormals = (normals != NULL);

    cInstanceScope *scope = customScope;
    VertexProgramStateAndDescriptor *vpState;
    if (scope != NULL)
    {
        // A custom scope uses the vertex descriptor of the streams it was given (copied on the first draw).
        if (!init.initialized)
        {
            customDescriptor = simpleDraw.m_vertexDescriptor[init.useNormals][init.useColours][init.useUVs];
            init.initialized = true;
        }
        vpState = &customDescriptor;
    }
    else
    {
        scope = simpleDraw.m_scope[useNormals][useColours][useUVs];
        vpState = &simpleDraw.m_vertexDescriptor[useNormals][useColours][useUVs];
    }

    scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("matWorld"), &matTranspose.xAxis, 4);
    if (colours == NULL)
        scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("ConstantColour"), reinterpret_cast<const rw::math::vpu::Vector4 *>(&sharedColour), 1);
    if (normals != NULL)
        scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("ConstantLightPos"), &ConstantLightPosition, 1);
    if (texture != NULL)
        scope->SetParamPointer<renderengine::Texture *>(gPixelParam, Util::PooledString("textureSampler"), reinterpret_cast<renderengine::Texture *const *>(texture), 1);
    if (texture1 != NULL)
        scope->SetParamPointer<renderengine::Texture *>(gPixelParam, Util::PooledString("textureSampler1"), reinterpret_cast<renderengine::Texture *const *>(texture1), 1);
    if (texture2 != NULL)
        scope->SetParamPointer<renderengine::Texture *>(gPixelParam, Util::PooledString("textureSampler2"), reinterpret_cast<renderengine::Texture *const *>(texture2), 1);

    GfxMan->GetMaterialMan().Dispatch(scope, cMaterialManager::DISPATCHFLAG_FORCEINSTANCE);
    const renderengine::ProgramBuffer *pVertexProgramBuffer = scope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetVertexShaderHandle().GetProgramBuffer();
    StateShadow::SetVertexProgramState(StateShadow::GetStateFactoryInstance()->GetVertexProgramState(vpState->vdDummy.vertexDescriptorBackup, pVertexProgramBuffer));

    // SimpleDraw's primitive types are renderengine's.
    const renderengine::PrimitiveType prim = static_cast<renderengine::PrimitiveType>(primitiveType);
    using renderengine::PRIMITIVETYPE_NA;
#line 153
    XCORE_ASSERT(prim != PRIMITIVETYPE_NA);

    if (indexMode == INDEXMODE_NON_INDEXED)
    {
        renderengine::Device::DirectDraw::Parameters directDrawParams;
        directDrawParams.SetPrimitiveType(prim);
        renderengine::Device::DirectDraw::BatchIterator directDrawBatchIterator;
        renderengine::Device::BeginDirectDraw(directDrawParams, directDrawBatchIterator);

        if (colours == NULL && normals == NULL && uvs == NULL)
        {
            VertexIteratorP vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours == NULL && normals != NULL && uvs == NULL)
        {
            VertexIteratorPN vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], normals[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours == NULL && normals == NULL && uvs != NULL)
        {
            VertexIteratorPT vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], uvs[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours == NULL && normals != NULL && uvs != NULL)
        {
            VertexIteratorPNT vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], normals[i], uvs[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours != NULL && normals == NULL && uvs == NULL)
        {
            VertexIteratorPC vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], colours[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours != NULL && normals != NULL && uvs == NULL)
        {
            VertexIteratorPNC vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], normals[i], colours[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours != NULL && normals == NULL && uvs != NULL)
        {
            VertexIteratorPCT vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], colours[i], uvs[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else if (colours != NULL && normals != NULL && uvs != NULL)
        {
            VertexIteratorPNCT vertexIterator;
            if (directDrawBatchIterator.BeginBatch(vertexCount, vertexIterator))
            {
                for (unsigned int i = 0; i < vertexCount; ++i)
                    vertexIterator.Write(vertices[i], normals[i], colours[i], uvs[i]);
                directDrawBatchIterator.EndBatch(vertexIterator);
            }
        }
        else
        {
#line 271
            XCORE_ASSERT(0);
        }

        renderengine::Device::EndDirectDraw(directDrawBatchIterator);
    }
    else
    {
        // Indexed: the indices and vertices go straight into the command buffer.
        const D3DFORMAT indexFormat = (indexMode == INDEXMODE_INDEXED16) ? D3DFMT_INDEX16 : D3DFMT_INDEX32;
        const unsigned int stride = vpState->vdDummy.vertexDescriptorBackup->GetStride();
        void *indexData;
        void *vertexData;
        renderengine::Device::GetD3DDevice()->BeginIndexedVertices(static_cast<D3DPRIMITIVETYPE>(prim), 0, vertexCount, indexCount, indexFormat, stride, &indexData, &vertexData);

        if (indexMode == INDEXMODE_INDEXED32)
        {
            renderengine::VertexIterator<unsigned int> indexIterator;
            indexIterator.SetBuffer(indexData);
            for (unsigned int i = 0; i < indexCount; ++i)
                indexIterator.Write(indices[i]);
        }
        else
        {
            // 16-bit indices are not supported.
#line 307
            XCORE_ASSERT(0);
        }

        if (colours == NULL && normals == NULL && uvs == NULL)
        {
            VertexIteratorP vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i]);
        }
        else if (colours == NULL && normals != NULL && uvs == NULL)
        {
            VertexIteratorPN vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], normals[i]);
        }
        else if (colours == NULL && normals == NULL && uvs != NULL)
        {
            VertexIteratorPT vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], uvs[i]);
        }
        else if (colours == NULL && normals != NULL && uvs != NULL)
        {
            VertexIteratorPNT vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], normals[i], uvs[i]);
        }
        else if (colours != NULL && normals == NULL && uvs == NULL)
        {
            VertexIteratorPC vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], colours[i]);
        }
        else if (colours != NULL && normals != NULL && uvs == NULL)
        {
            VertexIteratorPNC vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], normals[i], colours[i]);
        }
        else if (colours != NULL && normals == NULL && uvs != NULL)
        {
            VertexIteratorPCT vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], colours[i], uvs[i]);
        }
        else if (colours != NULL && normals != NULL && uvs != NULL)
        {
            VertexIteratorPNCT vertexIterator;
            vertexIterator.SetBuffer(vertexData);
            for (unsigned int i = 0; i < vertexCount; ++i)
                vertexIterator.Write(vertices[i], normals[i], colours[i], uvs[i]);
        }
        else
        {
#line 392
            XCORE_ASSERT(0);
        }

        renderengine::Device::GetD3DDevice()->EndIndexedVertices();
    }
}

/**
  \brief Draws a textured triangle list in one colour straight through the UV scope, without building a
         DrawParameters.
  \param numVerts  Number of vertices.
  \param verts     Vertex positions.
  \param uvs       Texture coordinates.
  \param tex       Texture.
  \param colour    Colour of all vertices.
  \param m         Model matrix.
*/
// 0x82F1E890
void SimpleDraw::Draw_TriListTextured_Fasttrack(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const rw::math::vpu::Vector2 *uvs, renderengine::Texture *tex, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m)
#line 528
{
    XCORE_ASSERT(verts);
    XCORE_ASSERT(uvs);
    XCORE_ASSERT(tex);

    cInstanceScope *scope = m_scope[0][0][1];
    const rw::math::vpu::Matrix44 mTranspose = rw::math::vpu::Transpose(m);
    scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("matWorld"), &mTranspose.xAxis, 4);
    scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("ConstantColour"), reinterpret_cast<const rw::math::vpu::Vector4 *>(&colour), 1);
    scope->SetParamPointer<renderengine::Texture *>(gPixelParam, Util::PooledString("textureSampler"), reinterpret_cast<renderengine::Texture *const *>(tex), 1);

    GfxMan->GetMaterialMan().Dispatch(scope, cMaterialManager::DISPATCHFLAG_FORCEINSTANCE);
    const renderengine::ProgramBuffer *pVertexProgramBuffer = scope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetVertexShaderHandle().GetProgramBuffer();
    StateShadow::SetVertexProgramState(StateShadow::GetStateFactoryInstance()->GetVertexProgramState(m_vertexDescriptor[0][0][1].vdDummy.vertexDescriptorBackup, pVertexProgramBuffer));

    renderengine::Device::DirectDraw::Parameters directDrawParams;
    directDrawParams.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLES);
    renderengine::Device::DirectDraw::BatchIterator directDrawBatchIterator;
    renderengine::Device::BeginDirectDraw(directDrawParams, directDrawBatchIterator);

    VertexIteratorPT vertexIterator;
    if (directDrawBatchIterator.BeginBatch(numVerts, vertexIterator))
    {
        for (unsigned int i = 0; i < numVerts; ++i)
            vertexIterator.Write(verts[i], uvs[i]);
        directDrawBatchIterator.EndBatch(vertexIterator);
    }

    renderengine::Device::EndDirectDraw(directDrawBatchIterator);
}

/**
  \brief Builds the vertex descriptor of one combination of streams and the vertex program state of it with
         the vertex shader of that combination's effect.
  \param normalStream  1 with normals.
  \param colourStream  1 with per-vertex colours.
  \param uvStream      1 with UVs.
*/
// 0x82F1EC20
void SimpleDraw::SetupVertexProgramStatesAndDescriptors(int normalStream, int colourStream, int uvStream)
#line 572
{
    VertexProgramStateAndDescriptor vpad;
    vpad.vdDummy = CreateVertexDescriptors(normalStream, colourStream, uvStream);

    const renderengine::ProgramBuffer *pVertexProgramBuffer = m_scope[normalStream][colourStream][uvStream]->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetVertexShaderHandle().GetProgramBuffer();
#line 578
    XCORE_ASSERT(pVertexProgramBuffer != NULL);
    vpad.vertexProgramState = StateShadow::GetStateFactoryInstance()->GetVertexProgramState(vpad.vdDummy.vertexDescriptorBackup, pVertexProgramBuffer);
    m_vertexDescriptor[normalStream][colourStream][uvStream] = vpad;
}

/**
  \brief Creates a vertex descriptor: a float4 position, then a float4 normal, a float4 colour and a float2
         UV as asked for, packed in one stream.
  \param normalStream  Non-zero with normals.
  \param colourStream  Non-zero with per-vertex colours.
  \param uvStream      Non-zero with UVs.
  \return              The descriptor and the resource it lives in.
*/
// 0x82F0DC48
DummyForRWRes SimpleDraw::CreateVertexDescriptors(int normalStream, int colourStream, int uvStream)
{
    renderengine::VertexDescriptor::Parameters vertexDescriptorParams;
    unsigned int element = 1;
    unsigned int offset = 16;

    vertexDescriptorParams.SetElementStream(0, 0);
    vertexDescriptorParams.SetElementOffset(0, 0);
    vertexDescriptorParams.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT4);
    vertexDescriptorParams.SetElementType(0, renderengine::VertexDescriptor::ELEMENTTYPE_XYZ);

    if (normalStream != 0)
    {
        vertexDescriptorParams.SetElementStream(1, 0);
        vertexDescriptorParams.SetElementOffset(1, 16);
        vertexDescriptorParams.SetElementFormat(1, renderengine::VERTEXFORMAT_FLOAT4);
        vertexDescriptorParams.SetElementType(1, renderengine::VertexDescriptor::ELEMENTTYPE_NORMAL);
        offset = 32;
        element = 2;
    }

    if (colourStream != 0)
    {
        vertexDescriptorParams.SetElementStream(element, 0);
        vertexDescriptorParams.SetElementOffset(element, offset);
        vertexDescriptorParams.SetElementFormat(element, renderengine::VERTEXFORMAT_FLOAT4);
        vertexDescriptorParams.SetElementType(element, renderengine::VertexDescriptor::ELEMENTTYPE_VERTEXCOLOR);
        offset += 16;
        ++element;
    }

    if (uvStream != 0)
    {
        vertexDescriptorParams.SetElementStream(element, 0);
        vertexDescriptorParams.SetElementOffset(element, offset);
        vertexDescriptorParams.SetElementFormat(element, renderengine::VERTEXFORMAT_FLOAT2);
        vertexDescriptorParams.SetElementType(element, renderengine::VertexDescriptor::ELEMENTTYPE_TEX0);
    }

    const rw::ResourceDescriptor vertexDescriptorResDesc = renderengine::VertexDescriptor::GetResourceDescriptor(vertexDescriptorParams);
    DummyForRWRes dummy;
    dummy.vertexDescriptorResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(vertexDescriptorResDesc, NULL);
    dummy.vertexDescriptorBackup = renderengine::VertexDescriptor::Initialize(dummy.vertexDescriptorResource, vertexDescriptorParams);
    return dummy;
}

} // namespace Render
} // namespace Sk8
