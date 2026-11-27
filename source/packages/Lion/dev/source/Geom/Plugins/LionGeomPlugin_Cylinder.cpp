// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Cylinder" geometry plugin (cLionGeomPluginCylinder) and its behaviour's members (cLionGeomBehaviourCylinder):
/// a cylinder or cone.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionGeomPlugin_Cylinder.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A45718), its inline destructor (0x83A45730) and scalar deleting destructor first.

#include "liongeomplugin.h"
#include "liongeombehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a Cylinder behaviour the text sets (0x844B41C0).
sLionMemberToken gLionGeomPluginCylinderTokens[5] =
{
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourCylinder, mHeight), "HEIGHT", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourCylinder, mTopWidth), "TOP_WIDTH", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourCylinder, mBotWidth), "BOT_WIDTH", 0 },
    { eLMT_U32, NULL, offsetof(cLionGeomBehaviourCylinder, mSubdivisions), "SUBDIVISIONS", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionGeomPluginCylinderTokens (0x844B4224; its dynamic initializer 0x84207110 builds the name hashes
/// and registers the destructor).
static cLionTokenTable sLionGeomPluginCylinderTokenTable(gLionGeomPluginCylinderTokens);

/**
  \brief Sets the defaults: A unit cylinder of 8 subdivisions.
*/
// 0x83A45788
void cLionGeomBehaviourCylinder::Init()
{
    mBotWidth = 1.0f;
    mTopWidth = 1.0f;
    mHeight = 1.0f;
    mSubdivisions = 8;
}

// 0x83A457A8
void cLionGeomBehaviourCylinder::DeInit()
{
}

// 0x83A457B0
const cLionTokenTable *cLionGeomBehaviourCylinder::GetpTokenTable() const
{
    return &sLionGeomPluginCylinderTokenTable;
}

/**
  \brief The same constant for every shape (its meaning is not known).
*/
// 0x83A457C0
unsigned int cLionGeomBehaviourCylinder::GetSize() const
{
    return 4;
}

// 0x83A457C8
void cLionGeomPluginCylinder::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x83A457D0
void cLionGeomPluginCylinder::AppDeInit()
{
}

// 0x83A457D8
const cLionTokenTable *cLionGeomPluginCylinder::GetpTokenTable() const
{
    return &sLionGeomPluginCylinderTokenTable;
}

/**
  \brief Allocates a behaviour with the default settings.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A457E8
cLionGeomBehaviour *cLionGeomPluginCylinder::BehaviourCreate()
{
#line 154 // the binary's allocation line
    cLionGeomBehaviourCylinder *pBehaviour = static_cast<cLionGeomBehaviourCylinder *>(mpAllocator->Alloc(sizeof(cLionGeomBehaviourCylinder), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionGeomBehaviourCylinder;
        pBehaviour->Init();
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A45860
void cLionGeomPluginCylinder::BehaviourDestroy(cLionGeomBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A458D0
const char *cLionGeomPluginCylinder::GetpName() const
{
    return "Cylinder";
}

// 0x83A458E0
unsigned int cLionGeomPluginCylinder::GetBehaviourSize() const
{
    return sizeof(cLionGeomBehaviourCylinder);
}
