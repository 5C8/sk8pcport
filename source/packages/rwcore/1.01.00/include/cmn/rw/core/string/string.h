// (c) Electronic Arts. All Rights Reserved.

/// \file
/// String class definition: rw::core::String and its allocator interface IStringAllocator.

#ifndef RW_CORE_STRING_STRING_H
#define RW_CORE_STRING_STRING_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {

// forward declaration
class String;

/*
 String allocator interface class
 The allocator handles the length and capacity of the strings it allocates, and their
 modification so that ref-counted strings can update their ref-counts. Assign and Compare are
 only called when both strings are of the same type.
*/
class IStringAllocator
{
public:
    virtual void Modify(char **p) = 0;

    virtual char *Allocate(unsigned int n) = 0;

    virtual void Deallocate(char *p) = 0;

    virtual unsigned int GetAllocatorType() const = 0;

    virtual void Assign(String &s1, char **p1, const String &s2, char *p2) = 0;

    virtual int Compare(const char *s1, const char *s2) = 0;

    virtual void SetLength(char *p, unsigned int n) = 0;

    virtual unsigned int GetLength(const char *p) const = 0;

    virtual unsigned int GetCapacity(const char *p) const = 0;

    IStringAllocator()
    {
    }

    virtual ~IStringAllocator()
    {
    }
};

/*
 String class
 All functions work on a single pointer to the start of the string and ask the allocator for its
 length and capacity, so ref-counted, constant and fixed (stack) strings share one implementation.
 Without an explicit allocator a string uses the default allocator (SetDefaultAllocator).
*/
class String
{
public:
    enum StringTypes
    {
        STRING_TYPE_ALLOCATED = 0,
        STRING_TYPE_REFCOUNT = 1,
        STRING_TYPE_CONST = 2,
        STRING_TYPE_FIXED = 3,
    };

    struct CtorDoNotInitialize
    {
    };

    struct CtorSprintf
    {
    };

    struct CtorBuffer
    {
    };

    // 'npos' means non-valid position or simply non-position.
    static const unsigned int npos = static_cast<unsigned int>(-1);
    static char *mEmpty;
private:
    IStringAllocator *mAllocator;
    char *mString;
    static IStringAllocator *mDefaultAllocator;

public:
    String(String::CtorSprintf unused, IStringAllocator *a, const char *pFormat, ...);

    String(String::CtorSprintf unused, const char *pFormat, ...);

    String(String::CtorDoNotInitialize unused, unsigned int n, IStringAllocator *a);

    String(String::CtorDoNotInitialize unused, unsigned int n);

    String(const char *pBegin, const char *pEnd, IStringAllocator *a);

    String(const char *pBegin, const char *pEnd);

    String(unsigned int n, char c, IStringAllocator *a);

    String(unsigned int n, char c);

    String(const char *p, IStringAllocator *a);

    String(const char *p);

    String(const char *p, unsigned int n, IStringAllocator *a);

    String(const char *p, unsigned int n);

    String(const String &s, unsigned int pos, unsigned int n, IStringAllocator *a);

    String(const String &s, unsigned int pos, unsigned int n);

    String(const String &s, IStringAllocator *a);

    String(const String &s);

    String(String::CtorBuffer unused, char *p, IStringAllocator *a);

    String(IStringAllocator *a);

    String();

    void PreDerivedDtorBaseCleanUp();

    ~String();

    String &operator=(char c);

    String &operator=(const char *p);

    String &operator=(const String &s);

    const IStringAllocator *GetAllocator() const
    {
        return mAllocator;
    }

    static void SetDefaultAllocator(IStringAllocator *a);

    const char *GetPointer() const
    {
        return mString;
    }

    unsigned int GetCapacity() const;

    unsigned int GetLength() const;

    bool IsEmpty() const;

    void SetCapacity(unsigned int n);

    void Clear();

    unsigned int GetMaxSize() const
    {
        return static_cast<unsigned int>(-2);
    }

    char operator[](unsigned int n) const;

    char GetAt(unsigned int n) const;

    void SetAt(unsigned int n, char c);

    String &operator+=(char c);

    String &operator+=(const char *p);

    String &operator+=(const String &s);

    String &Append(const char *pBegin, const char *pEnd);

    String &Append(unsigned int n, char c);

    String &Append(const char *p);

    String &Append(const char *p, unsigned int n);

    String &Append(const String &s, unsigned int pos, unsigned int n);

    String &Append(const String &s);

    void PushOnBack(char c);

    void PopFromBack();

    String &Assign(const char *pBegin, const char *pEnd);

    String &Assign(unsigned int n, char c);

    String &Assign(const char *p);

    String &Assign(const char *p, unsigned int n);

    String &Assign(const String &s, unsigned int pos, unsigned int n);

    String &Assign(const String &s);

private:
    void Insert(char *p, const char *pBegin, const char *pEnd);

public:
    String &Insert(unsigned int pos, unsigned int n, char c);

