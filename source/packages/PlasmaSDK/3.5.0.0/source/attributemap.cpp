// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl attribute maps: AttributeMap, the StringMapAttributeMap stores and TransactionAttributeMap (transaction view).
#include "lobbytagfield.h"
#include "fesl/debug.h"
#include "fesl/transaction.h"
#include "fesl/gamemanager/encodable.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/util.h"
#include <stdio.h>
#include <string.h>
namespace Fesl {
// 0x832210C0
int AttributeMap::ToBuffer(EncodingBuffer &buf) const
{
    buf.EncodeUint16(GetAttributeCount());
    char *key = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxKeyLength(), ALLOCATION_TYPE_TEMPORARY_USE);
    char *value = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxStringValueLength(), ALLOCATION_TYPE_TEMPORARY_USE);
    void *itr = GetFirstKeyPos();
    while (GetNextKey(itr, key, GetMaxKeyLength()))
    {
        buf.EncodeString(key);

        GetString(key, value, GetMaxStringValueLength());
        buf.EncodeString(value);
    }

    AllocatorImpl::InternalInstance()->Free(key, ALLOCATION_TYPE_TEMPORARY_USE);
    AllocatorImpl::InternalInstance()->Free(value, ALLOCATION_TYPE_TEMPORARY_USE);

    return buf.GetErrorCode();
}
// 0x832212E0
int AttributeMap::FromBuffer(const DecodingBuffer &buf)
{
    unsigned short count = 0;
    buf.DecodeUint16(count);

    char *key = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxKeyLength(), ALLOCATION_TYPE_TEMPORARY_USE);
    char *value = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxStringValueLength(), ALLOCATION_TYPE_TEMPORARY_USE);

    for (unsigned short counter = 0; counter < count; ++counter)
    {
        buf.DecodeString(key, GetMaxKeyLength());
        buf.DecodeString(value, GetMaxStringValueLength());

        SetString(key, value);
    }

    AllocatorImpl::InternalInstance()->Free(key, ALLOCATION_TYPE_TEMPORARY_USE);
    AllocatorImpl::InternalInstance()->Free(value, ALLOCATION_TYPE_TEMPORARY_USE);

    return buf.GetErrorCode();
}




// 0x832214D0
AttributeMap::~AttributeMap() { }







// 0x83221508
AttributeMap *AttributeMap::Create(unsigned int maxAttributeCount, unsigned int maxKeyLength, unsigned int maxStringValueLength)
{
    return StringMapAttributeMapBase::Create(maxAttributeCount, maxKeyLength, maxStringValueLength);
}
// 0x83221548
AttributeMap *AttributeMap::Create(const AttributeMap *other)
{
    return StringMapAttributeMapBase::Create(other);
}
// 0x83221578
void AttributeMap::Destroy(AttributeMap *map)
{
    delete map;
}
/// Creates a map whose key and value buffers hold the given lengths: 64, 128 or 256 characters.
// 0x832215F8
StringMapAttributeMapBase *StringMapAttributeMapBase::Create(unsigned int maxAttributeCount, unsigned int maxKeyLength, unsigned int maxStringValueLength)
{
    if (maxKeyLength <= 64 && maxStringValueLength <= 64)
    {
        return new StringMapAttributeMap<64, 64>(maxAttributeCount);
    }
    else if (maxKeyLength <= 128 && maxStringValueLength <= 128)
    {
        return new StringMapAttributeMap<128, 128>(maxAttributeCount);
    }
    else
    {
        return new StringMapAttributeMap<256, 256>(maxAttributeCount);
    }
}
// 0x83221730
StringMapAttributeMapBase *StringMapAttributeMapBase::Create(const StringMapAttributeMapBase *other, bool onlyModified)
{
    // A map of the same sizes with a copy of the (modified) attributes, none of them marked modified.
    StringMapAttributeMapBase *map = StringMapAttributeMapBase::Create(other->GetMaxAttributeCount(), other->GetMaxKeyLength(), other->GetMaxStringValueLength());
    map->Copy(other, onlyModified);
    map->ClearModifiedFlags();

    return map;
}
// 0x832217F8
AttributeMap *StringMapAttributeMapBase::Create(const AttributeMap *other)
{
    // A map of the same sizes with a copy of the attributes, none of them marked modified.
    StringMapAttributeMapBase *map = StringMapAttributeMapBase::Create(other->GetMaxAttributeCount(), other->GetMaxKeyLength(), other->GetMaxStringValueLength());
    map->Copy(other);
    map->ClearModifiedFlags();

    return map;
}


