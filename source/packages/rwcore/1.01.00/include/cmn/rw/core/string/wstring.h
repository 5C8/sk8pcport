// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Wide string class definition: rw::core::WString (wchar_t, UTF-16) and its allocator interface
/// IWStringAllocator.

#ifndef RW_CORE_STRING_WSTRING_H
#define RW_CORE_STRING_WSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {

// forward declaration
class WString;

/*
 WString allocator interface class
 The allocator handles the length and capacity of the strings it allocates, and their
 modification so that ref-counted strings can update their ref-counts. Assign and Compare are
 only called when both strings are of the same type.
*/
class IWStringAllocator
{
public:
    virtual void Modify(wchar_t **p) = 0;

    virtual wchar_t *Allocate(unsigned int n) = 0;

    virtual void Deallocate(wchar_t *p) = 0;

    virtual unsigned int GetAllocatorType() const = 0;

    virtual void Assign(WString &s1, wchar_t **p1, const WString &s2, wchar_t *p2) = 0;

    virtual int Compare(const wchar_t *s1, const wchar_t *s2) = 0;

    virtual void SetLength(wchar_t *p, unsigned int n) = 0;

    virtual unsigned int GetLength(const wchar_t *p) const = 0;

    virtual unsigned int GetCapacity(const wchar_t *p) const = 0;

    // 0x833BE498
    IWStringAllocator()
    {
    }

    // 0x833BE4A8
    virtual ~IWStringAllocator()
    {
    }
};

/*
 WString class
 The wide (UTF-16) counterpart of String: all functions work on a single pointer to the start of
 the string and ask the allocator for its length and capacity, so ref-counted, constant and fixed
 (stack) strings share one implementation. Without an explicit allocator a string uses the default
 allocator (SetDefaultAllocator).
*/
class WString
{
public:
    /// Allocator types, as IWStringAllocator::GetAllocatorType returns them.
    enum WStringTypes
    {
        STRING_TYPE_ALLOCATED = 0,
        STRING_TYPE_REFCOUNT = 1,
        STRING_TYPE_CONST = 2,
        STRING_TYPE_FIXED = 3,
    };

    /// Constructor selection tags: CtorDoNotInitialize allocates without initializing,
    /// CtorSprintf formats the string, CtorBuffer uses a caller-supplied buffer.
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
    static wchar_t *mEmpty;
private:
    IWStringAllocator *mAllocator;
    wchar_t *mWString;
    static IWStringAllocator *mDefaultAllocator;

public:
    WString(WString::CtorSprintf unused, IWStringAllocator *a, const wchar_t *pFormat, ...);

    WString(WString::CtorSprintf unused, const wchar_t *pFormat, ...);

    WString(WString::CtorDoNotInitialize unused, unsigned int n, IWStringAllocator *a);

    WString(WString::CtorDoNotInitialize unused, unsigned int n);

    WString(const wchar_t *pBegin, const wchar_t *pEnd, IWStringAllocator *a);

    WString(const wchar_t *pBegin, const wchar_t *pEnd);

    WString(unsigned int n, wchar_t c, IWStringAllocator *a);

    WString(unsigned int n, wchar_t c);

    WString(const wchar_t *p, IWStringAllocator *a);

    WString(const wchar_t *p);

    WString(const wchar_t *p, unsigned int n, IWStringAllocator *a);

    WString(const wchar_t *p, unsigned int n);

    WString(const WString &s, unsigned int pos, unsigned int n, IWStringAllocator *a);

    WString(const WString &s, unsigned int pos, unsigned int n);

    WString(const WString &s, IWStringAllocator *a);

    WString(const WString &s);

    WString(WString::CtorBuffer unused, wchar_t *p, IWStringAllocator *a);

    WString(IWStringAllocator *a);

    WString();

    void PreDerivedDtorBaseCleanUp();

    ~WString();

    WString &operator=(wchar_t c);

    WString &operator=(const wchar_t *p);

    WString &operator=(const WString &s);

    // 0x833BE500
    const IWStringAllocator *GetAllocator() const
    {
        return mAllocator;
    }

    static void SetDefaultAllocator(IWStringAllocator *a);

    // 0x833BE508
    const wchar_t *GetPointer() const
    {
        return mWString;
    }

    unsigned int GetCapacity() const;

    unsigned int GetLength() const;

