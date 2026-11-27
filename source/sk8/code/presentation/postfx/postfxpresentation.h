// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PostfxPresentation: the post-process effect state of the presentation (ICE cutscene
/// effects, screen fades, wipes) the renderer reads each frame.

#ifndef PRESENTATION_POSTFX_POSTFXPRESENTATION_H
#define PRESENTATION_POSTFX_POSTFXPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/debugmanager.h"
#include "generated/attribsys/classes/postfx_animation.h"
#include "generated/attribsys/classes/rendering.h"
#include "render/postprocessor.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/containers/xmultimap.h"
#include "presentation/visualdirector/vdreader.h"
#include "reflect/renderreflect.h"
#include "singletons/thesimpledraw.h"
#include "render/rpostfx/rwgpfxhelper.h"
namespace Sk8 {

/// The post-process effects the presentation hands to the renderer: the ICE (cutscene editor)
/// effects with their defaults, the general screen fade and wipe and the post-FE screen fade, each
/// kept for ICE and for the game; ICE values win while ICE post-processing is active.
class PostfxPresentation
{
public:
    /// Screen wipe effects.
    enum eWipeEffectType
    {
        WIPE_EFFECT_TYPE_NONE = 0,
        WIPE_EFFECT_TYPE_OWNED = 1,
        WIPE_EFFECT_TYPE_COUNT = 2,
    };

    /// The ICE post-process settings: near/far NIS effects, tonemap, motion blur, bloom, noise, fog
    /// and fisheye.
    struct ICEPostFX_t
    {
        NisFX_t nisNear;
        NisFX_t nisFar;
        float nisFarStart;
        float nisFarEnd;
        float tonemapValue;
        float motionBlurValue;
        bool motionBlurObjectApply;
        float bloomThreshold;
        float bloomIntensity;
        float noiseIntensity;
        rw::math::vpu::Vector3 noiseColour;
        float noiseScaleX;
        float noiseScaleY;
        float noiseScrollRate;
        float noiseScrollX;
        float noiseScrollY;
        rw::math::vpu::Vector3 fogColour;
        float fogStart;
        float fogEnd;
        float fogMax;
        float fisheyeAdjustHRatio;
        float fisheyeAdjustVRatio;
        float fisheyeHUpscaler;
        float fisheyeVUpscaler;
        float fisheyeHWarpMultiplier;
        float fisheyeVWarpMultiplier;
        float fisheyeVignetteMultiplier;
        float fisheyeVignettePower;
        float fisheyeWarpMultiplier;
        float fisheyeWarpPower;
        float characterEffectMaskValue;
        bool tintEnable;
        bool cheatEnable;
    };

    /// Screen fade colour and wipe effect.
    struct GeneralPostFX_t
    {
        rw::math::vpu::Vector4 screenFadeColour;
        PostfxPresentation::eWipeEffectType wipeEffectType;
        float wipeEffectValue;
    };

    /// Screen fade colour applied after the front end.
    struct PostFEPostFX_t
    {
        rw::math::vpu::Vector4 screenFadeColour;
    };

private:
    PostfxPresentation::ICEPostFX_t mDefaultICEPostfxData;
    PostfxPresentation::ICEPostFX_t mICEPostfxData;
    PostfxPresentation::GeneralPostFX_t mDefaultGeneralPostfxData;
    PostfxPresentation::GeneralPostFX_t mICEGeneralPostfxData;
    PostfxPresentation::GeneralPostFX_t mGameGeneralPostfxData;
    PostfxPresentation::PostFEPostFX_t mDefaultPostFEPostfxData;
    PostfxPresentation::PostFEPostFX_t mICEPostFEPostfxData;
    PostfxPresentation::PostFEPostFX_t mGamePostFEPostfxData;
    bool mICEPostfxActive;
    int mReplayFXState;
    Attrib::Gen::postfx_animation mPostfxAnimGameAttribs;
    Attrib::Gen::rendering mRenderAttribs;
    Attrib::Gen::debugmanager mDebugAttribs;

public:
    PostfxPresentation();

    ~PostfxPresentation();

    void PrintNisFX(const NisFX_t &nisfx) const;

    void PrintAllICEPostFX(const PostfxPresentation::ICEPostFX_t &postfx) const;

    void PrintAllGeneralPostFX(const PostfxPresentation::GeneralPostFX_t &postfx) const;

