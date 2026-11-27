// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The element interfaces of the rwmovie private containers (copy, compare and destroy an element), the result
/// of a comparison and the EA result code the containers return.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the Skate 1 PDB types and the
/// binary (Skate 2 and Skate It name this header; ~IComparator is on Skate It's struct.h:75). The types were
/// in rwcore's resourcetarget.h before (the generator had no file for them).

#ifndef RWMOVIE_PRIVATE_STRUCT_H
#define RWMOVIE_PRIVATE_STRUCT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {

/// Result code of the container operations (Skate 2 PDB: an unnamed enum of namespace EA).
enum
{
    SUCCESS = 0
};

} // namespace EA

namespace rw {

/// The result of a comparison.
enum Relation
{
    LESS = -1,
    EQUAL = 0,
    GREATER = 1,
};

/// Copies an element into a node's storage.
class ICloner
{
public:
    virtual int Clone(void *, const void *, const unsigned int) = 0;

    virtual ~ICloner()
    {
    }
};

/// Compares two elements (the containers' sorted insert, merge, find and sort).
class IComparator
{
public:
    virtual Relation Compare(const void *, const void *) = 0;

    // 0x839D4B08 (out-of-line copy in videorenderablemanager.obj)
    virtual ~IComparator()
    {
    }
};

/// Destroys an element.
class IDestructor
{
public:
    virtual void Destroy(void *) = 0;

    virtual ~IDestructor()
    {
    }
};

} // namespace rw

#endif // RWMOVIE_PRIVATE_STRUCT_H
