// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Gropers: the groper system (registered textures, gropers, bind groups and their instances), the text
/// load and save of gropers and bind groups, and the per-pass building of cGroperIterator.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and constants are reconstructions; the allocations sit on the lines the binary
/// passes, through #line). The definition order follows the allocation lines and the compiler's emission
/// runs, not the code addresses.

#include "ext-include/gropers/gropers.h"
#include "ext-include/common/elfhash.h"
#include "ext-include/coreallocator/itaggedallocator.h"
#include "ext-include/maths/qtrig.h"
#include "xcore/impl/util.h"

#include <stddef.h>

/// Allocations of the groper system: the debug name is the file, the flags are the line.
#define GROPERS_ALLOC(size) GROPERS::mpAllocator->Alloc((size), __FILE__, __LINE__)
#define GROPERS_FREE(pointer) GROPERS::mpAllocator->Free((pointer), 0)

/// States of the text loaders (GroperTextLoad and BindGroupTextLoad share the numbering).
enum
{
    eTEXT_NONE = 0,
    eTEXT_BINDGROUP = 1,
    eTEXT_BINDING = 2,
    eTEXT_GROPER = 3,
    eTEXT_PASS = 4,
    eTEXT_STATE = 5,
    eTEXT_UV = 6,
    eTEXT_PASS_WAVEFORM = 7,
    eTEXT_UV_WAVEFORM = 8
};

/// Seed of the next control's random seed (each control steps it by kRANDOM_SEED_STEP).
static unsigned int sGroperRandomSeed = 0x54321;

enum
{
    kRANDOM_SEED_STEP = 43
};

namespace GROPERS
{

sKeyString gGroperGropeTypeStrings[3] =
{
    { eGROPER_GROPE_NONE, "NONE", 0 },
    { eGROPER_GROPE_CONST, "CONST", 0 },
    { eGROPER_GROPE_WAVE, "WAVE", 0 }
};

sKeyString gGroperUVTypeStrings[6] =
{
    { eGROPER_UV_NONE, "none", 0 },
    { eGROPER_UV_ROTATE, "ROTATE", 0 },
    { eGROPER_UV_SCALE, "SCALE", 0 },
    { eGROPER_UV_SCROLL, "SCROLL", 0 },
    { eGROPER_UV_STRETCH, "STRETCH", 0 },
    { eGROPER_UV_TRANSFORM, "TRANSFORM", 0 }
};

sKeyString gGroperAlphaTestModeStrings[8] =
{
    { eGROPER_ALPHATEST_NEVER, "NEVER", 0 },
    { eGROPER_ALPHATEST_ALWAYS, "ALWAYS", 0 },
    { eGROPER_ALPHATEST_LESS, "LESS", 0 },
    { eGROPER_ALPHATEST_LEQUAL, "LEQUAL", 0 },
    { eGROPER_ALPHATEST_EQUAL, "EQUAL", 0 },
    { eGROPER_ALPHATEST_GEQUAL, "GEQUAL", 0 },
    { eGROPER_ALPHATEST_GREATER, "GREATER", 0 },
    { eGROPER_ALPHATEST_NOTEQUAL, "NOTEQUAL", 0 }
};

sKeyString gGroperBlendModeStrings[eGROPER_BLEND_COUNT] =
{
    { eGROPER_BLEND_COPYRGB, "COPYRGB", 0 },
    { eGROPER_BLEND_SRCALPHA, "SRCALPHA", 0 },
    { eGROPER_BLEND_SRCALPHA_KEEP, "SRCALPHA_KEEP", 0 },
    { eGROPER_BLEND_COPYALPHA, "COPYALPHA", 0 },
    { eGROPER_BLEND_DESTALPHA, "DESTALPHA", 0 },
    { eGROPER_BLEND_DESTALPHA_KEEP, "DESTALPHA_KEEP", 0 },
    { eGROPER_BLEND_SRCALPHA_ADD, "SRCALPHA_ADD", 0 },
    { eGROPER_BLEND_DESTALPHA_ADD, "DESTALPHA_ADD", 0 },
    { eGROPER_BLEND_SRCALPHA_SUB, "SRCALPHA_SUB", 0 },
    { eGROPER_BLEND_DESTALPHA_SUB, "DESTALPHA_SUB", 0 },
    { eGROPER_BLEND_SRCDEST_5050, "SRCDEST_5050", 0 },
    { eGROPER_BLEND_SRCALPHA_ADD_KEEP, "SRCALPHA_ADD_KEEP", 0 },
    { eGROPER_BLEND_DESTALPHA_ADD_KEEP, "DESTALPHA_ADD_KEEP", 0 },
    { eGROPER_BLEND_COPYRGB_KEEP, "COPYRGB_KEEP", 0 },
    { eGROPER_BLEND_SRCINVALPHA, "SRCINVALPHA", 0 },
    { eGROPER_BLEND_SRCINVALPHA_KEEP, "SRCINVALPHA_KEEP", 0 },
    { eGROPER_BLEND_DESTINVALPHA, "DESTINVALPHA", 0 },
    { eGROPER_BLEND_DESTINVALPHA_KEEP, "DESTINVALPHA_KEEP", 0 },
    { eGROPER_BLEND_SRCALPHA_LIGHTMAP, "SRCALPHA_LIGHTMAP", 0 },
    { eGROPER_BLEND_SRCALPHA_LIGHTMAP_KEEP, "SRCALPHA_LIGHTMAP_KEEP", 0 },
    { eGROPER_BLEND_ADD_SRCALPHA, "ADD_SRCALPHA", 0 },
    { eGROPER_BLEND_ADD_SRCALPHA_KEEP, "ADD_SRCALPHA_KEEP", 0 },
    { eGROPER_BLEND_ZWRITE_ONLY, "ZWRITE_ONLY", 0 },
    { eGROPER_BLEND_SRCMINUSDEST, "SRCMINUSDEST", 0 },
    { eGROPER_BLEND_DESTMINUSSRC, "DESTMINUSSRC", 0 },
    { eGROPER_BLEND_SRCADDDEST, "SRCADDDEST", 0 }
};

sKeyString gGroperCullTypeStrings[4] =
{
    { eGROPER_CULL_DEFAULT, "DEFAULT", 0 },
    { eGROPER_CULL_DOUBLESIDED, "DOUBLESIDED", 0 },
    { eGROPER_CULL_BACKFACED, "BACKFACED", 0 },
    { eGROPER_CULL_FRONTFACED, "FRONTFACED", 0 }
};

sKeyString gGroperPassWaveStrings[eGROPER_PASSWAVE_COUNT] =
{
    { eGROPER_PASSWAVE_ALPHA, "ALPHA", 0 },
    { eGROPER_PASSWAVE_ALPHATEST, "ALPHATEST", 0 },
    { eGROPER_PASSWAVE_MIPMAPBIAS, "MIPMAPBIAS", 0 },
    { eGROPER_PASSWAVE_RGB, "RGB", 0 }
};

sKeyString gGroperSurfaceStrings[2] =
{
    { eGROPER_SURFACE_TEXTURE, "TEXTURE", 0 },
    { eGROPER_SURFACE_ENVMAP, "ENVMAP", 0 }
};

sKeyString gGroperTextureModeStrings[8] =
{
    { eGROPER_TEXTURE_POINTSAMPLE, "POINTSAMPLE", 0 },
    { eGROPER_TEXTURE_BILINEAR, "BILINEAR", 0 },
    { eGROPER_TEXTURE_POINTSAMPLE_MIPMAPPED, "POINTSAMPLE_MIPMAPPED", 0 },
    { eGROPER_TEXTURE_POINTSAMPLE_LINEARMIPMAPPED, "POINTSAMPLE_LINEARMIPMAPPED", 0 },
    { eGROPER_TEXTURE_BILINEAR_MIPMAPPED, "BILINEAR_MIPMAPPED", 0 },
    { eGROPER_TEXTURE_TRILINEAR_MIPMAPPED, "TRILINEAR_MIPMAPPED", 0 },
    { eGROPER_TEXTURE_ANISOTROPIC2_MIPMAPPED, "ANISOTROPIC2_MIPMAPPED", 0 },
    { eGROPER_TEXTURE_ANISOTROPIC4_MIPMAPPED, "ANISOTROPIC4_MIPMAPPED", 0 }
};

sKeyString gGroperWaveTypeStrings[8] =
{
    { cParticleWaveForm::eTYPE_NONE, "NONE", 0 },
    { cParticleWaveForm::eTYPE_NOISE, "NOISE", 0 },
    { cParticleWaveForm::eTYPE_NOISE_SMOOTH, "NOISE_SMOOTH", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH, "SAW", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH_INV, "SAW_INV", 0 },
    { cParticleWaveForm::eTYPE_SQUARE, "SQUARE", 0 },
    { cParticleWaveForm::eTYPE_SIN, "SIN", 0 },
    { cParticleWaveForm::eTYPE_TRIANGLE, "TRIANGLE", 0 }
};

sKeyString gGroperZTestModeStrings[6] =
{
    { eGROPER_ZTEST_NEVER, "NEVER", 0 },
    { eGROPER_ZTEST_ALWAYS, "ALWAYS", 0 },
    { eGROPER_ZTEST_GEQUAL, "GEQUAL", 0 },
    { eGROPER_ZTEST_GREATER, "GREATER", 0 },
    { eGROPER_ZTEST_LEQUAL, "LEQUAL", 0 },
    { eGROPER_ZTEST_LESS, "LESS", 0 }
};

/// Offset of a pass member inside its render settings.
#define GROPER_SETTINGS(member) (offsetof(cGroperPass, mSettings) + offsetof(cGroperMaterialSettings, member))

sLionMemberToken gGroperTokens[2] =
{
    { eLMT_STRING, NULL, offsetof(cGroper, mpName), "NAME", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

sLionMemberToken gGroperBindGroupTokens[6] =
{
    { eLMT_FLAG, (void *)cGroperBindGroup::eFLAG_GLOBAL, offsetof(cGroperBindGroup, mFlags), "FLAG_GLOBAL", 0 },
    { eLMT_FLAG, (void *)cGroperBindGroup::eFLAG_INSTANCING, offsetof(cGroperBindGroup, mFlags), "FLAG_INSTANCING", 0 },
    { eLMT_FLAG, (void *)cGroperBindGroup::eFLAG_BASEMATERIAL, offsetof(cGroperBindGroup, mFlags), "FLAG_BASEMATERIAL", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperBindGroup, mpBaseTexture), "BASE_TEXTURE", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperBindGroup, mpScubiNode), "SCUBI_NODE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

sLionMemberToken gGroperBindingTokens[4] =
{
    { eLMT_FLAG, (void *)cGroperBinding::eFLAG_CROSSFADE, offsetof(cGroperBinding, mFlags), "FLAG_CROSSFADE", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperBinding, mCrossFadeTime), "CROSSFADETIME", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperBinding, mpScubiVar), "SCUBI_VAR", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

sLionMemberToken gGroperPassTokens[59] =
{
    { eLMT_U8, &gGroperAlphaTestModeTokenTable, GROPER_SETTINGS(mAlphaTestMode), "ALPHATESTMODE", 0 },
    { eLMT_U16, &gGroperBlendModeTokenTable, GROPER_SETTINGS(mBlendMode), "BLENDMODE", 0 },
    { eLMT_U32, &gGroperSurfaceTokenTable, GROPER_SETTINGS(mSurface), "SURFACE", 0 },
    { eLMT_U8, &gGroperTextureModeTokenTable, GROPER_SETTINGS(mTextureMode), "TEXTUREMODE", 0 },
    { eLMT_U8, &gGroperZTestModeTokenTable, GROPER_SETTINGS(mZTestMode), "ZTESTMODE", 0 },
    { eLMT_U16, &gGroperCullTypeTokenTable, offsetof(cGroperPass, mCullType), "CULLTYPE", 0 },
    { eLMT_U8, &gGroperGropeTypeTokenTable, offsetof(cGroperPass, mAlphaGrope), "ALPHAGROPE", 0 },
    { eLMT_U8, &gGroperGropeTypeTokenTable, offsetof(cGroperPass, mAlphaTestGrope), "ALPHATESTGROPE", 0 },
    { eLMT_U8, &gGroperGropeTypeTokenTable, offsetof(cGroperPass, mMipMapBiasGrope), "MIPMAPBIASGROPE", 0 },
    { eLMT_U8, &gGroperGropeTypeTokenTable, offsetof(cGroperPass, mRGBGrope), "RGBGROPE", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_ALPHATESTENABLE, GROPER_SETTINGS(mFlags), "FLAG_ALPHATESTENABLE", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_ALPHAWRITEDISABLE, GROPER_SETTINGS(mFlags), "FLAG_ALPHAWRITEDISABLE", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_BIND, GROPER_SETTINGS(mFlags), "FLAG_BIND", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_LAYERGROUP, GROPER_SETTINGS(mFlags), "FLAG_LAYERGROUP", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_RGBWRITEDISABLE, GROPER_SETTINGS(mFlags), "FLAG_RGBWRITEDISABLE", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_VERTEXMOD, GROPER_SETTINGS(mFlags), "FLAG_VERTEXMOD", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_WRAPU, GROPER_SETTINGS(mFlags), "FLAG_WRAPU", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_WRAPV, GROPER_SETTINGS(mFlags), "FLAG_WRAPV", 0 },
    { eLMT_FLAG, (void *)cGroperMaterialSettings::eFLAG_ZWRITE, GROPER_SETTINGS(mFlags), "FLAG_ZWRITE", 0 },
    { eLMT_U8, NULL, GROPER_SETTINGS(mAlphaTestValue), "ALPHATESTVALUE", 0 },
    { eLMT_U16, NULL, GROPER_SETTINGS(mBindWidth), "BINDWIDTH", 0 },
    { eLMT_U16, NULL, GROPER_SETTINGS(mBindHeight), "BINDHEIGHT", 0 },
    { eLMT_S32, NULL, GROPER_SETTINGS(mLayer), "LAYER", 0 },
    { eLMT_FP32, NULL, GROPER_SETTINGS(mMipMapBias), "MIPMAPBIAS", 0 },
    { eLMT_STRING, NULL, GROPER_SETTINGS(mpLayerGroupName), "LAYERGROUPNAME", 0 },
    { eLMT_STRING, NULL, GROPER_SETTINGS(mpRenderRegionName), "RENDERREGIONNAME", 0 },
    { eLMT_S32, NULL, GROPER_SETTINGS(mZBias), "ZBIAS", 0 },
    { eLMT_FLAG, (void *)0x01, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE0_BASE", 0 },
    { eLMT_FLAG, (void *)0x02, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE1_BASE", 0 },
    { eLMT_FLAG, (void *)0x04, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE2_BASE", 0 },
    { eLMT_FLAG, (void *)0x08, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE3_BASE", 0 },
    { eLMT_FLAG, (void *)0x10, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE4_BASE", 0 },
    { eLMT_FLAG, (void *)0x20, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE5_BASE", 0 },
    { eLMT_FLAG, (void *)0x40, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE6_BASE", 0 },
    { eLMT_FLAG, (void *)0x80, offsetof(cGroperPass, mTextureBaseFlags), "FLAG_TEXTURE7_BASE", 0 },
    { eLMT_FLAG, (void *)cGroperPass::eFLAG_DISABLED, offsetof(cGroperPass, mFlags), "FLAG_DISABLED", 0 },
    { eLMT_FLAG, (void *)cGroperPass::eFLAG_ANIM_PINGPONG, offsetof(cGroperPass, mFlags), "FLAG_ANIM_PINGPONG", 0 },
    { eLMT_FLAG, (void *)cGroperPass::eFLAG_INFINITE, offsetof(cGroperPass, mFlags), "FLAG_INFINITE", 0 },
    { eLMT_FLAG, (void *)cGroperPass::eFLAG_INTERFRAMEBLEND, offsetof(cGroperPass, mFlags), "FLAG_INTERFRAMEBLEND", 0 },
    { eLMT_FLAG, (void *)cGroperPass::eFLAG_LOOPING, offsetof(cGroperPass, mFlags), "FLAG_LOOPING", 0 },
    { eLMT_FLAG, (void *)cGroperPass::eFLAG_FOG, offsetof(cGroperPass, mFlags), "FLAG_FOG", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperPass, mAnimSpeed), "ANIMSPEED", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperPass, mDuration), "DURATION", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperPass, mFadeInTime), "FADEINTIME", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperPass, mFadeOutTime), "FADEOUTTIME", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperPass, mLoopTime), "LOOPTIME", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperPass, mPauseTime), "PAUSETIME", 0 },
    { eLMT_RGBA, NULL, offsetof(cGroperPass, mRGBA0), "RGBA0", 0 },
    { eLMT_RGBA, NULL, offsetof(cGroperPass, mRGBA1), "RGBA1", 0 },
    { eLMT_U8, NULL, offsetof(cGroperPass, mTextureCount), "TEXTURECOUNT", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[0]), "TEXTURE0", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[1]), "TEXTURE1", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[2]), "TEXTURE2", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[3]), "TEXTURE3", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[4]), "TEXTURE4", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[5]), "TEXTURE5", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[6]), "TEXTURE6", 0 },
    { eLMT_STRING, NULL, offsetof(cGroperPass, mpTextureNames[7]), "TEXTURE7", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

sLionMemberToken gGroperStateTokens[2] =
{
    { eLMT_STRING, NULL, offsetof(cGroperState, mpGroperName), "GROPER", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

sLionMemberToken gGroperUVTokens[9] =
{
    { eLMT_U32, &gGroperUVTypeTokenTable, offsetof(cGroperUV, mType), "TYPE", 0 },
    { eLMT_MATRIX, NULL, offsetof(cGroperUV, mMatrix), "MATRIX", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperUV, mBaseU), "BASEU", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperUV, mBaseV), "BASEV", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperUV, mSpeedU), "SPEEDU", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperUV, mSpeedV), "SPEEDV", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperUV, mQuantiseU), "QUANTISEU", 0 },
    { eLMT_FP32, NULL, offsetof(cGroperUV, mQuantiseV), "QUANTISEV", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

sLionMemberToken gGroperWaveTokens[14] =
{
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mAmp), "AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mBase), "BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMin), "CLAMP_MIN", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMax), "CLAMP_MAX", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mFreq), "FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mPhase), "PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mAmpVariance), "AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mBaseVariance), "BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMinVariance), "CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMaxVariance), "CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mFreqVariance), "FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mPhaseVariance), "PHASE_VARIANCE", 0 },
    { eLMT_U32, &gGroperWaveTypeTokenTable, offsetof(cParticleWaveForm, mType), "TYPE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

#undef GROPER_SETTINGS

// The tables hash their strings when constructed (dynamic initializers 0x841F7C20 to 0x841F7E60 for
// the key string tables, 0x841F7EA0 to 0x841F7FF0 for the token tables, which also register their
// destructors).
cKeyStringTable gGroperAlphaTestModeTokenTable(gGroperAlphaTestModeStrings, 8);
cKeyStringTable gGroperBlendModeTokenTable(gGroperBlendModeStrings, eGROPER_BLEND_COUNT);
cKeyStringTable gGroperCullTypeTokenTable(gGroperCullTypeStrings, 4);
cKeyStringTable gGroperGropeTypeTokenTable(gGroperGropeTypeStrings, 3);
cKeyStringTable gGroperPassWaveTokenTable(gGroperPassWaveStrings, eGROPER_PASSWAVE_COUNT);
cKeyStringTable gGroperSurfaceTokenTable(gGroperSurfaceStrings, 2);
cKeyStringTable gGroperTextureModeTokenTable(gGroperTextureModeStrings, 8);
cKeyStringTable gGroperUVTypeTokenTable(gGroperUVTypeStrings, 6);
cKeyStringTable gGroperWaveTypeTokenTable(gGroperWaveTypeStrings, 8);
cKeyStringTable gGroperZTestModeTokenTable(gGroperZTestModeStrings, 6);

cLionTokenTable gGroperTokenTable(gGroperTokens);
cLionTokenTable gGroperBindGroupTokenTable(gGroperBindGroupTokens);
cLionTokenTable gGroperBindingTokenTable(gGroperBindingTokens);
cLionTokenTable gGroperPassTokenTable(gGroperPassTokens);
cLionTokenTable gGroperStateTokenTable(gGroperStateTokens);
cLionTokenTable gGroperUVTokenTable(gGroperUVTokens);
cLionTokenTable gGroperWaveTokenTable(gGroperWaveTokens);

cGroper *mpGropers;
cGroperBindGroup *mpBindGroups;
cGroperMaterial mMaterials[kMAX_MATERIALS];
unsigned int mMaterialActiveFlags[kMAX_MATERIALS / 32];
EA::Allocator::ITaggedAllocator *mpAllocator;
iGroper *mpRenderer;
unsigned int mDisabledFlag;
unsigned int mMaterialIndexLast;

/**
  \brief Whether a material slot is in use.
  \param aMaterial  The material index.
  \return           1 when it is in use, else 0.
*/
// 0x831D7F28
unsigned int GetMaterialActiveFlag(const unsigned short aMaterial)
{
    return (mMaterialActiveFlags[aMaterial >> 5] >> (aMaterial & 31)) & 1;
}

// 0x831D7F50
void SetMaterialActiveFlag(const unsigned short aMaterial)
{
    mMaterialActiveFlags[aMaterial >> 5] |= 1 << (aMaterial & 31);
}

// 0x831D7F80
void ClearMaterialActiveFlag(const unsigned short aMaterial)
{
    mMaterialActiveFlags[aMaterial >> 5] &= ~(1 << (aMaterial & 31));
}

// 0x831D7FB0
EA::Allocator::ITaggedAllocator *GetpAllocator()
{
    return mpAllocator;
}

/**
  \brief Stops cGroperIterator::Init from building passes (textures then draw with their base material).
*/
// 0x831D7FC0
void Disable()
{
    mDisabledFlag = 1;
}

// 0x831D7FD0
void Enable()
{
    mDisabledFlag = 0;
}

// 0x831D7FE0
void SetpRenderer(iGroper *apRenderer)
{
    mpRenderer = apRenderer;
}

/**
  \brief Starts the groper system: no renderer, gropers or bind groups, every material slot free.
  \param apAllocator  The allocator of everything the gropers allocate.
*/
// 0x831DAAE8
void AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpRenderer = NULL;
    mpBindGroups = NULL;
    mpGropers = NULL;

    for (unsigned int index = 0; index < kMAX_MATERIALS; ++index)
    {
        mMaterials[index].Init();
        ClearMaterialActiveFlag(index);
    }
}