    void PrintAllPostFEPostFX(const PostfxPresentation::PostFEPostFX_t &postfx) const;

    // 0x82EE19F0
    const PostfxPresentation::ICEPostFX_t &GetICEPostfx() const
    {
        if (mICEPostfxActive)
            return mICEPostfxData;
        return mDefaultICEPostfxData;
    }

    // 0x82EE1A10
    const PostfxPresentation::GeneralPostFX_t &GetGeneralPostfx()
    {
        if (mICEPostfxActive)
            return mICEGeneralPostfxData;
        else
            return mGameGeneralPostfxData;
    }

    // 0x82EE1A38
    const PostfxPresentation::PostFEPostFX_t &GetPostFEPostfx()
    {
        if (mICEPostfxActive)
            return mICEPostFEPostfxData;
        else
            return mGamePostFEPostfxData;
    }

    // 0x82F54600
    void StartICEPostfx()
    {
        mICEPostfxActive = true;
    }

    // 0x82F54610
    void EndICEPostfx()
    {
        mICEPostfxActive = false;
    }

    // 0x82EE1A60
    bool IsICEPostfx() const
    {
        return mICEPostfxActive;
    }

    void ResetGamePostFEScreenFadeColor();

    // 0x82DF0B38
    void SetGamePostFEScreenFadeColor(float r, float g, float b, float a)
    {
        mGamePostFEPostfxData.screenFadeColour = rw::math::vpu::Vector4(r, g, b, a);
    }

    void ResetICEPostFEScreenFadeColor();

    void SetICEPostFEScreenFadeColor(float, float, float, float);

    void ResetGameScreenFadeColor();

    void SetGameScreenFadeColor(float, float, float, float);

    void ResetGameWipeEffect();

    void SetGameWipeEffect(PostfxPresentation::eWipeEffectType, float);

    void ResetICEScreenFadeColor();

    // 0x82A69E78
    void SetICEScreenFadeColor(float r, float g, float b, float a)
    {
        mICEGeneralPostfxData.screenFadeColour = rw::math::vpu::Vector4(r, g, b, a);
    }

    void ResetICEWipeEffect();

    void SetICEWipeEffect(PostfxPresentation::eWipeEffectType, float);

    // 0x82A69EA8
    void ResetICETonemapValue()
    {
        mICEPostfxData.tonemapValue = mDefaultICEPostfxData.tonemapValue;
    }

    // 0x82A69EB8
    void SetICETonemapValue(float th)
    {
        mICEPostfxData.tonemapValue = th;
    }

    // 0x82A69EC8
    void ResetICEMotionBlurValue()
    {
        mICEPostfxData.motionBlurValue = mDefaultICEPostfxData.motionBlurValue;
    }

    // 0x82A69ED8
    void SetICEMotionBlurValue(float th)
    {
        mICEPostfxData.motionBlurValue = th;
    }

    // 0x82A69EE8
    void ResetICEMotionBlurObjectApply()
    {
        mICEPostfxData.motionBlurObjectApply = false;
    }

    // 0x82A69EF8
    void SetICEMotionBlurObjectApply(bool enable)
    {
        mICEPostfxData.motionBlurObjectApply = enable;
    }

    // 0x82A69F08
    void ResetICEBloomThreshold()
    {
        mICEPostfxData.bloomThreshold = mDefaultICEPostfxData.bloomThreshold;
    }

    // 0x82A69F18
    void SetICEBloomThreshold(float th)
    {
        mICEPostfxData.bloomThreshold = th;
    }

    // 0x82A69F28
    void ResetICEBloomIntensity()
    {
        mICEPostfxData.bloomIntensity = mDefaultICEPostfxData.bloomIntensity;
    }

    // 0x82A69F38
    void SetICEBloomIntensity(float i)
    {
        mICEPostfxData.bloomIntensity = i;
    }

    void ResetICENoiseIntensity();

    // 0x82A69F48
    void SetICENoiseIntensity(float i)
    {
        mICEPostfxData.noiseIntensity = i;
    }

    void ResetICENoiseColor();

    void SetICENoiseColor(float, float, float);

    void ResetICENoiseScaleX();

    // 0x82A69F58
    void SetICENoiseScaleX(float i)
    {
        mICEPostfxData.noiseScaleX = i;
    }

    void ResetICENoiseScaleY();

    // 0x82A69F68
    void SetICENoiseScaleY(float i)
    {
        mICEPostfxData.noiseScaleY = i;
    }

