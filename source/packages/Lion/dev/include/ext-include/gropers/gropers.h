// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Gropers: animated material passes for Lion (texture animation, UV transforms, colour and alpha waves),
/// switched between by bind groups whose bindings pick a groper per renderer state, with cross-fades.
/// The Lion library shipped without debug information and no game code uses this part of it, so no PDB
/// describes these types: this header was rebuilt from the binary. The header name, the enumerator,
/// class member and iGroper method names are reconstructions (UNPROVEN); the names of the members a text
/// file can set come from the token tables (gGroper*Tokens), the layouts from the code.

// The Lion types this header uses (cColour8, cMatrix, cTime, cParticleRandomSeed, cParticleWaveForm) come
// from the former global PDB type header.
#include "ext-include/common/colour.h"  // cColour8
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "ext-include/maths/c/matrix_c.inl"  // cMatrix
#include "ext-include/maths/vector.h"  // cVector
#include "particlerandomseed.h"  // cParticleRandomSeed
#include "particlewaveform.h"  // cParticleWaveForm, cParticleWaveFormTable, eTABLE_LIMIT, eTYPE_NOISE, eTYPE_NOISE_SMOOTH, eTYPE_NONE, ...
class cParticleWaveForm;

#ifndef EXT_INCLUDE_GROPERS_GROPERS_H
#define EXT_INCLUDE_GROPERS_GROPERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "liontokeniser.h"

namespace EA
{
    namespace Allocator
    {
        class ITaggedAllocator;
    }
}

class cGroper;
class cGroperBindGroup;
class cGroperBinding;
class cGroperInstance;
class cGroperMaterial;
class cGroperMaterialSettings;
class cGroperState;

/// What drives a pass's colour, alpha, alpha test value or mip map bias (gGroperGropeTypeStrings).
enum eGroperGropeType
{
    eGROPER_GROPE_NONE = 0,
    eGROPER_GROPE_CONST = 1,
    eGROPER_GROPE_WAVE = 2
};

/// Transform of a cGroperUV (gGroperUVTypeStrings).
enum eGroperUVType
{
    eGROPER_UV_NONE = 0,
    eGROPER_UV_ROTATE = 1,
    eGROPER_UV_SCALE = 2,
    eGROPER_UV_SCROLL = 3,
    eGROPER_UV_STRETCH = 4,
    eGROPER_UV_TRANSFORM = 5
};

/// Alpha test comparison (gGroperAlphaTestModeStrings).
enum eGroperAlphaTestMode
{
    eGROPER_ALPHATEST_NEVER = 0,
    eGROPER_ALPHATEST_ALWAYS = 1,
    eGROPER_ALPHATEST_LESS = 2,
    eGROPER_ALPHATEST_LEQUAL = 3,
    eGROPER_ALPHATEST_EQUAL = 4,
    eGROPER_ALPHATEST_GEQUAL = 5,
    eGROPER_ALPHATEST_GREATER = 6,
    eGROPER_ALPHATEST_NOTEQUAL = 7
};