// 0x831DADD0
void AppDeInit()
{
    for (unsigned int index = 0; index < kMAX_MATERIALS; ++index)
    {
        mMaterials[index].DeInit();
        ClearMaterialActiveFlag(index);
    }
}

/**
  \brief Allocates an empty bind group.
  \return  The bind group (NULL when out of memory).
*/
// 0x831DAE10
cGroperBindGroup *BindGroupCreate()
{
#line 530
    cGroperBindGroup *pBindGroup = (cGroperBindGroup *)GROPERS_ALLOC(sizeof(cGroperBindGroup));

    if (pBindGroup != NULL)
    {
        pBindGroup->Init();
    }

    return pBindGroup;
}

/**
  \brief Attaches a bind group: finds its states' gropers, gives every registered texture it matches
         (and that has no instance yet) an instance of it, and adds it to the bind group list.
  \param apBindGroup  The bind group.
*/
// 0x831DCFC0
void BindGroupAttach(cGroperBindGroup *apBindGroup)
{
    if (apBindGroup == NULL)
    {
        return;
    }

    for (unsigned int bindingIndex = 0; bindingIndex < apBindGroup->mBindingCount; ++bindingIndex)
    {
        cGroperBinding &binding = apBindGroup->mpBindings[bindingIndex];

        for (unsigned int stateIndex = 0; stateIndex < binding.mStateCount; ++stateIndex)
        {
            binding.mpStates[stateIndex].mpGroper = GroperFind(binding.mpStates[stateIndex].mGroperHash);
        }
    }

    for (unsigned short materialIndex = 0; materialIndex < kMAX_MATERIALS; ++materialIndex)
    {
        cGroperMaterial &material = mMaterials[materialIndex];

        if (GetMaterialActiveFlag(materialIndex) && material.mpInstance == NULL &&
            apBindGroup->mBaseTextureHash == material.mHash &&
            (mpRenderer->IsBindGroupMatch(material.mpUserData, apBindGroup) ||
             (apBindGroup->mFlags & cGroperBindGroup::eFLAG_GLOBAL)))
        {
            InstanceDestroy(material.mpInstance);
            material.mpInstance = NULL;
            material.mpInstance = InstanceCreate(&material, apBindGroup);
        }
    }

    apBindGroup->mpNext = mpBindGroups;
    mpBindGroups = apBindGroup;
}

/**
  \brief Detaches a bind group: destroys its instances and takes it out of the bind group list.
  \param apBindGroup  The bind group.
*/
// 0x831DD158
void BindGroupDetach(cGroperBindGroup *apBindGroup)
{
    if (apBindGroup == NULL)
    {
        return;
    }

    for (unsigned short materialIndex = 0; materialIndex < kMAX_MATERIALS; ++materialIndex)
    {
        if (GetMaterialActiveFlag(materialIndex))
        {
            cGroperInstance *pInstance = mMaterials[materialIndex].mpInstance;

            if (pInstance != NULL && pInstance->mpBindGroup == apBindGroup)
            {
                InstanceDestroy(pInstance);
                mMaterials[materialIndex].mpInstance = NULL;
            }
        }
    }

    // The walk also stops at a bind group linked to itself, which is then the one unlinked.
    cGroperBindGroup **ppLink = &mpBindGroups;
    cGroperBindGroup *pBindGroup = *ppLink;

    while (pBindGroup != NULL && pBindGroup != apBindGroup && pBindGroup->mpNext != pBindGroup)
    {
        ppLink = &pBindGroup->mpNext;
        pBindGroup = *ppLink;
    }

    if (pBindGroup != NULL)
    {
        *ppLink = pBindGroup->mpNext;
        pBindGroup->mpNext = NULL;
    }
}

/**
  \brief Writes a bind group as text (its bindings and their states).
  \param apBindGroup  The bind group.
  \param apWriter     Where the text goes.
*/
// 0x831D7FF0
void BindGroupTextSave(cGroperBindGroup *apBindGroup, iLionTokeniserWriter *apWriter)
{
    if (apBindGroup == NULL || apWriter == NULL)
    {
        return;
    }

    // The chunk names are left empty.
    apWriter->Write("<GROPER_BINDGROUP name=\"");
    apWriter->Write("\">\n");
    apWriter->Write("{\n");
    gGroperBindGroupTokenTable.StructWrite(apBindGroup, apWriter);

    for (unsigned int bindingIndex = 0; bindingIndex < apBindGroup->mBindingCount; ++bindingIndex)
    {
        apWriter->Write("<GROPER_BINDING name=\"");
        apWriter->Write("\">\n");
        apWriter->Write("{\n");

        cGroperBinding *pBinding = &apBindGroup->mpBindings[bindingIndex];
        gGroperBindingTokenTable.StructWrite(pBinding, apWriter);

        if (pBinding->mpStates != NULL)
        {
            for (unsigned int stateIndex = 0; stateIndex < pBinding->mStateCount; ++stateIndex)
            {
                apWriter->Write("<GROPER_STATE name=\"");
                apWriter->Write("\">\n");
                apWriter->Write("{\n");
                gGroperStateTokenTable.StructWrite(&pBinding->mpStates[stateIndex], apWriter);
                apWriter->Write("}\n");
            }
        }

        apWriter->Write("}\n");
    }

    apWriter->Write("}\n");
}

