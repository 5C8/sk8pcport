// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL queue: an adapter giving a sequence container (deque by default) the first-in,
/// first-out interface of std::queue, plus get_container() for access to the container.
///
/// The generated file had one explicit specialization per instantiation (8 queue classes; 34
/// functions of 8 members in the binary); this is the generic template they came from. Its member
/// set is the one the PDB lists for EASTL 1.05 (no swap or validate yet).

#ifndef EASTL_QUEUE_H
#define EASTL_QUEUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/deque.h"
#include <stddef.h>

namespace eastl {

/// queue
///
/// queue is an adapter class that provides a FIFO (first-in, first-out) interface by wrapping a
/// sequence container that provides push_back, pop_front, front and back: deque, list,
/// fixed_list (the game uses all of these). vector cannot be used, as it has no pop_front.
/// Stripped libraries: 0x83A52998: queue<RealmcCore::IRunnableTask *,deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>> implicit destructor, 0x83A53DE8: queue<RealmcCore::MessagePtr,list<RealmcCore::MessagePtr,RealmcCore::allocator>> implicit destructor.
template <typename T, typename Container = eastl::deque<T, EASTLAllocatorType, DEQUE_DEFAULT_SUBARRAY_SIZE(T)> >
class queue
{
public:
    typedef queue<T, Container>                 this_type;
    typedef Container                           container_type;
    typedef typename Container::value_type      value_type;
    typedef typename Container::reference       reference;
    typedef typename Container::const_reference const_reference;
    typedef typename Container::size_type       size_type;

public:               // Public so that the global comparison operators can be implemented without friend declarations.
    container_type c; // The C++ standard specifies a protected member variable of type Container called 'c'.

public:
    queue();
    explicit queue(const container_type &x);

    bool      empty() const;
    size_type size() const;

    reference       front();
    const_reference front() const;

    reference       back();
    const_reference back() const;

    void push(const value_type &value);
    void pop();

    container_type       &get_container();
    const container_type &get_container() const;

}; // class queue



///////////////////////////////////////////////////////////////////////
// queue
///////////////////////////////////////////////////////////////////////

// 0x829FD5F0: queue<int,deque<int,allocator,64> > (and the other 5; the container's default
// constructor, inlined for deque, called for fixed_list); stripped libraries: 0x83A52D58: queue<RealmcCore::IRunnableTask *,deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>>, 0x83A53BF0: queue<RealmcCore::MessagePtr,list<RealmcCore::MessagePtr,RealmcCore::allocator>>
template <typename T, typename Container>
inline queue<T, Container>::queue()
    : c()
{
    // Empty
}


template <typename T, typename Container>
inline queue<T, Container>::queue(const Container &x)
    : c(x)
{
    // Empty
}


// 0x82A750C8: queue<ICEAction,deque<ICEAction,allocator,32> > (and the other 4); stripped libraries: 0x83A50668: queue<RealmcCore::IRunnableTask *,deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>>, 0x83A50680: queue<RealmcCore::MessagePtr,list<RealmcCore::MessagePtr,RealmcCore::allocator>>
template <typename T, typename Container>
inline bool queue<T, Container>::empty() const
{
    return c.empty();
}


// 0x829F46E0: queue<int,deque<int,allocator,64> > (and the other 2)
template <typename T, typename Container>
inline typename queue<T, Container>::size_type
queue<T, Container>::size() const
{
    return c.size();
}


// 0x829F4738: queue<int,deque<int,allocator,64> > (and the other 5); stripped libraries: 0x83A50698: queue<RealmcCore::MessagePtr,list<RealmcCore::MessagePtr,RealmcCore::allocator>>, 0x83A51428: queue<RealmcCore::IRunnableTask *,deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>>
template <typename T, typename Container>
inline typename queue<T, Container>::reference
queue<T, Container>::front()
{
    return c.front();
}


// 0x82B91A18: queue<Sk8::LivingWorld::cIntentGenPacket *,fixed_list<Sk8::LivingWorld::cIntentGenPacket *,32,0,allocator> >
template <typename T, typename Container>
inline typename queue<T, Container>::const_reference
queue<T, Container>::front() const
{
    return c.front();
}


// 0x82B91A38: queue<Sk8::LivingWorld::cIntentGenPacket *,fixed_list<Sk8::LivingWorld::cIntentGenPacket *,32,0,allocator> >
template <typename T, typename Container>
inline typename queue<T, Container>::reference
queue<T, Container>::back()
{
    return c.back();
}


template <typename T, typename Container>
inline typename queue<T, Container>::const_reference
queue<T, Container>::back() const
{
    return c.back();
}


// 0x829FD678: queue<int,deque<int,allocator,64> > (and the other 5; deque's push_back inlined,
// list's DoInsertValue called for fixed_list); stripped libraries: 0x83A52D98: queue<RealmcCore::IRunnableTask *,deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>>, 0x83A53748: queue<RealmcCore::MessagePtr,list<RealmcCore::MessagePtr,RealmcCore::allocator>>
template <typename T, typename Container>
inline void queue<T, Container>::push(const value_type &value)
{
    c.push_back(const_cast<value_type &>(value)); // const_cast so that intrusive_list can work.
}


// 0x829F9B08: queue<int,deque<int,allocator,64> > (and the other 5); stripped libraries: 0x83A52200: queue<RealmcCore::IRunnableTask *,deque<RealmcCore::IRunnableTask *,RealmcCore::allocator,64>>, 0x83A53790: queue<RealmcCore::MessagePtr,list<RealmcCore::MessagePtr,RealmcCore::allocator>>
template <typename T, typename Container>
inline void queue<T, Container>::pop()
{
    c.pop_front();
}


template <typename T, typename Container>
inline typename queue<T, Container>::container_type &
queue<T, Container>::get_container()
{
    return c;
}


template <typename T, typename Container>
inline const typename queue<T, Container>::container_type &
queue<T, Container>::get_container() const
{
    return c;
}



///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename T, typename Container>
inline bool operator==(const queue<T, Container> &a, const queue<T, Container> &b)
{
    return (a.c == b.c);
}


template <typename T, typename Container>
inline bool operator!=(const queue<T, Container> &a, const queue<T, Container> &b)
{
    return !(a.c == b.c);
}


template <typename T, typename Container>
inline bool operator<(const queue<T, Container> &a, const queue<T, Container> &b)
{
    return (a.c < b.c);
}


template <typename T, typename Container>
inline bool operator>(const queue<T, Container> &a, const queue<T, Container> &b)
{
    return (b.c < a.c);
}


template <typename T, typename Container>
inline bool operator<=(const queue<T, Container> &a, const queue<T, Container> &b)
{
    return !(b.c < a.c);
}


template <typename T, typename Container>
inline bool operator>=(const queue<T, Container> &a, const queue<T, Container> &b)
{
    return !(a.c < b.c);
}

} // namespace eastl

#endif // EASTL_QUEUE_H
