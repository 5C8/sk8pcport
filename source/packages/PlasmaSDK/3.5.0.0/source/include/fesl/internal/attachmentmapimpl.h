// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AttachmentMapImpl: the Fesl attachment map implementation.

#ifndef FESL_INTERNAL_ATTACHMENTMAPIMPL_H
#define FESL_INTERNAL_ATTACHMENTMAPIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "theaterservice.h"
#include "eastl/fixed_string.h"
#include "eastl/utility.h"
#include "eastl/vector.h"
#include "eastl/vector_map.h"
#include "fesl/extensiblemessageservice.h"

namespace Fesl {

class Transaction;

/// Implementation of AttachmentMap: a sorted vector map from a key name (fixed string of 64 characters) to an Attachment
/// (MIME type and data); read from and written to a transaction as an array. Allocated from the Fesl heap (HeapStore).
class AttachmentMapImpl : public AttachmentMap, public HeapStore
{
    typedef plasma_eastl::fixed_string<char,64,1> KeyStringType;
    typedef plasma_eastl::vector_map<plasma_eastl::fixed_string<char,64,1>,Attachment,plasma_eastl::less<plasma_eastl::fixed_string<char,64,1> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::fixed_string<char,64,1>,Attachment>,plasma_eastl::allocator> > AttachmentMapType;
    typedef plasma_eastl::pair<plasma_eastl::fixed_string<char,64,1>,Attachment> AttachmentMapPair;
    plasma_eastl::vector_map<plasma_eastl::fixed_string<char,64,1>,Attachment,plasma_eastl::less<plasma_eastl::fixed_string<char,64,1> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::fixed_string<char,64,1>,Attachment>,plasma_eastl::allocator> > mAttachmentMap;

public:
    AttachmentMapImpl();

    virtual ~AttachmentMapImpl();

    void Initialize(unsigned int maxAttachments);

    virtual const char *GetAttachmentDataType(const char *keyName) const;

    virtual unsigned int GetDataSize(const char *keyName) const;

    virtual const char *GetData(const char *keyName, unsigned int &dataSize) const;

    virtual void SetData(const char *keyName, const char *dataMimeType, const char *data, unsigned int dataSize);

private:
    void DropData(Attachment &att);

public:
    virtual void DropData(const char *keyName);

    virtual void DropAllData();

    virtual void DropAttachment(const char *keyName);

    virtual unsigned int GetCount() const;

    virtual const char *GetKeyByIndex(unsigned int index) const;

    virtual void WriteToTxnAsArray(Transaction *ft, const char *prefix) const;

    virtual void ReadFromTxnAsArray(Transaction *ft, const char *prefix);

private:
    void SetDataFromTransaction(const char *keyName, const char *dataMimeType, char *data, unsigned int dataSize);
};

} // namespace Fesl

#endif // FESL_INTERNAL_ATTACHMENTMAPIMPL_H
