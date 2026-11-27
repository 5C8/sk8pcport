// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::PostFX: the post-processing pass (depth of field, bloom, visual FX, tone map,
/// colour cubes, cascaded shadow maps) and its shader parameter lists.

#ifndef RENDER_POSTPROCESSOR_H
#define RENDER_POSTPROCESSOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "colourcubeman.h"
#include "RenderView.h"
#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "generated/attribsys/classes/material_model.h"
#include "generated/attribsys/classes/postfx.h"
#include "generated/attribsys/classes/postfx_animation.h"
#include "generated/attribsys/classes/rendering.h"
#include "render/rpostfx/rwgpfxrendertarget.h"
#include "renderengine/programbuffer.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {

/// One set of NIS (cutscene) post-process effect settings (64 bytes): brightness, contrast, greyscale,
/// saturation, negative and the post modulate, brightness and quantise; PostFXPresentation keeps a near
/// and a far set.
struct NisFX_t
{
    float brightness;
    float contrast;
    float contrastMidpoint;
    float greyscale;
    float saturateIntensity;
    rw::math::vpu::Vector3 saturateColour;
    float negative;
    float postModulate;
    float postBrightness;
    float postQuantise;
};

} // namespace Sk8

namespace Sk8 {
namespace Render {

/// The post-process parameters (224 bytes) PostProcessor evaluates from the postfx_animation attributes,
/// blends and commits: near and far NIS effects, grunge and quantise vignettes, NIS distances, bloom,
/// noise and the stencil lerp.
struct PostFX_Params
{
    Sk8::NisFX_t fx_near;
    Sk8::NisFX_t fx_far;
    float Grunge_radius;
    float Grunge_feather;
    float Grunge_CentreX;
    float Grunge_CentreY;
    float Quantise_radius;
    float Quantise_feather;
    float NIS_NearDist;
    float NIS_FarDist;
    float Bloom_Threshold;
    float Bloom_Low;
    float Bloom_Med;
    float Bloom_High;
    float Noise_Modulate_Red;
    float Noise_Modulate_Green;
    float Noise_Modulate_Blue;
    float Noise_Brightness_Red;
    float Noise_Brightness_Green;
    float Noise_Brightness_Blue;
    float Noise_ScaleX;
    float Noise_ScaleY;
    float Noise_ScrollX;
    float Noise_ScrollY;
    float Noise_ScrollTime;
    float StencilLerp_Mod;
};

} // namespace Render
} // namespace Sk8

namespace Sk8 {
namespace VisualDirector {

struct VD_PersonalBestInfo;

} // namespace VisualDirector
} // namespace Sk8

namespace renderengine {

class Texture3D;

namespace postfx {

class RenderTarget;
struct RenderTargetRects;

} // namespace postfx
} // namespace renderengine

namespace rw {

class IResourceAllocator;

} // namespace rw

class cBlendStateHandle;
class cDepthStencilStateHandle;

namespace Sk8 {
namespace Render {

struct PostFX_Params;

/// One shader constant of a post effect program: its handle, name, data and number of values;
/// Apply uploads the data.
class PostFxParameter
{
    renderengine::ProgramVariableHandle mHandle;
    const char *mName;
    void *mData;
    int mNumValues;

public:
    void SetParam(renderengine::ProgramVariableHandle handle, const char *name, void *data, int numValues);

    void Apply();
};

/// The shader constants of one post effect program, applied together before it is drawn.
class PostFxParamList
{
    typedef eastl::vector<PostFxParameter,eastl::allocator> paramlist_t;
    eastl::vector<PostFxParameter,eastl::allocator> m_ParamList;

public:
    PostFxParamList();

    void AddParam(renderengine::ProgramBuffer *pProgram, const char *mName, void *mData, int numValues);

    void Apply();
};

#if defined(SK8_PC)
/// PC: keeps the debug menu's MSAA mode (kbMSAAMode) and the msaa video setting equal; main thread, once per
/// main loop pass (Sk8AppMan::PreUpdate).
void PcMsaaSync();
#endif

/// The post-processing pass: renders the scene through the main, bloom and depth of field render
/// targets, applies the visual FX states (bail, personal best, out of bounds, challenge completed,
/// replay) with their postfx attributes, the tone map, colour cube grading and the front end's
/// brightness/contrast, and renders the cascaded shadow maps.
class PostFX
{
public:
    /// The effects Apply can run (bit flags).
    enum ePostEffects
    {
        eNone = 0,
        eDof = 1,
        eBloom = 2,
        eTint = 4,
        eFishEye = 8,
        eFE = 16,
    };