// 0x832218B8
StringMapAttributeMapBase::StringMapAttributeMapBase() : mReadOnly(false), mIsModified(false)
{
}
// 0x83221918
bool StringMapAttributeMapBase::GetString(const char *name, char *buffer, unsigned int size) const
{
    const char *result = GetString(name);

    if (result != NULL)
    {
        Utilities::StringCopy(buffer, size, result);
        return true;
    }
    else
    {
        buffer[0] = '\0';
        return false;
    }
}
// 0x832219B0
bool StringMapAttributeMapBase::GetBool(const char *name, bool defaultValue) const
{
    int val = GetInt(name, defaultValue != false);
    return val != 0;
}
// 0x83221A30
int StringMapAttributeMapBase::SetBool(const char *name, bool value)
{
    return SetInt(name, value != false);
}
// 0x83221A90
int StringMapAttributeMapBase::GetInt(const char *name, int defaultValue) const
{
    int result = defaultValue;
    char buf[16];
    if (GetString(name, buf, sizeof(buf)))
    {
        sscanf(buf, "%i", &result);
    }

    return result;
}
// 0x83221B48
int StringMapAttributeMapBase::SetInt(const char *name, int value)
{
    char buf[16];
    sprintf(buf, "%i", value);
    return SetString(name, buf);
}
// 0x83221BE0
__int64 StringMapAttributeMapBase::GetInt64(const char *name, __int64 defaultValue) const
{
    __int64 result = defaultValue;
    char buf[32];
    if (GetString(name, buf, sizeof(buf)))
    {
        sscanf(buf, "%I64d", &result);
    }

    return result;
}
// 0x83221C98
int StringMapAttributeMapBase::SetInt64(const char *name, __int64 value)
{
    char buf[32];
    sprintf(buf, "%I64d", value);
    return SetString(name, buf);
}
// 0x83221D30
float StringMapAttributeMapBase::GetFloat(const char *name, float defaultValue) const