/**
  \brief Finds the bind group of a registered texture: one with the texture's name as its base texture
         that the renderer matches with the texture's user data, or that is global.
  \param apMaterial  The registered texture.
  \return            The bind group, NULL when there is none.
*/
// 0x831D81F0
cGroperBindGroup *BindGroupFind(cGroperMaterial *apMaterial)
{
    for (cGroperBindGroup *pBindGroup = mpBindGroups; pBindGroup != NULL; pBindGroup = pBindGroup->mpNext)
    {
        if (pBindGroup->mBaseTextureHash == apMaterial->mHash &&
            (mpRenderer->IsBindGroupMatch(apMaterial->mpUserData, pBindGroup) ||
             (pBindGroup->mFlags & cGroperBindGroup::eFLAG_GLOBAL)))
        {
            return pBindGroup;
        }
    }

    return NULL;
}

/**
  \brief The base material of a registered texture.
  \param aMaterial  The material index.
  \return           Its base material, 0 for an index out of range.
*/
// 0x831D8280
unsigned int GetBaseMaterial(unsigned short aMaterial)
{
    unsigned int baseMaterial = 0;

    if (aMaterial < kMAX_MATERIALS)
    {
        baseMaterial = mMaterials[aMaterial].mBaseMaterial;
    }

    return baseMaterial;
}

/**
  \brief Attaches a groper: adds it to the groper list, loads its textures and makes its materials for
         every instance whose binding states name it.
  \param apGroper  The groper.
*/
// 0x831DD248
void GroperAttach(cGroper *apGroper)
{
    if (apGroper == NULL)
    {
        return;
    }

    apGroper->mpNext = mpGropers;
    mpGropers = apGroper;
    GroperTexturesLoad(apGroper);

    for (cGroperBindGroup *pBindGroup = mpBindGroups; pBindGroup != NULL; pBindGroup = pBindGroup->mpNext)
    {
        for (unsigned int bindingIndex = 0; bindingIndex < pBindGroup->mBindingCount; ++bindingIndex)
        {
            cGroperBinding &binding = pBindGroup->mpBindings[bindingIndex];

            for (unsigned int stateIndex = 0; stateIndex < binding.mStateCount; ++stateIndex)
            {
                cGroperState &state = binding.mpStates[stateIndex];

                if (state.mpGroper == NULL && state.mGroperHash == apGroper->mHash)
                {
                    state.mpGroper = apGroper;

                    for (cGroperInstance *pInstance = pBindGroup->mpInstances; pInstance != NULL; pInstance = pInstance->mpNext)
                    {
                        const cGroperMaterial *pMaterial = pInstance->mpMaterial;
                        pInstance->mpControls[bindingIndex].mppMaterials[stateIndex] =
                            GroperMaterialsLoad(apGroper, pMaterial->mpName, pMaterial->mType, pMaterial->mFlags,
                                                pMaterial->mTexture, pMaterial->mValue);
                    }
                }
            }
        }
    }
}

/**
  \brief Detaches a groper: frees the materials made for it, unloads its textures and takes it out of
         the groper list.
  \param apGroper  The groper.
*/
// 0x831DD370
void GroperDetach(cGroper *apGroper)
{
    if (apGroper == NULL)
    {
        return;
    }

    for (cGroperBindGroup *pBindGroup = mpBindGroups; pBindGroup != NULL; pBindGroup = pBindGroup->mpNext)
    {
        for (unsigned int bindingIndex = 0; bindingIndex < pBindGroup->mBindingCount; ++bindingIndex)
        {
            cGroperBinding &binding = pBindGroup->mpBindings[bindingIndex];

            for (unsigned int stateIndex = 0; stateIndex < binding.mStateCount; ++stateIndex)
            {
                cGroperState &state = binding.mpStates[stateIndex];

                if (state.mpGroper == apGroper)
                {
                    // Kept from the shipped code: the state is set to the groper it already has.
                    state.mpGroper = apGroper;

                    for (cGroperInstance *pInstance = pBindGroup->mpInstances; pInstance != NULL; pInstance = pInstance->mpNext)
                    {
                        GroperMaterialsUnLoad(apGroper, pInstance->mpControls[bindingIndex].mppMaterials[stateIndex]);
                    }

                    state.mpGroper = NULL;
                }
            }
        }
    }

    GroperTexturesUnLoad(apGroper);

    // The walk also stops at a groper linked to itself, which is then the one unlinked.
    cGroper **ppLink = &mpGropers;
    cGroper *pGroper = *ppLink;

    while (pGroper != NULL && pGroper != apGroper && pGroper->mpNext != pGroper)
    {
        ppLink = &pGroper->mpNext;
        pGroper = *ppLink;
    }

    if (pGroper != NULL)
    {
        *ppLink = pGroper->mpNext;
        pGroper->mpNext = NULL;
    }
}

/**
  \brief Allocates a groper with its passes, each pass initialised.
  \param aPassCount  Number of passes.
  \return            The groper (NULL when out of memory).
*/
// 0x831DD4C8
cGroper *GroperCreate(unsigned int aPassCount)
{
#line 999
    cGroper *pGroper = (cGroper *)GROPERS_ALLOC(sizeof(cGroper));

    if (pGroper != NULL)
    {
        pGroper->Init();
        pGroper->mPassCount = aPassCount;

        if (aPassCount != 0)
        {
#line 1006
            pGroper->mpPasses = (cGroperPass *)GROPERS_ALLOC(sizeof(cGroperPass) * aPassCount);

            for (unsigned int passIndex = 0; passIndex < aPassCount; ++passIndex)
            {
                pGroper->mpPasses[passIndex].Init();
            }
        }
    }

    return pGroper;
}

/**
  \brief Detaches and frees a groper.
  \param apGroper  The groper.
*/
// 0x831DD588
void GroperDestroy(cGroper *apGroper)
{
    if (apGroper != NULL)
    {
        GroperDetach(apGroper);
        apGroper->DeInit();
        GROPERS_FREE(apGroper);
    }
}

/**
  \brief Finds an attached groper by name.
  \param aHash  ELFHASH of the name.
  \return       The groper, NULL when there is none.
*/
// 0x831D82B0
cGroper *GroperFind(unsigned int aHash)
{
    cGroper *pGroper;

    for (pGroper = mpGropers; pGroper != NULL; pGroper = pGroper->mpNext)
    {
        if (pGroper->mHash == aHash)
        {
            break;
        }
    }

    return pGroper;
}

/**
  \brief Loads the textures of a groper's frames (frames that use the material's texture get none).
  \param apGroper  The groper.
*/
// 0x831D82E0
void GroperTexturesLoad(cGroper *apGroper)
{
    for (unsigned int passIndex = 0; passIndex < apGroper->mPassCount; ++passIndex)
    {
        for (unsigned int textureIndex = 0; textureIndex < apGroper->mpPasses[passIndex].mTextureCount; ++textureIndex)
        {
            if (apGroper->mpPasses[passIndex].mTextureBaseFlags & (1 << textureIndex))
            {
                apGroper->mpPasses[passIndex].mTextures[textureIndex] = 0;
            }
            else
            {
                apGroper->mpPasses[passIndex].mTextures[textureIndex] =
                    mpRenderer->TextureLoad(apGroper->mpPasses[passIndex].mpTextureNames[textureIndex],
                                            &apGroper->mpPasses[passIndex].mSettings);
            }
        }
    }
}

// 0x831D83D0
void GroperTexturesUnLoad(cGroper *apGroper)
{
    for (unsigned int passIndex = 0; passIndex < apGroper->mPassCount; ++passIndex)
    {
        for (unsigned int textureIndex = 0; textureIndex < apGroper->mpPasses[passIndex].mTextureCount; ++textureIndex)
        {
            mpRenderer->TextureUnLoad(apGroper->mpPasses[passIndex].mTextures[textureIndex]);
            apGroper->mpPasses[passIndex].mTextures[textureIndex] = 0;
        }
    }
}

/**
  \brief Makes the materials of every frame of a groper for one registered texture.
  \param apGroper      The groper.
  \param apName        The registered texture's name.
  \param aType         Its type.
  \param aFlags        Its flags.
  \param aBaseTexture  Its texture, for the frames that use it.
  \param aValue        Its value.
  \return              The materials, one per frame of every pass (NULL when the groper has none).
*/
// 0x831DAE88
unsigned int *GroperMaterialsLoad(cGroper *apGroper, const char *apName, int aType, unsigned int aFlags,
                                  unsigned int aBaseTexture, float aValue)
{
    unsigned int materialIndex = 0;
    unsigned int *pMaterials = NULL;

    if (apGroper != NULL)
    {
        const unsigned int materialCount = apGroper->GetTextureCount();

        if (materialCount != 0)
        {
#line 1121
            pMaterials = (unsigned int *)GROPERS_ALLOC(sizeof(unsigned int) * materialCount);

            for (unsigned int passIndex = 0; passIndex < apGroper->mPassCount; ++passIndex)
            {
                cGroperPass &pass = apGroper->mpPasses[passIndex];

                for (unsigned int textureIndex = 0; textureIndex < pass.mTextureCount; ++textureIndex)
                {
                    unsigned int texture = aBaseTexture;

                    if ((pass.mTextureBaseFlags & (1 << textureIndex)) == 0)
                    {
                        texture = pass.mTextures[textureIndex];
                    }

                    pMaterials[materialIndex] = mpRenderer->MaterialCreate(texture, &pass.mSettings, apName, aType,
                                                                           aFlags, aValue, &pMaterials[materialIndex]);
                    ++materialIndex;
                }
            }
        }
    }

    return pMaterials;
}

/**
  \brief Frees the materials GroperMaterialsLoad made.
  \param apGroper     The groper they were made for.
  \param apMaterials  The materials.
*/
// 0x831DB000
void GroperMaterialsUnLoad(cGroper *apGroper, unsigned int *apMaterials)
{
    if (apMaterials == NULL || apGroper == NULL)
    {
        return;
    }

    const unsigned int materialCount = apGroper->GetTextureCount();

    for (unsigned int materialIndex = 0; materialIndex < materialCount; ++materialIndex)
    {
        mpRenderer->MaterialDestroy(apMaterials[materialIndex]);
        apMaterials[materialIndex] = 0;
    }

    GROPERS_FREE(apMaterials);
}

/**
  \brief Makes a registered texture's instance of a bind group: a control per binding, with the
         materials of every state's groper, and adds it to the bind group's instances.
  \param apMaterial   The registered texture.
  \param apBindGroup  The bind group.
  \return             The instance (NULL without a texture or bind group, or out of memory).
*/
// 0x831DB0C0
cGroperInstance *InstanceCreate(cGroperMaterial *apMaterial, cGroperBindGroup *apBindGroup)
{
    cGroperInstance *pInstance = NULL;

    if (apMaterial != NULL && apBindGroup != NULL)
    {
#line 1228
        pInstance = (cGroperInstance *)GROPERS_ALLOC(sizeof(cGroperInstance));

        if (pInstance != NULL)
        {
            pInstance->mpBindGroup = apBindGroup;
            pInstance->mpMaterial = apMaterial;
            pInstance->mpControls = NULL;
            pInstance->mpNext = NULL;
#line 1234
            pInstance->mpControls = (cGroperControl *)GROPERS_ALLOC(sizeof(cGroperControl) * apBindGroup->mBindingCount);

            for (unsigned int bindingIndex = 0; bindingIndex < apBindGroup->mBindingCount; ++bindingIndex)
            {
                cGroperControl &control = pInstance->mpControls[bindingIndex];
                control.Init();

                cGroperBinding *pBinding = &apBindGroup->mpBindings[bindingIndex];
                control.mpBinding = pBinding;
#line 1244
                control.mppMaterials = (unsigned int **)GROPERS_ALLOC(sizeof(unsigned int *) * pBinding->mStateCount);

                if (control.mppMaterials != NULL)
                {
                    for (unsigned int stateIndex = 0; stateIndex < pBinding->mStateCount; ++stateIndex)
                    {
                        control.mppMaterials[stateIndex] =
                            GroperMaterialsLoad(pBinding->mpStates[stateIndex].mpGroper, apMaterial->mpName, apMaterial->mType,
                                                apMaterial->mFlags, apMaterial->mTexture, apMaterial->mValue);
                    }
                }

                control.mRendererState = mpRenderer->ControlStateCreate(apMaterial->mpUserData, apBindGroup, pBinding);
                control.mRendererData = mpRenderer->ControlDataCreate(apMaterial->mpUserData, apBindGroup, pBinding);
            }

            pInstance->mpNext = apBindGroup->mpInstances;
            apBindGroup->mpInstances = pInstance;
        }
    }

    return pInstance;
}

