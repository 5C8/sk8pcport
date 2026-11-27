// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The UCOM test: a door object whose animation interface is replaced at run time, queried through
/// UCOM::Object::QueryInterface.

#ifndef TESTS_TEST_COM_H
#define TESTS_TEST_COM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"
#include "unit/unit.h"
#include "xcore/impl/print.h"

#include <xobjbase.h>

namespace Tests {
namespace COM {

/// A UCOM interface of the test: something that animates.
struct IAnimatable : public UCOM::IUnknown
{
    // The UCOM interface members below sit on one line (17) of the original header.

    // 0x8308AA90
    static const char *_IName()
    {
        return "IAnimatable";
    }

    // 0x8308AAA0
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x8308BFA0
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAnimatable()
    {
    }

private:
    IAnimatable(const IAnimatable &);

protected:
    // 0x8308BFC0
    // Registers the interface with owner under _IName.
    IAnimatable(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IAnimatable &operator=(const IAnimatable &);

public:
    virtual void Animate() = 0;
};

/// The first animation of the door: prints its construction, destruction and animation.
class AnimateA : public IAnimatable
{
public:
    // 0x8308C130
#line 24
    AnimateA(UCOM::Object *owner)
        : IAnimatable(owner)
    {
        XCORE_SPAM("AnimateA()\n");
    }

    // 0x8308C1B8
#line 29
    virtual ~AnimateA()
    {
        XCORE_SPAM("~AnimateA()\n");
    }

    // 0x8308C250
#line 33
    virtual void Animate()
    {
        XCORE_SPAM("Animate A\n");
    }
};

/// The second animation of the door, which replaces the first: prints like AnimateA.
class AnimateB : public IAnimatable
{
public:
    // 0x8308C318
#line 40
    AnimateB(UCOM::Object *owner)
        : IAnimatable(owner)
    {
        XCORE_SPAM("AnimateB()\n");
    }

    // 0x8308C3A0
#line 46
    virtual ~AnimateB()
    {
        XCORE_SPAM("~AnimateB()\n");
    }

    // 0x8308C438
#line 50
    virtual void Animate()
    {
        XCORE_SPAM("Animate B\n");
    }
};

/// A UCOM object with one interface, IAnimatable: AnimateA at first, AnimateB after
/// DoSomethingDifferent.
class Door : public UCOM::Object
{
    IAnimatable *mAnim;

public:
    // 0x8308DC80
    Door()
        : UCOM::Object(5)
    {
        mAnim = new AnimateA(this);
    }

    /// Replaces the animation (AnimateA) with AnimateB.
    // 0x8308C500
    void DoSomethingDifferent()
    {
        delete mAnim;
        mAnim = new AnimateB(this);
    }

    // 0x8308DCF8
    ~Door()
    {
        delete mAnim;
    }
};

/// A UCOM interface of a named resource (declared only: the test never uses it).
struct IResource : public UCOM::IUnknown
{
    static const char *_IName();

    static const char *(*_IHandle())();

    virtual ~IResource();

protected:
    IResource(UCOM::Object *);

public:
    virtual const char *GetResourceName() const = 0;
};

inline void OperateOnAnimatable(IAnimatable *animate);

/// Animates pobj when it implements IAnimatable.
// 0x8308C5A0
inline void OperateOnCOMObject(UCOM::Object *pobj)
{
    IAnimatable *animate;
    if (pobj->QueryInterface(&animate))
    {
        OperateOnAnimatable(animate);
    }
}

/// Animates animate.
// 0x8308AAB0
inline void OperateOnAnimatable(IAnimatable *animate)
{
    animate->Animate();
}

} // namespace COM
} // namespace Tests

/// The UCOM test (no state).
class TestCOM
{
public:
    /// Animates a door, twice with its first animation, then once with its second.
    // 0x8308DDA0
#line 98
    void TestSimple()
    {
        Tests::COM::Door d;

        Tests::COM::OperateOnCOMObject(&d);
        Tests::COM::OperateOnCOMObject(&d);
        d.DoSomethingDifferent();
        Tests::COM::OperateOnCOMObject(&d);
    }
};

#endif // TESTS_TEST_COM_H
