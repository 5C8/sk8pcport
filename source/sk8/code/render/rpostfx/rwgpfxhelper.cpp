// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::postfx::PfxHelper: the post effect helper singleton. Creates the screen quad, its
/// vertex programs and states and the blur, down-sample and copy pixel programs; draws screen quads
/// and runs the 4/9/16 tap blurs and down-samples between render targets.

#include "rwgpfxhelper.h"

#if defined(SK8_PC)
namespace re_pc { void HintFullTargetQuad(); }
#endif

#include "rwgpfxrendertarget.h"
#include "rwgpfxrendertargetdebugger.h"
#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "renderengine/texture.h"
#include "renderengine/vertexbufferhelper.h"
#include "renderengine/vertexiterator.h"
#include "rw/math/math.h"
// The post-FX programs: Xbox 360 microcode arrays; on PC the re-authored RWSH containers under the same
// symbol names (port/shaders/tools/build_shaders.py -> port/shaders/out/postfx, design 5.7).
#if defined(SK8_PC) && __has_include("postfx/quad_shiftuv_vs.h")
#include "postfx/quad_shiftuv_vs.h"
#else
#include "shaders/xbox360/quad_shiftuv_vs.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/quad_transform_vs.h")
#include "postfx/quad_transform_vs.h"
#else
#include "shaders/xbox360/quad_transform_vs.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap4_minusthreshold_ps.h")
#include "postfx/tap4_minusthreshold_ps.h"
#else
#include "shaders/xbox360/tap4_minusthreshold_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap4_ps.h")
#include "postfx/tap4_ps.h"
#else
#include "shaders/xbox360/tap4_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap9_ps.h")
#include "postfx/tap9_ps.h"
#else
#include "shaders/xbox360/tap9_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap9_combined3_ps.h")
#include "postfx/tap9_combined3_ps.h"
#else
#include "shaders/xbox360/tap9_combined3_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap9dof_ps.h")
#include "postfx/tap9dof_ps.h"
#else
#include "shaders/xbox360/tap9dof_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap9motionblur_ps.h")
#include "postfx/tap9motionblur_ps.h"
#else
#include "shaders/xbox360/tap9motionblur_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap9dofmotionblur_ps.h")
#include "postfx/tap9dofmotionblur_ps.h"
#else
#include "shaders/xbox360/tap9dofmotionblur_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/tap16_ps.h")
#include "postfx/tap16_ps.h"
#else
#include "shaders/xbox360/tap16_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/basictex_ps.h")
#include "postfx/basictex_ps.h"
#else
#include "shaders/xbox360/basictex_ps.h"
#endif
#if defined(SK8_PC) && __has_include("postfx/showalpha_tex_ps.h")
#include "postfx/showalpha_tex_ps.h"
#else
#include "shaders/xbox360/showalpha_tex_ps.h"
#endif

#include <d3d9.h>
#include <d3d9gpu.h>
#include <d3d9types.h>
#include <math.h>
#include <new>
#include <xboxmath.h>
#include <xtl.h>

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

// Weights and offsets of the 9 tap blur, copied out of g_blur9SampleOffsets by Blur9DOFMotionBlur and
// never read (the 9 tap DOF motion blur program's weight and offset handles are not looked up). The PDB
// has no record of them: names reconstructed.
static float g_blur9Weights[9];
static float g_blur9Offsets[9];

// Sample offsets (x, y) and weights (z, w) of the 4, 16 and 9 tap filters, uploaded as float4 constants.
static float g_blur4SampleOffsets[16];
static float g_blur16SampleOffsets[64];
static float g_blur9SampleOffsets[36];

namespace renderengine {
namespace postfx {

PfxHelper *PfxHelper::m_instance;

/**
  \brief Memory the helper needs.
  \param params  The creation parameters (unused).
  \return        A main memory descriptor of sizeof(PfxHelper), 16 byte aligned.
*/
// 0x82F16918
rw::ResourceDescriptor PfxHelper::GetResourceDescriptor(const PfxHelper::Parameters & /*params*/)
{
    return rw::ResourceDescriptor(sizeof(PfxHelper), 16);
}

/**
  \brief Constructs the helper in the resource's memory (see GetResourceDescriptor); it becomes the
         instance GetInstance returns.
  \param resource  Memory allocated for the descriptor.
  \param params    The creation parameters.
  \return          The helper, or NULL when the resource has no memory.
*/
// 0x82F382A0
PfxHelper *PfxHelper::Initialize(const rw::Resource &resource, const PfxHelper::Parameters &params)
{
    return new (resource.GetMemoryResource()) PfxHelper(params);
}

/// Corners of the screen quad in clip space (strip order).
static const rw::math::vpu::Vector3 Vertex[4] =
{
    rw::math::vpu::Vector3(-1.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector3(1.0f, -1.0f, 0.0f),
    rw::math::vpu::Vector3(-1.0f, 1.0f, 0.0f),
    rw::math::vpu::Vector3(1.0f, 1.0f, 0.0f),
};

/**
  \brief Creates a program buffer from compiled shader microcode.
  \param type       Vertex or pixel program.
  \param buffer     The microcode.
  \param size       Its size in bytes.
  \param allocator  Allocator of the program buffer; NULL for the helper's.
  \return           The program buffer.
*/
// 0x82F16960
renderengine::ProgramBuffer *PfxHelper::CreateProgram(renderengine::ProgramBuffer::Type type, void *buffer, unsigned int size, rw::IResourceAllocator *allocator)
{
    renderengine::ProgramBuffer::Parameters pbParams;

    if (allocator == NULL)
    {
#line 118
        rwASSERT(PfxHelper::GetInstance());
        allocator = PfxHelper::GetInstance()->GetAllocator();
    }

    pbParams.SetType(type);
    pbParams.SetBuffer(buffer);
    pbParams.SetSize(size);

    rw::ResourceDescriptor pbResDesc = renderengine::ProgramBuffer::GetResourceDescriptor(pbParams);
    rw::Resource pbResource = allocator->Allocate(pbResDesc);
    return renderengine::ProgramBuffer::Initialize(pbResource, pbParams);
}

/**
  \brief Becomes the helper instance and creates everything it draws with: the screen quad (vertex
         descriptor and a 4 vertex strip of position and texture coordinates), its depth/stencil state
         (no depth test or write) and rasterizer state (no culling), the quad vertex programs and their
         states, the blur, down-sample and copy pixel programs with their variable handles, the opaque
         blend state and, if there is none yet, the render target debugger.
  \param params  The creation parameters (the allocator).
*/
// 0x82F340F0
PfxHelper::PfxHelper(const PfxHelper::Parameters &params)
: m_allocator(params.allocator)
{
    PfxHelper::m_instance = this;

    // The quad's vertices: position xyz, texture coordinates uv.
    renderengine::VertexDescriptor::Parameters vertexDescriptorParams;
    vertexDescriptorParams.SetElementStream(0, 0);
    vertexDescriptorParams.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT3);
    vertexDescriptorParams.SetElementType(0, renderengine::VertexDescriptor::ELEMENTTYPE_XYZ);
    vertexDescriptorParams.SetElementStream(1, 0);
    vertexDescriptorParams.SetElementFormat(1, renderengine::VERTEXFORMAT_FLOAT2);
    vertexDescriptorParams.SetElementType(1, renderengine::VertexDescriptor::ELEMENTTYPE_TEX0);

    rw::ResourceDescriptor vertexDescriptorResDesc = renderengine::VertexDescriptor::GetResourceDescriptor(vertexDescriptorParams);
    rw::Resource vertexDescriptorResource = m_allocator->Allocate(vertexDescriptorResDesc);
    m_quadVertexDescriptor = renderengine::VertexDescriptor::Initialize(vertexDescriptorResource, vertexDescriptorParams);

    renderengine::VertexBufferHelper::Parameters vbHelperParams;
    vbHelperParams.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT3);
    vbHelperParams.SetElementFormat(1, renderengine::VERTEXFORMAT_FLOAT2);
    vbHelperParams.SetNumVertices(4);

