// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProBehaviour: the settings of one Lion post-processing descriptor, and the shipped plugins'
/// behaviours.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the vtables from ??_7cLionPostProBehaviour@@6B@
/// (0x824D17A0) and the derived ones, the layouts from the code, the data member names from each plugin's
/// token table (gLionPostProPlugin<Name>Tokens); the header name and the other member names are
/// reconstructions (UNPROVEN).

#ifndef LIONPOSTPROBEHAVIOUR_H
#define LIONPOSTPROBEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/common/colour.h"
#include "lionpostproplugin.h"

#include <stddef.h>

class cLionBindings;
class cLionPostProDescriptor;
class cLionTokenTable;

/// The settings a post-processing descriptor hands to its plugin's renderer callback; a node of the
/// descriptor's list of behaviours (key frames). The members are read and blended through the plugin's
/// token table (GetpTokenTable). Its destructor is not virtual; the derived
/// classes declare a virtual destructor (the vtable's last slot); their constructors are compiler-generated.
class cLionPostProBehaviour
{
public:
    cLionPostProBehaviour *mpNext;

    // 0x83A45E70
    cLionPostProBehaviour()
    {
        mpNext = NULL;
    }

    virtual void Init() = 0;

    virtual void DeInit() = 0;

    virtual void Lerp(const cLionPostProBehaviour &, const cLionPostProBehaviour &, float);

    virtual unsigned int GetSize() = 0;

    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float) = 0;

    virtual const cLionTokenTable *GetpTokenTable() const = 0;

    // 0x831EA8C0
    cLionPostProBehaviour *GetpNext()
    {
        return mpNext;
    }

    // 0x831EA8C8
    void SetpNext(cLionPostProBehaviour *apNext)
    {
        mpNext = apNext;
    }
};

/// WARP settings (40 bytes): a scrolling, tiled perturbation of the screen.
class cLionPostProBehaviourWarp : public cLionPostProBehaviour
{
public:
    tLionPostProWarpCallback *mpDataCallback;   ///< The plugin's (BehaviourCreate).
    float mPerturbScale;
    float mTileScale[2];                        ///< TILE_SCALE_U, TILE_SCALE_V.
    float mScroll[2];                           ///< SCROLL_U, SCROLL_V.
    float mScrollRate;
    unsigned int mUnused;                       ///< No token, not set by Init.

    // 0x83A45EA0
    virtual ~cLionPostProBehaviourWarp()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// PALETTE settings (36 bytes): colour grading.
class cLionPostProBehaviourPalette : public cLionPostProBehaviour
{
public:
    tLionPostProPaletteCallback *mpDataCallback;
    float mDelta;
    unsigned int mPalette;
    float mBrightness;
    float mContrast;
    float mHue;
    float mSaturation;

    // 0x83A46130
    virtual ~cLionPostProBehaviourPalette()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// DOF (depth of field) settings (36 bytes).
class cLionPostProBehaviourDoF : public cLionPostProBehaviour
{
public:
    tLionPostProDoFCallback *mpDataCallback;
    float mNearPlane;
    float mFarPlane;
    float mNearFocalPlane;
    float mFarFocalPlane;
    float mMaxCoC;
    float mBlurBias;

    // 0x83A463B8
    virtual ~cLionPostProBehaviourDoF()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// GLOOM settings (32 bytes): a darkening bloom.
class cLionPostProBehaviourGloom : public cLionPostProBehaviour
{
public:
    tLionPostProGloomCallback *mpDataCallback;
    float mHighlightThreshold;
    float mGlowIntensity;
    float mHighlightIntensity;
    float mBlurWidth;
    unsigned int mBlurIterations;

    // 0x83A46650
    virtual ~cLionPostProBehaviourGloom()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// MOTION_BLUR settings (32 bytes).
class cLionPostProBehaviourMotionBlur : public cLionPostProBehaviour
{
public:
    tLionPostProMotionBlurCallback *mpDataCallback;
    float mEnvScale;
    float mCharScale;
    float mCamScale;
    float mBlurConst;
    float mBlurAtten;                           ///< Float in the code (Init, Render); its token says eLMT_U32.

    // 0x83A468D0
    virtual ~cLionPostProBehaviourMotionBlur()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// FOG settings (56 bytes).
class cLionPostProBehaviourFog : public cLionPostProBehaviour
{
public:
    tLionPostProFogCallback *mpDataCallback;
    unsigned int mFogType;
    float mFogScale[2];                         ///< FOG_SCALE_X, FOG_SCALE_Y.
    float mFogDir[2];                           ///< FOG_DIR_X, FOG_DIR_Y.
    float mFogRate;
    float mFogStart;
    float mFogEnd;
    float mFogDensity;
    bool mFogUseAlpha;                          ///< bool: Render passes it on unconverted; eLMT_U8 token.
    bool mFogUseColor;
    cColour8 mFogColor;

    // 0x83A46CC8
    virtual ~cLionPostProBehaviourFog()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// BLUR settings (72 bytes): directional, radial and zoom blurs.
class cLionPostProBehaviourBlur : public cLionPostProBehaviour
{
public:
    tLionPostProBlurCallback *mpDataCallback;
    unsigned int mBlurSamples;
    unsigned int mBlurType;
    float mDirStep[2];                          ///< DIR_STEP_X, DIR_STEP_Y.
    float mDirPlane;
    float mRadialCenter[2];                     ///< RADIAL_CENTER_X, RADIAL_CENTER_Y.
    float mRadialStep;
    float mRadialAoC;
    float mRadialMult;
    float mZoomCenter[2];                       ///< ZOOM_CENTER_X, ZOOM_CENTER_Y.
    float mZoomStep;
    float mZoomAoC;
    float mZoomMult;

    // 0x83A46E58
    virtual ~cLionPostProBehaviourBlur()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

/// BLOOM settings (36 bytes).
class cLionPostProBehaviourBloom : public cLionPostProBehaviour
{
public:
    tLionPostProBloomCallback *mpDataCallback;
    float mHighlightThreshold;
    float mGlowIntensity;
    float mHighlightIntensity;
    float mBlurWidth;
    float mSceneIntensity;
    unsigned int mBlurIterations;

    // 0x83A47158
    virtual ~cLionPostProBehaviourBloom()
    {
    }

    virtual void Init();
    virtual void DeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual unsigned int GetSize();
    virtual void Render(cLionPostProDescriptor *, cLionBindings *, float);
};

#endif // LIONPOSTPROBEHAVIOUR_H
