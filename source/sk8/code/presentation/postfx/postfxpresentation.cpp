// (c) Electronic Arts. All Rights Reserved.
/// \file postfxpresentation.cpp
/// Sk8::PostfxPresentation: the default post-process effect values and debug prints of the effect sets.

#include "postfxpresentation.h"

#include "render/postprocessor.h"
#include "render/renderman.h"

/// Attribute collections the presentation reads (Attrib collection keys).
#define POSTFX_ANIMATION_GAME_KEY 0x55BF8D817FD20157ull
#define POSTFX_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {

// 0x82E53508
PostfxPresentation::PostfxPresentation() : mICEPostfxActive(false), mPostfxAnimGameAttribs(POSTFX_ANIMATION_GAME_KEY, 0), mRenderAttribs(POSTFX_COLLECTION_DEFAULT, 0), mDebugAttribs(POSTFX_COLLECTION_DEFAULT, 0)
{
    SetDefaults();
    mICEPostfxData = mDefaultICEPostfxData;
    mICEGeneralPostfxData = mDefaultGeneralPostfxData;
    mGameGeneralPostfxData = mDefaultGeneralPostfxData;
    mICEPostFEPostfxData = mDefaultPostFEPostfxData;

    mGamePostFEPostfxData = mDefaultPostFEPostfxData;
    mReplayFXState = -1;
}

// 0x82E49888
#line 30
PostfxPresentation::~PostfxPresentation()
{
}

// 0x82E4D790
#line 34
void PostfxPresentation::PrintNisFX(const NisFX_t &nisfx) const
{
    XCORE_PRINT("Scene", "brightness = %f\n", nisfx.brightness);
    XCORE_PRINT("Scene", "contrast = %f\n", nisfx.contrast);
    XCORE_PRINT("Scene", "contrastMidpoint = %f\n", nisfx.contrastMidpoint);
    XCORE_PRINT("Scene", "greyscale = %f\n", nisfx.greyscale);
    XCORE_PRINT("Scene", "saturateIntensity = %f\n", nisfx.saturateIntensity);
    XCORE_PRINT("Scene", "saturateColourX = %f\n", (float)nisfx.saturateColour.GetX());
    XCORE_PRINT("Scene", "saturateColourY = %f\n", (float)nisfx.saturateColour.GetY());
    XCORE_PRINT("Scene", "saturateColourZ = %f\n", (float)nisfx.saturateColour.GetZ());
    XCORE_PRINT("Scene", "negative = %d\n", nisfx.negative != 0.0f);
    XCORE_PRINT("Scene", "postModulate = %f\n", nisfx.postModulate);
    XCORE_PRINT("Scene", "postBrightness = %f\n", nisfx.postBrightness);
    XCORE_PRINT("Scene", "postQuantise = %f\n", nisfx.postQuantise);
}