    void ResetICENoiseScrollRate();

    // 0x82A69F78
    void SetICENoiseScrollRate(float i)
    {
        mICEPostfxData.noiseScrollRate = i;
    }

    void ResetICENoiseScrollX();

    // 0x82A69F88
    void SetICENoiseScrollX(float i)
    {
        mICEPostfxData.noiseScrollX = i;
    }

    void ResetICENoiseScrollY();

    // 0x82A69F98
    void SetICENoiseScrollY(float i)
    {
        mICEPostfxData.noiseScrollY = i;
    }

    // 0x82A69FA8
    void ResetICEFogColor()
    {
        mICEPostfxData.fogColour = mDefaultICEPostfxData.fogColour;
    }

    // 0x82A69FC8
    void SetICEFogColor(float r, float g, float b)
    {
        mICEPostfxData.fogColour = rw::math::vpu::Vector3(r, g, b);
    }

    // 0x82A6A000
    void ResetICEFogStart()
    {
        mICEPostfxData.fogStart = mDefaultICEPostfxData.fogStart;
    }

    // 0x82A6A010
    void SetICEFogStart(float s)
    {
        mICEPostfxData.fogStart = s;
    }

    // 0x82A6A020
    void ResetICEFogEnd()
    {
        mICEPostfxData.fogEnd = mDefaultICEPostfxData.fogEnd;
    }

    // 0x82A6A030
    void SetICEFogEnd(float e)
    {
        mICEPostfxData.fogEnd = e;
    }

    // 0x82A6A040
    void ResetICEFogMax()
    {
        mICEPostfxData.fogMax = mDefaultICEPostfxData.fogMax;
    }

    // 0x82A6A050
    void SetICEFogMax(float m)
    {
        mICEPostfxData.fogMax = m;
    }

    // 0x82A6A060
    void ResetICEFishEyeHorizontal()
    {
        mICEPostfxData.fisheyeAdjustHRatio = mDefaultICEPostfxData.fisheyeAdjustHRatio;
    }

    // 0x82A6A070
    void SetICEFishEyeHorizontal(float h)
    {
        mICEPostfxData.fisheyeAdjustHRatio = h;
    }

    // 0x82A6A080
    void ResetICEFishEyeVertical()
    {
        mICEPostfxData.fisheyeAdjustVRatio = mDefaultICEPostfxData.fisheyeAdjustVRatio;
    }

    // 0x82A6A090
    void SetICEFishEyeVertical(float v)
    {
        mICEPostfxData.fisheyeAdjustVRatio = v;
    }

    // 0x82A6A0A0
    void ResetICEFishEyeMultiplier()
    {
        mICEPostfxData.fisheyeWarpMultiplier = mDefaultICEPostfxData.fisheyeWarpMultiplier;
    }

    // 0x82A6A0B0
    void SetICEFishEyeMultiplier(float m)
    {
        mICEPostfxData.fisheyeWarpMultiplier = m;
    }

    /// Scales the default fisheye warp and vignette by the ICE warp multiplier (relative to the
    /// default one) and takes the other fisheye values from the defaults.
    // 0x82A6A0C0
    void CalcFishEye()
    {
        mICEPostfxData.fisheyeHUpscaler = mDefaultICEPostfxData.fisheyeHUpscaler;
        mICEPostfxData.fisheyeVUpscaler = mDefaultICEPostfxData.fisheyeVUpscaler;
        mICEPostfxData.fisheyeVignettePower = mDefaultICEPostfxData.fisheyeVignettePower;
        mICEPostfxData.fisheyeWarpPower = mDefaultICEPostfxData.fisheyeWarpPower;
        mICEPostfxData.fisheyeHWarpMultiplier = (mDefaultICEPostfxData.fisheyeHWarpMultiplier / mDefaultICEPostfxData.fisheyeWarpMultiplier) * mICEPostfxData.fisheyeWarpMultiplier;
        mICEPostfxData.fisheyeVWarpMultiplier = (mDefaultICEPostfxData.fisheyeVWarpMultiplier / mDefaultICEPostfxData.fisheyeWarpMultiplier) * mICEPostfxData.fisheyeWarpMultiplier;
        mICEPostfxData.fisheyeVignetteMultiplier = (mDefaultICEPostfxData.fisheyeVignetteMultiplier / mDefaultICEPostfxData.fisheyeWarpMultiplier) * mICEPostfxData.fisheyeWarpMultiplier;
    }