    rw::ResourceDescriptor vertexBufferResDesc = renderengine::VertexBufferHelper::GetResourceDescriptor(vbHelperParams);
    rw::Resource vertexBufferResource = m_allocator->Allocate(vertexBufferResDesc);
    renderengine::VertexBufferHelper *vertexBuffer = renderengine::VertexBufferHelper::Initialize(vertexBufferResource, vbHelperParams);
    m_quadVertexBuffer = vertexBuffer;

    renderengine::VertexBuffer::BatchIterator vertexBufferBatch;
    if (vertexBuffer->Lock(vertexBufferBatch, vbHelperParams, renderengine::VertexBuffer::LOCK_WRITE, 0, 0))
    {
        unsigned int batchSize;
        renderengine::VertexIterator2<renderengine::VertexTypeFloat3, renderengine::VertexTypeFloat2> iterator;
        if (vertexBufferBatch.BeginBatch(batchSize, iterator))
        {
            iterator.Write(Vertex[0], rw::math::vpu::Vector2(0.0f, 1.0f));
            iterator.Write(Vertex[1], rw::math::vpu::Vector2(1.0f, 1.0f));
            iterator.Write(Vertex[2], rw::math::vpu::Vector2(0.0f, 0.0f));
            iterator.Write(Vertex[3], rw::math::vpu::Vector2(1.0f, 0.0f));

            vertexBufferBatch.EndBatch(iterator);
        }

        vertexBuffer->Unlock(vertexBufferBatch, vbHelperParams);
    }

    renderengine::DepthStencilState::Parameters dsParams;
    dsParams.SetDepthEnable(false);
    dsParams.SetDepthWriteEnable(false);
    dsParams.SetDepthFunction(renderengine::DepthStencilState::FUNCTION_ALWAYS);

    rw::ResourceDescriptor dsResDesc = renderengine::DepthStencilState::GetResourceDescriptor(dsParams);
    rw::Resource dsResource = m_allocator->Allocate(dsResDesc);
    m_quadDepthStencilState = renderengine::DepthStencilState::Initialize(dsResource, dsParams);

    renderengine::RasterizerState::Parameters rasParams;
    rasParams.SetCullMode(renderengine::RasterizerState::CULLMODE_NONE);

    rw::ResourceDescriptor rasResDesc = renderengine::RasterizerState::GetResourceDescriptor(rasParams);
    rw::Resource rasResource = m_allocator->Allocate(rasResDesc);
    m_quadRasterizerState = renderengine::RasterizerState::Initialize(rasResource, rasParams);

    m_quadVertexProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_VERTEX, (void *)quad_shiftuv_VS, sizeof(quad_shiftuv_VS), m_allocator);
    m_quadVertexProgram->GetVariableHandleByName("uvOffset", m_uvOffsetHandle);

