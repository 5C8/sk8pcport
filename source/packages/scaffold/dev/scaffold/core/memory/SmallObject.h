// (c) Electronic Arts. All Rights Reserved.
/// \file
/// SmallObject<T>, a base class whose operator new and delete take the instances of T from the
/// pool of SmallObjectAllocator<T>.
///
/// The out-of-room assert of operator new passes __LINE__ and the binary has that number: the
/// #line directive puts it on its line of the original file (30).

#ifndef SCAFFOLD_CORE_MEMORY_SMALLOBJECT_H
#define SCAFFOLD_CORE_MEMORY_SMALLOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "SmallObjectAllocator.h"
#include "scaffold/util/singletonholder.h"

/**
  \brief Base class of objects allocated from a pool (curiously recurring: class X : public
         SmallObject<X>). operator new takes a chunk from the SmallObjectAllocator<T> singleton,
         operator delete returns it; the debug draw primitives (Sk8::Debug) use it.
*/
template <typename T>
class SmallObject
{
public:
    virtual ~SmallObject();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int iSize);

    static void operator delete(void *p);

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *);
};

// 0x82A1A368: ~SmallObject<Sk8::Debug::Line3D> (Sk8::Debug: 0x82A1A380 <Line2D>, 0x82A1A398 <Sphere>,
// 0x82A1A3B0 <QuarterSphere>, 0x82A1A3C8 <Circle>, 0x82A1A3E0 <Box>, 0x82A1A3F8 <NonUniformBox>,
// 0x82A1A410 <Rectangle>, 0x82A1A428 <Arrow>, 0x82A1A440 <Cylinder>, 0x82A1A458 <Capsule>,
// 0x82A1A470 <Axes>, 0x82A1A488 <Text3D>, 0x82A1A4A0 <Text2D>, 0x82A1A4B8 <Text2DOutlined>,
// 0x82A1A4D0 <Triangle>, 0x82A1A4E8 <Line3D_Screen_01>, 0x82A1A500 <Triangle3D_Screen_01>;
// 0x8308B680 <MySmallObject>)
template <typename T>
inline SmallObject<T>::~SmallObject()
{
}

/**
  \brief Allocates an object from the pool of SmallObjectAllocator<T>.
  \param iSize  Size asked for; unused, every chunk of the pool holds one T.
  \return       The chunk. Asserts when the pool is full and may not grow.
*/
// 0x82A266A8: operator new<Sk8::Debug::Line3D> (Sk8::Debug: 0x82A26808 <Line2D>, 0x82A26968 <Sphere>,
// 0x82A26AC8 <QuarterSphere>, 0x82A26C28 <Circle>, 0x82A26D88 <Box>, 0x82A26EE8 <NonUniformBox>,
// 0x82A27048 <Rectangle>, 0x82A271A8 <Arrow>, 0x82A27308 <Cylinder>, 0x82A27468 <Capsule>,
// 0x82A275C8 <Axes>, 0x82A27728 <Text3D>, 0x82A27888 <Text2D>, 0x82A279E8 <Text2DOutlined>,
// 0x82A27B48 <Triangle>, 0x82A27CA8 <Line3D_Screen_01>, 0x82A27E08 <Triangle3D_Screen_01>;
// 0x8308E910 <MySmallObject>)
#line 26
template <typename T>
inline void *SmallObject<T>::operator new(unsigned int iSize)
{
    void *object = SingletonHolder<SmallObjectAllocator<T>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<T> > >::Get().Malloc();
    XCORE_ASSERT_MSG(object != NULL, "The SmallObjectAllocator has run out of room, expand it, or allow it to grow on construction");
    return object;
}

/**
  \brief Returns an object's chunk to the pool of SmallObjectAllocator<T>.
  \param p  The object.
*/
// 0x82A26768: operator delete<Sk8::Debug::Line3D> (Sk8::Debug: 0x82A268C8 <Line2D>, 0x82A26A28 <Sphere>,
// 0x82A26B88 <QuarterSphere>, 0x82A26CE8 <Circle>, 0x82A26E48 <Box>, 0x82A26FA8 <NonUniformBox>,
// 0x82A27108 <Rectangle>, 0x82A27268 <Arrow>, 0x82A273C8 <Cylinder>, 0x82A27528 <Capsule>,
// 0x82A27688 <Axes>, 0x82A277E8 <Text3D>, 0x82A27948 <Text2D>, 0x82A27AA8 <Text2DOutlined>,
// 0x82A27C08 <Triangle>, 0x82A27D68 <Line3D_Screen_01>, 0x82A27EC8 <Triangle3D_Screen_01>;
// 0x8308E9D0 <MySmallObject>)
template <typename T>
inline void SmallObject<T>::operator delete(void *p)
{
    // The binary runs the (virtual) destructor once more here, after the delete expression has
    // already run it, before the chunk goes back to the free list.
    static_cast<SmallObject *>(p)->~SmallObject();
    SingletonHolder<SmallObjectAllocator<T>, DynamicMemorySingletonTypeTraits<SmallObjectAllocator<T> > >::Get().Free(p);
}

#endif // SCAFFOLD_CORE_MEMORY_SMALLOBJECT_H