    bool IsEmpty() const;

    void SetCapacity(unsigned int n);

    void Clear();

    // 0x833BE510
    unsigned int GetMaxSize() const
    {
        return static_cast<unsigned int>(-2);
    }

    wchar_t operator[](unsigned int n) const;

    wchar_t GetAt(unsigned int n) const;

    void SetAt(unsigned int n, wchar_t c);

    WString &operator+=(wchar_t c);

    WString &operator+=(const wchar_t *p);

    WString &operator+=(const WString &s);

    WString &Append(const wchar_t *pBegin, const wchar_t *pEnd);

    WString &Append(unsigned int n, wchar_t c);

    WString &Append(const wchar_t *p);

    WString &Append(const wchar_t *p, unsigned int n);

    WString &Append(const WString &s, unsigned int pos, unsigned int n);

    WString &Append(const WString &s);

    void PushOnBack(wchar_t c);

    void PopFromBack();

    WString &Assign(const wchar_t *pBegin, const wchar_t *pEnd);

    WString &Assign(unsigned int n, wchar_t c);

    WString &Assign(const wchar_t *p);

    WString &Assign(const wchar_t *p, unsigned int n);

    WString &Assign(const WString &s, unsigned int pos, unsigned int n);

    WString &Assign(const WString &s);

private:
    void Insert(wchar_t *p, const wchar_t *pBegin, const wchar_t *pEnd);

public:
    WString &Insert(unsigned int pos, unsigned int n, wchar_t c);

    WString &Insert(unsigned int pos, const wchar_t *p);

    WString &Insert(unsigned int pos, const wchar_t *p, unsigned int n);

    WString &Insert(unsigned int pos, const WString &s, unsigned int beg, unsigned int n);

    WString &Insert(unsigned int pos, const WString &s);

private:
    WString &Erase(wchar_t *pBegin, const wchar_t *pEnd);

public:
    WString &Erase(unsigned int pos, unsigned int n);

private:
    WString &Replace(wchar_t *pBegin1, wchar_t *pEnd1, const wchar_t *pBegin2, const wchar_t *pEnd2);

public:
    WString &Replace(unsigned int pos, unsigned int n1, unsigned int n2, wchar_t c);

    WString &Replace(unsigned int pos, unsigned int n1, const wchar_t *p);

    WString &Replace(unsigned int pos, unsigned int n1, const wchar_t *p, unsigned int n2);

    WString &Replace(unsigned int pos1, unsigned int n1, const WString &s, unsigned int pos2, unsigned int n2);

    WString &Replace(unsigned int pos, unsigned int n, const WString &s);

    unsigned int Find(wchar_t c, unsigned int pos) const;

    unsigned int Find(const wchar_t *p, unsigned int pos, unsigned int n) const;

    unsigned int Find(const wchar_t *p, unsigned int pos) const;

    unsigned int Find(const WString &s, unsigned int pos) const;

    unsigned int Rfind(wchar_t c, unsigned int pos) const;

    unsigned int Rfind(const wchar_t *p, unsigned int pos, unsigned int n) const;

    unsigned int Rfind(const wchar_t *p, unsigned int pos) const;

    unsigned int Rfind(const WString &s, unsigned int pos) const;

    unsigned int FindFirstOf(wchar_t c, unsigned int pos) const;

    unsigned int FindFirstOf(const wchar_t *p, unsigned int pos, unsigned int n) const;

    unsigned int FindFirstOf(const wchar_t *p, unsigned int pos) const;

    unsigned int FindFirstOf(const WString &s, unsigned int pos) const;

    unsigned int FindLastOf(wchar_t c, unsigned int pos) const;

    unsigned int FindLastOf(const wchar_t *p, unsigned int pos, unsigned int n) const;

    unsigned int FindLastOf(const wchar_t *p, unsigned int pos) const;

    unsigned int FindLastOf(const WString &s, unsigned int pos) const;

    unsigned int FindFirstNotOf(wchar_t c, unsigned int pos) const;

    unsigned int FindFirstNotOf(const wchar_t *p, unsigned int pos, unsigned int n) const;

    unsigned int FindFirstNotOf(const wchar_t *p, unsigned int pos) const;

    unsigned int FindFirstNotOf(const WString &s, unsigned int pos) const;

    unsigned int FindLastNotOf(wchar_t c, unsigned int pos) const;

