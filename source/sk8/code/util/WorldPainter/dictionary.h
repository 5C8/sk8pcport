// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSequencer::Dictionary: the string dictionary of the world painter.

#ifndef UTIL_WORLDPAINTER_DICTIONARY_H
#define UTIL_WORLDPAINTER_DICTIONARY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/map.h"
#include "eventsys/runtime/common/eventsysinternal.h"
#include "state/transferable/behaviourcommon.h"

namespace EventSequencer {

/// String dictionary: an EASTL multimap from a key to a string (Add, Remove and Find by key), allocated through the
/// event system allocator.
struct Dictionary : public eastl::multimap<unsigned int,char const *,eastl::less<unsigned int>,EventSys::Internal::eastl_alloc>
{
    typedef eastl::multimap<unsigned int,char const *,eastl::less<unsigned int>,EventSys::Internal::eastl_alloc> base;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size);

    Dictionary();

    virtual ~Dictionary();

    void Add(const char *str, unsigned int key);

    void Remove(const char *str, unsigned int key);

    const char *Find(unsigned int key);
};

} // namespace EventSequencer

#endif // UTIL_WORLDPAINTER_DICTIONARY_H