    m_quadTransformVertexProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_VERTEX, (void *)quad_transform_VS, sizeof(quad_transform_VS), m_allocator);
    m_quadTransformVertexProgram->GetVariableHandleByName("posScale", m_QuadTransform_PosScale_Handle);
    m_quadTransformVertexProgram->GetVariableHandleByName("posTrans", m_QuadTransform_PosTrans_Handle);
    m_quadTransformVertexProgram->GetVariableHandleByName("uvTrans", m_QuadTransform_UVTrans_Handle);
    m_quadTransformVertexProgram->GetVariableHandleByName("uvScale", m_QuadTransform_UVScale_Handle);

    m_9tapPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap9_PS, sizeof(tap9_PS), m_allocator);
    m_9tapPixelProgram->GetVariableHandleByName("sampleOffsets4x4_1", m_blur9SamplesHandle[0]);
    m_9tapPixelProgram->GetVariableHandleByName("sampleOffsets4x4_2", m_blur9SamplesHandle[1]);
    m_9tapPixelProgram->GetVariableHandleByName("sampleOffsets4_1", m_blur9SamplesHandle[2]);

    m_9tap_combined3PixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap9_combined3_PS, sizeof(tap9_combined3_PS), m_allocator);
    m_9tap_combined3PixelProgram->GetVariableHandleByName("sampleOffsets4x4_1", m_blur9_combined3SamplesHandle[0]);
    m_9tap_combined3PixelProgram->GetVariableHandleByName("sampleOffsets4x4_2", m_blur9_combined3SamplesHandle[1]);
    m_9tap_combined3PixelProgram->GetVariableHandleByName("sampleOffsets4_1", m_blur9_combined3SamplesHandle[2]);
    m_9tap_combined3PixelProgram->GetVariableHandleByName("g_BloomMultiply", m_blur9_combined3_multiply);

    m_9tapdofPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap9dof_PS, sizeof(tap9dof_PS), m_allocator);
    m_9tapdofPixelProgram->GetVariableHandleByName("sampleOffsets4x4_1", m_blur9dofSamplesHandle[0]);
    m_9tapdofPixelProgram->GetVariableHandleByName("sampleOffsets4x4_2", m_blur9dofSamplesHandle[1]);
    m_9tapdofPixelProgram->GetVariableHandleByName("sampleOffsets4_1", m_blur9dofSamplesHandle[2]);
    m_9tapdofPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row1", m_blur9dof_MotionMatrix_row1);
    m_9tapdofPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row2", m_blur9dof_MotionMatrix_row2);
    m_9tapdofPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row3", m_blur9dof_MotionMatrix_row3);
    m_9tapdofPixelProgram->GetVariableHandleByName("g_MotionBlur_Intensity", m_blur9dof_Motion_Intensity);
    m_9tapdofPixelProgram->GetVariableHandleByName("g_DOFCameraInfoX", m_blur9dof_CamInfoX);
    m_9tapdofPixelProgram->GetVariableHandleByName("g_DOFCameraInfoY", m_blur9dof_CamInfoY);

    m_9tapdofmotionblurPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap9dofmotionblur_PS, sizeof(tap9dofmotionblur_PS), m_allocator);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("sampleOffsets4x4_1", m_blur9dofmotionblurSamplesHandle[0]);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("sampleOffsets4x4_2", m_blur9dofmotionblurSamplesHandle[1]);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("sampleOffsets4_1", m_blur9dofmotionblurSamplesHandle[2]);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row1", m_blur9dofmotionblur_MotionMatrix_row1);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row2", m_blur9dofmotionblur_MotionMatrix_row2);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row3", m_blur9dofmotionblur_MotionMatrix_row3);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlur_Intensity", m_blur9dofmotionblur_Motion_Intensity);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("g_DOFCameraInfoX", m_blur9dofmotionblur_CamInfoX);
    m_9tapdofmotionblurPixelProgram->GetVariableHandleByName("g_DOFCameraInfoY", m_blur9dofmotionblur_CamInfoY);

    m_9tapmotionblurPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap9motionblur_PS, sizeof(tap9motionblur_PS), m_allocator);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("sampleOffsets4x4_1", m_blur9motionblurSamplesHandle[0]);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("sampleOffsets4x4_2", m_blur9motionblurSamplesHandle[1]);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("sampleOffsets4_1", m_blur9motionblurSamplesHandle[2]);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row1", m_blur9motionblur_MotionMatrix_row1);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row2", m_blur9motionblur_MotionMatrix_row2);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlurMatrix_row3", m_blur9motionblur_MotionMatrix_row3);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("g_MotionBlur_Intensity", m_blur9motionblur_Motion_Intensity);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("g_DOFCameraInfoX", m_blur9motionblur_CamInfoX);
    m_9tapmotionblurPixelProgram->GetVariableHandleByName("g_DOFCameraInfoY", m_blur9motionblur_CamInfoY);

    m_16tapPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap16_PS, sizeof(tap16_PS), m_allocator);
    m_16tapPixelProgram->GetVariableHandleByName("sampleOffsets_1", m_blur16SamplesHandle[0]);
    m_16tapPixelProgram->GetVariableHandleByName("sampleOffsets_2", m_blur16SamplesHandle[1]);
    m_16tapPixelProgram->GetVariableHandleByName("sampleOffsets_3", m_blur16SamplesHandle[2]);
    m_16tapPixelProgram->GetVariableHandleByName("sampleOffsets_4", m_blur16SamplesHandle[3]);

    m_4tapPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap4_PS, sizeof(tap4_PS), m_allocator);
    m_4tapPixelProgram->GetVariableHandleByName("sampleOffsets", m_blur4SamplesHandle);

    m_4tapthresholdPixelProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)tap4_minusthreshold_PS, sizeof(tap4_minusthreshold_PS), m_allocator);
    m_4tapthresholdPixelProgram->GetVariableHandleByName("sampleOffsets", m_blur4SamplesthresholdsHandle);

    m_textureProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)basictex_PS, sizeof(basictex_PS), NULL);
    m_showalphaProgram = CreateProgram(renderengine::ProgramBuffer::TYPE_PIXEL, (void *)showalpha_tex_PS, sizeof(showalpha_tex_PS), NULL);

    rw::ResourceDescriptor vpsResDesc;
    renderengine::VertexProgramState::Parameters vpsParams;

    vpsParams.SetVertexDescriptor(m_quadVertexDescriptor);
    vpsParams.SetVertexProgram(m_quadVertexProgram);
    vpsResDesc = renderengine::VertexProgramState::GetResourceDescriptor(vpsParams);
    m_quadVertexProgramState = renderengine::VertexProgramState::Initialize(m_allocator->Allocate(vpsResDesc), vpsParams);

    vpsParams.SetVertexDescriptor(m_quadVertexDescriptor);
    vpsParams.SetVertexProgram(m_quadTransformVertexProgram);
    vpsResDesc = renderengine::VertexProgramState::GetResourceDescriptor(vpsParams);
    m_quadTransformVertexProgramState = renderengine::VertexProgramState::Initialize(m_allocator->Allocate(vpsResDesc), vpsParams);

    CreateStates();

    // One render target debugger serves every render target.
    if (RenderTarget::GetDebugger() == NULL)
    {
        rw::ResourceDescriptor resDesc;
        resDesc = RenderTargetDebugger::GetResourceDescriptor();
        RenderTarget::SetDebugger(RenderTargetDebugger::Initialize(m_allocator->Allocate(resDesc)));
    }
}

/**
  \brief Creates the opaque blend state (default parameters, blending off).
*/
// 0x82F16A70
void PfxHelper::CreateStates()
{
    rw::ResourceDescriptor resDesc;     // unused (the binary still constructs it)

    renderengine::BlendState::Parameters blendStateOpaqueParams;
    blendStateOpaqueParams.SetBlendEnable(false);

    rw::ResourceDescriptor blendStateOpaqueResDesc = renderengine::BlendState::GetResourceDescriptor(blendStateOpaqueParams);
    rw::Resource blendStateOpaqueResource = m_allocator->Allocate(blendStateOpaqueResDesc, __FUNCTION__);
    m_opaqueBlendState = renderengine::BlendState::Initialize(blendStateOpaqueResource, blendStateOpaqueParams);
#line 347
    rwASSERTM(m_opaqueBlendState != 0, ("Could not initialize BlendState."));
}

/**
  \brief Frees the opaque blend state.
*/
// 0x82F07EB0
void PfxHelper::DestroyStates()
{
    SafeRelease(m_opaqueBlendState);
}

/**
  \brief Frees everything the constructor created (the 9 tap DOF motion blur and motion blur programs
         are not freed) and stops being the helper instance.
*/
// 0x82F07EC0
void PfxHelper::Release()
{
    DestroyStates();

    SafeRelease(m_quadVertexDescriptor);
    SafeRelease(m_quadVertexBuffer);
    SafeRelease(m_quadVertexProgramState);
    SafeRelease(m_quadTransformVertexProgramState);
    SafeRelease(m_quadDepthStencilState);
    SafeRelease(m_quadRasterizerState);
    SafeRelease(m_quadVertexProgram);
    SafeRelease(m_quadTransformVertexProgram);
    SafeRelease(m_4tapPixelProgram);
    SafeRelease(m_16tapPixelProgram);
    SafeRelease(m_9tapPixelProgram);
    SafeRelease(m_9tap_combined3PixelProgram);
    SafeRelease(m_9tapdofPixelProgram);
    SafeRelease(m_textureProgram);
    SafeRelease(m_showalphaProgram);

    m_allocator = NULL;
    PfxHelper::m_instance = NULL;
}

/**
  \brief The allocator the helper creates its objects with.
*/
// 0x82EE2988
rw::IResourceAllocator *PfxHelper::GetAllocator()
{
    return m_allocator;
}

