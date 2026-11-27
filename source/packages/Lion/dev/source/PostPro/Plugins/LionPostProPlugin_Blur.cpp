// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "BLUR" post-processing plugin (cLionPostProPluginBlur) and its behaviour's members
/// (cLionPostProBehaviourBlur): directional, radial and zoom blurs.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_Blur.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A46E40), its inline destructor (0x83A46E58) and deleting destructor (0x83A46E68) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a BLUR behaviour the text sets (0x844B47B8).
sLionMemberToken gLionPostProPluginBlurTokens[16] =
{
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourBlur, mBlurSamples), "BLUR_SAMPLES", 0 },
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourBlur, mBlurType), "BLUR_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mDirStep[0]), "DIR_STEP_X", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mDirStep[1]), "DIR_STEP_Y", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mDirPlane), "DIR_PLANE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mRadialCenter[0]), "RADIAL_CENTER_X", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mRadialCenter[1]), "RADIAL_CENTER_Y", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mRadialStep), "RADIAL_STEP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mRadialAoC), "RADIAL_AOC", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mRadialMult), "RADIAL_MULT", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mZoomCenter[0]), "ZOOM_CENTER_X", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mZoomCenter[1]), "ZOOM_CENTER_Y", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mZoomStep), "ZOOM_STEP", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mZoomAoC), "ZOOM_AOC", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBlur, mZoomMult), "ZOOM_MULT", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginBlurTokens (0x844B48F8; its dynamic initializer 0x84207340 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginBlurTokenTable(gLionPostProPluginBlurTokens);

/**
  \brief Sets the default settings.
*/
// 0x83A46EB0
void cLionPostProBehaviourBlur::Init()
{
    mBlurSamples = 4;
    mBlurType = 0;
    mDirStep[1] = 0.0f;
    mDirStep[0] = 0.0f;
    mDirPlane = 0.75f;
    mRadialCenter[1] = 0.5f;
    mRadialCenter[0] = 0.5f;
    mRadialStep = 0.01f;
    mRadialAoC = 0.125f;
    mRadialMult = 2.0f;
    mZoomCenter[1] = 0.5f;
    mZoomCenter[0] = 0.5f;
    mZoomStep = 0.01f;
    mZoomAoC = 0.125f;
    mZoomMult = 2.0f;
}

// 0x83A46F28
void cLionPostProBehaviourBlur::DeInit()
{
}

// 0x83A46F30
const cLionTokenTable *cLionPostProBehaviourBlur::GetpTokenTable() const
{
    return &sLionPostProPluginBlurTokenTable;
}

/**
  \brief Size of the behaviour: 4 in the binary, not sizeof(cLionPostProBehaviourBlur) (72; binary bug,
         kept, as in the Blur, Fog and MotionBlur behaviours).
*/
// 0x83A46F40
unsigned int cLionPostProBehaviourBlur::GetSize()
{
    return 4;
}

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A46F48
void cLionPostProPluginBlur::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A46F58
void cLionPostProPluginBlur::AppDeInit()
{
}

// 0x83A46F60
const cLionTokenTable *cLionPostProPluginBlur::GetpTokenTable() const
{
    return &sLionPostProPluginBlurTokenTable;
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A46F70
cLionPostProBehaviour *cLionPostProPluginBlur::BehaviourCreate()
{
#line 176 // the binary's allocation line
    cLionPostProBehaviourBlur *pBehaviour = static_cast<cLionPostProBehaviourBlur *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourBlur), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourBlur;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A47000
void cLionPostProPluginBlur::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A47070
const char *cLionPostProPluginBlur::GetpName() const
{
    return "BLUR";
}

// 0x83A47080
unsigned int cLionPostProPluginBlur::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourBlur);
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A47088
void cLionPostProPluginBlur::SetDataCallbak(tLionPostProBlurCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourBlur *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourBlur *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourBlur *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourBlur *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}
