// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's copy of the EASTL queue (namespace plasma_eastl): an adapter giving a sequence container
/// (deque by default) the first-in, first-out interface of std::queue, plus get_container() for access
/// to the container.
///
/// The generated file had one explicit specialization per instantiation (one queue class, 5 members
/// with code in the binary); this is the generic template it came from: the code of the game's EASTL
/// 1.05 queue.h (EASTL/queue.h, whose members the PDB puts on the same lines) and the member set the PDB
/// lists (no swap or validate).

#ifndef PLASMA_EASTL_QUEUE_H
#define PLASMA_EASTL_QUEUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/internal/config.h"
#include "eastl/deque.h"
#include <stddef.h>

namespace plasma_eastl {

/// queue
///
/// queue is an adapter class that provides a FIFO (first-in, first-out) interface by wrapping a
/// sequence container that provides push_back, pop_front, front and back (deque, list). vector cannot
/// be used, as it has no pop_front. PlasmaSDK uses it over deque only (Xb360Session's parameter queue).
///
template <typename T, typename Container = deque<T, allocator, PLASMA_EASTL_DEQUE_DEFAULT_SUBARRAY_SIZE(T)> >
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

// 0x833455D0: queue<Fesl::TypedParameters *,deque<Fesl::TypedParameters *,allocator,64> > (deque's
// default constructor, its default allocator argument "EASTL deque" built here)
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


// 0x83345628: queue<Fesl::TypedParameters *,deque<Fesl::TypedParameters *,allocator,64> >
template <typename T, typename Container>
inline bool queue<T, Container>::empty() const
{
    return c.empty();
}


template <typename T, typename Container>
inline typename queue<T, Container>::size_type
queue<T, Container>::size() const
{
    return c.size();
}


// 0x83345658: queue<Fesl::TypedParameters *,deque<Fesl::TypedParameters *,allocator,64> >
template <typename T, typename Container>
inline typename queue<T, Container>::reference
queue<T, Container>::front()
{
    return c.front();
}


template <typename T, typename Container>
inline typename queue<T, Container>::const_reference
queue<T, Container>::front() const
{
    return c.front();
}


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


// 0x83345688: queue<Fesl::TypedParameters *,deque<Fesl::TypedParameters *,allocator,64> >
template <typename T, typename Container>
inline void queue<T, Container>::push(const value_type &value)
{
    c.push_back(const_cast<value_type &>(value)); // const_cast so that intrusive_list can work.
}


// 0x833456B8: queue<Fesl::TypedParameters *,deque<Fesl::TypedParameters *,allocator,64> >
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

} // namespace plasma_eastl

#endif // PLASMA_EASTL_QUEUE_H
