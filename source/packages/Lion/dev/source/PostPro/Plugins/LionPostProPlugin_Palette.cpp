// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "PALETTE" post-processing plugin (cLionPostProPluginPalette) and its behaviour's members
/// (cLionPostProBehaviourPalette): colour grading (palette, brightness, contrast, hue, saturation).
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_Palette.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A46118), its inline destructor (0x83A46130) and deleting destructor (0x83A46140) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a PALETTE behaviour the text sets (0x844B4450).
sLionMemberToken gLionPostProPluginPaletteTokens[7] =
{
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourPalette, mPalette), "PALETTE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourPalette, mDelta), "DELTA", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourPalette, mBrightness), "BRIGHTNESS", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourPalette, mContrast), "CONTRAST", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourPalette, mHue), "HUE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourPalette, mSaturation), "SATURATION", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginPaletteTokens (0x844B44DC; its dynamic initializer 0x84207228 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginPaletteTokenTable(gLionPostProPluginPaletteTokens);

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A46188
void cLionPostProPluginPalette::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A46198
void cLionPostProPluginPalette::AppDeInit()
{
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A461A0
cLionPostProBehaviour *cLionPostProPluginPalette::BehaviourCreate()
{
#line 72 // the binary's allocation line
    cLionPostProBehaviourPalette *pBehaviour = static_cast<cLionPostProBehaviourPalette *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourPalette), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourPalette;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A46230
void cLionPostProPluginPalette::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A462A0
unsigned int cLionPostProPluginPalette::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourPalette);
}

// 0x83A462A8
const char *cLionPostProPluginPalette::GetpName() const
{
    return "PALETTE";
}

// 0x83A462B8
const cLionTokenTable *cLionPostProPluginPalette::GetpTokenTable() const
{
    return &sLionPostProPluginPaletteTokenTable;
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A462C8
void cLionPostProPluginPalette::SetDataCallbak(tLionPostProPaletteCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourPalette *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourPalette *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourPalette *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourPalette *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}

/**
  \brief Sets the default settings.
*/
// 0x83A46300
void cLionPostProBehaviourPalette::Init()
{
    mDelta = 0.25f;
    mPalette = 0;
    mBrightness = 1.0f;
    mContrast = 1.0f;
    mSaturation = 1.0f;
    mHue = 0.0f;
}

// 0x83A46338
void cLionPostProBehaviourPalette::DeInit()
{
}

// 0x83A46340
const cLionTokenTable *cLionPostProBehaviourPalette::GetpTokenTable() const
{
    return &sLionPostProPluginPaletteTokenTable;
}

// 0x83A46350
unsigned int cLionPostProBehaviourPalette::GetSize()
{
    return sizeof(cLionPostProBehaviourPalette);
}