    /// State of the colour cube blend between districts.
    enum E_COLOURCUBE_STATE
    {
        E_COLOURCUBE_WAITING = 0,
        E_COLOURCUBE_TOGGLE = 1,
        E_COLOURCUBE_BLENDING = 2,
    };

private:
    int m_NoiseTexWidth;
    int m_NoiseTexHeight;
    renderengine::Texture *m_pNoiseTexture;
    renderengine::SamplerState *m_pNoiseSamplerState;
    renderengine::Texture *m_pBlackTexture;
    unsigned int m_screenWidth;
    unsigned int m_screenHeight;
    rw::math::vpu::Vector3 m_SunDir;
    rw::math::vpu::Matrix44 m_ShadowMatrix;
    rw::IResourceAllocator *m_Allocator;
    renderengine::postfx::RenderTarget *m_deviceRt;
    renderengine::postfx::RenderTarget *m_mainRt;
    renderengine::postfx::RenderTarget *m_main2Rt;
    renderengine::postfx::RenderTarget *m_bloomRt;
    renderengine::postfx::RenderTarget *m_bloom2Rt;
    PostFxParamList m_BloomParamList;
    renderengine::ProgramBuffer *m_BloomProgram;
    PostFxParamList m_BloomAlphaParamList;
    renderengine::ProgramBuffer *m_BloomProgram_Alpha;
    float m_BloomThreshold;
    renderengine::postfx::RenderTarget *m_bloomRtLow;
    renderengine::postfx::RenderTarget *m_bloomRt2Low;
    int m_iBloomRT_Render;
    int m_iBloomRT_Read;
    renderengine::postfx::RenderTarget *m_bloomRtUberLow[3];
    renderengine::Texture3D *m_p3DTexture[3];
    renderengine::SamplerState *m_p3DSamplerState;
    renderengine::ProgramBuffer *m_DOFDownsample;
    PostFxParamList m_DOFParamList;
    renderengine::postfx::RenderTarget *m_newDepthOfFieldRt;
    renderengine::postfx::RenderTarget *m_newDepthOfField2Rt;
    float m_CoC;
    renderengine::ProgramBuffer *m_MotionBlurDownsample;
    PostFxParamList m_MotionBlurParamList;
    renderengine::ProgramBuffer *m_MotionBlurDOFDownsample;
    PostFxParamList m_MotionBlurDOFParamList;
    renderengine::ProgramBuffer *m_uberProgram;
    PostFxParamList m_UberParamList;
    renderengine::ProgramBuffer *m_visualFXProgram;
    PostFxParamList m_visualFXParamList;
    rw::math::vpu::Vector4 m_DOF;
    rw::math::vpu::Vector4 m_Tint;
    rw::math::vpu::Vector4 m_Bloom;
    rw::math::vpu::Vector4 m_ShowStencil;
    float m_enableNISEffects;
    float m_contrast;
    float m_contrast_midpoint;
    float m_brightness;
    float m_negative;
    float m_threshold;
    float m_greyscale;
    rw::math::vpu::Vector4 m_bloomMultiply;
    rw::math::vpu::Vector4 m_NoiseOffset1;
    rw::math::vpu::Vector4 m_NoiseScale1;
    rw::math::vpu::Vector4 m_NoiseModulate1;
    rw::math::vpu::Vector4 m_NoiseBrightness1;
    rw::math::vpu::Vector4 m_NoiseDotP1;
    float m_NISNearDist;
    float m_NISFarDist;
    float m_saturate_Intensity_A;
    float m_postbrightness_A;
    float m_postmodulate_A;
    float m_postquantise_A;
    rw::math::vpu::Vector4 m_saturate_Colour_A;
    rw::math::vpu::Vector4 m_FXMatrixR_A;
    rw::math::vpu::Vector4 m_FXMatrixG_A;
    rw::math::vpu::Vector4 m_FXMatrixB_A;
    float m_saturate_Intensity_B;
    float m_postbrightness_B;
    float m_postmodulate_B;
    float m_postquantise_B;
    float m_stencillerpmod;
    rw::math::vpu::Vector4 m_saturate_Colour_B;
    rw::math::vpu::Vector4 m_FXMatrixR_B;
    rw::math::vpu::Vector4 m_FXMatrixG_B;
    rw::math::vpu::Vector4 m_FXMatrixB_B;
    rw::math::vpu::Vector4 m_FXFinalMatrixR;
    rw::math::vpu::Vector4 m_FXFinalMatrixG;
    rw::math::vpu::Vector4 m_FXFinalMatrixB;
    rw::math::vpu::Vector4 m_adjust_hv_ratio;
    rw::math::vpu::Vector4 m_warp_vignette_power;
    rw::math::vpu::Vector4 m_warp_multiplier;
    rw::math::vpu::Vector4 m_hv_upscaler;
    rw::math::vpu::Vector4 m_hv_warp_multiplier;
    rw::math::vpu::Vector4 m_vignette_multiplier;
    rw::math::vpu::Vector4 m_pixelSizeLow;
    rw::math::vpu::Vector4 m_pixelSizeHigh;
    rw::math::vpu::Vector4 m_grunge_vignette;
    rw::math::vpu::Vector4 m_grunge_vignette_center;
    rw::math::vpu::Vector4 m_quantise_vignette;
    float m_focalConstantsNear[4];
    float m_focalConstantsFar[4];
    float m_lerpScale;
    rw::math::vpu::Vector4 m_DOFCameraInfoX;
    rw::math::vpu::Vector4 m_DOFCameraInfoY;
    rw::math::vpu::Vector4 m_MotionBlurMatrix_row1;
    rw::math::vpu::Vector4 m_MotionBlurMatrix_row2;
    rw::math::vpu::Vector4 m_MotionBlurMatrix_row3;
    rw::math::vpu::Vector4 m_MotionBlurIntensity;
    float m_blur4SampleOffsets[16];
    float m_bloomCoefficient[4];
    float m_bloomLuminance[4];
    rw::math::vpu::Vector4 m_DeckMatrix_row1;
    rw::math::vpu::Vector4 m_DeckMatrix_row2;
    rw::math::vpu::Vector4 m_DeckMatrix_row3;
    rw::math::vpu::Vector4 m_FOV;
    float m_DeckAO_XLen;
    float m_DeckAO_ZLen;
    float m_DeckAO_Radius;
    float m_DeckAO_HeightFallOff;
    rw::math::vpu::Vector4 m_DeckAO_Colour;
    Attrib::Gen::rendering m_fishEyeAttribs;
    Attrib::Gen::rendering m_deckAOArtribs;
    Attrib::Gen::postfx m_MainAttribs;
    Attrib::Gen::postfx m_NISAttribsFX_Control;
    Attrib::Gen::postfx m_NISAttribsNear;
    Attrib::Gen::postfx m_FinalAttribs;
    Attrib::Gen::postfx m_NISAttribsFar;
    Attrib::Gen::postfx m_DebugAttribs;
    Attrib::Gen::rendering m_SkateWatermarkAttribs;
    Attrib::Gen::rendering m_CheatWatermarkAttribs;
    Attrib::Gen::rendering m_ToneMap;
    Attrib::Gen::rendering m_ToneMap_XGames;
    Attrib::Gen::material_model m_materialModel;
    Attrib::Gen::material_model m_materialModel_char;
    Attrib::Gen::postfx_animation m_bail_control;
    Attrib::Gen::postfx_animation m_bail_fall;
    Attrib::Gen::postfx_animation m_bail_pain;
    Attrib::Gen::postfx_animation m_bail_impact;
    Attrib::Gen::postfx_animation m_bail_rest;
    Attrib::Gen::postfx_animation m_pb_control;
    Attrib::Gen::postfx_animation m_pb_intro;
    Attrib::Gen::postfx_animation m_pb_sine;
    Attrib::Gen::postfx_animation m_pb_acheived;
    Attrib::Gen::postfx_animation m_challenge_completed_control;
    Attrib::Gen::postfx_animation m_challenge_completed;
    Attrib::Gen::postfx_animation m_gameAttribs;
    Attrib::Gen::postfx_animation m_outofboundsAttribs;
    Attrib::Gen::postfx_animation m_personalbestAttribs;
    Attrib::Gen::postfx_animation m_debuganimAttribs;
    Attrib::Gen::postfx_animation m_replay_0;
    Attrib::Gen::postfx_animation m_replay_1;
    Attrib::Gen::postfx_animation m_replay_2;
    Attrib::Gen::postfx_animation m_replay_3;
    Attrib::Gen::postfx_animation m_replay_4;
    Attrib::Gen::postfx_animation m_replay_5;
    Attrib::Gen::postfx_animation m_replay_6;
    Attrib::Gen::postfx_animation m_replay_7;
    Attrib::Gen::postfx_animation m_replay_8;
    Attrib::Gen::postfx_animation m_replay_9;
    Attrib::Gen::postfx_animation m_replay_10;
    Attrib::Gen::rendering m_CSMAttribs;
    PostFXParams m_PostFXParams;
    bool m_FromFE_FunMeter;
    float m_FromFE_Brightness;
    float m_FromFE_Contrast;
    renderengine::Texture *m_pTexWaterMark;
    renderengine::Texture *m_pTexCheat;
    renderengine::Texture *m_pTexGrunge;
    bool m_pWaterMarkEnabled;
    int m_MovieWidth;
    int m_MovieHeight;
    eVisualFX_State m_VisFX_State;
    float m_blend_game;
    float m_blend_pain;
    float m_blend_rest;
    float m_impact_force;
    float m_time_in_recovery;
    float m_PB_sinBlend;
    float m_PB_normTime;
    float m_normTime;
    bool m_InScreenShotMode;
    ColourCubeManager m_ColourCubeManager;
    rw::Resource m_ColourCubeResource[2];
    unsigned int m_uiCur3dTexture;
    int m_iCubeDistrictCurrent;
    int m_iCubeDistrictTarget;
    float m_fColourCubeBlend;
    PostFX::E_COLOURCUBE_STATE m_eColourCubeState;
    void *m_ColourCubeData[9];
    float m_tonemap_CurrExposure;
    float m_tonemap_CurrLuminance;
    renderengine::postfx::RenderTarget *m_pShadowMap_Z;
    renderengine::postfx::RenderTarget *m_pShadowMap_HBLUR;
    renderengine::postfx::RenderTarget *m_pShadowMap_ATLAS;
    renderengine::SamplerState *m_samplerState;
    PostFxParamList m_Variance_HBlur_ParamList;
    PostFxParamList m_Variance_VBlur_ParamList;
    renderengine::ProgramBuffer *m_Variance_HBlurProgram[3];
    renderengine::ProgramBuffer *m_Variance_VBlurProgram[3];
    rw::math::vpu::Vector4 m_NumTaps[3];
    rw::math::vpu::Vector4 m_VerticalOffsets[5];
    rw::math::vpu::Vector4 m_HorizontalOffsets[5];
    rw::math::vpu::Vector4 CSM_MatRow0[4];
    rw::math::vpu::Vector4 CSM_MatRow1[4];
    rw::math::vpu::Vector4 CSM_MatRow2[4];

public:
    PostFX();