// The cosine and sine of a blur direction, the cosine snapped to 0 near 0 and the sine to 1 when its size
// is near 1 (also for a sine near -1). The angle is splatted with lvlx/vspltw as XMVectorReplicate does,
// but without its XMASSERT, which the binary does not have although render_lib was built with _DEBUG.
#define PFX_BLUR_DIRECTION(angle, cosAngle, sinAngle)                                   \
    float cosAngle = XMVectorCos(__vspltw(__lvlx(&angle, 0), 0)).x;                     \
    float sinAngle = XMVectorSin(__vspltw(__lvlx(&angle, 0), 0)).x;                     \
    if (fabsf(cosAngle) < 0.001f)                                                       \
    {                                                                                   \
        cosAngle = 0.0f;                                                                \
    }                                                                                   \
    if (fabsf(sinAngle) > 0.999f)                                                       \
    {                                                                                   \
        sinAngle = 1.0f;                                                                \
    }

/**
  \brief Fills the 9 tap directional blur: 9 equally weighted samples (1/9) spread over radius texels
         along the angle, centred on the pixel.
  \param blurWeights  Receives 9 (x offset, y offset, weight, 1) vectors.
  \param width        Width of the source in texels.
  \param height       Height of the source in texels.
  \param angle        Direction of the blur.
  \param radius       Half the length of the blur in texels.
*/
// 0x82EF4190
void PfxHelper::InitWeights_DirBlur9(float blurWeights[], int width, int height, float angle, float radius)
{
    const float invWidth = 1.0f / (float)width;
    const float invHeight = 1.0f / (float)height;
    PFX_BLUR_DIRECTION(angle, cosAngle, sinAngle)

    // Samples at (i - 4) * 2/9 of the radius (written out: the binary has the products as constants).
#define PFX_DIRBLUR9_TAP(i, position)                                                   \
    blurWeights[(i) * 4 + 0] = radius * (position) * cosAngle * invWidth;              \
    blurWeights[(i) * 4 + 1] = radius * (position) * sinAngle * invHeight;             \
    blurWeights[(i) * 4 + 2] = 1.0f / 9.0f;                                             \
    blurWeights[(i) * 4 + 3] = 1.0f;

    PFX_DIRBLUR9_TAP(0, -8.0f / 9.0f)
    PFX_DIRBLUR9_TAP(1, -6.0f / 9.0f)
    PFX_DIRBLUR9_TAP(2, -4.0f / 9.0f)
    PFX_DIRBLUR9_TAP(3, -2.0f / 9.0f)
    PFX_DIRBLUR9_TAP(4, 0.0f)
    PFX_DIRBLUR9_TAP(5, 2.0f / 9.0f)
    PFX_DIRBLUR9_TAP(6, 4.0f / 9.0f)
    PFX_DIRBLUR9_TAP(7, 6.0f / 9.0f)
    PFX_DIRBLUR9_TAP(8, 8.0f / 9.0f)

#undef PFX_DIRBLUR9_TAP
}

/**
  \brief Normal distribution density at (x, y).
  \param x    Distance along x.
  \param y    Distance along y.
  \param rho  Standard deviation.
  \return     exp(-(x^2 + y^2) / (2 rho^2)) / (sqrt(2 pi) rho).
*/
// 0x82EE2998
float GaussianDistribution(float x, float y, float rho)
{
    return expf(-(x * x + y * y) / (rho * rho * 2.0f)) * (1.0f / (sqrtf(2.0f * 3.14159265f) * rho));
}

/**
  \brief Fills a 9 tap gaussian bloom along a direction: the centre texel and 4 samples on each side,
         each placed between two texels (bilinear filtering adds both with their gaussian weights).
  \param dwD3DTexSize      Size of the source along the blur, in texels.
  \param blurWeightOffset  Receives 9 (x offset, y offset, weight, w) vectors: centre, then the 4
                           positive side samples, then the 4 mirrored ones (w 0).
  \param fDeviation        Standard deviation in texels.
  \param fMultiplier       Scale of the weights.
  \param angle             Direction of the blur.
*/
// 0x82EF44A8
void GetSampleOffsets_Bloom(int dwD3DTexSize, rw::math::fpu::Vector4Template<float> *blurWeightOffset, float fDeviation, float fMultiplier, float angle)
{
    const float tu = 1.0f / (float)dwD3DTexSize;
    PFX_BLUR_DIRECTION(angle, cosAngle, sinAngle)

    // The centre texel.
    blurWeightOffset[0].x = 0.0f;
    blurWeightOffset[0].y = 0.0f;
    blurWeightOffset[0].z = GaussianDistribution(0.0f, 0.0f, fDeviation) * fMultiplier;
    blurWeightOffset[0].w = 1.0f;

    // Texels 2i-1 and 2i in one bilinear sample, placed at their weighted average.
    for (int i = 1; i < 5; ++i)
    {
        const float weight1 = GaussianDistribution((float)(i * 2 - 1), 0.0f, fDeviation) * fMultiplier;
        const float weight2 = GaussianDistribution((float)(i * 2), 0.0f, fDeviation) * fMultiplier;
        const float weight = weight2 + weight1;
        const float offset = ((float)i * 2.0f - weight1 / weight) * tu;

        blurWeightOffset[i].x = offset * cosAngle;
        blurWeightOffset[i].y = offset * sinAngle;
        blurWeightOffset[i].z = weight;
        blurWeightOffset[i].w = 1.0f;
    }

    // The other side (w 0).
#define PFX_BLOOM_MIRROR(i)                                                             \
    blurWeightOffset[(i) + 4].x = -blurWeightOffset[i].x;                               \
    blurWeightOffset[(i) + 4].y = -blurWeightOffset[i].y;                               \
    blurWeightOffset[(i) + 4].z = blurWeightOffset[i].z;                                \
    blurWeightOffset[(i) + 4].w = 0.0f;

    PFX_BLOOM_MIRROR(1)
    PFX_BLOOM_MIRROR(2)
    PFX_BLOOM_MIRROR(3)
    PFX_BLOOM_MIRROR(4)

#undef PFX_BLOOM_MIRROR
}

/**
  \brief Fills the 9 tap directional blur with quadratic weights: 9 samples over radius texels along
         the angle, weighted 1 - (d / radius)^2 (scaled by 1 / radius, plus 0.05), normalised to a sum
         of weightFactor.
  \param blurWeights   Receives 9 (x offset, y offset, weight, x offset in uv) vectors.
  \param width         Width of the source in texels.
  \param height        Height of the source in texels.
  \param angle         Direction of the blur.
  \param radius        Half the length of the blur in texels.
  \param weightFactor  Sum of the weights.
*/
// 0x82EF47B8
void PfxHelper::InitWeights_DirBlur9Quadratic(float blurWeights[], int width, int height, float angle, float radius, float weightFactor)
{
    const float invWidth = 1.0f / (float)width;
    const float invHeight = 1.0f / (float)height;
    PFX_BLUR_DIRECTION(angle, cosAngle, sinAngle)

    float totalWeight = 0.0f;
    float *weights = blurWeights;
    for (int i = 0; i < 9; ++i)
    {
        const float offset = ((float)i - 4.0f) * radius * (2.0f / 9.0f);
        const float distance = (1.0f / radius) * offset;
        const float weight = (1.0f - distance * distance) * (1.0f / radius) + 0.05f;

        *weights++ = offset * cosAngle * invWidth;
        *weights++ = offset * sinAngle * invHeight;
        *weights++ = weight;
        *weights++ = offset * invWidth;
        totalWeight += weight;
    }

    for (int i = 0; i < 9; ++i)
    {
        blurWeights[i * 4 + 2] = (1.0f / totalWeight) * blurWeights[i * 4 + 2] * weightFactor;
    }
}

