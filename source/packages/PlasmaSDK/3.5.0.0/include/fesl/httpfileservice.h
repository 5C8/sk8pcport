// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::HTTPFileService, the interface of the Plasma HTTP file download service, and the result of its
/// file requests.

#ifndef FESL_HTTPFILESERVICE_H
#define FESL_HTTPFILESERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class ServiceHubImpl;
class Transaction;

/// What an HTTP file request retrieves: only the headers, the whole body, or the body as a stream.
enum HTTPFileGetType
{
    HTTP_FILE_HEADER_ONLY = 0,
    HTTP_FILE_BODY = 1,
    HTTP_FILE_BODY_STREAM = 2,
};

/// Result of an HTTP file request: file size, HTTP result code, header size and the downloaded content.
class HTTPFileGetFileResult
{
    unsigned int mFileSize;
    int mHTTPResultCode;
    unsigned int mHeaderSize;
    void *mContent;

public:
    HTTPFileGetFileResult(const Transaction *ft);

    ~HTTPFileGetFileResult();

    // 0x82CBDB70
    unsigned int GetFileSize() const
    {
        return mFileSize;
    }

    // 0x82CBDB80
    int GetResultCode() const
    {
        return mHTTPResultCode;
    }

    unsigned int GetHeaderSize() const;

    // 0x82CBDB90
    void *GetFileContent()
    {
        return mContent;
    }
};

/// The HTTP file service interface (implemented by HTTPFileServiceImpl): downloads a file by URL into a
/// caller buffer, whole or as a stream.
class HTTPFileService : public Service
{
public:
    virtual ~HTTPFileService();

    virtual void GetFile(Transaction *, const char *, HTTPFileGetType, void *, unsigned int) = 0;

    virtual void GetFileStream(Transaction *, const char *, void *, unsigned int) = 0;
};

Service *CreateHTTPFileService(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_HTTPFILESERVICE_H
