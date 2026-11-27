// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "WARP" post-processing plugin (cLionPostProPluginWarp) and its behaviour's members
/// (cLionPostProBehaviourWarp): a scrolling, tiled perturbation of the image.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_Warp.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A45E88), its inline destructor (0x83A45EA0) and deleting destructor (0x83A45EB0) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a WARP behaviour the text sets (0x844B43B0).
sLionMemberToken gLionPostProPluginWarpTokens[7] =
{
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourWarp, mPerturbScale), "PERTURB_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourWarp, mTileScale[0]), "TILE_SCALE_U", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourWarp, mTileScale[1]), "TILE_SCALE_V", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourWarp, mScroll[0]), "SCROLL_U", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourWarp, mScroll[1]), "SCROLL_V", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourWarp, mScrollRate), "SCROLL_RATE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginWarpTokens (0x844B443C; its dynamic initializer 0x842071F0 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginWarpTokenTable(gLionPostProPluginWarpTokens);

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A45EF8
void cLionPostProPluginWarp::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A45F08
void cLionPostProPluginWarp::AppDeInit()
{
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A45F10
cLionPostProBehaviour *cLionPostProPluginWarp::BehaviourCreate()
{
#line 72 // the binary's allocation line
    cLionPostProBehaviourWarp *pBehaviour = static_cast<cLionPostProBehaviourWarp *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourWarp), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourWarp;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A45FA0
void cLionPostProPluginWarp::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A46010
unsigned int cLionPostProPluginWarp::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourWarp);
}

// 0x83A46018
const char *cLionPostProPluginWarp::GetpName() const
{
    return "WARP";
}

// 0x83A46028
const cLionTokenTable *cLionPostProPluginWarp::GetpTokenTable() const
{
    return &sLionPostProPluginWarpTokenTable;
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A46038
void cLionPostProPluginWarp::SetDataCallbak(tLionPostProWarpCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourWarp *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourWarp *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourWarp *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourWarp *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}

/**
  \brief Sets the default settings.
*/
// 0x83A46070
void cLionPostProBehaviourWarp::Init()
{
    mPerturbScale = 5.0f;
    mTileScale[0] = 10.0f;
    mTileScale[1] = 5.0f;
    mScroll[0] = -1.0f;
    mScroll[1] = 0.0f;
    mScrollRate = 0.25f;
}

// 0x83A460B8
void cLionPostProBehaviourWarp::DeInit()
{
}

// 0x83A460C0
const cLionTokenTable *cLionPostProBehaviourWarp::GetpTokenTable() const
{
    return &sLionPostProPluginWarpTokenTable;
}

// 0x83A460D0
unsigned int cLionPostProBehaviourWarp::GetSize()
{
    return sizeof(cLionPostProBehaviourWarp);
}