    // 0x82A6A148
    void ResetICEInterpolationFarStart()
    {
        mICEPostfxData.nisFarStart = mDefaultICEPostfxData.nisFarStart;
    }

    // 0x82A6A158
    void SetICEInterpolationFarStart(float s)
    {
        mICEPostfxData.nisFarStart = s;
    }

    // 0x82A6A168
    void ResetICEInterpolationFarEnd()
    {
        mICEPostfxData.nisFarEnd = mDefaultICEPostfxData.nisFarEnd;
    }

    // 0x82A6A178
    void SetICEInterpolationFarEnd(float e)
    {
        mICEPostfxData.nisFarEnd = e;
    }

    // 0x82A6A188
    void ResetICEBrightnessNear()
    {
        mICEPostfxData.nisNear.brightness = mDefaultICEPostfxData.nisNear.brightness;
    }

    // 0x82A6A198
    void SetICEBrightnessNear(float b)
    {
        mICEPostfxData.nisNear.brightness = b;
    }

    // 0x82A6A1A8
    void ResetICEBrightnessFar()
    {
        mICEPostfxData.nisFar.brightness = mDefaultICEPostfxData.nisFar.brightness;
    }

    // 0x82A6A1B8
    void SetICEBrightnessFar(float b)
    {
        mICEPostfxData.nisFar.brightness = b;
    }

    // 0x82A6A1C8
    void ResetICEContrastNear()
    {
        mICEPostfxData.nisNear.contrast = mDefaultICEPostfxData.nisNear.contrast;
    }

    // 0x82A6A1D8
    void SetICEContrastNear(float c)
    {
        mICEPostfxData.nisNear.contrast = c;
    }

    // 0x82A6A1E8
    void ResetICEContrastFar()
    {
        mICEPostfxData.nisFar.contrast = mDefaultICEPostfxData.nisFar.contrast;
    }

    // 0x82A6A1F8
    void SetICEContrastFar(float c)
    {
        mICEPostfxData.nisFar.contrast = c;
    }

    // 0x82A6A208
    void ResetICEContrastMidpointNear()
    {
        mICEPostfxData.nisNear.contrastMidpoint = mDefaultICEPostfxData.nisNear.contrastMidpoint;
    }

    // 0x82A6A218
    void SetICEContrastMidpointNear(float cm)
    {
        mICEPostfxData.nisNear.contrastMidpoint = cm;
    }

    // 0x82A6A228
    void ResetICEContrastMidpointFar()
    {
        mICEPostfxData.nisFar.contrastMidpoint = mDefaultICEPostfxData.nisFar.contrastMidpoint;
    }

    // 0x82A6A238
    void SetICEContrastMidpointFar(float cm)
    {
        mICEPostfxData.nisFar.contrastMidpoint = cm;
    }

    // 0x82A6A248
    void ResetICEGreyscaleNear()
    {
        mICEPostfxData.nisNear.greyscale = mDefaultICEPostfxData.nisNear.greyscale;
    }

    // 0x82A6A258
    void SetICEGreyscaleNear(float g)
    {
        mICEPostfxData.nisNear.greyscale = g;
    }

    // 0x82A6A268
    void ResetICEPostBrightnessNear()
    {
        mICEPostfxData.nisNear.postBrightness = mDefaultICEPostfxData.nisNear.postBrightness;
    }

    // 0x82A6A278
    void SetICEPostBrightnessNear(float c)
    {
        mICEPostfxData.nisNear.postBrightness = c;
    }

    // 0x82A6A288
    void ResetICEPostModulateNear()
    {
        mICEPostfxData.nisNear.postModulate = mDefaultICEPostfxData.nisNear.postModulate;
    }

    // 0x82A6A298
    void SetICEPostModulateNear(float c)
    {
        mICEPostfxData.nisNear.postModulate = c;
    }

    // 0x82A6A2A8
    void ResetICEPostQuantiseNear()
    {
        mICEPostfxData.nisNear.postQuantise = mDefaultICEPostfxData.nisNear.postQuantise;
    }

    // 0x82A6A2B8
    void SetICEPostQuantiseNear(float c)
    {
        mICEPostfxData.nisNear.postQuantise = c;
    }

    // Resets from the near default (as the binary does).
    // 0x82A6A2C8
    void ResetICEPostBrightnessFar()
    {
        mICEPostfxData.nisFar.postBrightness = mDefaultICEPostfxData.nisNear.postBrightness;
    }