/**
  \brief Fills the 16 tap directional blur with quadratic weights (as InitWeights_DirBlur9Quadratic,
         16 samples spaced radius / 8).
  \param blurWeights   Receives 16 (x offset, y offset, weight, 1) vectors.
  \param width         Width of the source in texels.
  \param height        Height of the source in texels.
  \param angle         Direction of the blur.
  \param radius        Length of the blur in texels.
  \param weightFactor  Sum of the weights.
*/
// 0x82EF4A58
void PfxHelper::InitWeights_DirBlur16(float blurWeights[], int width, int height, float angle, float radius, float weightFactor)
{
    const float invWidth = 1.0f / (float)width;
    const float invHeight = 1.0f / (float)height;
    PFX_BLUR_DIRECTION(angle, cosAngle, sinAngle)

    float totalWeight = 0.0f;
    float *weights = blurWeights;
    for (int i = 0; i < 16; ++i)
    {
        const float offset = ((float)i - 8.0f) * radius * 0.125f;
        const float distance = (1.0f / radius) * offset;
        const float weight = (1.0f - distance * distance) * (1.0f / radius) + 0.05f;

        *weights++ = offset * cosAngle * invWidth;
        *weights++ = offset * sinAngle * invHeight;
        *weights++ = weight;
        *weights++ = 1.0f;
        totalWeight += weight;
    }

    for (int i = 0; i < 16; ++i)
    {
        blurWeights[i * 4 + 2] = (1.0f / totalWeight) * weightFactor * blurWeights[i * 4 + 2];
    }
}

#undef PFX_BLUR_DIRECTION

/**
  \brief Fills the 4 tap down-sample: 4 bilinear samples, each between 2x2 texels, weighted 1/4.
  \param blurWeights  Receives 4 (x offset, y offset, 0.25, 1) vectors.
  \param width        Width of the source in texels.
  \param height       Height of the source in texels.
*/
// 0x82EE2A28
void PfxHelper::InitWeights_Blur16WithBilinear(float blurWeights[], int width, int height)
{
    const float invWidth = 1.0f / (float)width;
    const float invHeight = 1.0f / (float)height;

    int index = 0;
    for (int y = 0; y < 4; y += 2)
    {
        for (int x = 0; x < 4; x += 2)
        {
            blurWeights[index++] = (float)(x - 1) * invWidth;
            blurWeights[index++] = (float)(y - 1) * invHeight;
            blurWeights[index++] = 0.25f;
            blurWeights[index++] = 1.0f;
        }
    }
}

/**
  \brief Fills the 16 tap down-sample: the 4x4 texels around the pixel, equally weighted (the w
         components are left as they are).
  \param blurWeights  Receives 16 (x offset, y offset, 1/16) vectors.
  \param width        Width of the source in texels.
  \param height       Height of the source in texels.
*/
// 0x82EE2B38
void PfxHelper::InitWeights_Blur16(float blurWeights[], int width, int height)
{
    float totalWeight = 0.0f;

    float *weights = blurWeights;
    for (int y = 0; y < 4; ++y)
    {
        // A row of 4 texels at x offsets -1.5 .. 1.5 (written out: the binary has the products of
        // the offsets as constants).
        const float offsetY = ((float)(y - 2) + 0.5f) * (1.0f / (float)height);
        weights[0] = (1.0f / (float)width) * -1.5f;
        weights[1] = offsetY;
        weights[2] = 1.0f / 16.0f;
        weights[4] = (1.0f / (float)width) * -0.5f;
        weights[5] = offsetY;
        weights[6] = 1.0f / 16.0f;
        weights[8] = (1.0f / (float)width) * 0.5f;
        weights[9] = offsetY;
        weights[10] = 1.0f / 16.0f;
        weights[12] = (1.0f / (float)width) * 1.5f;
        weights[13] = offsetY;
        weights[14] = 1.0f / 16.0f;
        totalWeight += 1.0f / 16.0f;
        totalWeight += 1.0f / 16.0f;
        totalWeight += 1.0f / 16.0f;
        totalWeight += 1.0f / 16.0f;
        weights += 16;
    }

    for (int i = 0; i < 16; ++i)
    {
        blurWeights[i * 4 + 2] = (1.0f / totalWeight) * blurWeights[i * 4 + 2];
    }
}

/**
  \brief 9 tap gaussian blur of srcRT1 into destRenderTarget (horizontal unless angle is set), the
         combined3 program also adding srcRT2 scaled by bloomMultiply.
  \param destRenderTarget  Target to render into.
  \param srcRT1            Blurred source (sampler 0).
  \param srcRT2            Second source (sampler 1).
  \param bloomMultiply     Scale of the second source.
  \param angle             Direction of the blur; about 0 blurs along the width.
  \param radius            Unused.
  \param weightFactor      Unused.
*/
// 0x82F25060
void PfxHelper::Blur9_combined3(RenderTarget *destRenderTarget, RenderTarget *srcRT1, RenderTarget *srcRT2, rw::math::vpu::Vector4 *bloomMultiply, float angle, float /*radius*/, float /*weightFactor*/)
{
    destRenderTarget->Begin();

    if (fabsf(angle) < 0.001f)
    {
        GetSampleOffsets_Bloom(srcRT1->GetWidth(), reinterpret_cast<rw::math::fpu::Vector4Template<float> *>(g_blur9SampleOffsets), 3.0f, 1.0f, 0.0f);
    }
    else
    {
        GetSampleOffsets_Bloom(srcRT1->GetHeight(), reinterpret_cast<rw::math::fpu::Vector4Template<float> *>(g_blur9SampleOffsets), 3.0f, 1.0f, angle);
    }

    renderengine::Device::SetPixelProgram(m_9tap_combined3PixelProgram);
    renderengine::Device::SetState(srcRT1->GetSamplerState(0), 0);
    renderengine::Device::SetResource(srcRT1->GetTexture(0), 0);
    renderengine::Device::SetState(srcRT2->GetSamplerState(0), 1);
    renderengine::Device::SetResource(srcRT2->GetTexture(0), 1);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_blur9_combined3SamplesHandle[0], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[0]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9_combined3SamplesHandle[1], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[16]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9_combined3SamplesHandle[2], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[32]), 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9_combined3_multiply, it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(bloomMultiply), 1);
    renderengine::Device::EndShaderStates(it);

    rw::math::vpu::Vector4 uvOffset = destRenderTarget->GetHalfPixelOffset();
    RenderQuad(&uvOffset);

    destRenderTarget->End(true, true, NULL);
}

