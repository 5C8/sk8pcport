// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomPlugin: interface of the Lion geometry shape plugins.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the vtable from ??_7cLionGeomPlugin@@6B@
/// (0x824D0CE0: seven pure virtuals), the layout from the code; the header name and the data member
/// names are reconstructions (UNPROVEN).

#ifndef LIONGEOMPLUGIN_H
#define LIONGEOMPLUGIN_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionGeomBehaviour;
class cLionTokenTable;

/// One geometry shape (cube, cylinder, quad, sphere): registered with cLionGeomPluginManager, found by
/// its name (GetpName) and makes the shape's cLionGeomBehaviour objects. Its constructor is
/// compiler-generated (0x83A45118 only stores the vtable).
class cLionGeomPlugin
{
public:
    cLionGeomPlugin *mpNext;                        ///< Next plugin of cLionGeomPluginManager's list.
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Set by AppInit; allocates the behaviours.

    virtual void AppInit(EA::Allocator::ITaggedAllocator *) = 0;

    virtual void AppDeInit() = 0;

    virtual const cLionTokenTable *GetpTokenTable() const = 0;

    virtual const char *GetpName() const = 0;

    virtual unsigned int GetBehaviourSize() const = 0;

    virtual cLionGeomBehaviour *BehaviourCreate() = 0;

    virtual void BehaviourDestroy(cLionGeomBehaviour *) = 0;
};

/// The shipped shape plugins (vtables ??_7cLionGeomPlugin<Shape>@@6B@ at 0x824D0CFC..0x824D0D50, the
/// instances gLionGeomPlugin<Shape> in LionGeomSystem.cpp). They add no data; their constructors are
/// compiler-generated (they only store the vtable: 0x83A45128, 0x83A45138, 0x83A45148, 0x83A452A8).
/// Each one's members are in Geom/Plugins/LionGeomPlugin_<Shape>.cpp.

/// The "Cube" plugin: makes cLionGeomBehaviourCube objects.
class cLionGeomPluginCube : public cLionGeomPlugin
{
public:
    virtual void AppInit(EA::Allocator::ITaggedAllocator *);

    virtual void AppDeInit();

    virtual const cLionTokenTable *GetpTokenTable() const;

    virtual const char *GetpName() const;

    virtual unsigned int GetBehaviourSize() const;

    virtual cLionGeomBehaviour *BehaviourCreate();

    virtual void BehaviourDestroy(cLionGeomBehaviour *);
};

/// The "Cylinder" plugin: makes cLionGeomBehaviourCylinder objects.
class cLionGeomPluginCylinder : public cLionGeomPlugin
{
public:
    virtual void AppInit(EA::Allocator::ITaggedAllocator *);

    virtual void AppDeInit();

    virtual const cLionTokenTable *GetpTokenTable() const;

    virtual const char *GetpName() const;

    virtual unsigned int GetBehaviourSize() const;

    virtual cLionGeomBehaviour *BehaviourCreate();

    virtual void BehaviourDestroy(cLionGeomBehaviour *);
};

/// The "Quad" plugin: makes cLionGeomBehaviourQuad objects.
class cLionGeomPluginQuad : public cLionGeomPlugin
{
public:
    virtual void AppInit(EA::Allocator::ITaggedAllocator *);

    virtual void AppDeInit();

    virtual const cLionTokenTable *GetpTokenTable() const;

    virtual const char *GetpName() const;

    virtual unsigned int GetBehaviourSize() const;

    virtual cLionGeomBehaviour *BehaviourCreate();

    virtual void BehaviourDestroy(cLionGeomBehaviour *);
};

/// The "Sphere" plugin: makes cLionGeomBehaviourSphere objects.
class cLionGeomPluginSphere : public cLionGeomPlugin
{
public:
    virtual void AppInit(EA::Allocator::ITaggedAllocator *);

    virtual void AppDeInit();

    virtual const cLionTokenTable *GetpTokenTable() const;

    virtual const char *GetpName() const;

    virtual unsigned int GetBehaviourSize() const;

    virtual cLionGeomBehaviour *BehaviourCreate();

    virtual void BehaviourDestroy(cLionGeomBehaviour *);
};

extern cLionGeomPluginCube gLionGeomPluginCube;
extern cLionGeomPluginCylinder gLionGeomPluginCylinder;
extern cLionGeomPluginQuad gLionGeomPluginQuad;
extern cLionGeomPluginSphere gLionGeomPluginSphere;

#endif // LIONGEOMPLUGIN_H
