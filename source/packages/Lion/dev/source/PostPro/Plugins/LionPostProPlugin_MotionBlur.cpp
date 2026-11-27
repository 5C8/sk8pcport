// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "MOTIONBLUR" post-processing plugin (cLionPostProPluginMotionBlur) and its behaviour's members
/// (cLionPostProBehaviourMotionBlur): motion blur of the environment, the characters and the camera.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionPostProPlugin_MotionBlur.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A468B8), its inline destructor (0x83A468D0) and deleting destructor (0x83A468E0) first.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a MOTIONBLUR behaviour the text sets (0x844B4618).
sLionMemberToken gLionPostProPluginMotionBlurTokens[6] =
{
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourMotionBlur, mEnvScale), "ENV_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourMotionBlur, mCharScale), "CHAR_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourMotionBlur, mCamScale), "CAM_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProBehaviourMotionBlur, mBlurConst), "BLUR_CONST", 0 },
    { eLMT_U32, NULL, offsetof(cLionPostProBehaviourMotionBlur, mBlurAtten), "BLUR_ATTEN", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionPostProPluginMotionBlurTokens (0x844B4690; its dynamic initializer 0x842072D0 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sLionPostProPluginMotionBlurTokenTable(gLionPostProPluginMotionBlurTokens);

/**
  \brief Sets the default settings.
*/
// 0x83A46928
void cLionPostProBehaviourMotionBlur::Init()
{
    mEnvScale = 25.0f;
    mCharScale = 25.0f;
    mCamScale = 0.1f;
    mBlurConst = 0.5f;
    mBlurAtten = 0.95f;
}

// 0x83A46960
void cLionPostProBehaviourMotionBlur::DeInit()
{
}

// 0x83A46968
const cLionTokenTable *cLionPostProBehaviourMotionBlur::GetpTokenTable() const
{
    return &sLionPostProPluginMotionBlurTokenTable;
}

/**
  \brief Size of the behaviour: 4 in the binary, not sizeof(cLionPostProBehaviourMotionBlur) (32; binary bug,
         kept, as in the Blur, Fog and MotionBlur behaviours).
*/
// 0x83A46978
unsigned int cLionPostProBehaviourMotionBlur::GetSize()
{
    return 4;
}

/**
  \brief Keeps the allocator the behaviours are made from and clears the renderer callback.
  \param apAllocator  The allocator.
*/
// 0x83A46980
void cLionPostProPluginMotionBlur::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpDataCallback = NULL;
}

// 0x83A46990
void cLionPostProPluginMotionBlur::AppDeInit()
{
}

// 0x83A46998
const cLionTokenTable *cLionPostProPluginMotionBlur::GetpTokenTable() const
{
    return &sLionPostProPluginMotionBlurTokenTable;
}

/**
  \brief Allocates a behaviour with the default settings and the plugin's renderer callback.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A469A8
cLionPostProBehaviour *cLionPostProPluginMotionBlur::BehaviourCreate()
{
#line 159 // the binary's allocation line
    cLionPostProBehaviourMotionBlur *pBehaviour = static_cast<cLionPostProBehaviourMotionBlur *>(mpAllocator->Alloc(sizeof(cLionPostProBehaviourMotionBlur), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionPostProBehaviourMotionBlur;
        pBehaviour->Init();
        pBehaviour->mpDataCallback = mpDataCallback;
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A46A38
void cLionPostProPluginMotionBlur::BehaviourDestroy(cLionPostProBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A46AA8
const char *cLionPostProPluginMotionBlur::GetpName() const
{
    return "MOTIONBLUR";
}

// 0x83A46AB8
unsigned int cLionPostProPluginMotionBlur::GetBehaviourSize() const
{
    return sizeof(cLionPostProBehaviourMotionBlur);
}

/**
  \brief Sets the renderer callback, for the plugin and its four behaviours (the default and the three
         blend behaviours PluginRegister made).
  \param apCallback  Pointer to the game's function pointer.
*/
// 0x83A46AC0
void cLionPostProPluginMotionBlur::SetDataCallbak(tLionPostProMotionBlurCallback *apCallback)
{
    mpDataCallback = apCallback;
    static_cast<cLionPostProBehaviourMotionBlur *>(mpBehaviourDefault)->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourMotionBlur *>(mpBehaviourBlend[0])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourMotionBlur *>(mpBehaviourBlend[1])->mpDataCallback = mpDataCallback;
    static_cast<cLionPostProBehaviourMotionBlur *>(mpBehaviourBlend[2])->mpDataCallback = mpDataCallback;
}