// 0x82E4DAD0
#line 50
void PostfxPresentation::PrintAllICEPostFX(const PostfxPresentation::ICEPostFX_t &postfx) const
{
    XCORE_PRINT("Scene", "AllPostFX ---------------\n");
    XCORE_PRINT("Scene", "nisFarStart = %f\n", postfx.nisFarStart);
    XCORE_PRINT("Scene", "nisFarEnd = %f\n", postfx.nisFarEnd);

    XCORE_PRINT("Scene", "NisFX Near ---------------\n");
    PrintNisFX(postfx.nisNear);
    XCORE_PRINT("Scene", "NisFX Far ---------------\n");
    PrintNisFX(postfx.nisFar);

    XCORE_PRINT("Scene", "Tonemap ---------------\n");
    XCORE_PRINT("Scene", "tonemapValue = %f\n", postfx.tonemapValue);

    XCORE_PRINT("Scene", "Motion Blur ---------------\n");
    XCORE_PRINT("Scene", "motionBlurValue = %f\n", postfx.motionBlurValue);
    XCORE_PRINT("Scene", "motionBlurObjectApply = %s\n", postfx.motionBlurObjectApply ? "true" : "false");

    XCORE_PRINT("Scene", "Bloom ---------------\n");
    XCORE_PRINT("Scene", "bloomThreshold = %f\n", postfx.bloomThreshold);
    XCORE_PRINT("Scene", "bloomIntensity = %f\n", postfx.bloomIntensity);

    XCORE_PRINT("Scene", "Noise ---------------\n");
    XCORE_PRINT("Scene", "noiseIntensity = %f\n", postfx.noiseIntensity);
    XCORE_PRINT("Scene", "noiseColourX = %f\n", (float)postfx.noiseColour.GetX());
    XCORE_PRINT("Scene", "noiseColourY = %f\n", (float)postfx.noiseColour.GetY());
    XCORE_PRINT("Scene", "noiseColourZ = %f\n", (float)postfx.noiseColour.GetZ());
    XCORE_PRINT("Scene", "noiseScaleX = %f\n", postfx.noiseScaleX);
    XCORE_PRINT("Scene", "noiseScaleY = %f\n", postfx.noiseScaleY);
    XCORE_PRINT("Scene", "noiseScrollRate = %f\n", postfx.noiseScrollRate);
    XCORE_PRINT("Scene", "noiseScrollX = %f\n", postfx.noiseScrollX);
    XCORE_PRINT("Scene", "noiseScrollY = %f\n", postfx.noiseScrollY);

    XCORE_PRINT("Scene", "Fog ---------------\n");
    XCORE_PRINT("Scene", "fogColourX = %f\n", (float)postfx.fogColour.GetX());
    XCORE_PRINT("Scene", "fogColourY = %f\n", (float)postfx.fogColour.GetY());
    XCORE_PRINT("Scene", "fogColourZ = %f\n", (float)postfx.fogColour.GetZ());
    XCORE_PRINT("Scene", "fogStart = %f\n", postfx.fogStart);
    XCORE_PRINT("Scene", "fogEnd = %f\n", postfx.fogEnd);
    XCORE_PRINT("Scene", "fogMax = %f\n", postfx.fogMax);

    XCORE_PRINT("Scene", "Fisheye ---------------\n");
    XCORE_PRINT("Scene", "fisheyeAdjustHRatio = %f\n", postfx.fisheyeAdjustHRatio);
    XCORE_PRINT("Scene", "fisheyeAdjustVRatio = %f\n", postfx.fisheyeAdjustVRatio);
    XCORE_PRINT("Scene", "fisheyeHUpscaler = %f\n", postfx.fisheyeHUpscaler);
    XCORE_PRINT("Scene", "fisheyeVUpscaler = %f\n", postfx.fisheyeVUpscaler);
    XCORE_PRINT("Scene", "fisheyeHWarpMultiplier = %f\n", postfx.fisheyeHWarpMultiplier);
    XCORE_PRINT("Scene", "fisheyeVWarpMultiplier = %f\n", postfx.fisheyeVWarpMultiplier);
    XCORE_PRINT("Scene", "fisheyeVignetteMultiplier = %f\n", postfx.fisheyeVignetteMultiplier);
    XCORE_PRINT("Scene", "fisheyeVignettePower = %f\n", postfx.fisheyeVignettePower);
    XCORE_PRINT("Scene", "fisheyeWarpMultiplier = %f\n", postfx.fisheyeWarpMultiplier);
    XCORE_PRINT("Scene", "fisheyeWarpPower = %f\n", postfx.fisheyeWarpPower);

    XCORE_PRINT("Scene", "Character Effect Mask ---------------\n");
    XCORE_PRINT("Scene", "characterEffectMaskValue = %f\n", postfx.characterEffectMaskValue);

    // (the cheat flag is not printed)
    XCORE_PRINT("Scene", "TintEnable ---------------\n");
    XCORE_PRINT("Scene", "tintEnable = %s\n", postfx.tintEnable ? "true" : "false");

}

// 0x82E4E580
#line 112
void PostfxPresentation::PrintAllGeneralPostFX(const PostfxPresentation::GeneralPostFX_t &postfx) const
{
    XCORE_PRINT("Scene", "Screen Fade Colour ---------------\n");
    XCORE_PRINT("Scene", "screenFadeColourX = %f\n", (float)postfx.screenFadeColour.GetX());
    XCORE_PRINT("Scene", "screenFadeColourY = %f\n", (float)postfx.screenFadeColour.GetY());
    XCORE_PRINT("Scene", "screenFadeColourZ = %f\n", (float)postfx.screenFadeColour.GetZ());
    XCORE_PRINT("Scene", "screenFadeColourW = %f\n", (float)postfx.screenFadeColour.GetW());

    XCORE_PRINT("Scene", "Wipe Effect ---------------\n");
    XCORE_PRINT("Scene", "wipeEffectType = %d\n", postfx.wipeEffectType);
    XCORE_PRINT("Scene", "wipeEffectValue = %f\n", postfx.wipeEffectValue);
}