    unsigned int FindLastNotOf(const wchar_t *p, unsigned int pos, unsigned int n) const;

    unsigned int FindLastNotOf(const wchar_t *p, unsigned int pos) const;

    unsigned int FindLastNotOf(const WString &s, unsigned int pos) const;

    WString Substr(unsigned int pos, unsigned int n) const;

    WString Left(unsigned int n) const;

    WString Right(unsigned int n) const;

    static int Compare(const wchar_t *pBegin1, const wchar_t *pEnd1, const wchar_t *pBegin2, const wchar_t *pEnd2);

    int Compare(unsigned int pos1, unsigned int n1, const wchar_t *p, unsigned int n2) const;

    int Compare(unsigned int pos1, unsigned int n1, const wchar_t *p) const;

    int Compare(const wchar_t *p) const;

    int Compare(unsigned int pos1, unsigned int n1, const WString &s, unsigned int pos2, unsigned int n2) const;

    int Compare(unsigned int pos1, unsigned int n1, const WString &s) const;

    int Compare(const WString &s) const;

    unsigned int Hash() const;

    void MakeLower();

    void MakeUpper();

    WString &Sprintf_va_list(const wchar_t *pFormat, char *arglist);

    WString &Sprintf(const wchar_t *pFormat, ...);

    static const wchar_t *GetBufferUTF16(const wchar_t *p, unsigned int n);

    const wchar_t *GetBufferUTF16(unsigned int n) const;

    static unsigned int GetLengthUTF16(const wchar_t *p);

    unsigned int GetLengthUTF16() const;

    int GetAtUTF16(unsigned int n) const;

    void SetAtUTF16(unsigned int n, int c);

    WString &AppendUTF16(const wchar_t *p, unsigned int n);

    WString &InsertUTF16(unsigned int pos, const wchar_t *p, unsigned int n);

    unsigned int FindUTF16(const wchar_t *pStrText, unsigned int iStart) const;

    WString SubstrUTF16(unsigned int iFirst, unsigned int iCount) const;

    void MakeLowerUTF16();

    void MakeUpperUTF16();

    static const wchar_t *ReadCharacterUTF16(const wchar_t *pBuffer, int *pCharacter);

    static int GetCharacterUTF16(const wchar_t *pBuffer);

    static int GetCharacterSizeUTF16(const int c);

    static int GetCharacterSizeUTF16(const wchar_t *p);

    static void SetCharacterUTF16(wchar_t *pBuffer, int iCharacter);

private:
    void RangeInitialize(const wchar_t *p, unsigned int n);

    void SizeInitialize(unsigned int n, wchar_t c);

    static const wchar_t *WStringFind(const wchar_t *pBegin, const wchar_t *pEnd, const wchar_t c);

    static const wchar_t *WStringFindEnd(const wchar_t *pBegin, const wchar_t *pEnd, wchar_t c);

    static const wchar_t *WStringRFind(const wchar_t *pRBegin, const wchar_t *pREnd, const wchar_t c);

    static const wchar_t *WStringSearch(const wchar_t *p1Begin, const wchar_t *p1End, const wchar_t *p2Begin, const wchar_t *p2End);

    static const wchar_t *WStringRSearch(const wchar_t *p1Begin, const wchar_t *p1End, const wchar_t *p2Begin, const wchar_t *p2End);

    static const wchar_t *WStringFindFirstOf(const wchar_t *p1Begin, const wchar_t *p1End, const wchar_t *p2Begin, const wchar_t *p2End);

    static const wchar_t *WStringRFindFirstOf(const wchar_t *p1RBegin, const wchar_t *p1REnd, const wchar_t *p2Begin, const wchar_t *p2End);

    static const wchar_t *WStringFindFirstNotOf(const wchar_t *p1Begin, const wchar_t *p1End, const wchar_t *p2Begin, const wchar_t *p2End);

    static const wchar_t *WStringRFindFirstNotOf(const wchar_t *p1RBegin, const wchar_t *p1REnd, const wchar_t *p2Begin, const wchar_t *p2End);
};

// wstring operators
WString operator+(const WString &x, const WString &y);
WString operator+(const wchar_t *p, const WString &y);
WString operator+(wchar_t c, const WString &y);
WString operator+(const WString &x, const wchar_t *p);
WString operator+(const WString &x, const wchar_t c);

} // namespace core
} // namespace rw

