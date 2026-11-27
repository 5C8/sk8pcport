// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMovieClip: the object new MovieClip() makes (a plain object of type AptVFT_MovieClip).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptMovieClip.h.

#ifndef APTOBJECT_APTMOVIECLIP_H
#define APTOBJECT_APTMOVIECLIP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// A script-created MovieClip object (32 bytes, AptVFT_MovieClip): an empty object; the movie
/// clip methods are found through MovieClip.prototype.
class AptMovieClip : public AptObject
{
public:
    /**
      \brief Allocates a movie clip object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A050E0
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a movie clip object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A19E50
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes an empty movie clip object.
    // 0x83A19D80
    AptMovieClip()
        : AptObject(AptVFT_MovieClip)
    {
    }

protected:
    // 0x83A19EB8
    virtual ~AptMovieClip()
    {
    }
};

#endif // APTOBJECT_APTMOVIECLIP_H