/// Blend mode of a pass (gGroperBlendModeStrings).
enum eGroperBlendMode
{
    eGROPER_BLEND_COPYRGB = 0,
    eGROPER_BLEND_SRCALPHA = 1,
    eGROPER_BLEND_SRCALPHA_KEEP = 2,
    eGROPER_BLEND_COPYALPHA = 3,
    eGROPER_BLEND_DESTALPHA = 4,
    eGROPER_BLEND_DESTALPHA_KEEP = 5,
    eGROPER_BLEND_SRCALPHA_ADD = 6,
    eGROPER_BLEND_DESTALPHA_ADD = 7,
    eGROPER_BLEND_SRCALPHA_SUB = 8,
    eGROPER_BLEND_DESTALPHA_SUB = 9,
    eGROPER_BLEND_SRCDEST_5050 = 10,
    eGROPER_BLEND_SRCALPHA_ADD_KEEP = 11,
    eGROPER_BLEND_DESTALPHA_ADD_KEEP = 12,
    eGROPER_BLEND_COPYRGB_KEEP = 13,
    eGROPER_BLEND_SRCINVALPHA = 14,
    eGROPER_BLEND_SRCINVALPHA_KEEP = 15,
    eGROPER_BLEND_DESTINVALPHA = 16,
    eGROPER_BLEND_DESTINVALPHA_KEEP = 17,
    eGROPER_BLEND_SRCALPHA_LIGHTMAP = 18,
    eGROPER_BLEND_SRCALPHA_LIGHTMAP_KEEP = 19,
    eGROPER_BLEND_ADD_SRCALPHA = 20,
    eGROPER_BLEND_ADD_SRCALPHA_KEEP = 21,
    eGROPER_BLEND_ZWRITE_ONLY = 22,
    eGROPER_BLEND_SRCMINUSDEST = 23,
    eGROPER_BLEND_DESTMINUSSRC = 24,
    eGROPER_BLEND_SRCADDDEST = 25,
    eGROPER_BLEND_COUNT = 26
};

/// Face culling of a pass (gGroperCullTypeStrings).
enum eGroperCullType
{
    eGROPER_CULL_DEFAULT = 0,
    eGROPER_CULL_DOUBLESIDED = 1,
    eGROPER_CULL_BACKFACED = 2,
    eGROPER_CULL_FRONTFACED = 3
};

/// The wave forms of a pass, by what they drive (gGroperPassWaveStrings; index of cGroperPass::mpWaveForms).
enum eGroperPassWave
{
    eGROPER_PASSWAVE_ALPHA = 0,
    eGROPER_PASSWAVE_ALPHATEST = 1,
    eGROPER_PASSWAVE_MIPMAPBIAS = 2,
    eGROPER_PASSWAVE_RGB = 3,
    eGROPER_PASSWAVE_COUNT = 4
};

/// What a pass's textures are mapped as (gGroperSurfaceStrings).
enum eGroperSurface
{
    eGROPER_SURFACE_TEXTURE = 0,
    eGROPER_SURFACE_ENVMAP = 1
};

/// Texture filtering of a pass (gGroperTextureModeStrings).
enum eGroperTextureMode
{
    eGROPER_TEXTURE_POINTSAMPLE = 0,
    eGROPER_TEXTURE_BILINEAR = 1,
    eGROPER_TEXTURE_POINTSAMPLE_MIPMAPPED = 2,
    eGROPER_TEXTURE_POINTSAMPLE_LINEARMIPMAPPED = 3,
    eGROPER_TEXTURE_BILINEAR_MIPMAPPED = 4,
    eGROPER_TEXTURE_TRILINEAR_MIPMAPPED = 5,
    eGROPER_TEXTURE_ANISOTROPIC2_MIPMAPPED = 6,
    eGROPER_TEXTURE_ANISOTROPIC4_MIPMAPPED = 7
};

/// Depth test comparison of a pass (gGroperZTestModeStrings).
enum eGroperZTestMode
{
    eGROPER_ZTEST_NEVER = 0,
    eGROPER_ZTEST_ALWAYS = 1,
    eGROPER_ZTEST_GEQUAL = 2,
    eGROPER_ZTEST_GREATER = 3,
    eGROPER_ZTEST_LEQUAL = 4,
    eGROPER_ZTEST_LESS = 5
};

