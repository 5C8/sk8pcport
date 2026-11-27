// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAStringC: Apt's reference-counted 8-bit (UTF-8) string, the string behind ActionScript values.

#ifndef APTSTRING_EASTRING_H
#define APTSTRING_EASTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>
#include <stddef.h>

struct AptUserFunctions;

/**
  \brief A string that shares its buffer between copies.

  m_pData points at a StringDataC header followed by the text. Copying a string adds a reference to
  the buffer; a string is copied into a buffer of its own before it is changed. Empty strings point
  at s_EmptyInternalData, which is never freed. Memory comes from the AptUserFunctions given to
  MemInitialize.
*/
class EAStringC
{
public:
    /// Header in front of every string buffer.
    class StringDataC
    {
    public:
        volatile unsigned short m_uRefCount;    ///< Number of strings sharing the buffer.
        unsigned short m_uSize;                 ///< Length of the text in bytes.
        unsigned short m_uMaxSize;              ///< Bytes of text the buffer has room for (less than m_uSize: constant text).
        unsigned short m_uHash;                 ///< Cached CalculateHashValue() of the text; 0 until computed.
    };

    /// The header as the debugger shows it: followed by (the start of) the text.
    class DebugDataC : public EAStringC::StringDataC
    {
    public:
        char m_strText[256];
    };

    /// Layout of a string with static storage (see operator=(const StaticStringHelperT &)).
    struct StaticStringHelperT
    {
        EAStringC::StringDataC sd;
        char pbuf[256];
    };

    /// Selects the private constructor that makes the shared empty string.
    enum EmptyString
    {
        EMPTY_STRING = 0,
    };

    /// Whether ChangeBuffer writes the terminating zero after the copied text.
    enum CBPushZero
    {
        CB_NO_PUSH_ZERO = 0,
        CB_PUSH_ZERO = 1,
    };

    enum
    {
        ZERO_HASH = 0x4567,     ///< Hash stored for text whose hash is 0 (0 means "not computed").
    };

private:
    EAStringC::DebugDataC *m_pData;                 ///< The shared buffer.
    static char s_EmptyInternalData[9];             ///< Header and terminator of the empty string.
    static AptUserFunctions *sAptCallbacks;         ///< Memory callbacks set by MemInitialize.

    /// Makes a reference to the shared empty string.
    // 0x839F2BB0
    EAStringC(const EAStringC::EmptyString)
        : m_pData((EAStringC::DebugDataC *)s_EmptyInternalData)
    {
        IncreaseInternalRefCount();
    }

public:
    ///////////////////////////////////////////////////////////////////////
    // Construction
    ///////////////////////////////////////////////////////////////////////

    /// The empty string: shares s_EmptyInternalData, so constructing it allocates nothing.
    EAStringC()
        : m_pData((EAStringC::DebugDataC *)s_EmptyInternalData)
    {
    }

    EAStringC(const unsigned int uReservedLength);

    EAStringC(const unsigned int cChar, const unsigned int uLength);

    /**
      \brief Makes a string holding a copy of \a pStrText.
      \param pStrText  Zero-terminated text.
    */
    EAStringC(const char *const pStrText)
        : m_pData(NULL)
    {
        InitFromBuffer(pStrText);
    }

    /// Makes a string sharing \a strText's buffer (one more reference to it).
    // 0x839F2B78
    EAStringC(const EAStringC &strText)
        : m_pData(strText.m_pData)
    {
        IncreaseInternalRefCount();
    }

    /// Releases this string's reference to its buffer (the buffer is freed with its last reference).
    ~EAStringC()
    {
        DecreaseInternalRefCount(m_pData);
    }

private:
    /// \return  The text, which follows the StringDataC header in the shared buffer.
    // 0x839E2218
    char *GetInternalBuffer() const
    {
        return ((char *)m_pData) + sizeof(StringDataC);
    }

public:
    ///////////////////////////////////////////////////////////////////////
    // Access
    ///////////////////////////////////////////////////////////////////////

    /// \return  The zero-terminated text.
    // 0x839E2228
    const char *GetBuffer() const
    {
        return GetInternalBuffer();
    }

