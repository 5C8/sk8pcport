// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomBehaviour: base class of the per-shape settings of a Lion geometry descriptor.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the vtable from ??_7cLionGeomBehaviour@@6B@
/// (0x824D121C), the layout from the code; the header name and the data member names are
/// reconstructions (UNPROVEN).

#ifndef LIONGEOMBEHAVIOUR_H
#define LIONGEOMBEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "lionbindings.h"  // cLionBindings

class cLionGeomDescriptor;
class cLionTokenTable;
struct sLionGeomDesTransform;

/// Settings of one shape (cube, cylinder, quad, sphere) of a geometry descriptor, made by the shape's
/// cLionGeomPlugin; a node of the descriptor's behaviour list. The members after the base's 8 bytes
/// belong to the derived class (their token table, GetpTokenTable, is what Lerp blends). The base
/// declares no destructor: the derived classes add a virtual one as their last vtable slot.
class cLionGeomBehaviour
{
public:
    cLionGeomBehaviour *mpNext;

    // 0x83A45700 (emitted in LionGeomPlugin_Cylinder.obj)
    cLionGeomBehaviour()
    {
        mpNext = NULL;
    }

    virtual void Init() = 0;

    virtual void DeInit() = 0;

    virtual void Lerp(const cLionGeomBehaviour &, const cLionGeomBehaviour &, float);

    virtual unsigned int GetSize() const = 0;

    virtual void Render(const cLionGeomDescriptor *, sLionGeomDesTransform *, cLionBindings *) = 0;

    virtual const cLionTokenTable *GetpTokenTable() const = 0;

    cLionGeomBehaviour *GetpNext();

    void SetpNext(cLionGeomBehaviour *);
};

// Inline members (map: inline; copies emitted in LionGeomDescriptor.obj).

// 0x831E96E0
inline cLionGeomBehaviour *cLionGeomBehaviour::GetpNext()
{
    return mpNext;
}

// 0x831E96E8
inline void cLionGeomBehaviour::SetpNext(cLionGeomBehaviour *apNext)
{
    mpNext = apNext;
}

/// The shipped shapes' settings (vtables ??_7cLionGeomBehaviour<Shape>@@6B@ at 0x824D1234..0x824D1624).
/// The members are what the shape's token table (gLionGeomPlugin<Shape>Tokens, names in quotes) reads;
/// Init, DeInit, GetSize and GetpTokenTable are in Geom/Plugins/LionGeomPlugin_<Shape>.cpp, Render in
/// Geom/RenderMethods/RenderWare/LionGeomPlugin_<Shape>_RW.cpp (empty in this build). The constructors
/// are compiler-generated (cLionGeomBehaviour's, then the vtable); the destructors are inline (map: inline,
/// copies in LionGeomPlugin_<Shape>.obj). Member names follow the tokens (UNPROVEN).

/// A box (20 bytes).
class cLionGeomBehaviourCube : public cLionGeomBehaviour
{
public:
    float mWidth;           ///< "WIDTH"
    float mHeight;          ///< "HEIGHT"
    float mDepth;           ///< "DEPTH"

    virtual void Init();

    virtual void DeInit();

    virtual unsigned int GetSize() const;

    virtual void Render(const cLionGeomDescriptor *, sLionGeomDesTransform *, cLionBindings *);

    virtual const cLionTokenTable *GetpTokenTable() const;

    // 0x83A45CC0
    virtual ~cLionGeomBehaviourCube()
    {
    }
};

/// A cylinder or cone (24 bytes).
class cLionGeomBehaviourCylinder : public cLionGeomBehaviour
{
public:
    float mBotWidth;                ///< "BOT_WIDTH"
    float mTopWidth;                ///< "TOP_WIDTH"
    float mHeight;                  ///< "HEIGHT"
    unsigned int mSubdivisions;     ///< "SUBDIVISIONS"

    virtual void Init();

    virtual void DeInit();

    virtual unsigned int GetSize() const;

    virtual void Render(const cLionGeomDescriptor *, sLionGeomDesTransform *, cLionBindings *);

    virtual const cLionTokenTable *GetpTokenTable() const;

    // 0x83A45730
    virtual ~cLionGeomBehaviourCylinder()
    {
    }
};

/// A flat rectangle, faded by the angle to the camera (24 bytes).
class cLionGeomBehaviourQuad : public cLionGeomBehaviour
{
public:
    float mWidth;           ///< "WIDTH"
    float mHeight;          ///< "HEIGHT"
    float mDotProdBase;     ///< "DOTPROD_BASE"
    float mDotProdScale;    ///< "DOTPROD_SCALE"

    virtual void Init();

    virtual void DeInit();

    virtual unsigned int GetSize() const;

    virtual void Render(const cLionGeomDescriptor *, sLionGeomDesTransform *, cLionBindings *);

    virtual const cLionTokenTable *GetpTokenTable() const;

    // 0x83A45900
    virtual ~cLionGeomBehaviourQuad()
    {
    }
};

/// A sphere or part of one, with its texture range (36 bytes).
class cLionGeomBehaviourSphere : public cLionGeomBehaviour
{
public:
    float mRadius;                  ///< "RADIUS"
    float mHeight;                  ///< "HEIGHT"
    float mU0;                      ///< "U0"
    float mU1;                      ///< "U1"
    float mV0;                      ///< "V0"
    float mV1;                      ///< "V1"
    unsigned int mSubdivisions;     ///< "SUBDIVISIONS"

    virtual void Init();

    virtual void DeInit();

    virtual unsigned int GetSize() const;

    virtual void Render(const cLionGeomDescriptor *, sLionGeomDesTransform *, cLionBindings *);

    virtual const cLionTokenTable *GetpTokenTable() const;

    // 0x83A45AD8
    virtual ~cLionGeomBehaviourSphere()
    {
    }
};

#endif // LIONGEOMBEHAVIOUR_H