/**
  \brief Frees an instance: its controls' materials and renderer data, and takes it out of its bind
         group's instances.
  \param apInstance  The instance.
*/
// 0x831DB2E8
void InstanceDestroy(cGroperInstance *apInstance)
{
    if (apInstance == NULL)
    {
        return;
    }

    for (unsigned int bindingIndex = 0; bindingIndex < apInstance->mpBindGroup->mBindingCount; ++bindingIndex)
    {
        cGroperControl &control = apInstance->mpControls[bindingIndex];
        cGroperBinding &binding = apInstance->mpBindGroup->mpBindings[bindingIndex];

        if (control.mppMaterials != NULL)
        {
            for (unsigned int stateIndex = 0; stateIndex < binding.mStateCount; ++stateIndex)
            {
                GroperMaterialsUnLoad(binding.mpStates[stateIndex].mpGroper, control.mppMaterials[stateIndex]);
                control.mppMaterials[stateIndex] = NULL;
            }

            GROPERS_FREE(control.mppMaterials);
            control.mppMaterials = NULL;
        }

        mpRenderer->ControlStateDestroy(control.mRendererState);
        mpRenderer->ControlDataDestroy(control.mRendererData);
    }

    cGroperBindGroup *pBindGroup = apInstance->mpBindGroup;

    if (pBindGroup != NULL)
    {
        // The walk also stops at an instance linked to itself, which is then the one unlinked.
        cGroperInstance **ppLink = &pBindGroup->mpInstances;

        if (*ppLink != NULL)
        {
            cGroperInstance *pInstance = *ppLink;

            while (pInstance != apInstance && pInstance->mpNext != pInstance)
            {
                ppLink = &pInstance->mpNext;
                pInstance = *ppLink;

                if (pInstance == NULL)
                {
                    break;
                }
            }

            if (pInstance != NULL)
            {
                *ppLink = pInstance->mpNext;
                pInstance->mpNext = NULL;
            }
        }

        apInstance->mpBindGroup = NULL;
    }

    GROPERS_FREE(apInstance->mpControls);
    apInstance->mpControls = NULL;
    GROPERS_FREE(apInstance);
}

/**
  \brief Finds a registered texture.
  \param aHash       ELFHASH of the texture name.
  \param aType       Its type.
  \param aFlags      Its flags.
  \param apUserData  Its user data.
  \return            The material index, 0 when there is none.
*/
// 0x831D8470
unsigned short TextureFind(unsigned int aHash, int aType, unsigned int aFlags, void *apUserData)
{
    for (unsigned short materialIndex = 0; materialIndex < kMAX_MATERIALS; ++materialIndex)
    {
        if (GetMaterialActiveFlag(materialIndex) && mMaterials[materialIndex].mHash == aHash &&
            mMaterials[materialIndex].mType == aType && mMaterials[materialIndex].mFlags == aFlags &&
            mMaterials[materialIndex].mpUserData == apUserData)
        {
            return materialIndex;
        }
    }

    return 0;
}

/**
  \brief Finds a free material slot, starting at the word of flags last used.
  \return  The material index, 0 when every slot is in use (slot 0 is never handed out).
*/
// 0x831D8518
unsigned short TextureGetFree()
{
    unsigned short wordIndex = (unsigned short)mMaterialIndexLast;

    for (unsigned short wordsLeft = kMAX_MATERIALS / 32; wordsLeft != 0; --wordsLeft)
    {
        unsigned int activeFlags = mMaterialActiveFlags[wordIndex];

        if (activeFlags != 0xFFFFFFFF)
        {
            mMaterialIndexLast = wordIndex;

            for (unsigned short bit = 0; bit < 32; ++bit)
            {
                if ((activeFlags & 1) == 0)
                {
                    const unsigned short materialIndex = wordIndex * 32 + bit;

                    if (materialIndex != 0)
                    {
                        return materialIndex;
                    }
                }

                activeFlags >>= 1;
            }
        }

        if (++wordIndex >= kMAX_MATERIALS / 32)
        {
            wordIndex = 0;
        }
    }

    return 0;
}

/**
  \brief Registers a texture: loads it, makes its base (and light map) material and its instance of the
         bind group that matches it.
  \param apTextureName  The texture to load (its name's hash identifies the registered texture).
  \param apName         The name handed to the renderer's materials.
  \param aType          Type handed to the renderer's materials.
  \param aFlags         cGroperMaterial flags.
  \param apUserData     The renderer's data for the texture.
  \param aValue         Value handed to the renderer's materials.
  \return               The material index, 0 when no slot is free.
*/
// 0x831DB4B8
unsigned short TextureRegister(const char *apTextureName, const char *apName, int aType, unsigned int aFlags,
                               void *apUserData, float aValue)
{
    const unsigned int hash = ELFHASH::BuildHash(apTextureName, 0);
    const unsigned short materialIndex = TextureGetFree();

    if (materialIndex != 0)
    {
        mMaterials[materialIndex].Init();
        mMaterials[materialIndex].mValue = aValue;
        mMaterials[materialIndex].mHash = hash;
        mMaterials[materialIndex].mpName = apName;
        mMaterials[materialIndex].mpUserData = apUserData;
        mMaterials[materialIndex].mFlags = aFlags;
        mMaterials[materialIndex].mType = aType;
        mMaterials[materialIndex].mRefCount = 1;
        mMaterials[materialIndex].mTexture = mpRenderer->TextureLoad(apTextureName, NULL);
        mMaterials[materialIndex].mBaseMaterial =
            mpRenderer->MaterialCreate(mMaterials[materialIndex].mTexture, NULL, apName, aType, 0, aValue,
                                       &mMaterials[materialIndex].mBaseMaterial);

        if (aFlags & cGroperMaterial::eFLAG_LIGHTMAP)
        {
            mMaterials[materialIndex].mLightMapMaterial =
                mpRenderer->MaterialCreate(mMaterials[materialIndex].mTexture, NULL, apName, aType - 1, 1, aValue,
                                           &mMaterials[materialIndex].mLightMapMaterial);
        }

        SetMaterialActiveFlag(materialIndex);
        mMaterials[materialIndex].mpInstance =
            InstanceCreate(&mMaterials[materialIndex], BindGroupFind(&mMaterials[materialIndex]));
    }

    return materialIndex;
}

/**
  \brief Drops a reference to a registered texture; the last one frees its instance, materials and
         texture and the slot.
  \param aMaterial  The material index.
*/
// 0x831DB688
void TextureUnRegister(unsigned short aMaterial)
{
    if (aMaterial >= kMAX_MATERIALS)
    {
        return;
    }

    if (--mMaterials[aMaterial].mRefCount <= 0)
    {
        mMaterialIndexLast = aMaterial >> 5;
        ClearMaterialActiveFlag(aMaterial);
        InstanceDestroy(mMaterials[aMaterial].mpInstance);
        mMaterials[aMaterial].mpInstance = NULL;
        mpRenderer->MaterialDestroy(mMaterials[aMaterial].mBaseMaterial);

        if (mMaterials[aMaterial].mLightMapMaterial != 0)
        {
            mpRenderer->MaterialDestroy(mMaterials[aMaterial].mLightMapMaterial);
        }

        mpRenderer->TextureUnLoad(mMaterials[aMaterial].mTexture);
        mMaterials[aMaterial].mBaseMaterial = 0;
        mMaterials[aMaterial].mTexture = 0;
        mMaterials[aMaterial].mLightMapMaterial = 0;
    }
}

/**
  \brief Reads a groper from text (a GROPER chunk with GROPER_PASS, GROPER_UV and WAVEFORM chunks) and
         attaches it; passes flagged disabled are dropped.
  \param apText      The text.
  \param aSize       Its length.
  \param aPosition   Where to start; left after the text read.
  \return            The groper.
*/
// 0x831DD5E8
cGroper *GroperTextLoad(const char *apText, unsigned int aSize, unsigned int &aPosition)
{
    unsigned int state = eTEXT_NONE;
    cGroper *pGroper = NULL;
    cGroperPass *pPass = NULL;
    cGroperUV *pUV = NULL;
    cParticleWaveForm *pWaveForm = NULL;
    unsigned int passIndex = 0;
    unsigned int uvIndex = 0;
    bool done = false;
    int depth = 0;
    cLionArgsParser args;

    while (aPosition < aSize && !done)
    {
        aPosition = args.BuildArgs(apText, aPosition, aSize);

        switch (state)
        {
        case eTEXT_NONE:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "GROPER") == 0)
                    {
                        pGroper = GroperCreate(args.GetChunkCount(apText, aPosition, aSize, "GROPER_PASS"));
                        passIndex = 0;
                        state = eTEXT_GROPER;
                        pPass = pGroper->mpPasses;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    done = --depth <= 0;
                }
            }
            break;

        case eTEXT_GROPER:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "GROPER_PASS") == 0)
                    {
                        pPass = &pGroper->mpPasses[passIndex];
                        uvIndex = 0;
                        pPass->UVsAlloc(args.GetChunkCount(apText, aPosition, aSize, "GROPER_UV"));
                        state = eTEXT_PASS;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    state = eTEXT_NONE;
                    pGroper->Build();
                }
                else
                {
                    gGroperTokenTable.MemberBuild(args, pGroper, mpAllocator);
                }
            }
            break;

        case eTEXT_PASS:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "GROPER_UV") == 0)
                    {
                        state = eTEXT_UV;
                        pUV = &pPass->mpUVs[uvIndex];
                    }
                    else if (xcore::stricmp(args.GetpArg(1), "WAVEFORM") == 0 &&
                             gGroperPassWaveTokenTable.IsStringInTable(args.GetpArg(4)))
                    {
                        pWaveForm = pPass->WaveFormAdd(gGroperPassWaveTokenTable.GetKey(args.GetpArg(4)));
                        state = eTEXT_PASS_WAVEFORM;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    pPass->Build();
                    ++passIndex;
                    state = eTEXT_GROPER;
                }
                else
                {
                    gGroperPassTokenTable.MemberBuild(args, pPass, mpAllocator);
                }
            }
            break;

        case eTEXT_UV:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "WAVEFORM") == 0)
                    {
                        pWaveForm = pUV->WaveFormAdd();
                        state = eTEXT_UV_WAVEFORM;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    ++uvIndex;
                    state = eTEXT_PASS;
                }
                else
                {
                    gGroperUVTokenTable.MemberBuild(args, pUV, mpAllocator);
                }
            }
            break;

        case eTEXT_PASS_WAVEFORM:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    state = eTEXT_PASS;
                }
                else
                {
                    gGroperWaveTokenTable.MemberBuild(args, pWaveForm, NULL);
                }
            }
            break;

        case eTEXT_UV_WAVEFORM:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    state = eTEXT_UV;
                }
                else
                {
                    gGroperWaveTokenTable.MemberBuild(args, pWaveForm, NULL);
                }
            }
            break;
        }
    }

    if (pGroper != NULL)
    {
        pGroper->Build();
        GroperAttach(pGroper);
    }

    // As shipped, this runs on a NULL groper too when the text had none.
    for (unsigned int index = 0; index < pGroper->mPassCount;)
    {
        cGroperPass *pDisabled = &pGroper->mpPasses[index];

        if (pDisabled->mFlags & cGroperPass::eFLAG_DISABLED)
        {
            pGroper->PassRemove(pDisabled);
        }
        else
        {
            ++index;
        }
    }

    return pGroper;
}

/**
  \brief Writes a groper as text (its passes with their wave forms and UV transforms).
  \param apGroper  The groper.
  \param apWriter  Where the text goes.
*/
// 0x831D85C8
void GroperTextSave(cGroper *apGroper, iLionTokeniserWriter *apWriter)
{
    if (apGroper == NULL)
    {
        return;
    }

    apWriter->Write("<GROPER name=\"");
    apWriter->Write(apGroper->mpName);
    apWriter->Write("\">\n");
    apWriter->Write("{\n");
    gGroperTokenTable.StructWrite(apGroper, apWriter);

    for (unsigned int passIndex = 0; passIndex < apGroper->mPassCount; ++passIndex)
    {
        apWriter->Write("<GROPER_PASS name=\"0\">\n");
        apWriter->Write("{\n");
        gGroperPassTokenTable.StructWrite(&apGroper->mpPasses[passIndex], apWriter);

        for (unsigned int wave = 0; wave < eGROPER_PASSWAVE_COUNT; ++wave)
        {
            if (apGroper->mpPasses[passIndex].mpWaveForms[wave] != NULL)
            {
                apWriter->Write("<WAVEFORM name=\"");
                apWriter->Write(gGroperPassWaveTokenTable.GetpString(wave));
                apWriter->Write("\">\n");
                apWriter->Write("{\n");
                gGroperWaveTokenTable.StructWrite(apGroper->mpPasses[passIndex].mpWaveForms[wave], apWriter);
                apWriter->Write("}\n");
            }
        }

        for (unsigned int uvIndex = 0; uvIndex < apGroper->mpPasses[passIndex].mUVCount; ++uvIndex)
        {
            apWriter->Write("<GROPER_UV name=\"0\">\n");
            apWriter->Write("{\n");
            gGroperUVTokenTable.StructWrite(&apGroper->mpPasses[passIndex].mpUVs[uvIndex], apWriter);

            if (apGroper->mpPasses[passIndex].mpUVs[uvIndex].mpWaveForm != NULL)
            {
                apWriter->Write("<WAVEFORM name=\"UV\">\n");
                apWriter->Write("{\n");
                gGroperWaveTokenTable.StructWrite(apGroper->mpPasses[passIndex].mpUVs[uvIndex].mpWaveForm, apWriter);
                apWriter->Write("}\n");
            }

            apWriter->Write("}\n");
        }

        apWriter->Write("}\n");
    }

    apWriter->Write("}\n");
}

// 0x831DDA20
void GroperUnLoad(cGroper *apGroper)
{
    if (apGroper != NULL)
    {
        GroperDestroy(apGroper);
    }
}

// 0x831D8900
cLionTokenTable *GetpGroperTokenTable()
{
    return &gGroperTokenTable;
}

