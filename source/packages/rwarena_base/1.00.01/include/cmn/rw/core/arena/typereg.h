// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The arena type registry: the unfix, refix, fixup and destruct callbacks of each arena object type.

#ifndef RW_CORE_ARENA_TYPEREG_H
#define RW_CORE_ARENA_TYPEREG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "arena.h"

namespace rw {
namespace core {
namespace arena {

/// The registration of an arena object type: its type id and the callbacks that unfix, refix,
/// fix up and destruct objects of that type.
class ArenaTypeReg
{
public:
    unsigned int id;
    SizeAndAlignment *(*unfixCB)(void *, SizeAndAlignment *);
    void (*refixCB)(void *, void *, ArenaIterator *);
    unsigned int (*fixupCB)(void *, ArenaIterator *);
    void (*destructCB)(void *);

    ArenaTypeReg(unsigned int id_);

    ArenaTypeReg();

    // 0x833E0498
    unsigned int GetId() const
    {
        return id;
    }
};

/// The name of an arena object type: Find looks a type id up in the table of named object types
/// (rwtypereg.cpp) and returns an iterator to its name, or End() (a NULL name) when it has none.
class TypeStaticMetadata
{
public:
    class ConstIterator;

private:
    const char *m_name;

public:
    static TypeStaticMetadata::ConstIterator Find(unsigned int typeId);

    static TypeStaticMetadata::ConstIterator End();

    const char *GetName() const;

private:
    TypeStaticMetadata(const char *name);
};

/// An iterator over the table of named object types: it holds the metadata it points at.
class TypeStaticMetadata::ConstIterator
{
    friend class TypeStaticMetadata;

    TypeStaticMetadata m_data;

public:
    /**
      \brief Accesses the metadata the iterator points at.
      \return  The metadata.
    */
    // 0x833E04A0
    const TypeStaticMetadata *operator->() const
    {
        return &m_data;
    }

    const TypeStaticMetadata &operator*() const;

    /**
      \brief Compares two iterators.
      \param rhs  The iterator to compare with.
      \return     Whether they point at different type names.
    */
    // 0x833E1A90
    bool operator!=(const TypeStaticMetadata::ConstIterator &rhs) const
    {
        return m_data.m_name != rhs.m_data.m_name;
    }

private:
    ConstIterator(const char *ptr);
};

/// The arena type registry: a header followed by its type registrations (numEntries of them,
/// numUsed in use), opened in a buffer by rwArenaOpen.
class rw_ArenaTypeRegistry
{
public:
    rw_ArenaTypeRegHeader header;
    ArenaTypeReg record[1];

    rw_ArenaTypeRegistry();

    static rw_ArenaTypeRegistry *Open(void *buffer, unsigned int bufSize);

    ArenaTypeReg *Add(unsigned int id);

    ArenaTypeReg *Find(unsigned int id);

    // 0x833E04A8
    unsigned int Size() const
    {
        return header.numUsed;
    }

    // 0x833E04B0
    unsigned int Capacity() const
    {
        return header.numEntries;
    }

    void CopyTypeIds(unsigned int *dest);
};

ArenaTypeReg *ArenaTypeRegGetType(unsigned int id);

SizeAndAlignment *rw_DefaultUnfixCB(void *obj, SizeAndAlignment *offset);

void rw_DefaultRefixCB(void *obj, void *offset, ArenaIterator *iterator);

unsigned int rw_DefaultFixupCB(void *obj, ArenaIterator *iterator);

unsigned int rw_PassthroughWriteCB(void *ptr, unsigned int size, unsigned int prePad);

SizeAndAlignment *rw_PassthroughUnfixCB(void *obj, SizeAndAlignment *offset);

void rw_PassthroughRefixCB(void *obj, void *offset, ArenaIterator *iterator);

unsigned int rw_PassthroughFixupCB(void *obj, ArenaIterator *iterator);

void rw_AssertObjectTypeIdNotFound(unsigned int typeId, char *location);

} // namespace arena
} // namespace core
} // namespace rw

#endif // RW_CORE_ARENA_TYPEREG_H
