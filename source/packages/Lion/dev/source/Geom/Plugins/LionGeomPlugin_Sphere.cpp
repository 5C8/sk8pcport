// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The "Sphere" geometry plugin (cLionGeomPluginSphere) and its behaviour's members (cLionGeomBehaviourSphere):
/// a sphere.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the token table are reconstructions; the allocation sits on the line the
/// binary passes). LionGeomPlugin_Sphere.obj also emitted the behaviour's compiler-generated constructor
/// (0x83A45AC0), its inline destructor (0x83A45AD8) and scalar deleting destructor first.

#include "liongeomplugin.h"
#include "liongeombehaviour.h"
#include "liontokeniser.h"
#include "ext-include/coreallocator/itaggedallocator.h"

#include <new>
#include <stddef.h>

/// Members of a Sphere behaviour the text sets (0x844B42A0).
sLionMemberToken gLionGeomPluginSphereTokens[8] =
{
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourSphere, mHeight), "HEIGHT", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourSphere, mRadius), "RADIUS", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourSphere, mU0), "U0", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourSphere, mU1), "U1", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourSphere, mV0), "V0", 0 },
    { eLMT_FP32, NULL, offsetof(cLionGeomBehaviourSphere, mV1), "V1", 0 },
    { eLMT_U32, NULL, offsetof(cLionGeomBehaviourSphere, mSubdivisions), "SUBDIVISIONS", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of gLionGeomPluginSphereTokens (0x844B4340; its dynamic initializer 0x84207180 builds the name hashes
/// and registers the destructor).
static cLionTokenTable sLionGeomPluginSphereTokenTable(gLionGeomPluginSphereTokens);

/**
  \brief Sets the defaults: A unit sphere of 8 subdivisions over the whole texture (u and v 0 to 1).
*/
// 0x83A45B30
void cLionGeomBehaviourSphere::Init()
{
    mHeight = 1.0f;
    mRadius = 1.0f;
    mU0 = 0.0f;
    mU1 = 1.0f;
    mV0 = 0.0f;
    mV1 = 1.0f;
    mSubdivisions = 8;
}

// 0x83A45B68
void cLionGeomBehaviourSphere::DeInit()
{
}

// 0x83A45B70
const cLionTokenTable *cLionGeomBehaviourSphere::GetpTokenTable() const
{
    return &sLionGeomPluginSphereTokenTable;
}

/**
  \brief The same constant for every shape (its meaning is not known).
*/
// 0x83A45B80
unsigned int cLionGeomBehaviourSphere::GetSize() const
{
    return 4;
}

// 0x83A45B88
void cLionGeomPluginSphere::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x83A45B90
void cLionGeomPluginSphere::AppDeInit()
{
}

// 0x83A45B98
const cLionTokenTable *cLionGeomPluginSphere::GetpTokenTable() const
{
    return &sLionGeomPluginSphereTokenTable;
}

/**
  \brief Allocates a behaviour with the default settings.
  \return  The behaviour, or NULL when the allocation failed.
*/
// 0x83A45BA8
cLionGeomBehaviour *cLionGeomPluginSphere::BehaviourCreate()
{
#line 160 // the binary's allocation line
    cLionGeomBehaviourSphere *pBehaviour = static_cast<cLionGeomBehaviourSphere *>(mpAllocator->Alloc(sizeof(cLionGeomBehaviourSphere), __FILE__, __LINE__));

    if (pBehaviour != NULL)
    {
        new (pBehaviour) cLionGeomBehaviourSphere;
        pBehaviour->Init();
    }

    return pBehaviour;
}

/**
  \brief Releases a behaviour made by BehaviourCreate (its DeInit, then the memory; no destructor).
  \param apBehaviour  The behaviour (NULL does nothing).
*/
// 0x83A45C20
void cLionGeomPluginSphere::BehaviourDestroy(cLionGeomBehaviour *apBehaviour)
{
    if (apBehaviour != NULL)
    {
        apBehaviour->DeInit();
        mpAllocator->Free(apBehaviour, 0);
    }
}

// 0x83A45C90
const char *cLionGeomPluginSphere::GetpName() const
{
    return "Sphere";
}

// 0x83A45CA0
unsigned int cLionGeomPluginSphere::GetBehaviourSize() const
{
    return sizeof(cLionGeomBehaviourSphere);
}
