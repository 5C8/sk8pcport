// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AttributeMap: the key/value attribute container of the Fesl library.

#ifndef FESL_ATTRIBUTEMAP_H
#define FESL_ATTRIBUTEMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "encodableinterface.h"

namespace Fesl {

class DecodingBuffer;
class EncodingBuffer;
class Transaction;

/// Interface of a Fesl attribute map: string, bool, int, 64-bit int and float values by key (limits on the number of
/// attributes, the key length and the string length), written to a transaction as an array or a map and encoded to or
/// decoded from a buffer. Create and Destroy are its factory.
class AttributeMap : public Encodable
{
public:
    static const int DEFAULT_FLOAT_PRECISION;

    virtual ~AttributeMap();

    static AttributeMap *Create(const AttributeMap *other);

    static AttributeMap *Create(unsigned int maxAttributeCount, unsigned int maxKeyLength, unsigned int maxStringValueLength);

    static void Destroy(AttributeMap *map);

    virtual bool IsReadOnly() const = 0;

    virtual unsigned int GetAttributeCount() const = 0;

    virtual unsigned int GetMaxAttributeCount() const = 0;

    virtual unsigned int GetMaxKeyLength() const = 0;

    virtual unsigned int GetMaxStringValueLength() const = 0;

    virtual bool GetString(const char *, char *, unsigned int) const = 0;

    virtual int SetString(const char *, const char *) = 0;

    virtual bool GetBool(const char *, bool) const = 0;

    virtual int SetBool(const char *, bool) = 0;

    virtual int GetInt(const char *, int) const = 0;

    virtual int SetInt(const char *, int) = 0;

    virtual __int64 GetInt64(const char *, __int64) const = 0;

    virtual int SetInt64(const char *, __int64) = 0;

    virtual float GetFloat(const char *, float) const = 0;

    virtual int SetFloat(const char *, float, int) = 0;

    virtual void *GetFirstKeyPos() const = 0;

    virtual bool GetNextKey(void *&, char *, unsigned int) const = 0;

    virtual int Copy(const AttributeMap *) = 0;

    virtual void WriteToTxnAsArray(Transaction *, const char *, const char *, const char *) const = 0;

    virtual void WriteToTxnAsMap(Transaction *, const char *, const char *) const = 0;

    virtual int ToBuffer(EncodingBuffer &buf) const;

    virtual int FromBuffer(const DecodingBuffer &buf);
};

} // namespace Fesl

#endif // FESL_ATTRIBUTEMAP_H
