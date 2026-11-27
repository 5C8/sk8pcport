// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Observable: a fixed-capacity list of observers that are notified together.

#ifndef UTIL_OBSERVABLE_H
#define UTIL_OBSERVABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/algorithm.h"
#include "EASTL/fixed_vector.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/util.h"

#include <utility>

namespace Sk8 {

class Actor;

/// Subject side of the observer pattern: up to N observers of the interface T, each attached at most once, all
/// called through Notify with a function object (e.g. eastl::bind2nd(eastl::mem_fun(&T::OnSkaterCreated), actor)).
/// The list is mutable: observers attach and detach through a const subject.
template <typename T, int N>
class Observable
{
    typedef eastl::fixed_vector<T *,N,1,eastl::allocator> Container;
    typedef T **iterator;
    mutable eastl::fixed_vector<T *,N,1,eastl::allocator> mList;

public:
    ~Observable();

    bool IsAttached(T *observer) const;

    void AddObserver(T *observer) const;

    void RmvObserver(T *observer) const;

    template <typename F>
    void Notify(const F &notifyFunc) const;
};

// (#line: the binary has the asserts of these members on lines 21, 30 and 37 of the original header, where they
// were defined in the class.)

/**
  \brief Destroys the list; every observer must have detached by now.
*/
// 0x82A49CC0: Observable<Sk8::ISkaterObserver,10>
template <typename T, int N>
inline Observable<T,N>::~Observable()
{
#line 21
    XCORE_ASSERT(mList.empty());
}
#line 61 // back to this file's own line numbers

/**
  \brief Whether observer is in the list.
*/
// 0x8297FC38: Observable<Sk8::ISkaterObserver,10>
template <typename T, int N>
inline bool Observable<T,N>::IsAttached(T *observer) const
{
    return eastl::find(mList.begin(), mList.end(), observer) != mList.end();
}

/**
  \brief Adds an observer that is not attached yet.
*/
// 0x829AC7A0: Observable<Sk8::ISkaterObserver,10>
template <typename T, int N>
inline void Observable<T,N>::AddObserver(T *observer) const
{
#line 30
    XCORE_ASSERT(!IsAttached(observer));
    mList.push_back(observer);
}
#line 84 // back to this file's own line numbers

/**
  \brief Removes an attached observer (the last observer of the list takes its place).
*/
// 0x82995450: Observable<Sk8::ISkaterObserver,10>
template <typename T, int N>
inline void Observable<T,N>::RmvObserver(T *observer) const
{
    iterator it = eastl::find(mList.begin(), mList.end(), observer);
#line 37
    XCORE_ASSERT(it != mList.end());
    xcore::vector_eraseback(mList, it);
}
#line 98 // back to this file's own line numbers

/**
  \brief Calls a function object on every observer.
  \param notifyFunc  Called with each observer (T *).
*/
// 0x82A5B488: Notify<eastl::binder2nd<eastl::mem_fun1_t<void,Sk8::ISkaterObserver,Sk8::Actor const *> > >
//             of Observable<Sk8::ISkaterObserver,10>
template <typename T, int N>
template <typename F>
inline void Observable<T,N>::Notify(const F &notifyFunc) const
{
    // Iterate over a copy of the list: an observer may attach or detach observers while it is notified.
    Container observers(mList);

    for (iterator it = observers.begin(), end = observers.end(); it != end; ++it)
        notifyFunc(*it);
}

} // namespace Sk8

#endif // UTIL_OBSERVABLE_H
