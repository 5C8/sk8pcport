// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Quad" geometry plugin (cLionGeomPluginQuad) and its behaviour's members (cLionGeomBehaviourQuad):
/// a flat rectangle.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionGeomPlugin_Quad.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A458E8), its inline destructor (0x83A45900) and scalar deleting destructor first.

#include "liongeomplugin.h"
#include "liongeombehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a Quad behaviour the text sets (0x844B4230).
sLionMemberToken gLionGeomPluginQuadTokens[5] =
{
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourQuad, mDotProdBase), "DOTPROD_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourQuad, mDotProdScale), "DOTPROD_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourQuad, mHeight), "HEIGHT", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourQuad, mWidth), "WIDTH", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionGeomPluginQuadTokens (0x844B4294; its dynamic initializer 0x84207148 builds the name hashes
/// and registers the destructor).
static cLionTokenTable sLionGeomPluginQuadTokenTable(gLionGeomPluginQuadTokens);

/**
  \brief Sets the defaults: A unit quad, not faded by the view angle (base 1, scale 0).
*/
// 0x83A45958
void cLionGeomBehaviourQuad::Init()
{
    mDotProdBase = 1.0f;
    mDotProdScale = 0.0f;
    mHeight = 1.0f;
    mWidth = 1.0f;
}

// 0x83A45980
void cLionGeomBehaviourQuad::DeInit()
{
}

// 0x83A45988
const cLionTokenTable *cLionGeomBehaviourQuad::GetpTokenTable() const
{
    return &sLionGeomPluginQuadTokenTable;
}

/**
  \brief The same constant for every shape (its meaning is not known).
*/
// 0x83A45998
unsigned int cLionGeomBehaviourQuad::GetSize() const
{
    return 4;
}

// 0x83A459A0
void cLionGeomPluginQuad::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x83A459A8
void cLionGeomPluginQuad::AppDeInit()
{
}

// 0x83A459B0
const cLionTokenTable *cLionGeomPluginQuad::GetpTokenTable() const
{
    return &sLionGeomPluginQuadTokenTable;
}

/**
  \brief Allocates a behaviour with the default settings.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A459C0
cLionGeomBehaviour *cLionGeomPluginQuad::BehaviourCreate()
{
#line 173 // the binary's allocation line
    cLionGeomBehaviourQuad *pBehaviour = static_cast<cLionGeomBehaviourQuad *>(mpAllocator->Alloc(sizeof(cLionGeomBehaviourQuad), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionGeomBehaviourQuad;
        pBehaviour->Init();
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A45A38
void cLionGeomPluginQuad::BehaviourDestroy(cLionGeomBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A45AA8
const char *cLionGeomPluginQuad::GetpName() const
{
    return "Quad";
}

// 0x83A45AB8
unsigned int cLionGeomPluginQuad::GetBehaviourSize() const
{
    return sizeof(cLionGeomBehaviourQuad);
}