/// The renderer the gropers drive (set with GROPERS::SetpRenderer): it loads textures, makes the
/// renderer's materials and states for gropers and bind groups, and applies per-pass values. Handles are
/// the renderer's own. No implementation is in the shipped game; the method names are reconstructions.
class iGroper
{
public:
    /// Makes a material from a texture and a pass's settings (NULL: default settings); also stores the
    /// result through apMaterial.
    virtual unsigned int MaterialCreate(unsigned int aTexture, cGroperMaterialSettings *apSettings, const char *apName,
                                        int aType, unsigned int aFlags, float aValue, unsigned int *apMaterial) = 0;
    virtual void MaterialDestroy(unsigned int aMaterial) = 0;
    /// Applies the fog of a control to a colour; true when it changed the colour.
    virtual bool FogApply(unsigned int aRendererData, unsigned int *apRGBA) = 0;
    virtual void MipMapBiasSet(unsigned int aMaterial, float aBias) = 0;
    virtual void AlphaTestValueSet(unsigned int aMaterial, unsigned char aValue) = 0;
    virtual unsigned int TextureLoad(const char *apName, cGroperMaterialSettings *apSettings) = 0;
    virtual void TextureUnLoad(unsigned int aTexture) = 0;
    virtual void TextureBind(unsigned int aTexture) = 0;
    /// True when a registered texture's user data belongs to a bind group.
    virtual bool IsBindGroupMatch(void *apUserData, cGroperBindGroup *apBindGroup) = 0;
    /// The state (index into the binding's states) a control is in at a time.
    virtual unsigned int StateGet(unsigned int aState, const cTime &aTime) = 0;
    virtual unsigned int ControlDataCreate(void *apUserData, cGroperBindGroup *apBindGroup, cGroperBinding *apBinding) = 0;
    virtual void ControlDataDestroy(unsigned int aData) = 0;
    virtual unsigned int ControlStateCreate(void *apUserData, cGroperBindGroup *apBindGroup, cGroperBinding *apBinding) = 0;
    virtual void ControlStateDestroy(unsigned int aState) = 0;
    virtual unsigned int BindGroupCreate(cGroperBindGroup *apBindGroup) = 0;
    virtual void BindGroupDestroy(unsigned int aData) = 0;
};

/// Render settings of a pass, handed to the renderer with its textures (40 bytes).
class cGroperMaterialSettings
{
public:
    /// mFlags bits (token names FLAG_*).
    enum
    {
        eFLAG_ALPHATESTENABLE = 0x001,
        eFLAG_ALPHAWRITEDISABLE = 0x002,
        eFLAG_BIND = 0x004,
        eFLAG_LAYERGROUP = 0x008,
        eFLAG_RGBWRITEDISABLE = 0x010,
        eFLAG_VERTEXMOD = 0x020,
        eFLAG_WRAPU = 0x040,
        eFLAG_WRAPV = 0x080,
        eFLAG_ZWRITE = 0x100
    };

    unsigned int mFlags;
    int mLayer;
    float mMipMapBias;
    unsigned int mSurface;                  ///< eGroperSurface.
    int mZBias;
    char *mpRenderRegionName;
    char *mpLayerGroupName;
    unsigned short mBlendMode;              ///< eGroperBlendMode.
    unsigned short mReserved;               ///< Cleared by Init; nothing in Lion reads it.
    unsigned short mBindWidth;
    unsigned short mBindHeight;
    unsigned char mTextureMode;             ///< eGroperTextureMode.
    unsigned char mAlphaTestMode;           ///< eGroperAlphaTestMode.
    unsigned char mAlphaTestValue;
    unsigned char mZTestMode;               ///< eGroperZTestMode.

    void Init();
    void DeInit();
};

/// A UV transform of a pass (96 bytes): the transform type, its parameters and an optional wave form
/// that drives it.
class cGroperUV
{
public:
    cParticleWaveForm *mpWaveForm;
    cMatrix mMatrix;                        ///< eGROPER_UV_TRANSFORM: the transform itself.
    float mBaseU;
    float mBaseV;
    float mSpeedU;
    float mSpeedV;
    float mQuantiseU;
    float mQuantiseV;
    unsigned int mType;                     ///< eGroperUVType.

