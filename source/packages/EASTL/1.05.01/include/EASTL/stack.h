// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL stack: a LIFO adapter over a sequence container, like std::stack, plus get_container().
///
/// The generated file had the one instantiation as an explicit specialization:
/// stack<Sk8::BE::CACPart, vector<Sk8::BE::CACPart> > (CACBackEnd::mTempPartStack, the create-a-
/// character back end's per-player stacks of parts), 6 functions compiled without optimization.
/// This is the EASTL 1.05 template: the later reference minus its C++11, allocator, swap and
/// assert parts (the PDB member list has no swap; top and pop do not check for an empty
/// container in the binary). The copy constructor, operator= and destructor are implicit.

#ifndef EASTL_STACK_H
#define EASTL_STACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/internal/config.h"
#include "EASTL/allocator.h"
#include "EASTL/vector.h"

namespace eastl {

/// stack
///
/// stack is an adapter class that provides a LIFO (last-in, first-out) interface via wrapping a
/// sequence container that provides push_back, pop_back and back: vector, deque, list,
/// intrusive_list and (the pseudo-container) string.
///
/// Note: the default underlying container is vector, rather than the standard's deque.
///
template <typename T, typename Container = eastl::vector<T> >
class stack
{
public:
    typedef stack<T, Container>                  this_type;
    typedef          Container                   container_type;
    typedef typename Container::value_type       value_type;
    typedef typename Container::reference        reference;
    typedef typename Container::const_reference  const_reference;
    typedef typename Container::size_type        size_type;

public:
    // Public so that global comparison operators can be implemented without an inline level.
    container_type c; // The C++ standard specifies a member variable of type Container called 'c'.

public:
    stack();
    explicit stack(const container_type &x);

    bool      empty() const;
    size_type size() const;

    reference       top();
    const_reference top() const;

    void push(const value_type &value);
    void pop();

    container_type       &get_container();
    const container_type &get_container() const;

}; // class stack


///////////////////////////////////////////////////////////////////////
// stack
///////////////////////////////////////////////////////////////////////

// 0x8390F838: stack<Sk8::BE::CACPart,vector<Sk8::BE::CACPart,allocator> >
template <typename T, typename Container>
inline stack<T, Container>::stack()
    : c() // The container's default allocator argument names it ("EASTL vector").
{
    // Empty
}

template <typename T, typename Container>
inline stack<T, Container>::stack(const container_type &x)
    : c(x)
{
    // Empty
}

// 0x838F7E20: stack<Sk8::BE::CACPart,vector<Sk8::BE::CACPart,allocator> >
template <typename T, typename Container>
inline bool stack<T, Container>::empty() const
{
    return c.empty();
}

// 0x838F7E48: stack<Sk8::BE::CACPart,vector<Sk8::BE::CACPart,allocator> >
template <typename T, typename Container>
inline typename stack<T, Container>::size_type
stack<T, Container>::size() const
{
    return c.size();
}

// 0x838F7E70: stack<Sk8::BE::CACPart,vector<Sk8::BE::CACPart,allocator> >
template <typename T, typename Container>
inline typename stack<T, Container>::reference
stack<T, Container>::top()
{
    return c.back();
}

template <typename T, typename Container>
inline typename stack<T, Container>::const_reference
stack<T, Container>::top() const
{
    return c.back();
}

// 0x838F7E98: stack<Sk8::BE::CACPart,vector<Sk8::BE::CACPart,allocator> >
template <typename T, typename Container>
inline void stack<T, Container>::push(const value_type &value)
{
    c.push_back(value);
}

// 0x838F7EC8: stack<Sk8::BE::CACPart,vector<Sk8::BE::CACPart,allocator> >
template <typename T, typename Container>
inline void stack<T, Container>::pop()
{
    c.pop_back();
}

template <typename T, typename Container>
inline typename stack<T, Container>::container_type &
stack<T, Container>::get_container()
{
    return c;
}

template <typename T, typename Container>
inline const typename stack<T, Container>::container_type &
stack<T, Container>::get_container() const
{
    return c;
}


///////////////////////////////////////////////////////////////////////
// global operators
///////////////////////////////////////////////////////////////////////

template <typename T, typename Container>
inline bool operator==(const stack<T, Container> &a, const stack<T, Container> &b)
{
    return (a.c == b.c);
}

template <typename T, typename Container>
inline bool operator!=(const stack<T, Container> &a, const stack<T, Container> &b)
{
    return !(a.c == b.c);
}

template <typename T, typename Container>
inline bool operator<(const stack<T, Container> &a, const stack<T, Container> &b)
{
    return (a.c < b.c);
}

template <typename T, typename Container>
inline bool operator>(const stack<T, Container> &a, const stack<T, Container> &b)
{
    return (b.c < a.c);
}

template <typename T, typename Container>
inline bool operator<=(const stack<T, Container> &a, const stack<T, Container> &b)
{
    return !(b.c < a.c);
}

template <typename T, typename Container>
inline bool operator>=(const stack<T, Container> &a, const stack<T, Container> &b)
{
    return !(a.c < b.c);
}

} // namespace eastl

#endif // EASTL_STACK_H