// 0x82E4E7C0
#line 125
void PostfxPresentation::PrintAllPostFEPostFX(const PostfxPresentation::PostFEPostFX_t &postfx) const
{
    XCORE_PRINT("Scene", "Screen Fade Colour ---------------\n");
    XCORE_PRINT("Scene", "screenFadeColourX = %f\n", (float)postfx.screenFadeColour.GetX());
    XCORE_PRINT("Scene", "screenFadeColourY = %f\n", (float)postfx.screenFadeColour.GetY());
    XCORE_PRINT("Scene", "screenFadeColourZ = %f\n", (float)postfx.screenFadeColour.GetZ());
    XCORE_PRINT("Scene", "screenFadeColourW = %f\n", (float)postfx.screenFadeColour.GetW());
}

/**
  \brief Sets the default effect sets: the NIS near/far effects and distances come from the game's
         postfx_animation attributes evaluated half way, the rest are fixed values.
*/
// 0x82E4E960
#line 134
void PostfxPresentation::SetDefaults()
{
    Render::PostFX_Params params;
    Render::RenderMan::Get()->GetPostFX().VisualFX_Animation_Evaluate(mPostfxAnimGameAttribs, 0.5f, params);

    mDefaultICEPostfxData.nisNear = params.fx_near;
    mDefaultICEPostfxData.nisFar = params.fx_far;
    mDefaultICEPostfxData.nisFarStart = params.NIS_NearDist;
    mDefaultICEPostfxData.nisFarEnd = params.NIS_FarDist;

    mDefaultICEPostfxData.tonemapValue = 1.0f;
    mDefaultICEPostfxData.motionBlurValue = 1.0f;
    mDefaultICEPostfxData.motionBlurObjectApply = false;
    mDefaultICEPostfxData.bloomThreshold = 0.4f;
    mDefaultICEPostfxData.bloomIntensity = 1.0f;

    mDefaultICEPostfxData.noiseIntensity = 0.0f;
    mDefaultICEPostfxData.noiseColour = rw::math::vpu::Vector3(1.0f, 1.0f, 1.0f);
    mDefaultICEPostfxData.noiseScaleX = 1.0f;
    mDefaultICEPostfxData.noiseScaleY = 1.0f;
    mDefaultICEPostfxData.noiseScrollRate = 1.0f;
    mDefaultICEPostfxData.noiseScrollX = 1.0f;
    mDefaultICEPostfxData.noiseScrollY = 1.0f;

    mDefaultICEPostfxData.fogColour = rw::math::vpu::Vector3(166.0f, 177.0f, 199.0f);
    mDefaultICEPostfxData.fogStart = 100.0f;
    mDefaultICEPostfxData.fogEnd = 100.0f;
    mDefaultICEPostfxData.fogMax = 0.9f;

    mDefaultICEPostfxData.fisheyeAdjustHRatio = 1.0f;
    mDefaultICEPostfxData.fisheyeAdjustVRatio = 1.0f;
    mDefaultICEPostfxData.fisheyeHUpscaler = 0.9f;
    mDefaultICEPostfxData.fisheyeVUpscaler = 0.9f;
    mDefaultICEPostfxData.fisheyeHWarpMultiplier = 0.3f;
    mDefaultICEPostfxData.fisheyeVWarpMultiplier = 0.3f;
    mDefaultICEPostfxData.fisheyeVignetteMultiplier = 0.26f;
    mDefaultICEPostfxData.fisheyeVignettePower = 4.0f;
    mDefaultICEPostfxData.fisheyeWarpMultiplier = 0.225f;
    mDefaultICEPostfxData.fisheyeWarpPower = 3.0f;

    mDefaultICEPostfxData.characterEffectMaskValue = 0.0f;
    mDefaultICEPostfxData.tintEnable = false;
    mDefaultICEPostfxData.cheatEnable = false;

    mDefaultGeneralPostfxData.screenFadeColour = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);
    mDefaultGeneralPostfxData.wipeEffectType = WIPE_EFFECT_TYPE_NONE;
    mDefaultGeneralPostfxData.wipeEffectValue = 0.0f;

    mDefaultPostFEPostfxData.screenFadeColour = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 0.0f);
}

} // namespace Sk8
