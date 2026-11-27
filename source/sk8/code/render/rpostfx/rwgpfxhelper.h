// (c) Electronic Arts. All Rights Reserved.

/// \file
/// renderengine::postfx::PfxHelper: the post effect helper singleton (screen quad drawing, 4/9/16 tap
/// blur and down-sample pixel programs, blur weight tables).

#ifndef RENDER_RPOSTFX_RWGPFXHELPER_H
#define RENDER_RPOSTFX_RWGPFXHELPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/programbuffer.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/vpu/vector4.h"

namespace renderengine {

struct DrawParameters;
class VertexBuffer;
class VertexDescriptor;
namespace postfx {

class RenderTarget;

} // namespace postfx
} // namespace renderengine

namespace rw {

class IResourceAllocator;

} // namespace rw

namespace renderengine {
namespace postfx {

/// Post effect helper singleton: owns the screen quad geometry, vertex programs and the blur,
/// down-sample and copy pixel programs the post effects draw with.
class PfxHelper
{
public:
    /// Down-sample filter.
    enum Method
    {
        METHOD_16TAP = 0,
        METHOD_16TAP_WITH_BILINEAR = 1,
        METHOD_16TAP_WITH_BILINEAR_THRESHOLD = 2,
    };

    /// Pixel program RenderQuad_Transform draws with.
    enum eBlitType
    {
        NORMAL = 0,
        SHOWALPHA = 1,
        NOOVERIDE_PS = 2,
    };

    /// Initialization parameters.
    struct Parameters
    {
        rw::IResourceAllocator *allocator;

        Parameters()
        : allocator(NULL)
        {
        }
    };

protected:
    rw::IResourceAllocator *m_allocator;
    renderengine::VertexDescriptor *m_quadVertexDescriptor;
    renderengine::VertexBuffer *m_quadVertexBuffer;
    renderengine::DrawParameters *m_quadDrawParams;
    renderengine::DepthStencilState *m_quadDepthStencilState;
    renderengine::RasterizerState *m_quadRasterizerState;
    renderengine::ProgramBuffer *m_quadTransformVertexProgram;
    renderengine::VertexProgramState *m_quadTransformVertexProgramState;
    renderengine::ProgramBuffer *m_quadVertexProgram;
    renderengine::ProgramVariableHandle m_uvOffsetHandle;
    renderengine::VertexProgramState *m_quadVertexProgramState;
    renderengine::ProgramVariableHandle m_QuadTransform_PosScale_Handle;
    renderengine::ProgramVariableHandle m_QuadTransform_PosTrans_Handle;
    renderengine::ProgramVariableHandle m_QuadTransform_UVTrans_Handle;
    renderengine::ProgramVariableHandle m_QuadTransform_UVScale_Handle;
    renderengine::ProgramBuffer *m_9tapPixelProgram;
    renderengine::ProgramVariableHandle m_blur9SamplesHandle[3];
    renderengine::ProgramBuffer *m_9tap_combined3PixelProgram;
    renderengine::ProgramVariableHandle m_blur9_combined3SamplesHandle[3];
    renderengine::ProgramVariableHandle m_blur9_combined3_multiply;
    renderengine::ProgramBuffer *m_9tapdofPixelProgram;
    renderengine::ProgramVariableHandle m_blur9dofSamplesHandle[3];
    renderengine::ProgramVariableHandle m_blur9dof_MotionMatrix_row1;
    renderengine::ProgramVariableHandle m_blur9dof_MotionMatrix_row2;
    renderengine::ProgramVariableHandle m_blur9dof_MotionMatrix_row3;
    renderengine::ProgramVariableHandle m_blur9dof_Motion_Intensity;
    renderengine::ProgramVariableHandle m_blur9dof_CamInfoX;
    renderengine::ProgramVariableHandle m_blur9dof_CamInfoY;
    renderengine::ProgramBuffer *m_9tapdofmotionblurPixelProgram;
    renderengine::ProgramVariableHandle m_blur9dofmotionblurSamplesHandle[3];
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_MotionMatrix_row1;
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_MotionMatrix_row2;
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_MotionMatrix_row3;
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_Motion_Intensity;
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_CamInfoX;
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_CamInfoY;
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_WeightsHandle[3];
    renderengine::ProgramVariableHandle m_blur9dofmotionblur_OffsetsHandle[3];
    renderengine::ProgramBuffer *m_9tapmotionblurPixelProgram;
    renderengine::ProgramVariableHandle m_blur9motionblurSamplesHandle[3];
    renderengine::ProgramVariableHandle m_blur9motionblur_MotionMatrix_row1;
    renderengine::ProgramVariableHandle m_blur9motionblur_MotionMatrix_row2;
    renderengine::ProgramVariableHandle m_blur9motionblur_MotionMatrix_row3;
    renderengine::ProgramVariableHandle m_blur9motionblur_Motion_Intensity;
    renderengine::ProgramVariableHandle m_blur9motionblur_CamInfoX;
    renderengine::ProgramVariableHandle m_blur9motionblur_CamInfoY;
    renderengine::ProgramBuffer *m_16tapPixelProgram;
    renderengine::ProgramVariableHandle m_blur16SamplesHandle[4];
    renderengine::ProgramBuffer *m_4tapPixelProgram;
    renderengine::ProgramVariableHandle m_blur4SamplesHandle;
    renderengine::ProgramBuffer *m_4tapthresholdPixelProgram;
    renderengine::ProgramVariableHandle m_blur4SamplesthresholdsHandle;
    renderengine::BlendState *m_opaqueBlendState;
    renderengine::ProgramBuffer *m_textureProgram;
    renderengine::ProgramBuffer *m_showalphaProgram;
    renderengine::ProgramVariableHandle m_TextureHandle;
    static PfxHelper *m_instance;

public:
    static rw::ResourceDescriptor GetResourceDescriptor(const PfxHelper::Parameters &params);

