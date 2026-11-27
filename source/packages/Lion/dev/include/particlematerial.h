// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleMaterial: the render material of a Lion particle emitter.
/// The Lion library shipped without debug information: the types come from the PDB, the inline
/// bodies were rebuilt from the copies the compiler emitted.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "ext-include/maths/vector.h"  // cVector

#ifndef PARTICLEMATERIAL_H
#define PARTICLEMATERIAL_H

#if defined _MSC_VER
    #pragma once
#endif

/// Render material of a descriptor: texture or mesh and the eFLAG_* render states.
class cParticleMaterial
{
public:
    enum
    {
        eFLAG_MULTIFRAME = 1,
        eFLAG_INTERFRAMEBLEND = 2,
        eFLAG_ALPHATESTENABLE = 4,
        eFLAG_DESTALPHATESTENABLE = 8,
        eFLAG_ZTESTENABLE = 16,
        eFLAG_ZWRITEENABLE = 32,
        eFLAG_MESH = 64,
        eFLAG_LAYERGROUP = 128,
        eFLAG_WRAPU = 256,
        eFLAG_WRAPV = 512,
        eFLAG_ZBLEND = 1024,
        eFLAG_WARPFACTORENABLE = 2048,
        eFLAG_LOWRES_BACKBUFFER = 4096,
        eDO_MESH0 = 8192,
        eDO_MESH1 = 16384,
        eDO_MESH2 = 32768,
        eDO_MESH3 = 65536,
        eDO_MESH4 = 131072,
        eDO_MESH5 = 262144,
        eDO_MESH6 = 524288,
        eDO_MESH7 = 1048576,
        eDO_MESH8 = 2097152,
        eDO_MESH9 = 4194304,
    };

    unsigned int mID;
    unsigned int mTextureHandle;
    unsigned int mMaterialHandle;
    unsigned int mMeshHandle[10];
    char *mpTextureName;
    char *mpNormalMapName;
    char *mpMeshNames[10];
    unsigned int mPercentages[10];
    unsigned int mNumMeshes;
    char *mpLayerGroupName;
    unsigned int mFlags;
    unsigned int mFrameMask;
    int mFrameBase;
    int mFrameVariance;
    int mFrameCount;
    float mZBlendDistance;
    float mNormalBlend;
    float mKeyLightAmount;
    float mIBLAmount;
    float mBumpScaleBase;
    float mBumpScaleVariance;
    cVector mWarpFactorBase;
    cVector mWarpFactorVariance;
    float mRibbonStretch;
    unsigned char mXFrames;
    unsigned char mYFrames;
    float mFPS;
    float mFPSVariance;
    unsigned char mBlendMode;
    unsigned char mAnimTexOptions;
    unsigned char mShader;
    unsigned char mNormalOption;
    unsigned char mUCoordOption;
    unsigned char mVCoordOption;
    unsigned char mAlphaTestMode;
    unsigned char mAlphaTestValue;
    unsigned char mZTestMode;
    unsigned char mPad;
    unsigned int mLayer;

    void Init();

    void CloneInit(const cParticleMaterial *);

    void DeInit();

    void Build();

    cParticleMaterial();
};

#endif // PARTICLEMATERIAL_H