    void Init();
    void DeInit();
    void Build();
    cParticleWaveForm *WaveFormAdd();
    void WaveFormRemove();
    void Update(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
    void BuildRotate(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
    void BuildScale(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
    void BuildScroll(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
    void BuildStretch(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
    void BuildTransform(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
};

/// One pass of a groper (204 bytes): up to 8 animation frames (textures), timing, colour and alpha
/// sources, wave forms, UV transforms and the render settings.
class cGroperPass
{
public:
    /// mFlags bits (token names FLAG_*).
    enum
    {
        eFLAG_DISABLED = 0x01,
        eFLAG_ANIM_PINGPONG = 0x02,
        eFLAG_INFINITE = 0x04,
        eFLAG_INTERFRAMEBLEND = 0x08,
        eFLAG_LOOPING = 0x10,
        eFLAG_FOG = 0x20
    };

    enum
    {
        kMAX_TEXTURES = 8
    };

    float mRGBABase[4];                     ///< mRGBA0 as floats, R G B A (Build).
    float mRGBADelta[4];                    ///< mRGBA1 - mRGBA0 as floats (Build).
    char *mpTextureNames[kMAX_TEXTURES];
    unsigned int mTextures[kMAX_TEXTURES];  ///< The renderer's textures (GROPERS::GroperTexturesLoad).
    unsigned int mFlags;
    unsigned int mTextureBaseFlags;         ///< Bit n: frame n uses the material's own texture.
    float mDuration;
    float mFadeInTime;
    float mFadeOutTime;
    float mLoopTime;
    float mPauseTime;
    float mAnimSpeed;                       ///< Animation frames per second.
    cParticleWaveForm *mpWaveForms[eGROPER_PASSWAVE_COUNT];
    cGroperUV *mpUVs;
    cColour8 mRGBA0;
    cColour8 mRGBA1;
    unsigned short mCullType;               ///< eGroperCullType.
    unsigned char mTextureCount;
    unsigned char mUVCount;
    unsigned char mRGBGrope;                ///< eGroperGropeType.
    unsigned char mAlphaGrope;              ///< eGroperGropeType.
    unsigned char mMipMapBiasGrope;         ///< eGroperGropeType.
    unsigned char mAlphaTestGrope;          ///< eGroperGropeType.
    cGroperMaterialSettings mSettings;

    void Init();
    void DeInit();
    void Build();
    bool BuildTime(float &aTime, float &aWeight);
    bool BuildUVs(float aTime, cMatrix &aMatrix, cParticleRandomSeed &aSeed);
    bool BuildRGBA(float aTime, unsigned int &aRGBA, cParticleRandomSeed &aSeed);
    cParticleWaveForm *WaveFormAdd(unsigned int aWave);
    void WaveFormRemove(unsigned int aWave);
    void UVsAlloc(unsigned int aCount);
    cGroperUV *UVAdd();
    void UVRemove(cGroperUV *apUV);
    void UVMoveUp(cGroperUV *apUV);
    void UVMoveDown(cGroperUV *apUV);
};

/// A named list of passes (20 bytes); GROPERS keeps the attached ones in a list.
class cGroper
{
public:
    char *mpName;
    unsigned int mHash;                     ///< ELFHASH of mpName.
    unsigned int mPassCount;
    cGroperPass *mpPasses;
    cGroper *mpNext;

    void Init();
    void DeInit();
    void Build();
    unsigned int GetTextureCount();
    void PassesAlloc(unsigned int aCount);
    cGroperPass *PassAdd();
    void PassRemove(cGroperPass *apPass);
    void PassMoveUp(cGroperPass *apPass);
    void PassMoveDown(cGroperPass *apPass);
};

/// A state of a binding (12 bytes): the groper, by name, the binding uses in that renderer state.
class cGroperState
{
public:
    char *mpGroperName;
    cGroper *mpGroper;                      ///< The attached groper of that name, NULL while there is none.
    unsigned int mGroperHash;               ///< ELFHASH of mpGroperName.

    void Init();
    void DeInit();
    void Build();
};

/// A binding of a bind group (24 bytes): its states and the cross-fade between them.
class cGroperBinding
{
public:
    /// mFlags bits (token names FLAG_*).
    enum
    {
        eFLAG_CROSSFADE = 0x01
    };

    unsigned int mFlags;
    float mCrossFadeTime;
    char *mpScubiVar;
    unsigned int mScubiVarHash;             ///< ELFHASH of mpScubiVar.
    unsigned int mStateCount;
    cGroperState *mpStates;

    void Init();
    void DeInit();
    void Build();
    void StatesAlloc(unsigned int aCount);
    cGroperState *StateAdd();
    void StateRemove(cGroperState *apState);
    void StateMoveUp(cGroperState *apState);
    void StateMoveDown(cGroperState *apState);
};

/// A bind group (40 bytes): the bindings of the textures it matches, with the instances made for them.
class cGroperBindGroup
{
public:
    /// mFlags bits (token names FLAG_*).
    enum
    {
        eFLAG_GLOBAL = 0x01,                ///< Matches every texture of its base texture's name.
        eFLAG_INSTANCING = 0x02,
        eFLAG_BASEMATERIAL = 0x04           ///< The base material is drawn first (cGroperIterator::PassBuild).
    };

    char *mpBaseTexture;
    char *mpScubiNode;
    unsigned int mBaseTextureHash;          ///< ELFHASH of mpBaseTexture.
    unsigned int mScubiNodeHash;            ///< ELFHASH of mpScubiNode.
    unsigned int mFlags;
    unsigned int mBindingCount;
    unsigned int mRendererData;             ///< iGroper::BindGroupCreate.
    cGroperBinding *mpBindings;
    cGroperInstance *mpInstances;
    cGroperBindGroup *mpNext;

    void Init();
    void DeInit();
    void Build();
    void BindingsAlloc(unsigned int aCount);
    cGroperBinding *BindAdd();
    void BindRemove(cGroperBinding *apBinding);
    void BindMoveUp(cGroperBinding *apBinding);
    void BindMoveDown(cGroperBinding *apBinding);
};

/// The run-time state of one binding for one registered texture (40 bytes): the current and previous
/// renderer state, when each started, and the materials made for every state's groper.
class cGroperControl
{
public:
    unsigned int mState;
    unsigned int mPrevState;
    float mCrossFadeLeft;                   ///< Seconds of cross-fade still to run when the state changed.
    cTime mStartTime;
    cTime mPrevStartTime;
    cGroperBinding *mpBinding;
    unsigned int mRendererState;            ///< iGroper::ControlStateCreate.
    unsigned int mRendererData;             ///< iGroper::ControlDataCreate.
    cParticleRandomSeed mRandomSeed;
    unsigned int **mppMaterials;            ///< Per state: the materials of its groper's frames.

    void Init();
    void DeInit();
};

/// A registered texture's instance of a bind group (16 bytes): one control per binding.
class cGroperInstance
{
public:
    cGroperMaterial *mpMaterial;
    cGroperControl *mpControls;
    cGroperBindGroup *mpBindGroup;
    cGroperInstance *mpNext;                ///< Next instance of the bind group.

    void Init();
    void DeInit();
};

/// A registered texture (48 bytes; GROPERS::mMaterials, by the index TextureRegister returns).
class cGroperMaterial
{
public:
    /// mFlags bits.
    enum
    {
        eFLAG_LIGHTMAP = 0x01                ///< TextureRegister also makes the light map material.
    };

    int mRefCount;
    unsigned int mHash;                     ///< ELFHASH of the texture name.
    const char *mpName;
    void *mpUserData;
    unsigned int mFlags;
    int mType;
    unsigned int mBaseMaterial;             ///< iGroper::MaterialCreate for the texture alone.
    unsigned int mTexture;                  ///< iGroper::TextureLoad.
    unsigned int mLightMapMaterial;
    unsigned int mReserved;                 ///< Cleared by Init; nothing in Lion reads it.
    float mValue;
    cGroperInstance *mpInstance;

    void Init();
    void DeInit();
};

/// Walks the passes to draw for a registered texture at a time (Init, then PassBuild until it returns
/// false): each pass leaves its material, UV matrix and colour here for the renderer.
class cGroperIterator
{
public:
    /// mBuiltFlags bits: what the current pass set.
    enum
    {
        eBUILT_RGBA = 0x01,
        eBUILT_UVS = 0x02,
        eBUILT_VERTEXMOD = 0x04,
        eBUILT_LIGHTMAP = 0x08
    };

    bool Init(unsigned short aMaterial, const cTime &aTime);
    bool PassBuild();

    cMatrix mUVMatrix;
    cTime mTime;
    cGroperInstance *mpInstance;
    unsigned int mRGBA;
    unsigned int mTextureIndex;             ///< First frame of the current pass in the control's materials.
    unsigned int mMaterial;                 ///< The current pass's material.
    unsigned int mBaseMaterial;
    unsigned int mLightMapMaterial;
    unsigned int mBuiltFlags;
    unsigned int mBaseDone;
    unsigned int mLightMapState;            ///< 0: to do, 1: done, 2: the closing base pass is done.
    unsigned int mCullType;
    unsigned int mControlIndex;
    unsigned int mGroperCount;              ///< Gropers in use (2 while cross-fading).
    unsigned int mGroperIndex;
    unsigned int mPassIndex;
    unsigned int mSecondFrame;              ///< Inter-frame blend: the second of the two frames is next.
    float mFrameWeights[2];
    unsigned int mSurface;
    float mTimes[2];
    unsigned int mStates[2];
    float mWeights[2];
    cGroper *mpGropers[2];

private:
    bool ControlInit();
};

/// The groper system: the registered textures (materials), the attached gropers and bind groups.
namespace GROPERS
{
    enum
    {
        kMAX_MATERIALS = 4096
    };

    extern sKeyString gGroperGropeTypeStrings[3];
    extern sKeyString gGroperUVTypeStrings[6];
    extern sKeyString gGroperAlphaTestModeStrings[8];
    extern sKeyString gGroperBlendModeStrings[eGROPER_BLEND_COUNT];
    extern sKeyString gGroperCullTypeStrings[4];
    extern sKeyString gGroperPassWaveStrings[eGROPER_PASSWAVE_COUNT];
    extern sKeyString gGroperSurfaceStrings[2];
    extern sKeyString gGroperTextureModeStrings[8];
    extern sKeyString gGroperWaveTypeStrings[8];
    extern sKeyString gGroperZTestModeStrings[6];

    extern sLionMemberToken gGroperTokens[2];
    extern sLionMemberToken gGroperBindGroupTokens[6];
    extern sLionMemberToken gGroperBindingTokens[4];
    extern sLionMemberToken gGroperPassTokens[59];
    extern sLionMemberToken gGroperStateTokens[2];
    extern sLionMemberToken gGroperUVTokens[9];
    extern sLionMemberToken gGroperWaveTokens[14];

    extern cKeyStringTable gGroperAlphaTestModeTokenTable;
    extern cKeyStringTable gGroperBlendModeTokenTable;
    extern cKeyStringTable gGroperCullTypeTokenTable;
    extern cKeyStringTable gGroperGropeTypeTokenTable;
    extern cKeyStringTable gGroperPassWaveTokenTable;
    extern cKeyStringTable gGroperSurfaceTokenTable;
    extern cKeyStringTable gGroperTextureModeTokenTable;
    extern cKeyStringTable gGroperUVTypeTokenTable;
    extern cKeyStringTable gGroperWaveTypeTokenTable;
    extern cKeyStringTable gGroperZTestModeTokenTable;

    extern cLionTokenTable gGroperTokenTable;
    extern cLionTokenTable gGroperBindGroupTokenTable;
    extern cLionTokenTable gGroperBindingTokenTable;
    extern cLionTokenTable gGroperPassTokenTable;
    extern cLionTokenTable gGroperStateTokenTable;
    extern cLionTokenTable gGroperUVTokenTable;
    extern cLionTokenTable gGroperWaveTokenTable;

    extern cGroper *mpGropers;
    extern cGroperBindGroup *mpBindGroups;
    extern cGroperMaterial mMaterials[kMAX_MATERIALS];
    extern unsigned int mMaterialActiveFlags[kMAX_MATERIALS / 32];
    extern EA::Allocator::ITaggedAllocator *mpAllocator;
    extern iGroper *mpRenderer;
    extern unsigned int mDisabledFlag;
    extern unsigned int mMaterialIndexLast;

    unsigned int GetMaterialActiveFlag(const unsigned short aMaterial);
    void SetMaterialActiveFlag(const unsigned short aMaterial);
    void ClearMaterialActiveFlag(const unsigned short aMaterial);
    EA::Allocator::ITaggedAllocator *GetpAllocator();
    void Disable();
    void Enable();
    void SetpRenderer(iGroper *apRenderer);

    void AppInit(EA::Allocator::ITaggedAllocator *apAllocator);
    void AppDeInit();

    cGroperBindGroup *BindGroupCreate();
    void BindGroupDestroy(cGroperBindGroup *apBindGroup);
    void BindGroupAttach(cGroperBindGroup *apBindGroup);
    void BindGroupDetach(cGroperBindGroup *apBindGroup);
    cGroperBindGroup *BindGroupFind(cGroperMaterial *apMaterial);
    cGroperBindGroup *BindGroupTextLoad(const char *apText, unsigned int aSize);
    void BindGroupTextSave(cGroperBindGroup *apBindGroup, iLionTokeniserWriter *apWriter);
    void BindGroupUnLoad(cGroperBindGroup *apBindGroup);

    unsigned int GetBaseMaterial(unsigned short aMaterial);

    cGroper *GroperCreate(unsigned int aPassCount);
    void GroperDestroy(cGroper *apGroper);
    cGroper *GroperFind(unsigned int aHash);
    void GroperAttach(cGroper *apGroper);
    void GroperDetach(cGroper *apGroper);
    void GroperTexturesLoad(cGroper *apGroper);
    void GroperTexturesUnLoad(cGroper *apGroper);
    unsigned int *GroperMaterialsLoad(cGroper *apGroper, const char *apName, int aType, unsigned int aFlags,
                                      unsigned int aBaseTexture, float aValue);
    void GroperMaterialsUnLoad(cGroper *apGroper, unsigned int *apMaterials);
    cGroper *GroperTextLoad(const char *apText, unsigned int aSize, unsigned int &aPosition);
    void GroperTextSave(cGroper *apGroper, iLionTokeniserWriter *apWriter);
    void GroperUnLoad(cGroper *apGroper);

    cGroperInstance *InstanceCreate(cGroperMaterial *apMaterial, cGroperBindGroup *apBindGroup);
    void InstanceDestroy(cGroperInstance *apInstance);

    unsigned short TextureFind(unsigned int aHash, int aType, unsigned int aFlags, void *apUserData);
    unsigned short TextureGetFree();
    unsigned short TextureRegister(const char *apTextureName, const char *apName, int aType, unsigned int aFlags,
                                   void *apUserData, float aValue);
    void TextureUnRegister(unsigned short aMaterial);

    cLionTokenTable *GetpGroperTokenTable();
    cLionTokenTable *GetpGroperBindGroupTokenTable();
    cLionTokenTable *GetpGroperBindingTokenTable();
    cLionTokenTable *GetpGroperPassTokenTable();
    cLionTokenTable *GetpGroperStateTokenTable();
    cLionTokenTable *GetpGroperUVTokenTable();
}

#endif // EXT_INCLUDE_GROPERS_GROPERS_H