    ~PostFX();

    void Init();

#if !defined(EA_PLATFORM_XENON)
    /// PC: the render size changed (XBox2GraphicsMan::ResizePC): the screen-sized targets (main, bloom, depth of
    /// field, the device's) take the new back buffer size in place (pc_resize.cpp).
    void ResizePC();
#endif

    void Begin();

    void End();

    void Apply(PostFX::ePostEffects activeEffects);

    void ApplyToneMap();

    float CalculateScreenPos(float &screenX, float &screenY, rw::math::vpu::Vector4 worldPos, eCAMERAIDX camid);

    void StopAllPostEffects();

    // 0x82EE1BC0
    renderengine::Texture *GetDownSampledScreenTexture()
    {
        return m_newDepthOfFieldRt->GetTexture(0);
    }

    renderengine::Texture *GetFullResScreenTexture();

    void SetMovieSize(int width, int height);

    void GetDownSampledScreenTextureSize(int *texWidth, int *texHeight, int *viewWidth, int *viewHeight, unsigned int *bufferSize);

    // 0x82CAD350
    void SetBrightnessContrast(float fBrightness, float fContrast)
    {
        m_FromFE_Brightness = fBrightness;
        m_FromFE_Contrast = fContrast;
    }

    // 0x82CAD360
    void SetFunMeter(bool fFunMeterVal)
    {
        m_FromFE_FunMeter = fFunMeterVal;
    }

