// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AttributeMap implementations: maps of strings (StringMapAttributeMap with its own fixed
/// strings, ConstStringMapAttributeMap with borrowed ones) and TransactionAttributeMap, a read-only
/// view of the fields of a transaction.

#ifndef FESL_INTERNAL_ATTRIBUTEMAPIMPL_H
#define FESL_INTERNAL_ATTRIBUTEMAPIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "heapstore.h"
#include "util.h"
#include "eastl/fixed_string.h"
#include "eastl/functional.h"
#include "eastl/internal/fixed_pool.h"
#include "eastl/string.h"
#include "eastl/utility.h"
#include "eastl/vector.h"
#include "eastl/vector_map.h"
#include "fesl/attributemap.h"
#include "fesl/namevaluepair.h"

#include <string.h>

namespace Fesl {

class Transaction;

/// What the AttributeMap setters of these maps return when they fail (the binary has no names).
enum
{
    kAttributeMapErrReadOnly       = -901,  ///< The map is read only.
    kAttributeMapErrFull           = -902,  ///< The key is new and the map holds its maximum count.
    kAttributeMapErrKeyTooLong     = -903,  ///< The key has GetMaxKeyLength() characters or more.
    kAttributeMapErrValueTooLong   = -904,  ///< The value has GetMaxStringValueLength() characters or more.
    kAttributeMapErrInvalidKeyChar = -905,  ///< The key holds a space, tab, newline, '}', '"' or '='.
    kAttributeMapErrEmptyKey       = -906   ///< The key is NULL or empty.
};

/// The base of the string maps: stores every attribute as a string, converts the typed getters and
/// setters (attributemap.cpp), and keeps the read-only and modified flags.
class StringMapAttributeMapBase : public AttributeMap, public HeapStore
{
protected:
    bool mReadOnly;
    bool mIsModified;

public:
    // 0x83259E38
    virtual bool IsReadOnly() const
    {
        return mReadOnly;
    }

    virtual bool GetString(const char *name, char *buffer, unsigned int size) const;

    virtual const char *GetString(const char *name) const = 0;

    virtual bool GetBool(const char *name, bool defaultValue) const;

    virtual int SetBool(const char *name, bool value);

    virtual int GetInt(const char *name, int defaultValue) const;

    virtual int SetInt(const char *name, int value);

    virtual __int64 GetInt64(const char *name, __int64 defaultValue) const;

    virtual int SetInt64(const char *name, __int64 value);

    virtual float GetFloat(const char *name, float defaultValue) const;

    virtual int SetFloat(const char *name, float value, int precision);

    virtual bool GetNextKey(void *&pos, char *keyName, unsigned int keyLength) const;

    virtual int Copy(const AttributeMap *other);

    virtual int Copy(const StringMapAttributeMapBase *other, bool onlyModified);

    virtual void WriteToTxnAsArray(Transaction *ft, const char *typePrefix, const char *keyPrefix, const char *valuePrefix) const;

    virtual void WriteToTxnAsMap(Transaction *ft, const char *keyPrefix, const char *keyPostfix) const;

    static StringMapAttributeMapBase *Create(unsigned int maxAttributeCount, unsigned int maxKeyLength, unsigned int maxStringValueLength);

    static AttributeMap *Create(const AttributeMap *other);

    static StringMapAttributeMapBase *Create(const StringMapAttributeMapBase *other, bool onlyModified);

    StringMapAttributeMapBase();

    virtual bool GetNextKeyInternal(void *&pos, char *keyName, unsigned int keyLength, bool &modified) const = 0;

    virtual void ClearModifiedFlags() = 0;

    // 0x832C9470
    void SetReadOnly(bool readOnly)
    {
        mReadOnly = readOnly;
    }