/**
  \brief 9 tap gaussian blur of sourceRenderTarget into destRenderTarget (horizontal unless angle is
         set).
  \param destRenderTarget    Target to render into.
  \param sourceRenderTarget  Blurred source.
  \param angle               Direction of the blur; about 0 blurs along the width.
  \param radius              Unused.
  \param weightFactor        Unused.
*/
// 0x82F25310
void PfxHelper::Blur9(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, float angle, float /*radius*/, float /*weightFactor*/)
{
    destRenderTarget->Begin();

    if (fabsf(angle) < 0.001f)
    {
        GetSampleOffsets_Bloom(sourceRenderTarget->GetWidth(), reinterpret_cast<rw::math::fpu::Vector4Template<float> *>(g_blur9SampleOffsets), 3.0f, 1.0f, 0.0f);
    }
    else
    {
        GetSampleOffsets_Bloom(sourceRenderTarget->GetHeight(), reinterpret_cast<rw::math::fpu::Vector4Template<float> *>(g_blur9SampleOffsets), 3.0f, 1.0f, angle);
    }

    renderengine::Device::SetPixelProgram(m_9tapPixelProgram);
    renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);
    renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_blur9SamplesHandle[0], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[0]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9SamplesHandle[1], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[16]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9SamplesHandle[2], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[32]), 1);
    renderengine::Device::EndShaderStates(it);

    rw::math::vpu::Vector4 uvOffset = destRenderTarget->GetHalfPixelOffset();
    RenderQuad(&uvOffset);

    destRenderTarget->End(true, true, NULL);
}

/**
  \brief 9 tap quadratic directional blur with the depth of field program (the motion blur and
         camera parameters are not uploaded).
  \param destRenderTarget       Target to render into.
  \param sourceRenderTarget     Blurred source.
  \param motionBlurMatrix_row1  Unused.
  \param motionBlurMatrix_row2  Unused.
  \param motionBlurMatrix_row3  Unused.
  \param motionBlurIntensity    Unused.
  \param CamInfoX               Unused.
  \param CamInfoY               Unused.
  \param angle                  Direction of the blur.
  \param radius                 Half the length of the blur in texels.
  \param weightFactor           Sum of the weights.
  \param maxCoC                 Unused.
*/
// 0x82F25568
void PfxHelper::Blur9DOF(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, rw::math::vpu::Vector4 & /*motionBlurMatrix_row1*/, rw::math::vpu::Vector4 & /*motionBlurMatrix_row2*/, rw::math::vpu::Vector4 & /*motionBlurMatrix_row3*/, rw::math::vpu::Vector4 & /*motionBlurIntensity*/, rw::math::vpu::Vector4 /*CamInfoX*/, rw::math::vpu::Vector4 /*CamInfoY*/, float angle, float radius, float weightFactor, float /*maxCoC*/)
{
    destRenderTarget->Begin();

    InitWeights_DirBlur9Quadratic(g_blur9SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight(), angle, radius, weightFactor);

    renderengine::Device::SetPixelProgram(m_9tapdofPixelProgram);
    renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);
    renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_blur9dofSamplesHandle[0], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[0]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofSamplesHandle[1], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[16]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofSamplesHandle[2], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[32]), 1);
    renderengine::Device::EndShaderStates(it);

    rw::math::vpu::Vector4 uvOffset = destRenderTarget->GetHalfPixelOffset();
    RenderQuad(&uvOffset);

    destRenderTarget->End(true, true, NULL);
}

/**
  \brief 9 tap quadratic directional blur with the motion blur program and its motion matrix,
         intensity and camera parameters.
  \param destRenderTarget       Target to render into.
  \param sourceRenderTarget     Blurred source.
  \param motionBlurMatrix_row1  Motion matrix row 1.
  \param motionBlurMatrix_row2  Motion matrix row 2.
  \param motionBlurMatrix_row3  Motion matrix row 3.
  \param motionBlurIntensity    Motion blur intensity.
  \param CamInfoX               Depth of field camera parameters (x).
  \param CamInfoY               Depth of field camera parameters (y).
  \param angle                  Direction of the blur.
  \param radius                 Half the length of the blur in texels.
  \param weightFactor           Sum of the weights.
  \param maxCoC                 Unused.
*/
// 0x82F257A8
void PfxHelper::Blur9MotionBlur(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, rw::math::vpu::Vector4 &motionBlurMatrix_row1, rw::math::vpu::Vector4 &motionBlurMatrix_row2, rw::math::vpu::Vector4 &motionBlurMatrix_row3, rw::math::vpu::Vector4 &motionBlurIntensity, rw::math::vpu::Vector4 CamInfoX, rw::math::vpu::Vector4 CamInfoY, float angle, float radius, float weightFactor, float /*maxCoC*/)
{
    destRenderTarget->Begin();

    InitWeights_DirBlur9Quadratic(g_blur9SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight(), angle, radius, weightFactor);

    renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);
    renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);
    renderengine::Device::SetPixelProgram(m_9tapmotionblurPixelProgram);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_blur9motionblurSamplesHandle[0], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[0]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblurSamplesHandle[1], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[16]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblurSamplesHandle[2], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[32]), 1);
    renderengine::Device::EndShaderStates(it);

    renderengine::Device::BeginShaderStates(m_blur9motionblur_MotionMatrix_row1, it);
    it.Write(&motionBlurMatrix_row1, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblur_MotionMatrix_row2, it);
    it.Write(&motionBlurMatrix_row2, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblur_MotionMatrix_row3, it);
    it.Write(&motionBlurMatrix_row3, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblur_CamInfoX, it);
    it.Write(&CamInfoX, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblur_CamInfoY, it);
    it.Write(&CamInfoY, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9motionblur_Motion_Intensity, it);
    it.Write(&motionBlurIntensity, 1);
    renderengine::Device::EndShaderStates(it);

    rw::math::vpu::Vector4 uvOffset = destRenderTarget->GetHalfPixelOffset();
    RenderQuad(&uvOffset);

    destRenderTarget->End(true, true, NULL);
}

