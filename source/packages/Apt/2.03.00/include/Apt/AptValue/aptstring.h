// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptString: the string value of the Apt (Flash) interpreter.

#ifndef APTVALUE_APTSTRING_H
#define APTVALUE_APTSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "AptValue/AptValue.h"  // AptValueNoGC, EAStringC
#include "aptdefine.h"

class AptValue;

/// String value of the Apt interpreter (16 bytes, not garbage collected): an EAStringC. Instances are recycled
/// through StringPool's free list (StringPool::spFirstFree, linked by mpNext); the psMethod_* natives are the
/// ActionScript String methods (charAt to toUpperCase) that objectMemberLookup finds.
class AptString : public AptValueNoGC
{
    friend class StringPool;    // the pool links and recycles the values (Apt 3.02.02 AptString.h)

public:
    enum
    {
        MAX_SIZE_KEPT_TEMP_STRING = 32,
    };

APT_ACCESS_INTERNAL:
    static AptNativeFunction *psMethod_charAt;
    static AptNativeFunction *psMethod_charCodeAt;
    static AptNativeFunction *psMethod_concat;
    static AptNativeFunction *psMethod_fromCharCode;
    static AptNativeFunction *psMethod_indexOf;
    static AptNativeFunction *psMethod_lastIndexOf;
    static AptNativeFunction *psMethod_slice;
    static AptNativeFunction *psMethod_split;
    static AptNativeFunction *psMethod_substr;
    static AptNativeFunction *psMethod_substring;
    static AptNativeFunction *psMethod_toLowerCase;
    static AptNativeFunction *psMethod_toUpperCase;

APT_ACCESS_INTERNAL:   // AptArray::sMethod_join assigns it directly (3.02.02: APT_ACCESS_INTERNAL too)
    EAStringC str;
private:
    AptString *mpNext;

public:
    /**
      \brief Allocates a string from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A018B0
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a string to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A08550
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    void cpy(const char *);

    void cpy(const EAStringC *);

    void cat(const char *);

    void cat(const EAStringC *);

    void printf(const char *, ...);

    /// \return  The string itself (the EAStringC the value holds).
    // 0x839E4690
    EAStringC *GetInternalString()
    {
        return &str;
    }

    static AptString *Create(const char *);

    /**
      \brief Creates an empty string.
      \return  The new string value.
    */
    // 0x83831488
    static AptString *Create()
    {
        return Create("");
    }

APT_ACCESS_INTERNAL:
    /// Returns the string to StringPool's free list or deletes it (Destroy).
    // 0x83A151F8
    virtual void DeleteThis()
    {
        Destroy();
    }

    /// Returns the string to StringPool's free list or deletes it (Destroy).
    // 0x83A15200
    virtual void ForceDelete()
    {
        Destroy();
    }

    void Destroy();

    virtual AptValue *objectMemberLookup(AptValue *const, const EAStringC *const) const;

    static void CleanNativeFunctions();

    static AptValue *sMethod_charAt(AptValue *, int);

    static AptValue *sMethod_charCodeAt(AptValue *, int);

    static AptValue *sMethod_concat(AptValue *, int);

    static AptValue *sMethod_fromCharCode(AptValue *, int);

    static AptValue *sMethod_indexOf(AptValue *, int);

    static AptValue *sMethod_lastIndexOf(AptValue *, int);

    static AptValue *sMethod_slice(AptValue *, int);

    static AptValue *sMethod_split(AptValue *, int);

    static AptValue *sMethod_substr(AptValue *, int);

    static AptValue *sMethod_substring(AptValue *, int);

    static AptValue *sMethod_toLowerCase(AptValue *, int);

    static AptValue *sMethod_toUpperCase(AptValue *, int);

protected:
    /// Links the string into StringPool's free list.
    // 0x839E4698
    void SetNext(AptString *const pNext)
    {
        mpNext = pNext;
    }

    /// \return  The next string in StringPool's free list.
    // 0x839E46A0
    AptString *GetNext() const
    {
        return mpNext;
    }

    /// Hidden: strings are destroyed through Destroy.
    // 0x83A085B8
    virtual ~AptString()
    {
    }

private:
    /**
      \brief Makes a string value holding a copy of \a szValue.
      \param szValue  The text.
    */
    // 0x83A084A8
    AptString(const char *szValue)
        : AptValueNoGC(AptVFT_StringValue),
          str(szValue),
          mpNext(NULL)
    {
    }

    AptString();

    bool IsConstantString();
};

#endif // APTVALUE_APTSTRING_H