// 0x831D8910
cLionTokenTable *GetpGroperBindGroupTokenTable()
{
    return &gGroperBindGroupTokenTable;
}

// 0x831D8920
cLionTokenTable *GetpGroperBindingTokenTable()
{
    return &gGroperBindingTokenTable;
}

// 0x831D8930
cLionTokenTable *GetpGroperPassTokenTable()
{
    return &gGroperPassTokenTable;
}

// 0x831D8940
cLionTokenTable *GetpGroperStateTokenTable()
{
    return &gGroperStateTokenTable;
}

// 0x831D8950
cLionTokenTable *GetpGroperUVTokenTable()
{
    return &gGroperUVTokenTable;
}

} // namespace GROPERS

using namespace GROPERS;

/**
  \brief Defaults: no transform, identity matrix, unit speeds.
*/
// 0x831D8960
void cGroperUV::Init()
{
    mMatrix.BuildIdentity();
    mType = eGROPER_UV_NONE;
    mBaseU = 0.0f;
    mpWaveForm = NULL;
    mBaseV = 0.0f;
    mQuantiseU = 0.0f;
    mQuantiseV = 0.0f;
    mSpeedU = 1.0f;
    mSpeedV = 1.0f;
}

// 0x831D89E0
void cGroperUV::DeInit()
{
    if (mpWaveForm != NULL)
    {
        GROPERS_FREE(mpWaveForm);
        mpWaveForm = NULL;
    }
}

// 0x831D8A38
void cGroperUV::Build()
{
}

/**
  \brief Gives the transform a wave form (the old one is not freed).
  \return  The wave form, initialised (NULL when out of memory).
*/
// 0x831D8A40
cParticleWaveForm *cGroperUV::WaveFormAdd()
{
#line 1885
    mpWaveForm = (cParticleWaveForm *)GROPERS_ALLOC(sizeof(cParticleWaveForm));

    if (mpWaveForm != NULL)
    {
        mpWaveForm->Init();
    }

    return mpWaveForm;
}

// 0x831D8AA8
void cGroperUV::WaveFormRemove()
{
    if (mpWaveForm != NULL)
    {
        GROPERS_FREE(mpWaveForm);
        mpWaveForm = NULL;
    }
}

/**
  \brief Applies a rotation about the texture centre (0.5, 0.5): the angle, in turns, is
         speed U * value + base U, the value being the wave form at aTime or aTime itself.
  \param aTime    Time into the pass, seconds.
  \param aMatrix  The UV matrix to multiply.
  \param aSeed    The control's random seed (for the wave form).
*/
// 0x831DB780
void cGroperUV::BuildRotate(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    float value = aTime;

    if (mpWaveForm != NULL)
    {
        value = mpWaveForm->Evaluate(aTime, aSeed);
    }

    const float angle = mSpeedU * value + mBaseU;
    const int tableIndex = (int)(angle * cParticleWaveFormTable::eTABLE_LIMIT);

    // The tables hold 0..1: scale back to -1..1.
    const float sine = (cParticleWaveFormTable::GetMe()->GetSin(tableIndex) - 0.5f) * 2.0f;
    const float cosine = (cParticleWaveFormTable::GetMe()->GetCos(tableIndex) - 0.5f) * 2.0f;

    cMatrix rotation;
    rotation.SetAxisX(cosine, sine, 0.0f, 0.0f);
    rotation.SetAxisY(-sine, cosine, 0.0f, 0.0f);
    rotation.SetAxisZ(0.5f - cosine * 0.5f + sine * 0.5f, 0.5f - sine * 0.5f - cosine * 0.5f, 0.0f, 1.0f);
    rotation.SetAxisW(0.0f, 0.0f, 0.0f, 1.0f);
    aMatrix.Mul(aMatrix, rotation);
}

/**
  \brief Applies a scale: speed * value + base on each axis.
*/
// 0x831DB8B0
void cGroperUV::BuildScale(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    float value = aTime;

    if (mpWaveForm != NULL)
    {
        value = mpWaveForm->Evaluate(aTime, aSeed);
    }

    cMatrix scale;
    scale.SetAxisX(mSpeedU * value + mBaseU, 0.0f, 0.0f, 0.0f);
    scale.SetAxisY(0.0f, mSpeedV * value + mBaseV, 0.0f, 0.0f);
    scale.SetAxisZ(0.0f, 0.0f, 1.0f, 0.0f);
    scale.SetAxisW(0.0f, 0.0f, 0.0f, 1.0f);
    aMatrix.Mul(aMatrix, scale);
}

/**
  \brief Applies a scroll: speed * value + base on each axis, stepped down to a multiple of the
         quantise steps, then wrapped to 0..1.
*/
// 0x831DB970
void cGroperUV::BuildScroll(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    float value = aTime;

    if (mpWaveForm != NULL)
    {
        value = mpWaveForm->Evaluate(aTime, aSeed);
    }

    float u = mSpeedU * value + mBaseU;
    float v = mSpeedV * value + mBaseV;

    if (mQuantiseU != 0.0f)
    {
        u -= qfmodf(u, mQuantiseU);
    }

    if (mQuantiseV != 0.0f)
    {
        // As shipped: the V step is taken from the U offset.
        v -= qfmodf(u, mQuantiseV);
    }

    cMatrix scroll;
    scroll.SetAxisX(1.0f, 0.0f, 0.0f, 0.0f);
    scroll.SetAxisY(0.0f, 1.0f, 0.0f, 0.0f);
    scroll.SetAxisZ(u - (float)(int)u, v - (float)(int)v, 1.0f, 0.0f);
    scroll.SetAxisW(0.0f, 0.0f, 0.0f, 1.0f);
    aMatrix.Mul(aMatrix, scroll);
}

/**
  \brief Applies a scale about the texture centre; with a wave form the scale is speed / wave + base.
*/
// 0x831DBAF8
void cGroperUV::BuildStretch(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    float value = aTime;

    if (mpWaveForm != NULL)
    {
        value = 1.0f / mpWaveForm->Evaluate(aTime, aSeed);
    }

    const float scaleU = mSpeedU * value + mBaseU;
    const float scaleV = mSpeedV * value + mBaseV;

    cMatrix stretch;
    stretch.SetAxisX(scaleU, 0.0f, 0.0f, 0.0f);
    stretch.SetAxisY(0.0f, scaleV, 0.0f, 0.0f);
    stretch.SetAxisZ(0.5f - scaleU * 0.5f, 0.5f - scaleV * 0.5f, 0.0f, 0.0f);
    stretch.SetAxisW(0.0f, 0.0f, 0.0f, 1.0f);
    aMatrix.Mul(aMatrix, stretch);
}

/**
  \brief Applies the transform's own matrix.
*/
// 0x831DBBE0
void cGroperUV::BuildTransform(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    aMatrix.Mul(aMatrix, mMatrix);
}

/**
  \brief Applies the transform of the UV's type.
  \param aTime    Time into the pass, seconds.
  \param aMatrix  The UV matrix to multiply.
  \param aSeed    The control's random seed.
*/
// 0x831DBBF0 (case tails 0x831DBC30, 0x831DBC38, 0x831DBC40, 0x831DBC48, 0x831DBC50)
void cGroperUV::Update(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    switch (mType)
    {
    case eGROPER_UV_ROTATE:
        BuildRotate(aTime, aMatrix, aSeed);
        break;

    case eGROPER_UV_SCALE:
        BuildScale(aTime, aMatrix, aSeed);
        break;

    case eGROPER_UV_SCROLL:
        BuildScroll(aTime, aMatrix, aSeed);
        break;

    case eGROPER_UV_STRETCH:
        BuildStretch(aTime, aMatrix, aSeed);
        break;

    case eGROPER_UV_TRANSFORM:
        BuildTransform(aTime, aMatrix, aSeed);
        break;
    }
}

/**
  \brief Defaults: no textures, wave forms or UVs, grey colours, 1 second duration.
*/
// 0x831DBC60
void cGroperPass::Init()
{
    mRGBADelta[0] = 0.0f;
    mRGBADelta[1] = 0.0f;
    mRGBADelta[2] = 0.0f;
    mRGBADelta[3] = 0.0f;
    mRGBABase[0] = 0.0f;
    mRGBABase[1] = 0.0f;
    mRGBABase[2] = 0.0f;
    mRGBABase[3] = 0.0f;

    for (unsigned int textureIndex = 0; textureIndex < kMAX_TEXTURES; ++textureIndex)
    {
        mpTextureNames[textureIndex] = NULL;
        mTextures[textureIndex] = 0;
    }

    mFadeInTime = 0.0f;
    mFadeOutTime = 0.0f;
    mLoopTime = 0.0f;
    mFlags = 0;
    mPauseTime = 0.0f;
    mTextureBaseFlags = 0;
    mAnimSpeed = 0.0f;
    mDuration = 1.0f;

    for (unsigned int wave = 0; wave < eGROPER_PASSWAVE_COUNT; ++wave)
    {
        mpWaveForms[wave] = NULL;
    }

    mpUVs = NULL;
    mAlphaGrope = eGROPER_GROPE_NONE;
    mAlphaTestGrope = eGROPER_GROPE_NONE;
    mRGBA0 = cColour8(0x80, 0x80, 0x80, 0x80);
    mRGBA1 = cColour8(0x80, 0x80, 0x80, 0x80);
    mCullType = eGROPER_CULL_DEFAULT;
    mMipMapBiasGrope = eGROPER_GROPE_NONE;
    mTextureCount = 0;
    mRGBGrope = eGROPER_GROPE_NONE;
    mUVCount = 0;
    mSettings.Init();
}

/**
  \brief Frees the UVs (with their wave forms), the wave forms and the pass's strings.
*/
// 0x831DBD70
void cGroperPass::DeInit()
{
    if (mpUVs != NULL)
    {
        for (unsigned int uvIndex = 0; uvIndex < mUVCount; ++uvIndex)
        {
            mpUVs[uvIndex].WaveFormRemove();
        }

        if (mpUVs != NULL)
        {
            GROPERS_FREE(mpUVs);
            mpUVs = NULL;
        }

        mUVCount = 0;
    }

    for (unsigned int wave = 0; wave < eGROPER_PASSWAVE_COUNT; ++wave)
    {
        WaveFormRemove(wave);
    }

    gGroperPassTokenTable.MemberFree(this, mpAllocator);
}

/**
  \brief Converts the two colours to floats for BuildRGBA: mRGBA0 and mRGBA1 - mRGBA0.
*/
// 0x831D8B00
void cGroperPass::Build()
{
    const float r = mRGBA0.GetR();
    const float g = mRGBA0.GetG();
    const float b = mRGBA0.GetB();
    const float a = mRGBA0.GetA();

    mRGBADelta[0] = mRGBA1.GetR() - r;
    mRGBADelta[1] = mRGBA1.GetG() - g;
    mRGBADelta[2] = mRGBA1.GetB() - b;
    mRGBADelta[3] = mRGBA1.GetA() - a;
    mRGBABase[0] = r;
    mRGBABase[1] = g;
    mRGBABase[2] = b;
    mRGBABase[3] = a;
}

/**
  \brief Fades the pass in and out over its time line (fade in, duration, fade out; looping wraps the
         time at the loop time once faded in).
  \param aTime    Time into the pass, seconds; wrapped when the pass loops.
  \param aWeight  Out: the fade weight (set while fading in or out).
  \return         true while the pass is visible (weight above 0).
*/
// 0x831D8BE0
bool cGroperPass::BuildTime(float &aTime, float &aWeight)
{
    bool visible = true;

    if (aTime < mFadeInTime)
    {
        aWeight = aTime / mFadeInTime;
    }
    else
    {
        if (mFlags & eFLAG_LOOPING)
        {
            aTime = qfmodf(aTime, mLoopTime);
        }

        if ((mFlags & eFLAG_INFINITE) == 0 && aTime - mFadeInTime > mDuration)
        {
            if (aTime - mFadeInTime - mDuration >= mFadeOutTime)
            {
                aWeight = 0.0f;
                return false;
            }

            aWeight = 1.0f - (aTime - mFadeInTime - mDuration) / mFadeOutTime;
        }
    }

    if (aWeight <= 0.0f)
    {
        visible = false;
    }

    return visible;
}

/**
  \brief Gives the pass a wave form (the old one is not freed).
  \param aWave  Which one (eGroperPassWave).
  \return       The wave form, initialised (NULL when out of memory or out of range).
*/
// 0x831D8CC0
cParticleWaveForm *cGroperPass::WaveFormAdd(unsigned int aWave)
{
    if (aWave < eGROPER_PASSWAVE_COUNT)
    {
#line 2272
        mpWaveForms[aWave] = (cParticleWaveForm *)GROPERS_ALLOC(sizeof(cParticleWaveForm));

        if (mpWaveForms[aWave] != NULL)
        {
            mpWaveForms[aWave]->Init();
        }
    }

    // As shipped, an index out of range is read anyway.
    return mpWaveForms[aWave];
}

// 0x831D8D48
void cGroperPass::WaveFormRemove(unsigned int aWave)
{
    if (mpWaveForms[aWave] != NULL)
    {
        GROPERS_FREE(mpWaveForms[aWave]);
        mpWaveForms[aWave] = NULL;
    }
}

/**
  \brief Allocates the pass's UVs, each initialised (the old ones are not freed).
  \param aCount  Number of UVs.
*/
// 0x831D8DB0
void cGroperPass::UVsAlloc(unsigned int aCount)
{
#line 2308
    mpUVs = (cGroperUV *)GROPERS_ALLOC(sizeof(cGroperUV) * aCount);

    if (mpUVs != NULL)
    {
        mUVCount = (unsigned char)aCount;

        for (unsigned int uvIndex = 0; uvIndex < aCount; ++uvIndex)
        {
            mpUVs[uvIndex].Init();
        }
    }
}