namespace rw {

class IResourceAllocator;

namespace core {

/**
 Const wide string allocator, for read-only strings that use the buffer they were given: Allocate returns
 nullptr, Modify/Deallocate/Assign/SetLength do nothing, GetLength and GetCapacity both return the
 length of the string.
*/
class WStringConstAllocator : public IWStringAllocator
{
public:
    WStringConstAllocator();

    virtual void Modify(wchar_t **p);

    virtual wchar_t *Allocate(unsigned int n);

    virtual void Deallocate(wchar_t *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(WString &s1, wchar_t **p1, const WString &s2, wchar_t *p2);

    virtual int Compare(const wchar_t *s1, const wchar_t *s2);

    virtual void SetLength(wchar_t *p, unsigned int n);

    virtual unsigned int GetLength(const wchar_t *p) const;

    virtual unsigned int GetCapacity(const wchar_t *p) const;
};

/**
 Default wide string allocator: every string buffer is allocated from the resource allocator supplied
 to the constructor, behind a 4-byte header (Data) that caches the capacity and the length.
*/
class WStringCoreAllocator : public IWStringAllocator
{
public:
    /// Layout of an allocation; WString::mWString points at mBuffer, sized for the real capacity.
    struct Data
    {
        unsigned short mCapacity;
        unsigned short mLength;
        wchar_t mBuffer[256];
    };

private:
    rw::IResourceAllocator *mCoreAllocator;

public:
    WStringCoreAllocator(rw::IResourceAllocator *allocator);

    virtual void Modify(wchar_t **p);

    virtual wchar_t *Allocate(unsigned int n);

    virtual void Deallocate(wchar_t *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(WString &s1, wchar_t **p1, const WString &s2, wchar_t *p2);

    virtual int Compare(const wchar_t *s1, const wchar_t *s2);

    virtual void SetLength(wchar_t *p, unsigned int n);

    virtual unsigned int GetLength(const wchar_t *p) const;

    virtual unsigned int GetCapacity(const wchar_t *p) const;
};

/**
 Fixed wide string allocator, the base of allocators whose string lives in a buffer of fixed size (in
 a structure or on the stack): Allocate returns nullptr and Deallocate does nothing.
*/
class WStringFixedAllocator : public IWStringAllocator
{
public:
    virtual void Modify(wchar_t **p);

    virtual wchar_t *Allocate(unsigned int n);

    virtual void Deallocate(wchar_t *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(WString &s1, wchar_t **p1, const WString &s2, wchar_t *p2);

    virtual int Compare(const wchar_t *s1, const wchar_t *s2);

    virtual void SetLength(wchar_t *p, unsigned int n);

    virtual unsigned int GetLength(const wchar_t *p) const;

    virtual unsigned int GetCapacity(const wchar_t *p) const;

protected:
    WStringFixedAllocator();
};

/**
 Reference-counted wide string allocator: like WStringCoreAllocator with a 6-byte header (Data) that also
 holds the reference count. Assign shares the source buffer, Deallocate frees it with the last
 reference, and Modify copies a shared buffer before it is written.
*/
class WStringRefAllocator : public IWStringAllocator
{
public:
    /// Layout of an allocation; WString::mWString points at mBuffer, sized for the real capacity.
    struct Data
    {
        unsigned short mRefCount;
        unsigned short mCapacity;
        unsigned short mLength;
        wchar_t mBuffer[256];
    };

private:
    rw::IResourceAllocator *mCoreAllocator;

public:
    WStringRefAllocator(rw::IResourceAllocator *allocator);

    virtual void Modify(wchar_t **p);

    virtual wchar_t *Allocate(unsigned int n);

    virtual void Deallocate(wchar_t *p);

    virtual unsigned int GetAllocatorType() const;

    virtual void Assign(WString &s1, wchar_t **p1, const WString &s2, wchar_t *p2);

    virtual int Compare(const wchar_t *s1, const wchar_t *s2);

    virtual void SetLength(wchar_t *p, unsigned int n);

    virtual unsigned int GetLength(const wchar_t *p) const;

    virtual unsigned int GetCapacity(const wchar_t *p) const;
};

} // namespace core
} // namespace rw

#endif // RW_CORE_STRING_WSTRING_H