    String &Insert(unsigned int pos, const char *p);

    String &Insert(unsigned int pos, const char *p, unsigned int n);

    String &Insert(unsigned int pos, const String &s, unsigned int beg, unsigned int n);

    String &Insert(unsigned int pos, const String &s);

private:
    String &Erase(char *pBegin, const char *pEnd);

public:
    String &Erase(unsigned int pos, unsigned int n);

private:
    String &Replace(char *pBegin1, char *pEnd1, const char *pBegin2, const char *pEnd2);

public:
    String &Replace(unsigned int pos, unsigned int n1, unsigned int n2, char c);

    String &Replace(unsigned int pos, unsigned int n1, const char *p);

    String &Replace(unsigned int pos, unsigned int n1, const char *p, unsigned int n2);

    String &Replace(unsigned int pos1, unsigned int n1, const String &s, unsigned int pos2, unsigned int n2);

    String &Replace(unsigned int pos, unsigned int n, const String &s);

    unsigned int Find(char c, unsigned int pos) const;

    unsigned int Find(const char *p, unsigned int pos, unsigned int n) const;

    unsigned int Find(const char *p, unsigned int pos) const;

    unsigned int Find(const String &s, unsigned int pos) const;

    unsigned int Rfind(char c, unsigned int pos) const;

    unsigned int Rfind(const char *p, unsigned int pos, unsigned int n) const;

    unsigned int Rfind(const char *p, unsigned int pos) const;

    unsigned int Rfind(const String &s, unsigned int pos) const;

    unsigned int FindFirstOf(char c, unsigned int pos) const;

    unsigned int FindFirstOf(const char *p, unsigned int pos, unsigned int n) const;

    unsigned int FindFirstOf(const char *p, unsigned int pos) const;

    unsigned int FindFirstOf(const String &s, unsigned int pos) const;

    unsigned int FindLastOf(char c, unsigned int pos) const;

    unsigned int FindLastOf(const char *p, unsigned int pos, unsigned int n) const;

    unsigned int FindLastOf(const char *p, unsigned int pos) const;

    unsigned int FindLastOf(const String &s, unsigned int pos) const;

    unsigned int FindFirstNotOf(char c, unsigned int pos) const;

    unsigned int FindFirstNotOf(const char *p, unsigned int pos, unsigned int n) const;

    unsigned int FindFirstNotOf(const char *p, unsigned int pos) const;

    unsigned int FindFirstNotOf(const String &s, unsigned int pos) const;

    unsigned int FindLastNotOf(char c, unsigned int pos) const;

    unsigned int FindLastNotOf(const char *p, unsigned int pos, unsigned int n) const;

    unsigned int FindLastNotOf(const char *p, unsigned int pos) const;

    unsigned int FindLastNotOf(const String &s, unsigned int pos) const;

    String Substr(unsigned int pos, unsigned int n) const;

    String Left(unsigned int n) const;

    String Right(unsigned int n) const;

    static int Compare(const char *pBegin1, const char *pEnd1, const char *pBegin2, const char *pEnd2);

    int Compare(unsigned int pos1, unsigned int n1, const char *p, unsigned int n2) const;

    int Compare(unsigned int pos1, unsigned int n1, const char *p) const;

    int Compare(const char *p) const;

    int Compare(unsigned int pos1, unsigned int n1, const String &s, unsigned int pos2, unsigned int n2) const;

    int Compare(unsigned int pos1, unsigned int n1, const String &s) const;

    int Compare(const String &s) const;

    unsigned int Hash() const;

    void MakeLower();

    void MakeUpper();

    String &Sprintf_va_list(const char *pFormat, char *arglist);

    String &Sprintf(const char *pFormat, ...);

    static const char *GetBufferUTF8(const char *p, unsigned int n);

    const char *GetBufferUTF8(unsigned int n) const;

    static unsigned int GetLengthUTF8(const char *p);

    unsigned int GetLengthUTF8() const;

    int GetAtUTF8(unsigned int n) const;

    void SetAtUTF8(unsigned int n, int c);

    String &AppendUTF8(const char *p, unsigned int n);

    String &InsertUTF8(unsigned int pos, const char *p, unsigned int n);

    unsigned int FindUTF8(const char *pStrText, unsigned int iStart) const;

    String SubstrUTF8(unsigned int iFirst, unsigned int iCount) const;

    void MakeLowerUTF8();

    void MakeUpperUTF8();

    static const char *ReadCharacterUTF8(const char *pBuffer, int *pCharacter);

    static int GetCharacterUTF8(const char *pBuffer);

    static int GetCharacterSizeUTF8(const int c);

    static int GetCharacterSizeUTF8(const char *p);

    static void SetCharacterUTF8(char *pBuffer, int iCharacter);

private:
    void RangeInitialize(const char *p, unsigned int n);

    void SizeInitialize(unsigned int n, char c);