    void DEBUG_Show_VisualFX_State();

    void BeginCACSnapShot();

    void EndCACSnapShot();

    renderengine::Texture *GetCACSnapShotTexture();

    void SetTexturePointers();

    void RenderShadows_CSM();

    void UpdateColourCubeBegin();

    // 0x82E47C30
    void SetDownSampledWaterMarkEnabled(bool enabled)
    {
        m_pWaterMarkEnabled = enabled;
    }

protected:
    void LoadColourCubes();

    void UnloadColourCubes();

    void SetColorCubeSamplerState();

    void UpdateColourCubeEnd();

    int GetColourCubeIndexFromViewPosition();

    unsigned int Get3DTexturePixelDataSize(renderengine::Texture3D *, renderengine::Texture::Locked);

    void SetBloomCoeefs(float threshold, const rw::math::vpu::Vector4 &color);

    void SetBloomLuminanceScale(float luminance, float stencilRef, float lerpCoefficient);

    void GenerateBloomBuffers();

    void SetLinearFocalPlanes(float nearPlane, float focalPlane1, float focalPlane2, float farPlane, float lerp_scale);

    void GenerateDOFBuffers();

    void GenerateDOFMotionBlurBuffers();

    void GenerateMotionBlurBuffers();

    void SetParameters_Vignette(Attrib::Gen::postfx *pFX, Attrib::Gen::postfx *pFX2, float lerp);