    /// \return  The zero-terminated text.
    // 0x839E2238
    operator const char *() const
    {
        return GetBuffer();
    }

    /// \return  Whether the string is a constant of the string pool (static storage: its size
    ///          is greater than its room).
    // 0x839E2248
    bool IsConstantString()
    {
        return (m_pData->m_uMaxSize < m_pData->m_uSize);
    }

    unsigned int operator[](const int index) const;

    ///////////////////////////////////////////////////////////////////////
    // Assignment, comparison and concatenation
    ///////////////////////////////////////////////////////////////////////

    EAStringC &operator=(const EAStringC &strText);

    EAStringC &operator=(const EAStringC::StaticStringHelperT &strStruct);

    bool operator==(const char *const pStrText) const;

    bool operator==(const EAStringC &strText) const;

    bool operator!=(const char *const pStrText) const;

    bool operator!=(const EAStringC &strText) const;

    bool operator<(const char *const pStrText) const;

    bool operator<(const EAStringC &strText) const;

    bool operator<=(const char *const pStrText) const;

    bool operator<=(const EAStringC &strText) const;

    bool operator>(const char *const pStrText) const;

    bool operator>(const EAStringC &strText) const;

    bool operator>=(const char *const pStrText) const;

    bool operator>=(const EAStringC &strText) const;

    EAStringC operator+(const char *const pStrText) const;

    EAStringC operator+(const EAStringC &strText) const;

    EAStringC &operator+=(const char *const pStrText);

    EAStringC &operator+=(const EAStringC &strText);

    EAStringC &Duplicate(const EAStringC &strText);

    ///////////////////////////////////////////////////////////////////////
    // Size and editing
    ///////////////////////////////////////////////////////////////////////

    unsigned int GetLength() const;

    void Clear();

    void ClearConstantValue();

    void ReserveSize(const unsigned int uSize);

    bool IsEnoughSize(const unsigned int uSize) const;

    EAStringC &Append(const char *const pStrText, const unsigned int uSize);

    void AppendFormat(const char *const pStrFormat, ...);

    void Format(const char *const pStrFormat, ...);

    void vsFormat(const char *const pStrFormat, va_list args);

    bool Equal(const EAStringC &strText) const;

    bool Equal(const char *const pStrText) const;

    bool EqualNoCase(const EAStringC &strText) const;

    bool EqualNoCase(const char *const pStrText) const;

    int Compare(const EAStringC &strText) const;

    int Compare(const char *const pStrText) const;

    int CompareNoCase(const EAStringC &strText) const;

    int CompareNoCase(const char *const pStrText) const;

    /// Compares the cached hashes first, the text only when they match.
    bool EqualHash(const EAStringC &strText) const;

    bool EqualNoCaseHash(const EAStringC &strText) const;

    int Find(const char cChar, const int iStart = 0) const;

    int Find(const char *const pStrText, const int iStart = 0) const;

    int FindOneOf(const char *const pStrText) const;

    int ReverseFind(const char cChar) const;

    int LastIndexOf(const char *const pStrText, const int iStart = 0) const;

    int Delete(const int iIndex, const int iCount = 1);

    int Remove(const char cRemove);

    int Insert(const int iIndex, const char cChar);

    int Insert(const int iIndex, const char *const pStrText);

    int Replace(const char cOld, const char cNew);

    int Replace(const char *const pStrOld, const char *const pStrNew);

    EAStringC Left(const int iCount) const;

    EAStringC Right(const int iCount) const;

    EAStringC Mid(const int iFirst, const int iCount) const;

    EAStringC Mid(const int iFirst) const;

    EAStringC &MakeLower();

    EAStringC &MakeUpper();

    EAStringC &MakeReverse();

    EAStringC &TrimLeft(const char *const pStrText);

    EAStringC &TrimRight(const char *const pStrText);

    EAStringC &Trim(const char *const pStrText);

    bool StartWith(const char *const pStrText) const;

    bool StartWithIgnoreCase(const char *const pStrText) const;

    bool EndWith(const char *const pStrText) const;

