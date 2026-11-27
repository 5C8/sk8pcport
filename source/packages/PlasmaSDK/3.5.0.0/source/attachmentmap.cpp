// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AttachmentMap / AttachmentMapImpl: a map of named attachments (MIME type and data), written to and read
/// from a transaction as an array (binary data base64 encoded).

#include "lobbybase64.h"

#include "fesl/debug.h"
#include "fesl/extensiblemessageservice.h"
#include "fesl/transaction.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/attachmentmapimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

// 0x8321FBB0
AttachmentMap::~AttachmentMap()
{
}
// 0x8321FBE0
AttachmentMap *AttachmentMap::Create(unsigned int maxAttachments)
{
    AttachmentMapImpl *mapImpl = new AttachmentMapImpl();
    if (mapImpl != NULL)
    {
        mapImpl->Initialize(maxAttachments);
    }

    return mapImpl;
}
// 0x8321FC70
void AttachmentMap::Destroy(AttachmentMap *attachmentMap)
{
    delete attachmentMap;
}
// 0x8321FCF0
AttachmentMapImpl::AttachmentMapImpl()
{
}
// 0x8321FD40
AttachmentMapImpl::~AttachmentMapImpl()
{
    // Free the data of every attachment (the map frees the rest).

    AttachmentMapType::iterator iter = mAttachmentMap.begin();
    AttachmentMapType::iterator itEnd = mAttachmentMap.end();
    for (; iter != itEnd; ++iter)
    {
        Attachment &att = iter->second;

        if (att.mData != NULL)
        {

            AllocatorImpl::InternalInstance()->Free(att.mData, ALLOCATION_TYPE_DEFAULT);
        }
    }
}
// 0x8321FE28
void AttachmentMapImpl::Initialize(unsigned int maxAttachments)
{
    mAttachmentMap.reserve(maxAttachments);
}
// 0x8321FE60
const char *AttachmentMapImpl::GetAttachmentDataType(const char *keyName) const
{
    AttachmentMapType::const_iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {
        const Attachment &att = iter->second;
        return att.mType;
    }

    return NULL;
}
// 0x8321FF00
unsigned int AttachmentMapImpl::GetDataSize(const char *keyName) const
{
    AttachmentMapType::const_iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {
        const Attachment &att = iter->second;
        return att.mDataSize;
    }

    return 0;
}
// 0x8321FFA8
const char *AttachmentMapImpl::GetData(const char *keyName, unsigned int &dataSize) const
{
    AttachmentMapType::const_iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {
        const Attachment &att = iter->second;
        dataSize = att.mDataSize;
        return att.mData;
    }

    return NULL;
}
// 0x83220060
void AttachmentMapImpl::SetData(const char *keyName, const char *dataMimeType, const char *data, unsigned int dataSize)
{
    AllocNamePusher tempMemPusher("AttachmentMapImpl::SetData");

    // Sets the attachment to a copy of the data (replacing the data of an attachment of that key); every
    // argument is required.

    if (keyName == NULL || keyName[0] == '\0' || dataMimeType == NULL || dataMimeType[0] == '\0' || data == NULL || dataSize == 0)
    {
        FESL_VERIFY(keyName != NULL && keyName[0] != '\0');
        FESL_VERIFY(dataMimeType != NULL && dataMimeType[0] != '\0');
        FESL_VERIFY(data != NULL && dataSize > 0);
        return;
    }


    AttachmentMapType::iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {
        // Replace the data of the existing attachment.
        Attachment &att = iter->second;

        DropData(att);

        Utilities::StringCopy(att.mType, sizeof(att.mType), dataMimeType);
        att.mDataSize = dataSize;
        att.mData = (char *)AllocatorImpl::InternalInstance()->Alloc(dataSize, ALLOCATION_TYPE_DEFAULT);
        memcpy(att.mData, data, dataSize);
    }
    else
    {

        Attachment att;
        memset(&att, 0, sizeof(att));
        Utilities::StringCopy(att.mType, sizeof(att.mType), dataMimeType);
        att.mDataSize = dataSize;
        att.mData = (char *)AllocatorImpl::InternalInstance()->Alloc(dataSize, ALLOCATION_TYPE_DEFAULT);
        memcpy(att.mData, data, dataSize);

        mAttachmentMap.insert(AttachmentMapPair(keyName, att));
    }
}
// 0x832203B8
void AttachmentMapImpl::SetDataFromTransaction(const char *keyName, const char *dataMimeType, char *data, unsigned int dataSize)
{
    // Sets the attachment to data read from a transaction: the map takes the buffer over. The data may be
    // empty; the key and type are required.
    if (keyName == NULL || keyName[0] == '\0' || dataMimeType == NULL || dataMimeType[0] == '\0')
    {
        FESL_VERIFY(keyName != NULL && keyName[0] != '\0');
        FESL_VERIFY(dataMimeType != NULL && dataMimeType[0] != '\0');
        return;
    }




    AttachmentMapType::iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {

        Attachment &att = iter->second;

        DropData(att);

        Utilities::StringCopy(att.mType, sizeof(att.mType), dataMimeType);
        att.mDataSize = dataSize;
        att.mData = data;
    }
    else
    {

        Attachment att;
        memset(&att, 0, sizeof(att));
        Utilities::StringCopy(att.mType, sizeof(att.mType), dataMimeType);
        att.mDataSize = dataSize;
        att.mData = data;

        mAttachmentMap.insert(AttachmentMapPair(keyName, att));
    }
}
/// Frees the data of an attachment (the attachment stays).
// 0x83220608
void AttachmentMapImpl::DropData(const char *keyName)
{
    AttachmentMapType::iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {

        Attachment &att = iter->second;
        DropData(att);
    }
}
// 0x832206A0
void AttachmentMapImpl::DropAllData()
{
    AttachmentMapType::iterator iter = mAttachmentMap.begin();
    AttachmentMapType::iterator itEnd = mAttachmentMap.end();
    for (; iter != itEnd; ++iter)
    {
        Attachment &att = iter->second;
        DropData(att);
    }
}
// 0x83220730
void AttachmentMapImpl::DropAttachment(const char *keyName)
{
    AttachmentMapType::iterator iter = mAttachmentMap.find(keyName);
    if (iter != mAttachmentMap.end())
    {
        // Free the data, then remove the attachment.
        Attachment &att = iter->second;
        DropData(att);

        mAttachmentMap.erase(iter);
    }
}
// 0x832207D8
unsigned int AttachmentMapImpl::GetCount() const
{
    return mAttachmentMap.size();
}
// 0x83220810
const char *AttachmentMapImpl::GetKeyByIndex(unsigned int index) const
{
    if (index < mAttachmentMap.size())
    {

        AttachmentMapType::const_iterator curKey = mAttachmentMap.begin();
        curKey += index;

        const KeyStringType &key = curKey->first;
        if (key.length() != 0)
        {
            return key.c_str();
        }
    }

    return NULL;
}
/// Writes the attachments as <prefix>.<n>.key / type / data and their count as <prefix>.[].
// 0x832208B0
void AttachmentMapImpl::WriteToTxnAsArray(Transaction *ft, const char *prefix) const
{
    char mapPrefix[256];


    int counter = 0;
    AttachmentMapType::const_iterator iter = mAttachmentMap.begin();
    AttachmentMapType::const_iterator itEnd = mAttachmentMap.end();
    for (; iter != itEnd; ++iter, ++counter)
    {
        const KeyStringType &key = iter->first;
        const Attachment &att = iter->second;

        // An attachment without a key, type or data is skipped (and asserts); it still takes up an index, so
        // the written array has a gap.

        if (key.length() == 0 || att.mType == NULL || att.mType[0] == '\0' || att.mData == NULL || att.mDataSize == 0)
        {
            FESL_VERIFY(key.length() > 0);
            FESL_VERIFY(att.mType != NULL && att.mType[0] != '\0');
            FESL_VERIFY(att.mData != NULL && att.mDataSize > 0);
            continue;
        }

        sprintf(mapPrefix, "%s.%i.key", prefix, counter);
        ft->AddString(mapPrefix, key.c_str());

        sprintf(mapPrefix, "%s.%i.type", prefix, counter);
        ft->AddString(mapPrefix, att.mType);

        sprintf(mapPrefix, "%s.%i.data", prefix, counter);
        if (AttachmentMap::IsAttachmentTypeText(att.mType))
        {
            // Text is written as is, anything else base64 encoded.
            ft->AddString(mapPrefix, att.mData);
        }
        else if (att.mData != NULL)
        {

            ft->AddBase64Content(mapPrefix, att.mData, att.mDataSize);
        }
    }

    sprintf(mapPrefix, "%s.[]", prefix);
    ft->AddInt(mapPrefix, counter);
}
// 0x83220BC8
void AttachmentMapImpl::ReadFromTxnAsArray(Transaction *ft, const char *prefix)
{
    AllocNamePusher tempMemPusher("AttachmentMapImpl::ReadFromTxnAsArray");
    char name[64];
    // Reads attachments written by WriteToTxnAsArray (<prefix>attachments.<n>.key / type / data).
    sprintf(name, "%sattachments.[]", prefix);
    int attachmentCount = ft->GetInt(name, 0);

    if (attachmentCount > 0)
    {
        mAttachmentMap.reserve(attachmentCount);

        for (int i = 0; i < attachmentCount; ++i)
        {
            char key[64];
            sprintf(name, "%sattachments.%d.key", prefix, i);
            ft->GetString(name, key, sizeof(key));

            char attachmentType[64];
            sprintf(name, "%sattachments.%d.type", prefix, i);
            ft->GetString(name, attachmentType, sizeof(attachmentType));

            sprintf(name, "%sattachments.%d.data", prefix, i);
            unsigned int bufSize = ft->GetStringLength(name) + 1;

            char *data = NULL;
            unsigned int dataSize = 0;

            // GetStringLength is -1 for a missing field.
            if (bufSize != (unsigned int)-1 && bufSize > 0)
            {
                if (AttachmentMap::IsAttachmentTypeText(attachmentType))
                {
                    // Text: the string itself, with its terminator.

                    data = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_DEFAULT);
                    ft->GetString(name, data, bufSize);
                    if (data != NULL)
                    {
                        dataSize = strlen(data) + 1;
                    }
                }
                else
                {

                    // Binary: decode the base64 text (4 characters per 3 bytes, '=' padding at the end).
                    char *encodedData = (char *)AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_TEMPORARY_USE);
                    ft->GetString(name, encodedData, bufSize);

                    unsigned int dataLen = strlen(encodedData);
                    FESL_VERIFY((dataLen & 0x3) == 0);

                    unsigned int decodeDataSize = (dataLen / 4) * 3;

                    data = (char *)AllocatorImpl::InternalInstance()->Alloc(decodeDataSize, ALLOCATION_TYPE_DEFAULT);

                    LobbyBase64Decode(dataLen, encodedData, data);

                    // Each trailing pad character is one byte less.


                    dataSize = decodeDataSize;
                    for (int cnt = 1; cnt <= 2; ++cnt)
                    {
                        unsigned int pos = dataLen - cnt;

                        if (encodedData[pos] == '=')
                        {
                            --dataSize;
                        }
                    }

                    AllocatorImpl::InternalInstance()->Free(encodedData, ALLOCATION_TYPE_TEMPORARY_USE);
                }
            }

            SetDataFromTransaction(key, attachmentType, data, dataSize);
        }
    }
}
// 0x83220F58
bool AttachmentMap::IsAttachmentTypeText(const char *dataMimeType)
{
    if (dataMimeType != NULL && dataMimeType[0] != '\0')
    {
        // Text types are "text/...".
        const char *MIMETYPE_TEXT = "text/";
        const unsigned int MIMETYPE_TEXT_SIZE = 6;
        char mimetype[MIMETYPE_TEXT_SIZE];
        memset(mimetype, 0, MIMETYPE_TEXT_SIZE);
        Utilities::StringNCopy(mimetype, MIMETYPE_TEXT_SIZE, dataMimeType, strlen(MIMETYPE_TEXT));

        if (stricmp(mimetype, MIMETYPE_TEXT) == 0)
        {
            return true;
        }
    }

    return false;
}
// 0x83221038
void AttachmentMapImpl::DropData(Attachment &att)
{
    if (att.mData != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(att.mData, ALLOCATION_TYPE_DEFAULT);
        att.mData = NULL;
        att.mDataSize = 0;
    }
}

} // namespace Fesl