    static PfxHelper *Initialize(const rw::Resource &resource, const PfxHelper::Parameters &params);

    void Release();

    static PfxHelper *GetInstance()
    {
        return PfxHelper::m_instance;
    }

    void Blur9(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, float angle, float radius, float weightFactor);

    void Blur9_combined3(RenderTarget *destRenderTarget, RenderTarget *srcRT1, RenderTarget *srcRT2, rw::math::vpu::Vector4 *bloomMultiply, float angle, float radius, float weightFactor);

    void Blur9DOF(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, rw::math::vpu::Vector4 &motionBlurMatrix_row1, rw::math::vpu::Vector4 &motionBlurMatrix_row2, rw::math::vpu::Vector4 &motionBlurMatrix_row3, rw::math::vpu::Vector4 &motionBlurIntensity, rw::math::vpu::Vector4 CamInfoX, rw::math::vpu::Vector4 CamInfoY, float angle, float radius, float weightFactor, float maxCoC);

    void Blur16(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, float angle, float radius, float weightFactor);

    void Blur9DOFMotionBlur(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, rw::math::vpu::Vector4 &motionBlurMatrix_row1, rw::math::vpu::Vector4 &motionBlurMatrix_row2, rw::math::vpu::Vector4 &motionBlurMatrix_row3, rw::math::vpu::Vector4 &motionBlurIntensity, rw::math::vpu::Vector4 CamInfoX, rw::math::vpu::Vector4 CamInfoY, float angle, float radius, float weightFactor, float maxCoC);

    void Blur9MotionBlur(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, rw::math::vpu::Vector4 &motionBlurMatrix_row1, rw::math::vpu::Vector4 &motionBlurMatrix_row2, rw::math::vpu::Vector4 &motionBlurMatrix_row3, rw::math::vpu::Vector4 &motionBlurIntensity, rw::math::vpu::Vector4 CamInfoX, rw::math::vpu::Vector4 CamInfoY, float angle, float radius, float weightFactor, float maxCoC);

    void DownSample(RenderTarget *destRenderTarget, RenderTarget *sourceRenderTarget, PfxHelper::Method method, bool bBeginEndRT);

    void RenderQuad(const rw::math::vpu::Vector4 *uvOffset);

    void RenderTexturedQuad(renderengine::Texture *pTexture, renderengine::SamplerState *pSamplerState, const rw::math::vpu::Vector4 *uvOffset);

    void RenderQuad_Transform(const rw::math::vpu::Vector4 *posScale, const rw::math::vpu::Vector4 *posTransform, const rw::math::vpu::Vector4 *uvTrans, PfxHelper::eBlitType blitype);

    void RenderQuad_UVTransform(const rw::math::vpu::Vector4 *uvTrans, const rw::math::vpu::Vector4 *uvScale);

    const renderengine::BlendState *GetOpaqueBlendState()
    {
        return m_opaqueBlendState;
    }

    /**
      \brief Releases an object allocated from the helper's allocator, frees it and clears the pointer.
      \param ptr  The object pointer; nothing happens when it is NULL.
    */
    // 0x82F00CA8: SafeRelease<renderengine::Texture>
    // 0x82F00D30: SafeRelease<renderengine::SamplerState>
    // 0x82F00EF8: SafeRelease<renderengine::BlendState>
    // 0x82F00F90: SafeRelease<renderengine::VertexDescriptor>
    // 0x82F01018: SafeRelease<renderengine::VertexBuffer>
    // 0x82F010A0: SafeRelease<renderengine::VertexProgramState>
    // 0x82F01128: SafeRelease<renderengine::DepthStencilState>
    // 0x82F011C0: SafeRelease<renderengine::RasterizerState>
    // 0x82F01258: SafeRelease<renderengine::ProgramBuffer>
    template <class T>
    void SafeRelease(T *&ptr)
    {
        if (ptr != NULL)
        {
            ptr->Release();
            m_allocator->Free(ptr);
            ptr = NULL;
        }
    }

    rw::IResourceAllocator *GetAllocator();

    static void InitWeights_Blur16(float blurWeights[], int width, int height);

    static void InitWeights_Blur16WithBilinear(float blurWeights[], int width, int height);

    static void InitWeights_DirBlur9Quadratic(float blurWeights[], int width, int height, float angle, float radius, float weightFactor);

    static void InitWeights_DirBlur9(float blurWeights[], int width, int height, float angle, float radius);

    static void InitWeights_DirBlur16(float blurWeights[], int width, int height, float angle, float radius, float weightFactor);

    static renderengine::ProgramBuffer *CreateProgram(renderengine::ProgramBuffer::Type type, void *buffer, unsigned int size, rw::IResourceAllocator *allocator);

protected:
    PfxHelper(const PfxHelper::Parameters &params);

    void CreateStates();

    void DestroyStates();
};

float GaussianDistribution(float x, float y, float rho);

void GetSampleOffsets_Bloom(int dwD3DTexSize, rw::math::fpu::Vector4Template<float> *blurWeightOffset, float fDeviation, float fMultiplier, float angle);

} // namespace postfx
} // namespace renderengine

#endif // RENDER_RPOSTFX_RWGPFXHELPER_H
