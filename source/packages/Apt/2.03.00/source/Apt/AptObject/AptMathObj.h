// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMathObj: the ActionScript Math object.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptobject\aptmathobj.h) and the Apt 3.02.02 AptMathObj.h (its
/// APT_USE_MATH_OBJECT branch, which this build has).

#ifndef APTOBJECT_APTMATHOBJ_H
#define APTOBJECT_APTMATHOBJ_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// The global Math object (32 bytes, AptVFT_Math; gpGlobalMathObject, a GC root): the Math
/// functions as native methods (the constants are looked up by objectMemberLookup).
class AptMathObj : public AptObject
{
public:
    /**
      \brief Allocates the math object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A02E68
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns the math object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A16050
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes the math object; it is a global object, so it is a GC root.
    // 0x83A15F70
    AptMathObj()
        : AptObject(AptVFT_Math, APT_OBJECTHASHSIZE)
    {
        setGCRoot(1);
    }

    // 0x83A16490
    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

    // 0x83A08BA8
    static AptValue *sMethod_sin(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_sin;
    // 0x83A08C08
    static AptValue *sMethod_cos(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_cos;
    // 0x83A08C68
    static AptValue *sMethod_atan2(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_atan2;
    // 0x83A08CF8
    static AptValue *sMethod_round(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_round;
    // 0x83A08D80
    static AptValue *sMethod_min(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_min;
    // 0x83A08E20
    static AptValue *sMethod_max(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_max;
    // 0x83A08EC0
    static AptValue *sMethod_abs(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_abs;
    // 0x83A08F68
    static AptValue *sMethod_acos(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_acos;
    // 0x83A08FC8
    static AptValue *sMethod_asin(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_asin;
    // 0x83A09028
    static AptValue *sMethod_atan(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_atan;
    // 0x83A09088
    static AptValue *sMethod_ceil(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_ceil;
    // 0x83A090E8
    static AptValue *sMethod_exp(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_exp;
    // 0x83A09148
    static AptValue *sMethod_floor(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_floor;
    // 0x83A091A8
    static AptValue *sMethod_log(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_log;
    // 0x83A09208
    static AptValue *sMethod_pow(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_pow;
    // 0x83A09298
    static AptValue *sMethod_random(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_random;
    // 0x83A09340
    static AptValue *sMethod_sqrt(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_sqrt;
    // 0x83A09398
    static AptValue *sMethod_tan(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_tan;

    // 0x839E5618
    static void CleanNativeFunctions();

protected:
    // 0x83A160B8
    virtual ~AptMathObj()
    {
    }
};

#endif // APTOBJECT_APTMATHOBJ_H