/**
  \brief 9 tap quadratic directional blur with the depth of field motion blur program and its motion
         matrix, intensity and camera parameters. Also copies the weights and offsets of the 9 taps
         into g_blur9Weights and g_blur9Offsets (never uploaded).
  \param destRenderTarget       Target to render into.
  \param sourceRenderTarget     Blurred source.
  \param motionBlurMatrix_row1  Motion matrix row 1.
  \param motionBlurMatrix_row2  Motion matrix row 2.
  \param motionBlurMatrix_row3  Motion matrix row 3.
  \param motionBlurIntensity    Motion blur intensity.
  \param CamInfoX               Depth of field camera parameters (x).
  \param CamInfoY               Depth of field camera parameters (y).
  \param angle                  Direction of the blur.
  \param radius                 Half the length of the blur in texels.
  \param weightFactor           Sum of the weights.
  \param maxCoC                 Unused.
*/
// 0x82F25B10
void PfxHelper::Blur9DOFMotionBlur(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, rw::math::vpu::Vector4 &motionBlurMatrix_row1, rw::math::vpu::Vector4 &motionBlurMatrix_row2, rw::math::vpu::Vector4 &motionBlurMatrix_row3, rw::math::vpu::Vector4 &motionBlurIntensity, rw::math::vpu::Vector4 CamInfoX, rw::math::vpu::Vector4 CamInfoY, float angle, float radius, float weightFactor, float /*maxCoC*/)
{
    destRenderTarget->Begin();

    InitWeights_DirBlur9Quadratic(g_blur9SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight(), angle, radius, weightFactor);
    for (int i = 0; i < 9; ++i)
    {
        g_blur9Weights[i] = g_blur9SampleOffsets[i * 4 + 2];
        g_blur9Offsets[i] = g_blur9SampleOffsets[i * 4 + 3];
    }

    renderengine::Device::SetPixelProgram(m_9tapdofmotionblurPixelProgram);
    renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);
    renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblurSamplesHandle[0], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[0]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblurSamplesHandle[1], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[16]), 4);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblurSamplesHandle[2], it);
    it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur9SampleOffsets[32]), 1);
    renderengine::Device::EndShaderStates(it);

    renderengine::Device::BeginShaderStates(m_blur9dofmotionblur_MotionMatrix_row1, it);
    it.Write(&motionBlurMatrix_row1, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblur_MotionMatrix_row2, it);
    it.Write(&motionBlurMatrix_row2, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblur_MotionMatrix_row3, it);
    it.Write(&motionBlurMatrix_row3, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblur_CamInfoX, it);
    it.Write(&CamInfoX, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblur_CamInfoY, it);
    it.Write(&CamInfoY, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_blur9dofmotionblur_Motion_Intensity, it);
    it.Write(&motionBlurIntensity, 1);
    renderengine::Device::EndShaderStates(it);

    rw::math::vpu::Vector4 uvOffset = destRenderTarget->GetHalfPixelOffset();
    RenderQuad(&uvOffset);

    destRenderTarget->End(true, true, NULL);
}

/**
  \brief 16 tap quadratic directional blur; uploads only the sample constants the program uses.
  \param destRenderTarget    Target to render into.
  \param sourceRenderTarget  Blurred source.
  \param angle               Direction of the blur.
  \param radius              Length of the blur in texels.
  \param weightFactor        Sum of the weights.
*/
// 0x82F26048
void PfxHelper::Blur16(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, float angle, float radius, float weightFactor)
{
    destRenderTarget->Begin();

    InitWeights_DirBlur16(g_blur16SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight(), angle, radius, weightFactor);

    renderengine::Device::SetPixelProgram(m_16tapPixelProgram);
    renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);
    renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);

    renderengine::FloatShaderStateIterator it;
    if (m_blur16SamplesHandle[0].m_numConstants != 0)
    {
        renderengine::Device::BeginShaderStates(m_blur16SamplesHandle[0], it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur16SampleOffsets[0]), 4);
        renderengine::Device::EndShaderStates(it);
    }
    if (m_blur16SamplesHandle[1].m_numConstants != 0)
    {
        renderengine::Device::BeginShaderStates(m_blur16SamplesHandle[1], it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur16SampleOffsets[16]), 4);
        renderengine::Device::EndShaderStates(it);
    }
    if (m_blur16SamplesHandle[2].m_numConstants != 0)
    {
        renderengine::Device::BeginShaderStates(m_blur16SamplesHandle[2], it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur16SampleOffsets[32]), 4);
        renderengine::Device::EndShaderStates(it);
    }
    if (m_blur16SamplesHandle[3].m_numConstants != 0)
    {
        renderengine::Device::BeginShaderStates(m_blur16SamplesHandle[3], it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(&g_blur16SampleOffsets[48]), 4);
        renderengine::Device::EndShaderStates(it);
    }

    rw::math::vpu::Vector4 uvOffset = destRenderTarget->GetHalfPixelOffset();
    RenderQuad(&uvOffset);

    destRenderTarget->End(true, true, NULL);
}

/**
  \brief Down-samples sourceRenderTarget into destRenderTarget with a 16 tap or a 4 tap bilinear
         filter (the 4 tap one with depth test and blending off, or minus the bloom threshold).
  \param destRenderTarget    Target to render into.
  \param sourceRenderTarget  Source.
  \param method              The filter.
  \param bBeginEndRT         Whether to Begin and End (with resolve) the destination here.
*/
// 0x82F262F0
void PfxHelper::DownSample(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, PfxHelper::Method method, bool bBeginEndRT)
{
    if (bBeginEndRT)
    {
        destRenderTarget->Begin();
    }

    renderengine::FloatShaderStateIterator it;
    if (method == METHOD_16TAP)
    {
        InitWeights_Blur16(g_blur16SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight());
        renderengine::Device::SetPixelProgram(m_16tapPixelProgram);
        renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);
        renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);
        renderengine::Device::BeginShaderStates(m_blur16SamplesHandle[0], it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(g_blur16SampleOffsets), 16);
        renderengine::Device::EndShaderStates(it);
        RenderQuad(NULL);
    }
    else if (method == METHOD_16TAP_WITH_BILINEAR)
    {
        InitWeights_Blur16WithBilinear(g_blur4SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight());
        renderengine::Device::SetPixelProgram(m_4tapPixelProgram);
        renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);
        renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);
        renderengine::Device::BeginShaderStates(m_blur4SamplesHandle, it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(g_blur4SampleOffsets), 4);
        renderengine::Device::EndShaderStates(it);

        AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
        RenderQuad(NULL);
    }
    else if (method == METHOD_16TAP_WITH_BILINEAR_THRESHOLD)
    {
        InitWeights_Blur16WithBilinear(g_blur4SampleOffsets, sourceRenderTarget->GetWidth(), sourceRenderTarget->GetHeight());
        renderengine::Device::SetPixelProgram(m_4tapthresholdPixelProgram);
        renderengine::Device::SetResource(sourceRenderTarget->GetTexture(0), 0);
        renderengine::Device::SetState(sourceRenderTarget->GetSamplerState(0), 0);
        renderengine::Device::BeginShaderStates(m_blur4SamplesthresholdsHandle, it);
        it.Write(reinterpret_cast<const rw::math::fpu::Vector4Template<float> *>(g_blur4SampleOffsets), 4);
        renderengine::Device::EndShaderStates(it);
        RenderQuad(NULL);
    }
    else
    {
#line 1099
        rwASSERTM(0, ("method %d is not supported", method));
    }

    if (bBeginEndRT)
    {
        destRenderTarget->End(true, true, NULL);
    }
}