    // 0x83335300
    bool IsModified()
    {
        return mIsModified;
    }

protected:
    /**
      \brief Checks a key before it is set.
      \param key  The key.
      \return     0 when the key is valid, else kAttributeMapErrEmptyKey, kAttributeMapErrInvalidKeyChar
                  or kAttributeMapErrKeyTooLong.
    */
    // 0x83278E20
    int ValidateMapKey(const char *key) const
    {
        if (key == NULL || *key == '\0')
            return kAttributeMapErrEmptyKey;

        // These characters delimit keys in the transaction text format.
        if (strpbrk(key, " \t\n}\"=") != NULL)
            return kAttributeMapErrInvalidKeyChar;

        if (strlen(key) >= GetMaxKeyLength())
            return kAttributeMapErrKeyTooLong;

        return 0;
    }
};

/// A string map that owns its strings: keys of up to N - 1 characters, values of up to M - 1
/// characters, each value with a modified flag, kept sorted by key in a vector_map. The binary has
/// <64, 64>, <128, 128>, <256, 256> and <32, 256>.
template <int N, int M>
class StringMapAttributeMap : public StringMapAttributeMapBase
{
    typedef StringMapAttributeMap<N, M> this_type;
    typedef plasma_eastl::fixed_string<char, N, true> KeyStringType;
    typedef plasma_eastl::fixed_string<char, M, true> ValueStringType;
    typedef plasma_eastl::pair<ValueStringType, bool> StringMapValueType;
    typedef plasma_eastl::vector_map<KeyStringType, StringMapValueType> StringMapType;

public:
    // 0x83278A70: <64, 64> (4 instantiations in the binary)
    virtual unsigned int GetAttributeCount() const
    {
        return mStringMap.size();
    }

    // 0x83278AA8: <64, 64> (4 instantiations in the binary)
    virtual unsigned int GetMaxAttributeCount() const
    {
        return mStringMap.capacity();
    }

    // 0x83278AE0: <64, 64> (4 instantiations in the binary)
    virtual unsigned int GetMaxKeyLength() const
    {
        return N;
    }

    // 0x83278B10: <64, 64> (4 instantiations in the binary)
    virtual unsigned int GetMaxStringValueLength() const
    {
        return M;
    }

    /**
      \brief Looks up the value of a key.
      \param name  The key.
      \return      The value, or NULL when the map does not have the key.
    */
    // 0x83278B40: <64, 64> (4 instantiations in the binary)
    virtual const char *GetString(const char *name) const
    {
        const char *result = NULL;
        typename StringMapType::const_iterator itr;
        KeyStringType key(name);

        itr = mStringMap.find(key);

        if (itr != mStringMap.end())
            result = itr->second.first.c_str();

        return result;
    }

    /**
      \brief Sets the value of a key, adding the key when the map has room; a changed value is
             flagged modified.
      \param name   The key.
      \param value  The value; NULL or empty clears it.
      \return       0, or one of the kAttributeMapErr codes.
    */
    // 0x83278C08: <64, 64> (4 instantiations in the binary)
    virtual int SetString(const char *name, const char *value)
    {
        if (IsReadOnly())
            return kAttributeMapErrReadOnly;

        int err = ValidateMapKey(name);
        if (err != 0)
            return err;

        if (strlen(value) >= GetMaxStringValueLength())
            return kAttributeMapErrValueTooLong;

        // A full map only takes values for the keys it has.
        if (GetAttributeCount() >= GetMaxAttributeCount())
        {
            if (mStringMap.find(name) == mStringMap.end())
                return kAttributeMapErrFull;
        }

        StringMapValueType &val = mStringMap[name];

        if (value != NULL && strcmp(val.first.c_str(), value) == 0)
            return 0;

        if (value == NULL || *value == '\0')
            val.first.clear();
        else
            val.first = value;

        val.second = true;
        mIsModified = true;
        return 0;
    }

    // 0x83278ED0: <64, 64> (4 instantiations in the binary)
    virtual void *GetFirstKeyPos() const
    {
        return (void *)mStringMap.begin();
    }

    // 0x83278A08: <64, 64> (4 instantiations in the binary)
    StringMapAttributeMap(unsigned int maxAttributeCount)
    {
        mStringMap.reserve(maxAttributeCount);
    }

    /**
      \brief Copies the key at pos out and moves pos on (pos is an iterator into the map).
      \param pos        The position, from GetFirstKeyPos or the previous call.
      \param keyName    Receives the key.
      \param keyLength  The size of keyName.
      \param modified   Receives the value's modified flag.
      \return           false when pos is at the end.
    */
    // 0x83278F08: <64, 64> (4 instantiations in the binary)
    virtual bool GetNextKeyInternal(void *&pos, char *keyName, unsigned int keyLength, bool &modified) const
    {
        bool result = false;
        typename StringMapType::const_iterator itr = (typename StringMapType::const_iterator)pos;

        if (itr != mStringMap.end())
        {
            result = true;
            Utilities::StringCopy(keyName, keyLength, itr->first.c_str());
            modified = itr->second.second;
            ++itr;
            pos = (void *)itr;
        }

        return result;
    }

