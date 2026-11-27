// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "GLOOM" post-processing plugin (cLionPostProPluginGloom) and its behaviour's members
/// (cLionPostProBehaviourGloom): a darkening bloom.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_Gloom.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A46638), its inline destructor (0x83A46650) and deleting destructor (0x83A46660) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a GLOOM behaviour the text sets (0x844B4590).
sLionMemberToken gLionPostProPluginGloomTokens[6] =
{
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourGloom, mHighlightThreshold), "HIGHLIGHT_THRESHOLD", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourGloom, mHighlightIntensity), "HIGHLIGHT_INTENSITY", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourGloom, mGlowIntensity), "GLOW_INTENSITY", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourGloom, mBlurWidth), "BLUR_WIDTH", 0 },
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourGloom, mBlurIterations), "BLUR_ITERATIONS", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginGloomTokens (0x844B4608; its dynamic initializer 0x84207298 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginGloomTokenTable(gLionPostProPluginGloomTokens);

/**
  \brief Keeps the allocator the behaviours are made from (the callback is left as it is).
  \param apAllocator  The allocator.
*/
// 0x83A466A8
void cLionPostProPluginGloom::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x83A466B0
void cLionPostProPluginGloom::AppDeInit()
{
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A466B8
cLionPostProBehaviour *cLionPostProPluginGloom::BehaviourCreate()
{
#line 70 // the binary's allocation line
    cLionPostProBehaviourGloom *pBehaviour = static_cast<cLionPostProBehaviourGloom *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourGloom), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourGloom;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A46748
void cLionPostProPluginGloom::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A467B8
unsigned int cLionPostProPluginGloom::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourGloom);
}

// 0x83A467C0
const char *cLionPostProPluginGloom::GetpName() const
{
    return "GLOOM";
}

// 0x83A467D0
const cLionTokenTable *cLionPostProPluginGloom::GetpTokenTable() const
{
    return &sLionPostProPluginGloomTokenTable;
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A467E0
void cLionPostProPluginGloom::SetDataCallbak(tLionPostProGloomCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourGloom *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourGloom *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourGloom *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourGloom *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}

/**
  \brief Sets the default settings.
*/
// 0x83A46818
void cLionPostProBehaviourGloom::Init()
{
    mHighlightThreshold = 0.9f;
    mBlurIterations = 4;
    mHighlightIntensity = 0.5f;
    mGlowIntensity = 2.0f;
    mBlurWidth = 2.8f;
}

// 0x83A46858
void cLionPostProBehaviourGloom::DeInit()
{
}

// 0x83A46860
const cLionTokenTable *cLionPostProBehaviourGloom::GetpTokenTable() const
{
    return &sLionPostProPluginGloomTokenTable;
}

// 0x83A46870
unsigned int cLionPostProBehaviourGloom::GetSize()
{
    return sizeof(cLionPostProBehaviourGloom);
}
