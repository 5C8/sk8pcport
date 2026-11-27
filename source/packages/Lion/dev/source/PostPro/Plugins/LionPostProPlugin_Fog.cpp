// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "FOG" post-processing plugin (cLionPostProPluginFog) and its behaviour's members
/// (cLionPostProBehaviourFog): screen-space fog.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_Fog.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A46CA0), its inline destructor (0x83A46CC8) and deleting destructor (0x83A46CD8) just before BehaviourCreate.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a FOG behaviour the text sets (0x844B46A0).
sLionMemberToken gLionPostProPluginFogTokens[13] =
{
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourFog, mFogType), "FOG_TYPE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogScale[0]), "FOG_SCALE_X", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogScale[1]), "FOG_SCALE_Y", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogDir[0]), "FOG_DIR_X", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogDir[1]), "FOG_DIR_Y", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogRate), "FOG_RATE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogStart), "FOG_START", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogEnd), "FOG_END", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourFog, mFogDensity), "FOG_DENSITY", 0 },
    { eLMT_U8, NULL, offsetof(cLionPostProBehaviourFog, mFogUseAlpha), "FOG_USE_ALPHA", 0 },
    { eLMT_U8, NULL, offsetof(cLionPostProBehaviourFog, mFogUseColor), "FOG_USE_COLOR", 0 },
    { eLMT_RGBA, NULL, offsetof(cLionPostProBehaviourFog, mFogColor), "FOG_COLOR", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginFogTokens (0x844B47A4; its dynamic initializer 0x84207308 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginFogTokenTable(gLionPostProPluginFogTokens);

/**
  \brief Sets the default settings.
*/
// 0x83A46B38
void cLionPostProBehaviourFog::Init()
{
    mFogType = 0;
    mFogScale[1] = 1.0f;
    mFogScale[0] = 1.0f;
    mFogDir[1] = 0.0f;
    mFogDir[0] = 0.0f;
    mFogRate = 0.0f;
    mFogStart = 0.75f;
    mFogEnd = 1.0f;
    mFogDensity = 0.125f;
    mFogUseAlpha = false;
    mFogUseColor = false;
    mFogColor.SetRGBA(255, 255, 255, 255);
}

// 0x83A46B98
void cLionPostProBehaviourFog::DeInit()
{
}

// 0x83A46BA0
const cLionTokenTable *cLionPostProBehaviourFog::GetpTokenTable() const
{
    return &sLionPostProPluginFogTokenTable;
}

/**
  \brief Size of the behaviour: 4 in the binary, not sizeof(cLionPostProBehaviourFog) (56; binary bug,
         kept, as in the Blur, Fog and MotionBlur behaviours).
*/
// 0x83A46BB0
unsigned int cLionPostProBehaviourFog::GetSize()
{
    return 4;
}

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A46BB8
void cLionPostProPluginFog::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A46BC8
void cLionPostProPluginFog::AppDeInit()
{
}

// 0x83A46BD0
const cLionTokenTable *cLionPostProPluginFog::GetpTokenTable() const
{
    return &sLionPostProPluginFogTokenTable;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A46BE0
void cLionPostProPluginFog::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A46C50
const char *cLionPostProPluginFog::GetpName() const
{
    return "FOG";
}

// 0x83A46C60
unsigned int cLionPostProPluginFog::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourFog);
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A46C68
void cLionPostProPluginFog::SetDataCallbak(tLionPostProFogCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourFog *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourFog *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourFog *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourFog *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A46D20
cLionPostProBehaviour *cLionPostProPluginFog::BehaviourCreate()
{
#line 171 // the binary's allocation line
    cLionPostProBehaviourFog *pBehaviour = static_cast<cLionPostProBehaviourFog *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourFog), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourFog;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}