/**
  \brief Adds an initialised UV at the end (the UVs are reallocated).
  \return  The new UV (NULL when there are no UVs).
*/
// 0x831DBE70
cGroperUV *cGroperPass::UVAdd()
{
#line 2331
    cGroperUV *pUVs = (cGroperUV *)GROPERS_ALLOC(sizeof(cGroperUV) * (mUVCount + 1));

    if (pUVs != NULL)
    {
        for (unsigned int uvIndex = 0; uvIndex < mUVCount; ++uvIndex)
        {
            pUVs[uvIndex] = mpUVs[uvIndex];
        }

        pUVs[mUVCount].Init();
        ++mUVCount;
        GROPERS_FREE(mpUVs);
        mpUVs = pUVs;
    }

    if (mpUVs != NULL)
    {
        return &mpUVs[mUVCount - 1];
    }

    return NULL;
}

/**
  \brief Removes a UV (the UVs are reallocated; removing the last one frees them).
  \param apUV  The UV.
*/
// 0x831D9188
void cGroperPass::UVRemove(cGroperUV *apUV)
{
    if (mUVCount == 0 || mpUVs == NULL)
    {
        return;
    }

    if (mUVCount > 1)
    {
#line 2350
        cGroperUV *pUVs = (cGroperUV *)GROPERS_ALLOC(sizeof(cGroperUV) * (mUVCount - 1));

        if (pUVs != NULL)
        {
            cGroperUV *pDest = pUVs;
            unsigned int kept = 1;

            for (unsigned int uvIndex = 0; uvIndex < mUVCount; ++uvIndex)
            {
                if (kept < mUVCount && apUV != &mpUVs[uvIndex])
                {
                    *pDest = mpUVs[uvIndex];
                    ++kept;
                    ++pDest;
                }
            }

            GROPERS_FREE(mpUVs);
            mpUVs = pUVs;
        }
    }
    else
    {
        mpUVs->DeInit();
        GROPERS_FREE(mpUVs);
        mpUVs = NULL;
    }

    // As shipped, the count also drops when the allocation fails.
    --mUVCount;
}

// 0x831DBFF0
void cGroperPass::UVMoveUp(cGroperUV *apUV)
{
    if (mUVCount == 0 || mpUVs == NULL)
    {
        return;
    }

    const unsigned int uvIndex = apUV - mpUVs;

    if (uvIndex < mUVCount && uvIndex != 0)
    {
        cGroperUV uv = mpUVs[uvIndex];
        mpUVs[uvIndex] = mpUVs[uvIndex - 1];
        mpUVs[uvIndex - 1] = uv;
    }
}

// 0x831D92D8
void cGroperPass::UVMoveDown(cGroperUV *apUV)
{
    if (mUVCount == 0 || mpUVs == NULL)
    {
        return;
    }

    const int uvIndex = apUV - mpUVs;

    if ((unsigned int)(uvIndex + 1) < mUVCount)
    {
        cGroperUV uv = mpUVs[uvIndex];
        mpUVs[uvIndex] = mpUVs[uvIndex + 1];
        mpUVs[uvIndex + 1] = uv;
    }
}

/**
  \brief Builds the UV matrix of the pass from its UVs in order.
  \param aTime    Time into the pass, seconds.
  \param aMatrix  Out: the UV matrix (identity without UVs).
  \param aSeed    The control's random seed.
  \return         true when the pass has UVs.
*/
// 0x831DC0A0
bool cGroperPass::BuildUVs(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed)
{
    aMatrix.BuildIdentity();

    if (mpUVs == NULL || mUVCount == 0)
    {
        return false;
    }

    for (unsigned char uvIndex = 0; uvIndex < mUVCount; ++uvIndex)
    {
        mpUVs[uvIndex].Update(aTime, aMatrix, aSeed);
    }

    return true;
}

/**
  \brief Builds the pass's colour: RGB from mRGBA0 (CONST) or blended towards mRGBA1 by the RGB wave
         (WAVE); alpha likewise with the alpha wave.
  \param aTime   Time into the pass, seconds.
  \param aRGBA   Out: the colour (grey when neither is set).
  \param aSeed   The control's random seed.
  \return        true when the colour or the alpha was set.
*/
// 0x831DC208
bool cGroperPass::BuildRGBA(float aTime, unsigned int &aRGBA, cParticleRandomSeed &aSeed)
{
    bool built = false;
    cColour8 colour(0x80, 0x80, 0x80, 0x80);

    switch (mRGBGrope)
    {
    case eGROPER_GROPE_CONST:
        colour = mRGBA0;
        built = true;
        break;

    case eGROPER_GROPE_WAVE:
        if (mpWaveForms[eGROPER_PASSWAVE_RGB] != NULL)
        {
            const float weight = mpWaveForms[eGROPER_PASSWAVE_RGB]->Evaluate(aTime, aSeed);
            colour.SetRGBA(cVector(mRGBABase[0] + mRGBADelta[0] * weight, mRGBABase[1] + mRGBADelta[1] * weight,
                                   mRGBABase[2] + mRGBADelta[2] * weight, 0.0f));
            colour.SetA(mRGBA0.GetA());
        }
        else
        {
            colour = mRGBA0;
        }
        built = true;
        break;
    }

    switch (mAlphaGrope)
    {
    case eGROPER_GROPE_CONST:
        colour.SetA(mRGBA0.GetA());
        built = true;
        break;

    case eGROPER_GROPE_WAVE:
        if (mpWaveForms[eGROPER_PASSWAVE_ALPHA] != NULL)
        {
            const float delta = mRGBADelta[3];
            const float weight = mpWaveForms[eGROPER_PASSWAVE_ALPHA]->Evaluate(aTime, aSeed);
            colour.SetA((unsigned char)(int)(mRGBA0.GetA() + weight * delta));
        }
        else
        {
            colour.SetA(mRGBA0.GetA());
        }
        built = true;
        break;
    }

    aRGBA = colour.GetRGBA();
    return built;
}

/**
  \brief Clears the groper (no name, no passes).
*/
// 0x831D9388
void cGroper::Init()
{
    mHash = 0;
    mPassCount = 0;
    mpName = NULL;
    mpNext = NULL;
    mpPasses = NULL;
}

/**
  \brief Frees the passes and the groper's name.
*/
// 0x831DC358
void cGroper::DeInit()
{
    if (mpPasses != NULL)
    {
        for (unsigned int passIndex = 0; passIndex < mPassCount; ++passIndex)
        {
            mpPasses[passIndex].DeInit();
        }

        GROPERS_FREE(mpPasses);
        mPassCount = 0;
        mpPasses = NULL;
    }

    gGroperTokenTable.MemberFree(this, mpAllocator);
}

/**
  \brief Allocates the passes, each initialised (the old ones are not freed).
  \param aCount  Number of passes.
*/
// 0x831DC3F0
void cGroper::PassesAlloc(unsigned int aCount)
{
    if (aCount == 0)
    {
        return;
    }

#line 2523
    mpPasses = (cGroperPass *)GROPERS_ALLOC(sizeof(cGroperPass) * aCount);

    if (mpPasses != NULL)
    {
        mPassCount = aCount;

        for (unsigned int passIndex = 0; passIndex < aCount; ++passIndex)
        {
            mpPasses[passIndex].Init();
        }
    }
}

/**
  \brief Adds an initialised pass at the end (the passes are reallocated).
  \return  The new pass (NULL when there are no passes).
*/
// 0x831DC478
cGroperPass *cGroper::PassAdd()
{
#line 2546
    cGroperPass *pPasses = (cGroperPass *)GROPERS_ALLOC(sizeof(cGroperPass) * (mPassCount + 1));

    if (pPasses != NULL)
    {
        for (unsigned int passIndex = 0; passIndex < mPassCount; ++passIndex)
        {
            pPasses[passIndex] = mpPasses[passIndex];
        }

        pPasses[mPassCount].Init();
        ++mPassCount;
        GROPERS_FREE(mpPasses);
        mpPasses = pPasses;
    }

    if (mpPasses != NULL)
    {
        return &mpPasses[mPassCount - 1];
    }

    return NULL;
}

/**
  \brief Removes a pass (the passes are reallocated; removing the last one frees them).
  \param apPass  The pass.
*/
// 0x831DC570
void cGroper::PassRemove(cGroperPass *apPass)
{
    if (mPassCount == 0 || mpPasses == NULL)
    {
        return;
    }

    if (mPassCount > 1)
    {
#line 2565
        cGroperPass *pPasses = (cGroperPass *)GROPERS_ALLOC(sizeof(cGroperPass) * (mPassCount - 1));

        if (pPasses != NULL)
        {
            cGroperPass *pDest = pPasses;
            unsigned int kept = 1;

            for (unsigned int passIndex = 0; passIndex < mPassCount; ++passIndex)
            {
                if (kept < mPassCount && apPass != &mpPasses[passIndex])
                {
                    *pDest = mpPasses[passIndex];
                    ++kept;
                    ++pDest;
                }
            }

            GROPERS_FREE(mpPasses);
            mpPasses = pPasses;
        }
    }
    else
    {
        // As shipped: the last pass is re-initialised, not de-initialised, before it is freed.
        mpPasses->Init();
        GROPERS_FREE(mpPasses);
        mpPasses = NULL;
    }

    // As shipped, the count also drops when the allocation fails.
    --mPassCount;
}

// 0x831DDA80
void cGroper::PassMoveUp(cGroperPass *apPass)
{
    if (mPassCount == 0 || mpPasses == NULL)
    {
        return;
    }

    const unsigned int passIndex = apPass - mpPasses;

    if (passIndex < mPassCount && passIndex != 0)
    {
        cGroperPass pass = mpPasses[passIndex];
        mpPasses[passIndex] = mpPasses[passIndex - 1];
        mpPasses[passIndex - 1] = pass;
    }
}

// 0x831DC6C8
void cGroper::PassMoveDown(cGroperPass *apPass)
{
    if (mPassCount == 0 || mpPasses == NULL)
    {
        return;
    }

    const int passIndex = apPass - mpPasses;

    if ((unsigned int)(passIndex + 1) < mPassCount)
    {
        cGroperPass pass = mpPasses[passIndex];
        mpPasses[passIndex] = mpPasses[passIndex + 1];
        mpPasses[passIndex + 1] = pass;
    }
}

/**
  \brief Hashes the groper's name.
*/
// 0x831D9548
void cGroper::Build()
{
    mHash = ELFHASH::BuildHash(mpName, 0);
}

/**
  \brief Number of frames over all passes.
*/
// 0x831D9580
unsigned int cGroper::GetTextureCount()
{
    unsigned int count = 0;

    if (mpPasses != NULL)
    {
        for (unsigned int passIndex = 0; passIndex < mPassCount; ++passIndex)
        {
            count += mpPasses[passIndex].mTextureCount;
        }
    }

    return count;
}

// 0x831D95C0
void cGroperState::Init()
{
    mpGroperName = NULL;
    mpGroper = NULL;
    mGroperHash = 0;
}

// 0x831D95D8
void cGroperState::DeInit()
{
    gGroperStateTokenTable.MemberFree(this, mpAllocator);
    mpGroperName = NULL;
    mGroperHash = 0;
    mpGroper = NULL;
}

/**
  \brief Hashes the groper name.
*/
// 0x831D9628
void cGroperState::Build()
{
    if (mpGroperName != NULL)
    {
        mGroperHash = ELFHASH::BuildHash(mpGroperName, 0);
    }
}

// 0x831D9668
void cGroperBinding::Init()
{
    mCrossFadeTime = 0.0f;
    mFlags = 0;
    mpScubiVar = NULL;
    mScubiVarHash = 0;
    mStateCount = 0;
    mpStates = NULL;
}

/**
  \brief Frees the states and the binding's strings (the state count is kept).
*/
// 0x831D9690
void cGroperBinding::DeInit()
{
    if (mpStates != NULL)
    {
        for (unsigned int stateIndex = 0; stateIndex < mStateCount; ++stateIndex)
        {
            mpStates[stateIndex].DeInit();
        }

        GROPERS_FREE(mpStates);
        mpStates = NULL;
    }

    gGroperBindingTokenTable.MemberFree(this, mpAllocator);
    mpScubiVar = NULL;
    mScubiVarHash = 0;
}

/**
  \brief Hashes the scubi variable name.
*/
// 0x831D9750
void cGroperBinding::Build()
{
    if (mpScubiVar != NULL)
    {
        mScubiVarHash = ELFHASH::BuildHash(mpScubiVar, 0);
    }
}

/**
  \brief Allocates the states, each initialised (the old ones are not freed).
  \param aCount  Number of states.
*/
// 0x831D9790
void cGroperBinding::StatesAlloc(unsigned int aCount)
{
#line 2742
    mpStates = (cGroperState *)GROPERS_ALLOC(sizeof(cGroperState) * aCount);

    if (mpStates != NULL)
    {
        mStateCount = aCount;

        for (unsigned int stateIndex = 0; stateIndex < aCount; ++stateIndex)
        {
            mpStates[stateIndex].Init();
        }
    }
}

/**
  \brief Adds an initialised state at the end (the states are reallocated).
  \return  The new state (NULL when there are no states).
*/
// 0x831D9840
cGroperState *cGroperBinding::StateAdd()
{
#line 2764
    cGroperState *pStates = (cGroperState *)GROPERS_ALLOC(sizeof(cGroperState) * (mStateCount + 1));

    if (pStates != NULL)
    {
        for (unsigned int stateIndex = 0; stateIndex < mStateCount; ++stateIndex)
        {
            pStates[stateIndex] = mpStates[stateIndex];
        }

        pStates[mStateCount].Init();
        ++mStateCount;
        GROPERS_FREE(mpStates);
        mpStates = pStates;
    }

    if (mpStates != NULL && mStateCount != 0)
    {
        return &mpStates[mStateCount - 1];
    }

    return NULL;
}

