// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Cube" geometry plugin (cLionGeomPluginCube) and its behaviour's members (cLionGeomBehaviourCube):
/// a box.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionGeomPlugin_Cube.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A45CA8), its inline destructor (0x83A45CC0) and scalar deleting destructor first.

#include "liongeomplugin.h"
#include "liongeombehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a Cube behaviour the text sets (0x844B4350).
sLionMemberToken gLionGeomPluginCubeTokens[4] =
{
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourCube, mHeight), "HEIGHT", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourCube, mWidth), "WIDTH", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourCube, mDepth), "DEPTH", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionGeomPluginCubeTokens (0x844B43A0; its dynamic initializer 0x842071B8 builds the name hashes
/// and registers the destructor).
static cLionTokenTable sLionGeomPluginCubeTokenTable(gLionGeomPluginCubeTokens);

/**
  \brief Sets the defaults: A unit box.
*/
// 0x83A45D18
void cLionGeomBehaviourCube::Init()
{
    mWidth = 1.0f;
    mHeight = 1.0f;
    mDepth = 1.0f;
}

// 0x83A45D30
void cLionGeomBehaviourCube::DeInit()
{
}

// 0x83A45D38
const cLionTokenTable *cLionGeomBehaviourCube::GetpTokenTable() const
{
    return &sLionGeomPluginCubeTokenTable;
}

/**
  \brief The same constant for every shape (its meaning is not known).
*/
// 0x83A45D48
unsigned int cLionGeomBehaviourCube::GetSize() const
{
    return 4;
}

// 0x83A45D50
void cLionGeomPluginCube::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x83A45D58
void cLionGeomPluginCube::AppDeInit()
{
}

// 0x83A45D60
const cLionTokenTable *cLionGeomPluginCube::GetpTokenTable() const
{
    return &sLionGeomPluginCubeTokenTable;
}

/**
  \brief Allocates a behaviour with the default settings.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A45D70
cLionGeomBehaviour *cLionGeomPluginCube::BehaviourCreate()
{
#line 152 // the binary's allocation line
    cLionGeomBehaviourCube *pBehaviour = static_cast<cLionGeomBehaviourCube *>(mpAllocator->Alloc(sizeof(cLionGeomBehaviourCube), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionGeomBehaviourCube;
        pBehaviour->Init();
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A45DE8
void cLionGeomPluginCube::BehaviourDestroy(cLionGeomBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A45E58
const char *cLionGeomPluginCube::GetpName() const
{
    return "Cube";
}

// 0x83A45E68
unsigned int cLionGeomPluginCube::GetBehaviourSize() const
{
    return sizeof(cLionGeomBehaviourCube);
}
