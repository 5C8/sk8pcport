// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "BLOOM" post-processing plugin (cLionPostProPluginBloom) and its behaviour's members
/// (cLionPostProBehaviourBloom): a glow around the bright parts of the image.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_Bloom.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A47140), its inline destructor (0x83A47158) and deleting destructor (0x83A47168) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a BLOOM behaviour the text sets (0x844B4908).
sLionMemberToken gLionPostProPluginBloomTokens[7] =
{
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBloom, mHighlightThreshold), "HIGHLIGHT_THRESHOLD", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBloom, mHighlightIntensity), "HIGHLIGHT_INTENSITY", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBloom, mGlowIntensity), "GLOW_INTENSITY", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBloom, mSceneIntensity), "SCENE_INTENSITY", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourBloom, mBlurWidth), "BLUR_WIDTH", 0 },
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourBloom, mBlurIterations), "BLUR_ITERATIONS", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginBloomTokens (0x844B4994; its dynamic initializer 0x84207378 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginBloomTokenTable(gLionPostProPluginBloomTokens);

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A471B0
void cLionPostProPluginBloom::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A471C0
void cLionPostProPluginBloom::AppDeInit()
{
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A471C8
cLionPostProBehaviour *cLionPostProPluginBloom::BehaviourCreate()
{
#line 72 // the binary's allocation line
    cLionPostProBehaviourBloom *pBehaviour = static_cast<cLionPostProBehaviourBloom *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourBloom), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourBloom;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A47258
void cLionPostProPluginBloom::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A472C8
unsigned int cLionPostProPluginBloom::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourBloom);
}

// 0x83A472D0
const char *cLionPostProPluginBloom::GetpName() const
{
    return "BLOOM";
}

// 0x83A472E0
const cLionTokenTable *cLionPostProPluginBloom::GetpTokenTable() const
{
    return &sLionPostProPluginBloomTokenTable;
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A472F0
void cLionPostProPluginBloom::SetDataCallbak(tLionPostProBloomCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourBloom *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourBloom *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourBloom *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourBloom *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}

/**
  \brief Sets the default settings.
*/
// 0x83A47328
void cLionPostProBehaviourBloom::Init()
{
    mHighlightThreshold = 0.9f;
    mBlurIterations = 4;
    mHighlightIntensity = 0.5f;
    mGlowIntensity = 2.0f;
    mBlurWidth = 2.8f;
    mSceneIntensity = 0.95f;
}

// 0x83A47370
void cLionPostProBehaviourBloom::DeInit()
{
}

// 0x83A47378
const cLionTokenTable *cLionPostProBehaviourBloom::GetpTokenTable() const
{
    return &sLionPostProPluginBloomTokenTable;
}

// 0x83A47388
unsigned int cLionPostProBehaviourBloom::GetSize()
{
    return sizeof(cLionPostProBehaviourBloom);
}
