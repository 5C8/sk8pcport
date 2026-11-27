// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptArray: ActionScript's Array object.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01, include\apt\aptvalue\aptarray.h) and the Apt 3.02.02 AptArray.h.

#ifndef APTVALUE_APTARRAY_H
#define APTVALUE_APTARRAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"

/// ActionScript array (44 bytes, AptVFT_Array, garbage collected): mnLength values in mpValues
/// (mnCapacity allocated), plus the object's member hash; the psMethod_* natives are the
/// Array methods (concat to sortOn) that objectMemberLookup finds.
class AptArray : public AptObject
{
public:
    static AptNativeFunction *psMethod_concat;
    static AptNativeFunction *psMethod_join;
    static AptNativeFunction *psMethod_pop;
    static AptNativeFunction *psMethod_push;
    static AptNativeFunction *psMethod_shift;
    static AptNativeFunction *psMethod_unshift;
    static AptNativeFunction *psMethod_reverse;
    static AptNativeFunction *psMethod_sort;
    static AptNativeFunction *psMethod_splice;
    static AptNativeFunction *psMethod_slice;
    static AptNativeFunction *psMethod_sortOn;

private:
    AptValue **mpValues;
    int mnCapacity;
    int mnLength;

public:
    void set(int, AptValue *);

    AptValue *get(int);

    void toString(char *, const char * = ",");

    void toString(EAStringC &, const char * = ",");

    /// \return  The number of values in the array.
    // 0x839E47D8
    int length()
    {
        return mnLength;
    }

    /**
      \brief Allocates an array from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A021F8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns an array to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A17F28
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptArray(int, AptValue **);

    AptArray();

    static void CleanNativeFunctions();

    virtual AptValue *objectMemberLookup(AptValue *const, const EAStringC *const) const;

    virtual bool objectMemberSet(AptValue *const, const EAStringC *const, AptValue *const);

    AptValue *GetAt(const int) const;

    void SetAt(const int, AptValue *const);

    static AptValue *sMethod_concat(AptValue *, int);

    static AptValue *sMethod_join(AptValue *, int);

    static AptValue *sMethod_pop(AptValue *, int);

    static AptValue *sMethod_push(AptValue *, int);

    static AptValue *sMethod_shift(AptValue *, int);

    static AptValue *sMethod_unshift(AptValue *, int);

    static AptValue *sMethod_reverse(AptValue *, int);

    static AptValue *sMethod_sort(AptValue *, int);

    static AptValue *sMethod_splice(AptValue *, int);

    static AptValue *sMethod_slice(AptValue *, int);

    static AptValue *sMethod_sortOn(AptValue *, int);

protected:
    virtual ~AptArray();

    virtual void RegisterReferences();

    virtual void DestroyGCPointers();

private:
    void _reserve(int);

    static int defaultSortCompareFunc(const void *, const void *);

    static int defaultSortOnCompareFunc(const void *, const void *);

    static int scriptFunctionSortFunc(const void *, const void *);
};

#endif // APTVALUE_APTARRAY_H