/**
  \brief Removes a state (the states are reallocated; removing the last one frees them).
  \param apState  The state.
*/
// 0x831D9970
void cGroperBinding::StateRemove(cGroperState *apState)
{
    if (mStateCount == 0 || mpStates == NULL)
    {
        return;
    }

    if (mStateCount > 1)
    {
#line 2783
        cGroperState *pStates = (cGroperState *)GROPERS_ALLOC(sizeof(cGroperState) * (mStateCount - 1));

        if (pStates != NULL)
        {
            cGroperState *pDest = pStates;
            unsigned int kept = 1;

            for (unsigned int stateIndex = 0; stateIndex < mStateCount; ++stateIndex)
            {
                if (kept < mStateCount && apState != &mpStates[stateIndex])
                {
                    ++kept;
                    *pDest = mpStates[stateIndex];
                    ++pDest;
                }
            }

            GROPERS_FREE(mpStates);
            mpStates = pStates;
        }
    }
    else
    {
        mpStates->DeInit();
        GROPERS_FREE(mpStates);
        mpStates = NULL;
    }

    // As shipped, the count also drops when the allocation fails.
    --mStateCount;
}

// 0x831D9AC8
void cGroperBinding::StateMoveUp(cGroperState *apState)
{
    if (mStateCount == 0 || mpStates == NULL)
    {
        return;
    }

    const unsigned int stateIndex = apState - mpStates;

    if (stateIndex < mStateCount && stateIndex != 0)
    {
        cGroperState state = mpStates[stateIndex];
        mpStates[stateIndex] = mpStates[stateIndex - 1];
        mpStates[stateIndex - 1] = state;
    }
}

// 0x831D9B60
void cGroperBinding::StateMoveDown(cGroperState *apState)
{
    if (mStateCount == 0 || mpStates == NULL)
    {
        return;
    }

    const int stateIndex = apState - mpStates;

    if ((unsigned int)(stateIndex + 1) < mStateCount)
    {
        cGroperState state = mpStates[stateIndex];
        mpStates[stateIndex] = mpStates[stateIndex + 1];
        mpStates[stateIndex + 1] = state;
    }
}

// 0x831D9BF8
void cGroperBindGroup::Init()
{
    mpBaseTexture = NULL;
    mpScubiNode = NULL;
    mBaseTextureHash = 0;
    mFlags = 0;
    mBindingCount = 0;
    mScubiNodeHash = 0;
    mRendererData = 0;
    mpBindings = NULL;
    mpInstances = NULL;
    mpNext = NULL;
}

/**
  \brief Frees the bindings and the bind group's strings.
*/
// 0x831D9C28
void cGroperBindGroup::DeInit()
{
    if (mpBindings != NULL)
    {
        for (unsigned int bindingIndex = 0; bindingIndex < mBindingCount; ++bindingIndex)
        {
            mpBindings[bindingIndex].DeInit();
        }

        GROPERS_FREE(mpBindings);
        mpBindings = NULL;
    }

    gGroperBindGroupTokenTable.MemberFree(this, mpAllocator);
}

/**
  \brief Hashes the names and makes the renderer's data for the bind group.
*/
// 0x831D9CC0
void cGroperBindGroup::Build()
{
    if (mpBaseTexture != NULL)
    {
        mBaseTextureHash = ELFHASH::BuildHash(mpBaseTexture, 0);
    }

    if (mpScubiNode != NULL)
    {
        mScubiNodeHash = ELFHASH::BuildHash(mpScubiNode, 0);
    }

    mRendererData = mpRenderer->BindGroupCreate(this);
}

/**
  \brief Allocates the bindings, each initialised (the old ones are not freed).
  \param aCount  Number of bindings.
*/
// 0x831D9D38
void cGroperBindGroup::BindingsAlloc(unsigned int aCount)
{
    mBindingCount = 0;

    if (aCount == 0)
    {
        return;
    }

#line 2887
    mpBindings = (cGroperBinding *)GROPERS_ALLOC(sizeof(cGroperBinding) * aCount);

    if (mpBindings != NULL)
    {
        for (unsigned int bindingIndex = 0; bindingIndex < aCount; ++bindingIndex)
        {
            mpBindings[bindingIndex].Init();
        }

        mBindingCount = aCount;
    }
}

/**
  \brief Adds an initialised binding at the end (the bindings are reallocated).
  \return  The new binding (NULL when there are no bindings).
*/
// 0x831D9EA8
cGroperBinding *cGroperBindGroup::BindAdd()
{
#line 2910
    cGroperBinding *pBindings = (cGroperBinding *)GROPERS_ALLOC(sizeof(cGroperBinding) * (mBindingCount + 1));

    if (pBindings != NULL)
    {
        for (unsigned int bindingIndex = 0; bindingIndex < mBindingCount; ++bindingIndex)
        {
            pBindings[bindingIndex] = mpBindings[bindingIndex];
        }

        pBindings[mBindingCount].Init();
        ++mBindingCount;
        GROPERS_FREE(mpBindings);
        mpBindings = pBindings;
    }

    if (mpBindings != NULL && mBindingCount != 0)
    {
        return &mpBindings[mBindingCount - 1];
    }

    return NULL;
}

/**
  \brief Removes a binding (the bindings are reallocated; removing the last one frees them).
  \param apBinding  The binding.
*/
// 0x831D9FF0
void cGroperBindGroup::BindRemove(cGroperBinding *apBinding)
{
    if (mBindingCount == 0 || mpBindings == NULL)
    {
        return;
    }

    if (mBindingCount > 1)
    {
#line 2929
        cGroperBinding *pBindings = (cGroperBinding *)GROPERS_ALLOC(sizeof(cGroperBinding) * (mBindingCount - 1));

        if (pBindings != NULL)
        {
            cGroperBinding *pDest = pBindings;
            unsigned int kept = 1;

            for (unsigned int bindingIndex = 0; bindingIndex < mBindingCount; ++bindingIndex)
            {
                if (kept < mBindingCount && apBinding != &mpBindings[bindingIndex])
                {
                    *pDest = mpBindings[bindingIndex];
                    ++kept;
                    ++pDest;
                }
            }

            GROPERS_FREE(mpBindings);
            mpBindings = pBindings;
        }
    }
    else
    {
        mpBindings->DeInit();
        GROPERS_FREE(mpBindings);
        mpBindings = NULL;
    }

    // As shipped, the count also drops when the allocation fails.
    --mBindingCount;
}

// 0x831DA150
void cGroperBindGroup::BindMoveUp(cGroperBinding *apBinding)
{
    if (mBindingCount == 0 || mpBindings == NULL)
    {
        return;
    }

    const unsigned int bindingIndex = apBinding - mpBindings;

    if (bindingIndex < mBindingCount && bindingIndex != 0)
    {
        cGroperBinding binding = mpBindings[bindingIndex];
        mpBindings[bindingIndex] = mpBindings[bindingIndex - 1];
        mpBindings[bindingIndex - 1] = binding;
    }
}

// 0x831DA218
void cGroperBindGroup::BindMoveDown(cGroperBinding *apBinding)
{
    if (mBindingCount == 0 || mpBindings == NULL)
    {
        return;
    }

    const int bindingIndex = apBinding - mpBindings;

    if ((unsigned int)(bindingIndex + 1) < mBindingCount)
    {
        cGroperBinding binding = mpBindings[bindingIndex];
        mpBindings[bindingIndex] = mpBindings[bindingIndex + 1];
        mpBindings[bindingIndex + 1] = binding;
    }
}

/**
  \brief Clears the control and gives it the next random seed.
*/
// 0x831DA2E0
void cGroperControl::Init()
{
    mCrossFadeLeft = 0.0f;
    mRandomSeed.Set(sGroperRandomSeed);
    mState = 0;
    mPrevState = 0;
    mpBinding = NULL;
    mRendererState = 0;
    sGroperRandomSeed += kRANDOM_SEED_STEP;
    mRendererData = 0;
    mppMaterials = NULL;
    mStartTime = cTime(0);
    mPrevStartTime = cTime(0);
}

// 0x831DA328
void cGroperControl::DeInit()
{
}

// 0x831DA330
void cGroperInstance::Init()
{
    mpMaterial = NULL;
    mpControls = NULL;
    mpBindGroup = NULL;
    mpNext = NULL;
}

// 0x831DA348
void cGroperInstance::DeInit()
{
}

// 0x831DA350
void cGroperMaterial::Init()
{
    mValue = 0.0f;
    mBaseMaterial = 0;
    mTexture = 0;
    mLightMapMaterial = 0;
    mRefCount = 0;
    mHash = 0;
    mpUserData = NULL;
    mFlags = 0;
    mType = 0;
    mReserved = 0;
    mpInstance = NULL;
}

// 0x831DA390
void cGroperMaterial::DeInit()
{
}

/**
  \brief Starts the passes of a registered texture at a time.
  \param aMaterial  The material index.
  \param aTime      The time.
  \return           true when there is a pass to build: a control with a visible groper, or the light
                    map material.
*/
// 0x831DC780
bool cGroperIterator::Init(unsigned short aMaterial, const cTime &aTime)
{
    bool result = false;

    mUVMatrix.BuildIdentity();
    mBuiltFlags = 0;
    mBaseDone = 0;
    mCullType = 0;
    mLightMapState = 0;
    mGroperIndex = 0;
    mControlIndex = 0;
    mRGBA = 0x80808080;
    mFrameWeights[0] = 0.0f;
    mTextureIndex = 0;
    mFrameWeights[1] = 0.0f;
    mMaterial = 0;
    mTimes[0] = 0.0f;
    mSecondFrame = 0;
    mTimes[1] = 0.0f;
    mSurface = 0;
    mWeights[0] = 1.0f;
    mpGropers[0] = NULL;
    mWeights[1] = 0.0f;
    mpGropers[1] = NULL;

    if (aMaterial >= kMAX_MATERIALS)
    {
        return result;
    }

    const cGroperMaterial &material = mMaterials[aMaterial];
    mMaterial = material.mBaseMaterial;
    mpInstance = material.mpInstance;
    mBaseMaterial = material.mBaseMaterial;
    mLightMapMaterial = material.mLightMapMaterial;

    if (mDisabledFlag)
    {
        return result;
    }

    if (mpInstance != NULL && mpRenderer != NULL)
    {
        mTime = aTime;

        for (mControlIndex = 0; mControlIndex < mpInstance->mpBindGroup->mBindingCount; ++mControlIndex)
        {
            if (ControlInit())
            {
                break;
            }
        }

        if (mControlIndex < mpInstance->mpBindGroup->mBindingCount)
        {
            result = true;
        }
    }

    if (mLightMapMaterial != 0)
    {
        return true;
    }

    return result;
}