    bool EndWithIgnoreCase(const char *const pStrText) const;

    bool StartWithRemove(const char *const pStrText);

    bool StartWithRemoveIgnoreCase(const char *const pStrText);

    bool EndWithRemove(const char *const pStrText);

    bool EndWithRemoveIgnoreCase(const char *const pStrText);

    ///////////////////////////////////////////////////////////////////////
    // UTF-8: indices and sizes in characters, not bytes
    ///////////////////////////////////////////////////////////////////////

    static const char *UTF8_GetBuffer(const char *const pBuffer, const int iIndex);

    const char *UTF8_GetBuffer(const int iIndex);

    int UTF8_CharAt(const int iIndex) const;

    int UTF8_Size() const;

    EAStringC UTF8_Mid(const int iFirst, const int iCount) const;

    EAStringC UTF8_Mid(const int iFirst) const;

    EAStringC &UTF8_Append(const char *const pStrText, const int iSize);

    int UTF8_Find(const char *const pStrText, const int iStart = 0) const;

    EAStringC &UTF8_MakeLower();

    EAStringC &UTF8_MakeUpper();

    EAStringC &UTF8_Initialize(const int iCharacter);

    static int UTF8_GetCharacterSize(const int iCharacter);

    static int UTF8_GetCharacterSize(const char *const pBuffer);

    static int UTF8_GetSize(const char *const pBuffer);

    static int UTF8_GetCharacter(const char *const pBuffer);

    static void UTF8_SetCharacter(char *const pBuffer, const int iCharacter);

    void UTF8_SetOneCharacter(const int iCharacter);

    static const char *UTF8_ReadCharacter(const char *const pBuffer, int *const iCharacter);

    /// \return  Whether \a iCharacter is a Unicode code point (no greater than 0x10FFFF).
    static bool UTF8_IsValid(const int iCharacter);

    ///////////////////////////////////////////////////////////////////////
    // Adapter for Apt
    ///////////////////////////////////////////////////////////////////////

    bool IsEmpty() const;

    const char *c_str() const;

    const char *ConstRawPtr() const;

    int Size() const;

    void Reserve(int iSize);

    static void MemInitialize(AptUserFunctions *const callbacks);

    static void MemUninitialize();

    void Invalidate();

    void Validate(const EAStringC &strText);

    void Validate();

    bool IsValid() const;

    ///////////////////////////////////////////////////////////////////////
    // Hash
    ///////////////////////////////////////////////////////////////////////

    unsigned short GetHashValue() const;

    unsigned short UpdateHashValue() const;

    static unsigned short CalculateHashValue(const char *const pText);

    void CalculateHashValue() const;

    ///////////////////////////////////////////////////////////////////////
    // Internal state, for debugging and profiling
    ///////////////////////////////////////////////////////////////////////

    unsigned int GetInternalSize() const;

    unsigned int GetInternalMaxSize() const;

    unsigned int GetInternalRefCount() const;

private:
    void SetInternalSize(const unsigned int uSize);

    void SetInternalMaxSize(const unsigned int uMaxSize);

    void SetInternalRefCount(const unsigned int uRefCount);

    void IncreaseInternalRefCount();

    static void DecreaseInternalRefCount(EAStringC::StringDataC *const pData);

    void InvalidateHashValue() const;

    void ChangeBuffer(const unsigned int uSizeToReserve, const unsigned int uOffsetCopy, const unsigned int uSizeCopy, const EAStringC::CBPushZero ePushZero, const unsigned int uInternalSize);

    void InitFromBuffer(const char *const pStrText);

    void AllocateBuffer(const unsigned int uSize);

    static void DeallocateBuffer(const void *const pBuffer, const unsigned int uSize);

    // builds the new string in place (private buffer access)
    friend EAStringC operator+(const char *const pStrText, const EAStringC &strText);
};

EAStringC operator+(const char *const pStrText, const EAStringC &strText);

/// The library's native string type (Apt 3.02.02 EAString.h; asserts spell it).
typedef EAStringC AptNativeString;

#endif // APTSTRING_EASTRING_H
