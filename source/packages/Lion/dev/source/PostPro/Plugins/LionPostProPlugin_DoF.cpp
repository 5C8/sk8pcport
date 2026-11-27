// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "DOF" post-processing plugin (cLionPostProPluginDoF) and its behaviour's members
/// (cLionPostProBehaviourDoF): depth of field.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_DoF.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A463A0), its inline destructor (0x83A463B8) and deleting destructor (0x83A463C8) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a DOF behaviour the text sets (0x844B44F0).
sLionMemberToken gLionPostProPluginDoFTokens[7] =
{
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourDoF, mNearPlane), "NEAR_PLANE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourDoF, mFarPlane), "FAR_PLANE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourDoF, mNearFocalPlane), "NEAR_FOCAL_PLANE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourDoF, mFarFocalPlane), "FAR_FOCAL_PLANE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourDoF, mMaxCoC), "MAX_COC", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourDoF, mBlurBias), "BLUR_BIAS", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginDoFTokens (0x844B457C; its dynamic initializer 0x84207260 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginDoFTokenTable(gLionPostProPluginDoFTokens);

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A46410
void cLionPostProPluginDoF::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A46420
void cLionPostProPluginDoF::AppDeInit()
{
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A46428
cLionPostProBehaviour *cLionPostProPluginDoF::BehaviourCreate()
{
#line 72 // the binary's allocation line
    cLionPostProBehaviourDoF *pBehaviour = static_cast<cLionPostProBehaviourDoF *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourDoF), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourDoF;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A464B8
void cLionPostProPluginDoF::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A46528
unsigned int cLionPostProPluginDoF::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourDoF);
}

// 0x83A46530
const char *cLionPostProPluginDoF::GetpName() const
{
    return "DOF";
}

// 0x83A46540
const cLionTokenTable *cLionPostProPluginDoF::GetpTokenTable() const
{
    return &sLionPostProPluginDoFTokenTable;
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A46550
void cLionPostProPluginDoF::SetDataCallbak(tLionPostProDoFCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourDoF *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourDoF *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourDoF *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourDoF *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}

/**
  \brief Sets the default settings.
*/
// 0x83A46588
void cLionPostProBehaviourDoF::Init()
{
    mNearPlane = 0.0f;
    mNearFocalPlane = 5.0f;
    mFarFocalPlane = 15.0f;
    mFarPlane = 100.0f;
    mMaxCoC = 5.0f;
    mBlurBias = 1.5f;
}

// 0x83A465D0
void cLionPostProBehaviourDoF::DeInit()
{
}

// 0x83A465D8
const cLionTokenTable *cLionPostProBehaviourDoF::GetpTokenTable() const
{
    return &sLionPostProPluginDoFTokenTable;
}

// 0x83A465E8
unsigned int cLionPostProBehaviourDoF::GetSize()
{
    return sizeof(cLionPostProBehaviourDoF);
}