/**
  \brief Builds the next pass: the light map material first, then the base material when the bind group
         wants it, then each visible pass of the current control's gropers (UVs, colour, frame and
         alpha), and the base material again at the end.
  \return  true when a pass was built (mMaterial and the rest are set), false at the end.
*/
// 0x831DC958
bool cGroperIterator::PassBuild()
{
    bool built = false;
    mBuiltFlags = 0;

    if (mLightMapState == 0)
    {
        mLightMapState = 1;

        if (mLightMapMaterial != 0)
        {
            mMaterial = mLightMapMaterial;
            mBuiltFlags = eBUILT_LIGHTMAP;
            return true;
        }
    }

    if (mpInstance != NULL)
    {
        if (!mBaseDone)
        {
            mBaseDone = 1;

            if (mpInstance->mpBindGroup->mFlags & cGroperBindGroup::eFLAG_BASEMATERIAL)
            {
                mMaterial = mBaseMaterial;
                return true;
            }
        }

        for (;;)
        {
            cGroper *pGroper = mpGropers[mGroperIndex];

            if (pGroper != NULL && mPassIndex < pGroper->mPassCount)
            {
                cGroperPass &pass = pGroper->mpPasses[mPassIndex];
                float time = mTimes[mGroperIndex];
                float weight = mWeights[mGroperIndex];

                if (!pass.BuildTime(time, weight))
                {
                    // Not visible now: on to the next pass.
                    mSecondFrame = 0;
                    ++mPassIndex;
                    mTextureIndex += pass.mTextureCount;
                    continue;
                }

                mBuiltFlags = 0;
                cGroperControl &control = mpInstance->mpControls[mControlIndex];
                cParticleRandomSeed seed = control.mRandomSeed;

                if (pass.BuildUVs(time, mUVMatrix, seed))
                {
                    mBuiltFlags |= eBUILT_UVS;
                }

                if (pass.BuildRGBA(time, mRGBA, seed))
                {
                    mBuiltFlags |= eBUILT_RGBA;
                }

                // As shipped, the fog always comes from the first control.
                if ((pass.mFlags & cGroperPass::eFLAG_FOG) &&
                    mpRenderer->FogApply(mpInstance->mpControls->mRendererData, &mRGBA))
                {
                    mBuiltFlags |= eBUILT_RGBA;
                }

                if (pass.mSettings.mFlags & cGroperMaterialSettings::eFLAG_VERTEXMOD)
                {
                    mBuiltFlags |= eBUILT_VERTEXMOD;
                }

                unsigned int *pMaterials = control.mppMaterials[mStates[mGroperIndex]];
                unsigned int frame = 0;

                if (pass.mTextureCount > 1)
                {
                    // Frames run at the animation speed; with inter-frame blending each frame is drawn
                    // twice, the second time with the next frame (mSecondFrame).
                    float frameTime = pass.mAnimSpeed * time;
                    mFrameWeights[1] = frameTime - (float)(int)frameTime;
                    mFrameWeights[0] = 1.0f - mFrameWeights[1];

                    if ((pass.mFlags & cGroperPass::eFLAG_ANIM_PINGPONG) && pass.mTextureCount > 2)
                    {
                        const float cycle = (float)(2 * pass.mTextureCount - 2);
                        frameTime = qfmodf(frameTime, cycle);

                        if (frameTime >= (float)pass.mTextureCount)
                        {
                            frameTime = cycle - frameTime;

                            if (mSecondFrame)
                            {
                                frameTime -= 1.0f;

                                if (frameTime < 0.0f)
                                {
                                    frameTime = 1.0f;
                                }
                            }
                        }
                    }
                    else
                    {
                        const float count = (float)pass.mTextureCount;
                        frameTime = qfmodf(frameTime, count);

                        if (mSecondFrame)
                        {
                            frameTime += 1.0f;

                            if (frameTime >= count)
                            {
                                frameTime = 0.0f;
                            }
                        }
                    }

                    frame = (int)frameTime;
                }

                if (pass.mTextureCount != 0)
                {
                    if (pMaterials != NULL)
                    {
                        mMaterial = pMaterials[mTextureIndex + frame];
                    }

                    if (pass.mSettings.mFlags & cGroperMaterialSettings::eFLAG_BIND)
                    {
                        mpRenderer->TextureBind(pass.mTextures[frame]);
                    }
                }
                else
                {
                    mMaterial = mBaseMaterial;
                }

                if (pass.mAlphaTestGrope == eGROPER_GROPE_WAVE && pass.mpWaveForms[eGROPER_PASSWAVE_ALPHATEST] != NULL)
                {
                    float alphaTest = pass.mpWaveForms[eGROPER_PASSWAVE_ALPHATEST]->Evaluate(time);

                    if (alphaTest > 0.0f)
                    {
                        if (alphaTest >= 255.0f)
                        {
                            alphaTest = 255.0f;
                        }
                    }
                    else
                    {
                        alphaTest = 0.0f;
                    }

                    mpRenderer->AlphaTestValueSet(mMaterial, (unsigned char)alphaTest);
                }

                if (pass.mMipMapBiasGrope == eGROPER_GROPE_WAVE && pass.mpWaveForms[eGROPER_PASSWAVE_MIPMAPBIAS] != NULL)
                {
                    mpRenderer->MipMapBiasSet(mMaterial, pass.mpWaveForms[eGROPER_PASSWAVE_MIPMAPBIAS]->Evaluate(time));
                }

                mCullType = pass.mCullType;
                mSurface = pass.mSettings.mSurface;

                float alpha = weight;

                if (pass.mTextureCount > 1 && (pass.mFlags & cGroperPass::eFLAG_INTERFRAMEBLEND))
                {
                    alpha = mFrameWeights[mSecondFrame] * weight;
                }

                if (pass.mTextureCount <= 1 || (pass.mFlags & cGroperPass::eFLAG_INTERFRAMEBLEND) == 0 || mSecondFrame)
                {
                    mSecondFrame = 0;
                    ++mPassIndex;
                    mTextureIndex += pass.mTextureCount;
                }
                else
                {
                    mSecondFrame = 1;
                }

                if (alpha < 1.0f)
                {
                    // Fade the pass by its weight.
                    mBuiltFlags |= eBUILT_RGBA;
                    mRGBA = ((unsigned char)(int)((mRGBA >> 24) * alpha) << 24) | (mRGBA & 0x00FFFFFF);
                }

                built = true;
            }

            if (built)
            {
                return built;
            }

            // This groper is done: the next one, then the next control.
            mTextureIndex = 0;
            mPassIndex = 0;
            ++mGroperIndex;

            if (mGroperIndex >= mGroperCount)
            {
                ++mControlIndex;

                if (!ControlInit())
                {
                    return built;
                }
            }
        }
    }

    if (mLightMapState >= 2)
    {
        return false;
    }

    mMaterial = mBaseMaterial;
    mLightMapState = 2;
    return true;
}

/**
  \brief Starts the current control (mControlIndex): asks the renderer for its state, restarts its time
         when the state changed, and sets up its groper, and while cross-fading the previous state's
         groper as the second one.
  \return  true when a groper has a visible pass.
*/
// 0x831DA398
bool cGroperIterator::ControlInit()
{
    bool built = false;
    cGroperControl &control = mpInstance->mpControls[mControlIndex];

    if (mControlIndex >= mpInstance->mpBindGroup->mBindingCount)
    {
        return built;
    }

    mGroperIndex = 0;
    mTextureIndex = 0;
    mPassIndex = 0;
    mGroperCount = 0;

    const unsigned int state = mpRenderer->StateGet(control.mRendererState, mTime);

    if (state == control.mState && control.mStartTime)
    {
        control.mCrossFadeLeft = 0.0f;
    }
    else
    {
        // A new state: it starts now, less the cross-fade that was still to run.
        control.mPrevState = control.mState;
        control.mState = state;
        control.mPrevStartTime = control.mStartTime;

        cTime crossFade;
        crossFade.SetTimeSeconds(control.mCrossFadeLeft);
        control.mStartTime = mTime - crossFade;
    }

    cGroperBinding *pBinding = control.mpBinding;

    if (pBinding == NULL)
    {
        return built;
    }

    if (state < pBinding->mStateCount)
    {
        mpGropers[0] = pBinding->mpStates[state].mpGroper;

        if (mpGropers[0] != NULL && mpGropers[0]->mPassCount != 0)
        {
            const float time = mTime.GetTimeDiffSeconds(control.mStartTime);
            mTimes[0] = time;
            mWeights[0] = 1.0f;
            mStates[0] = control.mState;

            for (unsigned int passIndex = 0; passIndex < mpGropers[0]->mPassCount; ++passIndex)
            {
                float passTime = time;
                float passWeight = 1.0f;
                built |= mpGropers[0]->mpPasses[passIndex].BuildTime(passTime, passWeight);
            }

            if (built)
            {
                ++mGroperCount;
            }
        }

        // Cross-fade from the previous state's groper.
        if ((pBinding->mFlags & cGroperBinding::eFLAG_CROSSFADE) && pBinding->mCrossFadeTime != 0.0f &&
            control.mPrevState < pBinding->mStateCount && (mTimes[0] < pBinding->mCrossFadeTime || mGroperCount == 0))
        {
            control.mCrossFadeLeft = pBinding->mCrossFadeTime - mTimes[0];
            mWeights[0] = mTime.GetTimeDiffSeconds(control.mStartTime);
            mWeights[0] = mWeights[0] / pBinding->mCrossFadeTime;
            mWeights[1] = 1.0f - mWeights[0];
            mWeights[mGroperCount] = 1.0f - mWeights[0];
            mpGropers[mGroperCount] = pBinding->mpStates[control.mPrevState].mpGroper;

            cGroper *pPrevGroper = mpGropers[mGroperCount];

            if (pPrevGroper != NULL && pPrevGroper->mPassCount != 0)
            {
                bool prevBuilt = false;
                mTimes[mGroperCount] = mTime.GetTimeDiffSeconds(control.mPrevStartTime);
                mStates[mGroperCount] = control.mPrevState;

                cGroper *pFading = mpGropers[mGroperCount];
                const float time = mTimes[mGroperCount];
                const float weight = mWeights[mGroperCount];

                for (unsigned int passIndex = 0; passIndex < pFading->mPassCount; ++passIndex)
                {
                    float passTime = time;
                    float passWeight = weight;
                    prevBuilt |= pFading->mpPasses[passIndex].BuildTime(passTime, passWeight);
                }

                if (prevBuilt)
                {
                    ++mGroperCount;
                    return true;
                }
            }
        }
    }
    else if (control.mPrevState < pBinding->mStateCount && pBinding->mCrossFadeTime != 0.0f &&
             (pBinding->mFlags & cGroperBinding::eFLAG_CROSSFADE))
    {
        // The state has no groper: fade the previous state's groper out.
        mpGropers[0] = pBinding->mpStates[control.mPrevState].mpGroper;

        if (mpGropers[0] != NULL && mpGropers[0]->mPassCount != 0)
        {
            mWeights[0] = mTime.GetTimeDiffSeconds(control.mStartTime);

            if (mWeights[0] < pBinding->mCrossFadeTime)
            {
                mWeights[0] = 1.0f - mWeights[0] / pBinding->mCrossFadeTime;
                const float time = mTime.GetTimeDiffSeconds(control.mPrevStartTime);
                mTimes[0] = time;
                mStates[0] = control.mPrevState;

                const float weight = mWeights[0];

                for (unsigned int passIndex = 0; passIndex < mpGropers[0]->mPassCount; ++passIndex)
                {
                    float passTime = time;
                    float passWeight = weight;
                    built |= mpGropers[0]->mpPasses[passIndex].BuildTime(passTime, passWeight);
                }

                if (built)
                {
                    ++mGroperCount;
                }
            }
        }
    }

    return built;
}

/**
  \brief Defaults: z write on, bilinear mip mapped, alpha test always, blend SRCALPHA, z test GEQUAL,
         256 x 256 bind size.
*/
// 0x831DA898
void cGroperMaterialSettings::Init()
{
    mFlags = eFLAG_ZWRITE;
    mBindWidth = 256;
    mBindHeight = 256;
    mMipMapBias = 0.0f;
    mAlphaTestMode = eGROPER_ALPHATEST_ALWAYS;
    mBlendMode = eGROPER_BLEND_SRCALPHA;
    mTextureMode = eGROPER_TEXTURE_BILINEAR_MIPMAPPED;
    mLayer = 0;
    mAlphaTestValue = 0;
    mpLayerGroupName = NULL;
    mpRenderRegionName = NULL;
    mReserved = 0;
    mZBias = 0;
    mZTestMode = eGROPER_ZTEST_GEQUAL;
}

// 0x831DA8F0
void cGroperMaterialSettings::DeInit()
{
}

namespace GROPERS
{

/**
  \brief Detaches a bind group, frees its renderer data and frees it.
  \param apBindGroup  The bind group.
*/
// 0x831DDB40
void BindGroupDestroy(cGroperBindGroup *apBindGroup)
{
    if (apBindGroup != NULL)
    {
        BindGroupDetach(apBindGroup);
        mpRenderer->BindGroupDestroy(apBindGroup->mRendererData);
        apBindGroup->DeInit();
        GROPERS_FREE(apBindGroup);
    }
}

/**
  \brief Reads a bind group from text (a GROPER_BINDGROUP chunk with GROPER_BINDING and GROPER_STATE
         chunks), builds and attaches it.
  \param apText  The text.
  \param aSize   Its length.
  \return        The bind group, NULL when the text has none.
*/
// 0x831DDBB8
cGroperBindGroup *BindGroupTextLoad(const char *apText, unsigned int aSize)
{
    cGroperBindGroup *pBindGroup = NULL;
    cGroperBinding *pBinding = NULL;
    cGroperState *pState = NULL;
    unsigned int bindingIndex = 0;
    unsigned int stateIndex = 0;
    unsigned int position = 0;
    bool done = false;
    unsigned int state = eTEXT_NONE;
    int depth = 0;
    cLionArgsParser args;

    while (position < aSize && !done)
    {
        position = args.BuildArgs(apText, position, aSize);

        switch (state)
        {
        case eTEXT_NONE:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "GROPER_BINDGROUP") == 0)
                    {
                        pBindGroup = BindGroupCreate();
                        pBindGroup->BindingsAlloc(args.GetChunkCount(apText, position, aSize, "GROPER_BINDING"));
                        pBinding = pBindGroup->mpBindings;
                        bindingIndex = 0;
                        state = eTEXT_BINDGROUP;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    done = --depth <= 0;
                }
            }
            break;

        case eTEXT_BINDGROUP:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "GROPER_BINDING") == 0)
                    {
                        pBinding = &pBindGroup->mpBindings[bindingIndex];
                        pBinding->StatesAlloc(args.GetChunkCount(apText, position, aSize, "GROPER_STATE"));
                        pState = pBinding->mpStates;
                        stateIndex = 0;
                        state = eTEXT_BINDING;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    if (--depth <= 0)
                    {
                        state = eTEXT_NONE;
                    }
                }
                else
                {
                    gGroperBindGroupTokenTable.MemberBuild(args, pBindGroup, mpAllocator);
                }
            }
            break;

        case eTEXT_BINDING:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp(args.GetpArg(1), "GROPER_STATE") == 0)
                    {
                        state = eTEXT_STATE;
                        pState = &pBinding->mpStates[stateIndex];
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    pBinding->Build();
                    ++bindingIndex;
                    state = eTEXT_BINDGROUP;
                }
                else
                {
                    gGroperBindingTokenTable.MemberBuild(args, pBinding, mpAllocator);
                }
            }
            break;

        case eTEXT_STATE:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    pState->Build();
                    ++stateIndex;
                    state = eTEXT_BINDING;
                }
                else
                {
                    gGroperStateTokenTable.MemberBuild(args, pState, mpAllocator);
                }
            }
            break;
        }
    }

    if (pBindGroup != NULL)
    {
        pBindGroup->Build();
        BindGroupAttach(pBindGroup);
    }

    return pBindGroup;
}

// 0x831DDEB8
void BindGroupUnLoad(cGroperBindGroup *apBindGroup)
{
    if (apBindGroup != NULL)
    {
        BindGroupDestroy(apBindGroup);
    }
}

} // namespace GROPERS