/**
  \brief Draws the screen quad with the quad states and the uv shifting vertex program; the pixel
         program and its inputs are the caller's.
  \param uvOffset  Offset added to the texture coordinates, or NULL for none.
*/
// 0x82F16BF0
void PfxHelper::RenderQuad(const rw::math::vpu::Vector4 *uvOffset)
{
    renderengine::Device::SetState(m_quadDepthStencilState);
    renderengine::Device::SetState(m_quadRasterizerState);
    renderengine::Device::SetResource(m_quadVertexBuffer, 0, 0);
    renderengine::Device::SetState(m_quadVertexProgramState);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_uvOffsetHandle, it);
    if (uvOffset != NULL)
    {
        it.Write(uvOffset, 1);
    }
    else
    {
        rw::math::fpu::Vector4Template<float> vZero(0.0f, 0.0f, 0.0f, 0.0f);
        it.Write(&vZero, 1);
    }
    renderengine::Device::EndShaderStates(it);

    renderengine::DrawParameters quadDraw;
    quadDraw.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLESTRIPS);
    quadDraw.SetStartVertex(0);
    quadDraw.SetVertexCount(4);
#if defined(SK8_PC)
    // The quad covers the whole viewport (positions -1..1): with a state that writes every pixel, re_pc's resolve
    // swap knows the target's previous contents are not needed (docs/perf_profile.md round 5).
    re_pc::HintFullTargetQuad();
#endif
    renderengine::Device::Draw(quadDraw);
}

/**
  \brief Draws the screen quad scaled and moved, with the texture copy program (NORMAL), the alpha
         display program (SHOWALPHA) or the caller's pixel program (NOOVERIDE_PS).
  \param posScale      Scale of the quad.
  \param posTransform  Offset of the quad.
  \param uvTrans       Offset of the texture coordinates, or NULL for none.
  \param blitype       Pixel program choice.
*/
// 0x82F16CF0
void PfxHelper::RenderQuad_Transform(const rw::math::vpu::Vector4 *posScale, const rw::math::vpu::Vector4 *posTransform, const rw::math::vpu::Vector4 *uvTrans, PfxHelper::eBlitType blitype)
{
    renderengine::Device::SetState(m_quadDepthStencilState);
    renderengine::Device::SetState(m_quadRasterizerState);
    renderengine::Device::SetResource(m_quadVertexBuffer, 0, 0);

    if (blitype == NORMAL)
    {
        renderengine::Device::SetPixelProgram(m_textureProgram);
    }
    else if (blitype == SHOWALPHA)
    {
        renderengine::Device::SetPixelProgram(m_showalphaProgram);
    }

    renderengine::Device::SetState(m_quadTransformVertexProgramState);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_QuadTransform_PosScale_Handle, it);
    it.Write(posScale, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_QuadTransform_PosTrans_Handle, it);
    it.Write(posTransform, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_QuadTransform_UVScale_Handle, it);
    rw::math::fpu::Vector4Template<float> vOnes(1.0f, 1.0f, 1.0f, 1.0f);
    it.Write(&vOnes, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_QuadTransform_UVTrans_Handle, it);
    if (uvTrans != NULL)
    {
        it.Write(uvTrans, 1);
    }
    else
    {
        rw::math::fpu::Vector4Template<float> vZero(0.0f, 0.0f, 0.0f, 0.0f);
        it.Write(&vZero, 1);
    }
    renderengine::Device::EndShaderStates(it);

    renderengine::DrawParameters quadDraw;
    quadDraw.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLESTRIPS);
    quadDraw.SetStartVertex(0);
    quadDraw.SetVertexCount(4);
    renderengine::Device::Draw(quadDraw);
}

/**
  \brief Draws the full screen quad with the texture copy program, its texture coordinates moved and
         scaled.
  \param uvTrans  Offset of the texture coordinates.
  \param uvScale  Scale of the texture coordinates.
*/
// 0x82F16EF0
void PfxHelper::RenderQuad_UVTransform(const rw::math::vpu::Vector4 *uvTrans, const rw::math::vpu::Vector4 *uvScale)
{
    renderengine::Device::SetState(m_quadDepthStencilState);
    renderengine::Device::SetState(m_quadRasterizerState);
    renderengine::Device::SetResource(m_quadVertexBuffer, 0, 0);
    renderengine::Device::SetPixelProgram(m_textureProgram);
    renderengine::Device::SetState(m_quadTransformVertexProgramState);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_QuadTransform_PosScale_Handle, it);
    rw::math::fpu::Vector4Template<float> posScale(1.0f, 1.0f, 1.0f, 1.0f);
    it.Write(&posScale, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_QuadTransform_PosTrans_Handle, it);
    rw::math::fpu::Vector4Template<float> posTrans(0.0f, 0.0f, 0.0f, 0.0f);
    it.Write(&posTrans, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_QuadTransform_UVTrans_Handle, it);
    it.Write(uvTrans, 1);
    renderengine::Device::EndShaderStates(it);
    renderengine::Device::BeginShaderStates(m_QuadTransform_UVScale_Handle, it);
    it.Write(uvScale, 1);
    renderengine::Device::EndShaderStates(it);

    renderengine::DrawParameters quadDraw;
    quadDraw.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLESTRIPS);
    quadDraw.SetStartVertex(0);
    quadDraw.SetVertexCount(4);
    renderengine::Device::Draw(quadDraw);
}

/**
  \brief Draws a texture on the screen quad with the texture copy program.
  \param pTexture       The texture.
  \param pSamplerState  How it is sampled.
  \param uvOffset       Offset added to the texture coordinates, or NULL for none.
*/
// 0x82F17098
void PfxHelper::RenderTexturedQuad(renderengine::Texture *pTexture, renderengine::SamplerState *pSamplerState, const rw::math::vpu::Vector4 *uvOffset)
{
    renderengine::Device::SetResource(pTexture, 0);
    renderengine::Device::SetState(pSamplerState, 0);
    renderengine::Device::SetPixelProgram(m_textureProgram);
    renderengine::Device::SetState(m_quadDepthStencilState);
    renderengine::Device::SetState(m_quadRasterizerState);
    renderengine::Device::SetState(m_quadVertexProgramState);

    renderengine::FloatShaderStateIterator it;
    renderengine::Device::BeginShaderStates(m_uvOffsetHandle, it);
    if (uvOffset != NULL)
    {
        it.Write(uvOffset, 1);
    }
    else
    {
        rw::math::fpu::Vector4Template<float> vZero(0.0f, 0.0f, 0.0f, 0.0f);
        it.Write(&vZero, 1);
    }
    renderengine::Device::EndShaderStates(it);

    renderengine::DrawParameters quadDraw;
    quadDraw.SetPrimitiveType(renderengine::PRIMITIVETYPE_TRIANGLESTRIPS);
    quadDraw.SetStartVertex(0);
    quadDraw.SetVertexCount(4);
    renderengine::Device::Draw(quadDraw);
}

} // namespace postfx
} // namespace renderengine