    static const char *StringFind(const char *pBegin, const char *pEnd, const char c);

    static const char *StringFindEnd(const char *pBegin, const char *pEnd, char c);

    static const char *StringRFind(const char *pRBegin, const char *pREnd, const char c);

    static const char *StringSearch(const char *p1Begin, const char *p1End, const char *p2Begin, const char *p2End);

    static const char *StringRSearch(const char *p1Begin, const char *p1End, const char *p2Begin, const char *p2End);

    static const char *StringFindFirstOf(const char *p1Begin, const char *p1End, const char *p2Begin, const char *p2End);

    static const char *StringRFindFirstOf(const char *p1RBegin, const char *p1REnd, const char *p2Begin, const char *p2End);

    static const char *StringFindFirstNotOf(const char *p1Begin, const char *p1End, const char *p2Begin, const char *p2End);

    static const char *StringRFindFirstNotOf(const char *p1RBegin, const char *p1REnd, const char *p2Begin, const char *p2End);
};

// string operators
String operator+(const String &x, const String &y);
String operator+(const char *p, const String &y);
String operator+(char c, const String &y);
String operator+(const String &x, const char *p);
String operator+(const String &x, const char c);

} // namespace core
} // namespace rw

namespace rw {

class IResourceAllocator;

namespace core {

/**
 Const string allocator, for read-only strings that use the buffer they were given: Allocate returns
 nullptr, Modify/Deallocate/Assign/SetLength do nothing, GetLength and GetCapacity both return the
 length of the string.
*/
class StringConstAllocator : public IStringAllocator
{
public:
    StringConstAllocator();

    virtual void Modify(char **p);

    virtual char *Allocate(unsigned int n);

    virtual void Deallocate(char *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(String &s1, char **p1, const String &s2, char *p2);

    virtual int Compare(const char *s1, const char *s2);

    virtual void SetLength(char *p, unsigned int n);

    virtual unsigned int GetLength(const char *p) const;

    virtual unsigned int GetCapacity(const char *p) const;
};

/**
 Default string allocator: every string buffer is allocated from the resource allocator supplied
 to the constructor, behind a 4-byte header (Data) that caches the capacity and the length.
*/
class StringCoreAllocator : public IStringAllocator
{
public:
    /// Layout of an allocation; String::mString points at mBuffer, sized for the real capacity.
    struct Data
    {
        unsigned short mCapacity;
        unsigned short mLength;
        char mBuffer[256];
    };

private:
    rw::IResourceAllocator *mCoreAllocator;

public:
    StringCoreAllocator(rw::IResourceAllocator *allocator);

    virtual void Modify(char **p);

    virtual char *Allocate(unsigned int n);

    virtual void Deallocate(char *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(String &s1, char **p1, const String &s2, char *p2);

    virtual int Compare(const char *s1, const char *s2);

    virtual void SetLength(char *p, unsigned int n);

    virtual unsigned int GetLength(const char *p) const;

    virtual unsigned int GetCapacity(const char *p) const;
};

/**
 Fixed string allocator, the base of allocators whose string lives in a buffer of fixed size (in
 a structure or on the stack): Allocate returns nullptr and Deallocate does nothing.
*/
class StringFixedAllocator : public IStringAllocator
{
public:
    virtual void Modify(char **p);

    virtual char *Allocate(unsigned int n);

    virtual void Deallocate(char *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(String &s1, char **p1, const String &s2, char *p2);

    virtual int Compare(const char *s1, const char *s2);

    virtual void SetLength(char *p, unsigned int n);

    virtual unsigned int GetLength(const char *p) const;

    virtual unsigned int GetCapacity(const char *p) const;

protected:
    StringFixedAllocator();
};

/**
 Reference-counted string allocator: like StringCoreAllocator with a 6-byte header (Data) that also
 holds the reference count. Assign shares the source buffer, Deallocate frees it with the last
 reference, and Modify copies a shared buffer before it is written.
*/
class StringRefAllocator : public IStringAllocator
{
public:
    /// Layout of an allocation; String::mString points at mBuffer, sized for the real capacity.
    struct Data
    {
        unsigned short mRefCount;
        unsigned short mCapacity;
        unsigned short mLength;
        char mBuffer[256];
    };

private:
    rw::IResourceAllocator *mCoreAllocator;

public:
    StringRefAllocator(rw::IResourceAllocator *allocator);

    virtual void Modify(char **p);

    virtual char *Allocate(unsigned int n);

    virtual void Deallocate(char *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(String &s1, char **p1, const String &s2, char *p2);

    virtual int Compare(const char *s1, const char *s2);

    virtual void SetLength(char *p, unsigned int n);

    virtual unsigned int GetLength(const char *p) const;

    virtual unsigned int GetCapacity(const char *p) const;
};

} // namespace core
} // namespace rw

#endif // RW_CORE_STRING_STRING_H
