// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptDate: the ActionScript Date class, compiled out of this build of Apt.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptDate.h (its branch without APT_USE_DATE_OBJECT, which is what the binary has: the constructor
/// only asserts). The assert sits on the line the binary passes (#line).

#ifndef APTOBJECT_APTDATE_H
#define APTOBJECT_APTDATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// Date object (32 bytes, AptVFT_Date): an empty object. Apt was built without
/// APT_USE_DATE_OBJECT, so new Date(...) makes an object without methods and asserts.
class AptDate : public AptObject
{
public:
    /**
      \brief Allocates a date object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a date object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes an empty object (the date arguments are ignored) and reports that dates are compiled out.
    // 0x83A19498
    AptDate(int year, int month, int date, int hour, int minute, int second, int millisecond)
        : AptObject(AptVFT_Date)
    {
#line 120
        APT_ASSERT(0 && "APT-Warning-Date object cannot be used as it is compiled out, make sure to compile with APT_USE_DATE_OBJECT defined");
    }

protected:
    // 0x83A19590
    virtual ~AptDate()
    {
    }
};

#endif // APTOBJECT_APTDATE_H
