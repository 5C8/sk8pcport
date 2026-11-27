// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The uploadable content (IUploadable) the game hands to the upload service: a content type
/// and slot, and the files (content and thumbnail) read from disk or from the sidekick device.

#ifndef NET_NETUPLOADABLE_H
#define NET_NETUPLOADABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netinterfaces.h"
#include "netmessages.h"
#include "EASTL/fixed_string.h"

namespace rw {
namespace core {
namespace filesys {

class Handle;

} // namespace filesys
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Net {

/// Base of the uploadables: the content type and the slot it goes to.
class UploadBase : public IUploadable
{
    ContentType mType;
    int mSlot;

public:
    UploadBase(ContentType type, int slot)
    : mType(type),
      mSlot(slot)
    {
    }

    virtual int GetContentSlot() const
    {
        return mSlot;
    }

    virtual ContentType GetContentType() const
    {
        return mType;
    }
};

/// Uploads a file (and its thumbnail file) read through rw::core::filesys.
class FileUploadable : public UploadBase
{
    typedef eastl::fixed_string<char,256,1,eastl::allocator> FileString;
protected:
    eastl::fixed_string<char,256,1,eastl::allocator> mFilename;
    eastl::fixed_string<char,256,1,eastl::allocator> mThumbnailFilename;
    rw::core::filesys::Handle *mHandle;
    unsigned int mFileSize;

public:
    FileUploadable(const char *filename, const char *thumbnailFile, ContentType type, int slot)
    : UploadBase(type, slot),
      mFilename(filename),
      mThumbnailFilename(thumbnailFile),
      mHandle(NULL),
      mFileSize(0)
    {
    }

    virtual unsigned int GetContentSize() const
    {
        return mFileSize;
    }

    virtual const char *GetContentExtension() const;

    virtual void UploadComplete(__int64)
    {
    }

    virtual bool GetThumbnailData(void **data, unsigned int *dataSize, xcore::Allocator &allocator);

    virtual bool Open();

    virtual bool Read(unsigned int offset, unsigned int size, void *dest);

    virtual void Close(UploadResult resultCode);

    virtual void UploadStateChanged(UploadState state, int param);
};

/// A FileUploadable whose file is opened through the sidekick device (its own handle and size).
class SidekickFileUploadable : public FileUploadable
{
    rw::core::filesys::Handle *mHandle;
    unsigned int mFileSize;

public:
    SidekickFileUploadable(const char *filename, const char *thumbnailFile, ContentType type, int slot)
    : FileUploadable(filename, thumbnailFile, type, slot),
      mHandle(NULL),
      mFileSize(0)
    {
    }

    virtual void Close(UploadResult resultCode);
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETUPLOADABLE_H