    void SetParameters_FX(Attrib::Gen::postfx *pFX1, Attrib::Gen::postfx *pFX2, float lerp, rw::math::vpu::Vector4 &FXMatrixR, rw::math::vpu::Vector4 &FXMatrixG, rw::math::vpu::Vector4 &FXMatrixB, rw::math::vpu::Vector4 &saturate_Colour, float &saturate_Intensity, float &postbrightness, float &postmodulate, float &postquantise);

    void SetParameters();

    void ApplyFX(void *in, rw::math::vpu::Vector4 &FXMatrixR, rw::math::vpu::Vector4 &FXMatrixG, rw::math::vpu::Vector4 &FXMatrixB, rw::math::vpu::Vector4 &saturate_Colour, float &saturate_Intensity, float &postbrightness, float &postmodulate, float &postquantise);

    void SetFinalMatrix();

    void ApplyVisualFX(PostFX::ePostEffects activeEffects);

    void ApplyUber(PostFX::ePostEffects activeEffects);

    void ApplyFE();

    void CopyMainToScreenShot();

    void SwapBuffers(renderengine::postfx::RenderTarget **pSrc, renderengine::postfx::RenderTarget **pDst);

    void DownsampleForScreenshot();

    void Blit_ToDeviceRT();

    void DisplayLuminanceTexture();

    bool VisualFX_Animation_DEBUGOVERIDE();

    void VisualFX_Animation_PB(Sk8::VisualDirector::VD_PersonalBestInfo &pPB);

    void VisualFX_Animation_Bail();

    void VisualFX_Animation_ChallengeCompleted();

    void VisualFX_Animation();

public:
    void VisualFX_Animation_Evaluate(Attrib::Gen::postfx_animation &attrib, float fAnimVal, PostFX_Params &params);

protected:
    void VisualFX_Animation_Blend(PostFX_Params &paramsOut, PostFX_Params &params1, PostFX_Params &params2, float Blend);

    void VisualFX_Animation_Commit(PostFX_Params &params);

private:
    void SetRects(bool isWideScreen, renderengine::postfx::RenderTargetRects *rect1XMSAA, renderengine::postfx::RenderTargetRects *rect2XMSAA, renderengine::postfx::RenderTargetRects *rect4XMSAA);

    void InitBuffers_Xbox360();

    void CreateBlacktexture_ARGB32();

    void CreateNoiseTexture_ARGB32();

    void CreateNoiseTexture_DXT1();

    void Debug_DrawBloomProcess();

    void CalculateDeckShadowMatrix();

    void Shadows_CSM_Init();

    bool CSM_Cull_Entity(rw::math::vpu::Matrix44 &shadMatrix, rw::math::vpu::Matrix44 &localToWorldMatrix);

    void CSM_Cull(rw::math::vpu::Matrix44 &);

    void Begin_ShadowMapPass();

    void Begin_CSM(int iMap);

    void End_CSM();

    void End_ShadowMapPass();

public:
    void DEBUG_Show_CSM();

    // 0x82E47C40
    // Every cascade is a region of the one shadow map atlas, so num does not matter.
    renderengine::Texture *Get_ShadowMap_CSM(int num)
    {
        return m_pShadowMap_ATLAS->GetTexture(0);
    }

    // 0x82EE1BD0
    rw::math::vpu::Vector4 *Get_ShadowMap_CSM_MatRow0(int i)
    {
        return &CSM_MatRow0[i];
    }

    // 0x82EE1BE8
    rw::math::vpu::Vector4 *Get_ShadowMap_CSM_MatRow1(int i)
    {
        return &CSM_MatRow1[i];
    }

    // 0x82EE1C00
    rw::math::vpu::Vector4 *Get_ShadowMap_CSM_MatRow2(int i)
    {
        return &CSM_MatRow2[i];
    }
};

rw::math::vpu::Matrix44 ConvertToMatrix44(const rw::math::vpu::Matrix44Affine &mat);

} // namespace Render
} // namespace Sk8

namespace States {

extern cBlendStateHandle *AlphaBlendDisabled_AlphaTestDisabled;
extern cBlendStateHandle *CSrcSrcAlpha_CDestInvSrcAlpha_Add;
extern cDepthStencilStateHandle *ZTestDisable_ZWriteDisable;
extern cBlendStateHandle *AlphaBlendDisabled_AlphaTestEnabled;

} // namespace States

#endif // RENDER_POSTPROCESSOR_H
