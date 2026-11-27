// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Names the stream (archive file) a set of asset collections is loaded from.
#ifndef ASSETS_ASSETSTREAMID_H
#define ASSETS_ASSETSTREAMID_H
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"   // xcore::kMaxFilenameSize

namespace assman {
/// An asset stream identified by its file name (at most xcore::kMaxFilenameSize - 1 characters).
class cAssetStream
{
    char mFilename[256];
public:
    cAssetStream(const char *filename)
    {
        XCORE_ASSERT(int32_t(strlen(filename)) < xcore::kMaxFilenameSize);
        strcpy(mFilename, filename);
    }
    ~cAssetStream()
    {
    }
    const char *GetFilename() const
    {
        return mFilename;
    }
};

} // namespace assman

#endif // ASSETS_ASSETSTREAMID_H