    // 0x82A6A2D8
    void SetICEPostBrightnessFar(float c)
    {
        mICEPostfxData.nisFar.postBrightness = c;
    }

    // 0x82A6A2E8
    void ResetICEPostModulateFar()
    {
        mICEPostfxData.nisFar.postModulate = mDefaultICEPostfxData.nisFar.postModulate;
    }

    // 0x82A6A2F8
    void SetICEPostModulateFar(float c)
    {
        mICEPostfxData.nisFar.postModulate = c;
    }

    // 0x82A6A308
    void ResetICEPostQuantiseFar()
    {
        mICEPostfxData.nisFar.postQuantise = mDefaultICEPostfxData.nisFar.postQuantise;
    }

    // 0x82A6A318
    void SetICEPostQuantiseFar(float c)
    {
        mICEPostfxData.nisFar.postQuantise = c;
    }

    // 0x82A6A328
    void ResetICEGreyscaleFar()
    {
        mICEPostfxData.nisFar.greyscale = mDefaultICEPostfxData.nisFar.greyscale;
    }

    // 0x82A6A338
    void SetICEGreyscaleFar(float g)
    {
        mICEPostfxData.nisFar.greyscale = g;
    }

    // 0x82A6A348
    void ResetICESaturateIntensityNear()
    {
        mICEPostfxData.nisNear.saturateIntensity = mDefaultICEPostfxData.nisNear.saturateIntensity;
    }

    // 0x82A6A358
    void SetICESaturateIntensityNear(float si)
    {
        mICEPostfxData.nisNear.saturateIntensity = si;
    }

    // 0x82A6A368
    void ResetICESaturateIntensityFar()
    {
        mICEPostfxData.nisFar.saturateIntensity = mDefaultICEPostfxData.nisFar.saturateIntensity;
    }

    // 0x82A6A378
    void SetICESaturateIntensityFar(float si)
    {
        mICEPostfxData.nisFar.saturateIntensity = si;
    }

    // 0x82A6A388
    void ResetICETintNear()
    {
        mICEPostfxData.nisNear.saturateColour = mDefaultICEPostfxData.nisNear.saturateColour;
    }

    // 0x82A6A3A8
    void SetICETintNear(float r, float g, float b)
    {
        mICEPostfxData.nisNear.saturateColour = rw::math::vpu::Vector3(r, g, b);
    }

    // 0x82A6A3E0
    void ResetICETintFar()
    {
        mICEPostfxData.nisFar.saturateColour = mDefaultICEPostfxData.nisFar.saturateColour;
    }

    // 0x82A6A400
    void SetICETintFar(float r, float g, float b)
    {
        mICEPostfxData.nisFar.saturateColour = rw::math::vpu::Vector3(r, g, b);
    }

    // 0x82A6A438
    void ResetICENegativeNear()
    {
        mICEPostfxData.nisNear.negative = mDefaultICEPostfxData.nisNear.negative;
    }

    // 0x82A6A448
    void SetICENegativeNear(bool value)
    {
        mICEPostfxData.nisNear.negative = (float)value;
    }

    // 0x82A6A470
    void ResetICENegativeFar()
    {
        mICEPostfxData.nisFar.negative = mDefaultICEPostfxData.nisFar.negative;
    }

    // 0x82A6A480
    void SetICENegativeFar(bool value)
    {
        mICEPostfxData.nisFar.negative = (float)value;
    }

    // 0x82A6A4A8
    void ResetICECharacterEffectMaskValue()
    {
        mICEPostfxData.characterEffectMaskValue = mDefaultICEPostfxData.characterEffectMaskValue;
    }

    // 0x82A6A4B8
    void SetICECharacterEffectMaskValue(float th)
    {
        mICEPostfxData.characterEffectMaskValue = th;
    }

    // 0x82CAD330
    void SetCheatState(bool value)
    {
        mDefaultICEPostfxData.cheatEnable = value;
    }

    // 0x82CAD340
    void SetReplayFXState(int state)
    {
        mReplayFXState = state;
    }

    // 0x82EE1A70
    int GetReplayFXState()
    {
        return mReplayFXState;
    }

private:
    void SetDefaults();
};

} // namespace Sk8

#endif // PRESENTATION_POSTFX_POSTFXPRESENTATION_H
