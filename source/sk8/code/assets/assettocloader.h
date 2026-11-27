// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Loader for asset table-of-contents files: registers TOC files and their folders with the asset manager and reloads them on change.

#ifndef ASSETS_ASSETTOCLOADER_H
#define ASSETS_ASSETTOCLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"

namespace assman {

class cAssetManager;

} // namespace assman

/// Loads the asset table-of-contents (TOC) files the game registers, each with its list of asset folders.
class cAssetTocLoader
{
public:
    /// One asset folder listed for a TOC file.
    struct tAssetTocFolderEntry
    {
        char mFolder[256];
    };

    typedef eastl::vector<cAssetTocLoader::tAssetTocFolderEntry,eastl::allocator> tAssetTocFolderVector;
    /// One registered TOC file: its name, whether it is loaded, and its folders.
    struct tAssetTocEntry
    {
        char mFilename[256];
        bool mLoaded;
        eastl::vector<cAssetTocLoader::tAssetTocFolderEntry,eastl::allocator> mFolders;
    };

    typedef eastl::vector<cAssetTocLoader::tAssetTocEntry,eastl::allocator> tAssetTocVector;
private:
    eastl::vector<cAssetTocLoader::tAssetTocEntry,eastl::allocator> mAssetToc;
    assman::cAssetManager *mAssetManager;

public:
    cAssetTocLoader(assman::cAssetManager *assetManager)
        : mAssetManager(assetManager)
    {
    }

    ~cAssetTocLoader()
    {
    }

    unsigned int AddAssetTocFile(const char *filename);

    void SyncLoadAssetToc();

    void AddAssetTocFolder(unsigned int assetTocID, const char *folder);

    void SyncRefreshAssetToc(unsigned int);

private:
    unsigned __int64 GetModTime(unsigned int);
};

#endif // ASSETS_ASSETTOCLOADER_H