{
    float result = defaultValue;
    char buf[32];
    if (GetString(name, buf, sizeof(buf)))
    {
        sscanf(buf, "%f", &result);
    }

    return result;
}
// 0x83221DE8
int StringMapAttributeMapBase::SetFloat(const char *name, float value, int precision)
{
    char formatString[16];
    sprintf(formatString, "%%.%if", precision);
    // Written with precision digits after the point ("%.<precision>f").
    char buf[32];
    sprintf(buf, formatString, value);
    return SetString(name, buf);
}
// 0x83221EA0
bool StringMapAttributeMapBase::GetNextKey(void *&pos, char *keyName, unsigned int keyLength) const
{
    bool modified;
    return GetNextKeyInternal(pos, keyName, keyLength, modified);
}
/// Writes the attributes as <typePrefix>.<n>.<keyPrefix> / <valuePrefix> pairs (empty values skipped) and their count.
// 0x83221F28
void StringMapAttributeMapBase::WriteToTxnAsArray(Transaction *ft, const char *typePrefix, const char *keyPrefix, const char *valuePrefix) const
{
    // Room for the longest field name: the prefixes, an index and the separators.
    char *output = (char *)AllocatorImpl::InternalInstance()->Alloc(strlen(typePrefix) + strlen(keyPrefix) + strlen(valuePrefix) + 32, ALLOCATION_TYPE_TEMPORARY_USE);
    char *keybuf = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxKeyLength(), ALLOCATION_TYPE_TEMPORARY_USE);
    char *valuebuf = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxStringValueLength(), ALLOCATION_TYPE_TEMPORARY_USE);


    int counter = 0;
    void *itr = GetFirstKeyPos();
    while (GetNextKey(itr, keybuf, GetMaxKeyLength()))
    {

        if (GetString(keybuf, valuebuf, GetMaxStringValueLength()) && strlen(valuebuf) != 0)
        {
            sprintf(output, "%s.%i.%s", typePrefix, counter, keyPrefix);
            ft->AddString(output, keybuf);
            sprintf(output, "%s.%i.%s", typePrefix, counter, valuePrefix);
            ft->AddString(output, valuebuf);
            ++counter;
        }
    }

    sprintf(output, "%s.[]", typePrefix);
    ft->AddInt(output, counter);

    AllocatorImpl::InternalInstance()->Free(output, ALLOCATION_TYPE_TEMPORARY_USE);
    AllocatorImpl::InternalInstance()->Free(keybuf, ALLOCATION_TYPE_TEMPORARY_USE);
    AllocatorImpl::InternalInstance()->Free(valuebuf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83222238
void StringMapAttributeMapBase::WriteToTxnAsMap(Transaction *ft, const char *keyPrefix, const char *keyPostfix) const
{
    // Each attribute as the field <keyPrefix><key><keyPostfix>.
    char *key = (char *)AllocatorImpl::InternalInstance()->Alloc(strlen(keyPrefix) + strlen(keyPostfix) + GetMaxKeyLength(), ALLOCATION_TYPE_TEMPORARY_USE);
    char *keybuf = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxKeyLength(), ALLOCATION_TYPE_TEMPORARY_USE);
    char *valuebuf = (char *)AllocatorImpl::InternalInstance()->Alloc(GetMaxStringValueLength(), ALLOCATION_TYPE_TEMPORARY_USE);

    void *itr = GetFirstKeyPos();
    while (GetNextKey(itr, keybuf, GetMaxKeyLength()))
    {
        if (GetString(keybuf, valuebuf, GetMaxStringValueLength()))
        {
            sprintf(key, "%s%s%s", keyPrefix != NULL ? keyPrefix : "", keybuf, keyPostfix != NULL ? keyPostfix : "");
            ft->AddString(key, valuebuf);
        }
    }

    AllocatorImpl::InternalInstance()->Free(key, ALLOCATION_TYPE_TEMPORARY_USE);
    AllocatorImpl::InternalInstance()->Free(keybuf, ALLOCATION_TYPE_TEMPORARY_USE);
    AllocatorImpl::InternalInstance()->Free(valuebuf, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x83222528
int StringMapAttributeMapBase::Copy(const AttributeMap *other)
{
    char key[1024];
    char value[1024];
    void *itr = other->GetFirstKeyPos();


    while (other->GetNextKey(itr, key, sizeof(key)))
    {
        int err;
        other->GetString(key, value, sizeof(value));
        if ((err = SetString(key, value)) != 0)
            return err;
    }

    return 0;
}
// 0x83222638
int StringMapAttributeMapBase::Copy(const StringMapAttributeMapBase *other, bool onlyModified)
{
    char key[1024];
    char value[1024];
    void *itr = other->GetFirstKeyPos();

    bool modified;

    while (other->GetNextKeyInternal(itr, key, sizeof(key), modified))
    {
        if (!onlyModified || modified)
        {
            int err;
            other->GetString(key, value, sizeof(value));
            if ((err = SetString(key, value)) != 0)
                return err;
        }

    }

    ClearModifiedFlags();

    return 0;
}





// 0x83222780
TransactionAttributeMap::TransactionAttributeMap()
{
    mPostfix[0] = '\0';
    mPrefix[0] = '\0';
    mTransaction = NULL;
    mAttributeCount = 0;
}

// 0x832227F8
TransactionAttributeMap::TransactionAttributeMap(const Transaction *ft, const char *prefix, const char *postfix)
{
    Set(ft, prefix, postfix);
}




/// Views the fields <prefix><key><postfix> of a transaction as attributes and counts them.
// 0x83222860
void TransactionAttributeMap::Set(const Transaction *ft, const char *prefix, const char *postfix)
{
    mTransaction = ft;
    Utilities::StringCopy(mPrefix, sizeof(mPrefix), prefix);
    Utilities::StringCopy(mPostfix, sizeof(mPostfix), postfix);


    mAttributeCount = 0;
    void *itr = GetFirstKeyPos();
    char temp[128];
    while (GetNextKey(itr, temp, sizeof(temp)))
        ++mAttributeCount;
}



/// The Get*Internal functions read <prefix><name><postfix>, or name itself when raw.
// 0x83222960
bool TransactionAttributeMap::GetStringInternal(const char *name, char *buffer, unsigned int size, bool raw) const
{
    char tempKey[128];
    if (!raw)
        BuildKey(name, tempKey, sizeof(tempKey));

    return mTransaction->GetString(raw ? name : tempKey, buffer, size);
}



// 0x83222A28
bool TransactionAttributeMap::GetBoolInternal(const char *name, bool defaultValue, bool raw) const
{
    char tempKey[128];
    if (!raw)
        BuildKey(name, tempKey, sizeof(tempKey));

    return mTransaction->GetBool(raw ? name : tempKey, defaultValue);
}



// 0x83222AE8
int TransactionAttributeMap::GetIntInternal(const char *name, int defaultValue, bool raw) const
{
    char tempKey[128];
    if (!raw)
        BuildKey(name, tempKey, sizeof(tempKey));

    return mTransaction->GetInt(raw ? name : tempKey, defaultValue);
}



// 0x83222BA8
__int64 TransactionAttributeMap::GetInt64Internal(const char *name, __int64 defaultValue, bool raw) const
{
    char tempKey[128];
    if (!raw)
        BuildKey(name, tempKey, sizeof(tempKey));

    return mTransaction->GetInt64(raw ? name : tempKey, defaultValue);
}




// 0x83222C68
float TransactionAttributeMap::GetFloatInternal(const char *name, float defaultValue, bool raw) const
{
    char tempKey[128];
    if (!raw)
        BuildKey(name, tempKey, sizeof(tempKey));

    return mTransaction->GetFloat(raw ? name : tempKey, defaultValue);
}

// 0x83222D28
void TransactionAttributeMap::BuildKey(const char *name, char *buffer, unsigned int bufSize) const
{
    int overflow = _snprintf(buffer, bufSize, "%s%s%s", mPrefix, name, mPostfix);
    FESL_VERIFY(overflow >= 0);
}
// 0x83222DE8
void *TransactionAttributeMap::GetFirstKeyPos() const
{
    return mTransaction->GetBuffer();
}
// 0x83222E20
bool TransactionAttributeMap::GetNextKey(void *&pos, char *keyName, unsigned int keyNameSize) const
{
    bool result = false;

    unsigned int prefixLen = strlen(mPrefix);
    char buf[256];
    // Walk the transaction's tag fields to the next one named <prefix><key><postfix>.
    pos = (void *)TagFieldFindNext((const char *)pos, buf, sizeof(buf));
    while (pos != NULL)
    {
        char *postfixStart = NULL;
        if (prefixLen == 0 || strstr(buf, mPrefix) == buf)
        {
            if (mPostfix[0] == '\0' || (postfixStart = strstr(buf + strlen(mPrefix), mPostfix)) != NULL)
            {

                const char *start = buf + prefixLen;
                unsigned int len = mPostfix[0] == '\0' ? strlen(start) : postfixStart - start;


                if (len > 0)
                {
                    result = true;
                    memset(keyName, 0, keyNameSize);
                    Utilities::StringNCopy(keyName, keyNameSize, start, len);
                    break;
                }
            }
        }

        pos = (void *)TagFieldFindNext((const char *)pos, buf, sizeof(buf));
    }

    return result;
}
// 0x83222FF0
void TransactionAttributeMap::WriteToTxnAsArray(Transaction *ft, const char *typePrefix, const char *keyPrefix, const char *valuePrefix) const
{
    FESL_ASSERT(false && "WriteToTxnAsArray: Unsupported operation.");
}
// 0x83223078
void TransactionAttributeMap::WriteToTxnAsMap(Transaction *ft, const char *keyPrefix, const char *keyPostfix) const
{
    FESL_ASSERT(false && "WriteToTxnAsMap: Unsupported operation.");
}

} // namespace Fesl