    // 0x83278FC8: <64, 64> (4 instantiations in the binary)
    virtual void ClearModifiedFlags()
    {
        mIsModified = false;

        for (typename StringMapType::iterator itr = mStringMap.begin(), itrend = mStringMap.end(); itr != itrend; ++itr)
            itr->second.second = false;
    }

private:
    StringMapType mStringMap;
};

/// A string map of borrowed strings: keys and values are pointers the caller keeps alive (the map
/// does not copy them), compared as strings; no length limits, no modified flags.
class ConstStringMapAttributeMap : public StringMapAttributeMapBase
{
    typedef const char *KeyStringType;
    typedef const char *ValueStringType;
    typedef plasma_eastl::less<plasma_eastl::basic_string<char, plasma_eastl::allocator> > KeyCompare;
    typedef plasma_eastl::vector_map<KeyStringType, ValueStringType, KeyCompare> StringMapType;
    StringMapType mStringMap;

public:
    // 0x832C8DA8
    virtual unsigned int GetAttributeCount() const
    {
        return mStringMap.size();
    }

    // 0x832C8DE0
    virtual unsigned int GetMaxAttributeCount() const
    {
        return mStringMap.capacity();
    }

    // 0x832C8E18: no limit.
    virtual unsigned int GetMaxKeyLength() const
    {
        return 0x7FFFFFFF;
    }

    // 0x832C8E48: no limit.
    virtual unsigned int GetMaxStringValueLength() const
    {
        return 0x7FFFFFFF;
    }

    /**
      \brief Looks up the value of a key.
      \param name  The key.
      \return      The value, or NULL when the map does not have the key.
    */
    // 0x832C8E78
    virtual const char *GetString(const char *name) const
    {
        const char *result = NULL;
        StringMapType::const_iterator itr;
        KeyStringType key(name);

        itr = mStringMap.find(key);

        if (itr != mStringMap.end())
            result = itr->second;

        return result;
    }

    /**
      \brief Sets the value of a key (the pointer is stored), adding the key when the map has room.
      \param name   The key.
      \param value  The value.
      \return       0, or one of the kAttributeMapErr codes.
    */
    // 0x832C8F28
    virtual int SetString(const char *name, const char *value)
    {
        if (IsReadOnly())
            return kAttributeMapErrReadOnly;

        int err = ValidateMapKey(name);
        if (err != 0)
            return err;

        // A full map only takes values for the keys it has.
        if (GetAttributeCount() >= GetMaxAttributeCount())
        {
            if (mStringMap.find(name) == mStringMap.end())
                return kAttributeMapErrFull;
        }

        mStringMap[name] = value;
        return 0;
    }

    // 0x832C9048
    virtual void *GetFirstKeyPos() const
    {
        return (void *)mStringMap.begin();
    }

    // 0x832C9080
    virtual bool GetNextKey(void *&pos, char *keyName, unsigned int keyLength) const
    {
        bool modified;
        return GetNextKeyInternal(pos, keyName, keyLength, modified);
    }

    ConstStringMapAttributeMap(unsigned int);

    // 0x832C8D58
    ConstStringMapAttributeMap()
    {
    }

    /**
      \brief Copies the key at pos out and moves pos on (pos is an iterator into the map).
      \param pos        The position, from GetFirstKeyPos or the previous call.
      \param keyName    Receives the key.
      \param keyLength  The size of keyName.
      \param modified   Set to false (this map keeps no modified flags).
      \return           false when pos is at the end.
    */
    // 0x832C9108
    virtual bool GetNextKeyInternal(void *&pos, char *keyName, unsigned int keyLength, bool &modified) const
    {
        bool result = false;
        modified = false;
        StringMapType::const_iterator itr = (StringMapType::const_iterator)pos;

        if (itr != mStringMap.end())
        {
            result = true;
            Utilities::StringCopy(keyName, keyLength, itr->first);
            ++itr;
            pos = (void *)itr;
        }

        return result;
    }

    // 0x832C91C0
    virtual void ClearModifiedFlags()
    {
    }

    // 0x832C94A0
    void Reserve(unsigned int attributeCount)
    {
        mStringMap.reserve(attributeCount);
    }

    // 0x832C94D8
    void Clear()
    {
        SetReadOnly(false);
        mStringMap.clear();
    }

private:
    void ImportNameValuePairs(const NameValuePair<char const *> *, unsigned int);
};

/// A read-only AttributeMap over the fields of a transaction whose names have a given prefix and
/// postfix (prefix + name + postfix); the setters fail. Their verifies use __LINE__: the #line
/// directives put each on the line the shipped header has it on.
class TransactionAttributeMap : public AttributeMap, public HeapStore
{
    static const int ATTRIBUTE_MAP_MAX_KEY = 128;
    static const int ATTRIBUTE_MAP_MAX_VALUE = 128;
    unsigned int mAttributeCount;
    char mPostfix[32];
    char mPrefix[32];
    const Transaction *mTransaction;

public:
    // 0x83259F30
    virtual bool IsReadOnly() const
    {
        return true;
    }

    // 0x83259F60
    virtual unsigned int GetAttributeCount() const
    {
        return mAttributeCount;
    }

    // 0x83259F90
    virtual unsigned int GetMaxAttributeCount() const
    {
        return mAttributeCount;
    }

    // 0x83259FC0
    virtual unsigned int GetMaxKeyLength() const
    {
        return ATTRIBUTE_MAP_MAX_KEY;
    }

    // 0x83259FF0
    virtual unsigned int GetMaxStringValueLength() const
    {
        return ATTRIBUTE_MAP_MAX_VALUE;
    }

    // 0x8325A020
    virtual bool GetString(const char *name, char *buffer, unsigned int size) const
    {
        return GetStringInternal(name, buffer, size, false);
    }

    // 0x8325A070
    virtual int SetString(const char *, const char *)
    {
#line 332
        FESL_VERIFY(false && "Attempting to set a read only Attribute.");
        return kAttributeMapErrReadOnly;
    }

    // 0x8325A100
    virtual bool GetBool(const char *name, bool defaultValue) const
    {
        return GetBoolInternal(name, defaultValue, false);
    }

    // 0x8325A148
    virtual int SetBool(const char *, bool)
    {
#line 335
        FESL_VERIFY(false && "Attempting to set a read only Attribute.");
        return kAttributeMapErrReadOnly;
    }

    // 0x8325A1D8
    virtual int GetInt(const char *name, int defaultValue) const
    {
        return GetIntInternal(name, defaultValue, false);
    }

    // 0x8325A220
    virtual int SetInt(const char *, int)
    {
#line 338
        FESL_VERIFY(false && "Attempting to set a read only Attribute.");
        return kAttributeMapErrReadOnly;
    }

    // 0x8325A2B0
    virtual __int64 GetInt64(const char *name, __int64 defaultValue) const
    {
        return GetInt64Internal(name, defaultValue, false);
    }

    // 0x8325A2F8
    virtual int SetInt64(const char *, __int64)
    {
#line 341
        FESL_VERIFY(false && "Attempting to set a read only Attribute.");
        return kAttributeMapErrReadOnly;
    }

    // 0x8325A388
    virtual float GetFloat(const char *name, float defaultValue) const
    {
        return GetFloatInternal(name, defaultValue, false);
    }

    // 0x8325A3D0
    virtual int SetFloat(const char *, float, int)
    {
#line 344
        FESL_VERIFY(false && "Attempting to set a read only Attribute.");
        return kAttributeMapErrReadOnly;
    }

    virtual void *GetFirstKeyPos() const;

    virtual bool GetNextKey(void *&pos, char *keyName, unsigned int keyNameSize) const;

    // 0x8325A460
    virtual int Copy(const AttributeMap *)
    {
#line 349
        FESL_VERIFY(false && "Attempting to set a read only Attribute.");
        return kAttributeMapErrReadOnly;
    }

    virtual void WriteToTxnAsArray(Transaction *ft, const char *typePrefix, const char *keyPrefix, const char *valuePrefix) const;

    virtual void WriteToTxnAsMap(Transaction *ft, const char *keyPrefix, const char *keyPostfix) const;

    TransactionAttributeMap();

    TransactionAttributeMap(const Transaction *ft, const char *prefix, const char *postfix);

    bool GetStringInternal(const char *name, char *buffer, unsigned int size, bool raw) const;

    bool GetBoolInternal(const char *name, bool defaultValue, bool raw) const;

    int GetIntInternal(const char *name, int defaultValue, bool raw) const;

    __int64 GetInt64Internal(const char *name, __int64 defaultValue, bool raw) const;

    float GetFloatInternal(const char *name, float defaultValue, bool raw) const;

    void Set(const Transaction *ft, const char *prefix, const char *postfix);

private:
    void BuildKey(const char *name, char *buffer, unsigned int bufSize) const;
};

} // namespace Fesl

#endif // FESL_INTERNAL_ATTRIBUTEMAPIMPL_H
