// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cAssetTocLoader: registers the assets the game's asset tables of contents (.xst files) list with the asset manager.
#include "assettocloader.h"

#include "collectionrequest.h"
#include "assman/assetmanager.h"
#include "rw/core/filesys/async.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/core/confman/consolevar.h"
#include "xcore/impl/fileloader.h"

#include <string.h>

/// Debug: assert when a table lists an asset again with other sizes.
#line 9
static cVarBoolRef kEnableBadDuplicateAssetAssert("Asset", "kEnableBadDuplicateAssetAssert", "Enable Bad Duplicate Asset Assert", false, NULL);

/**
  \brief Registers a table of contents file (loaded by SyncLoadAssetToc).
  \param filename  The file.
  \return          Its ID (for AddAssetTocFolder).
*/
// 0x828B3038
#line 12
unsigned int cAssetTocLoader::AddAssetTocFile(const char *filename)
{
    unsigned int assetTocID = mAssetToc.size();

    tAssetTocEntry entry;
    xcore::ConvertSlashes(filename, entry.mFilename);
    entry.mLoaded = false;

    mAssetToc.push_back(entry);

    return assetTocID;
}

/**
  \brief Loads every registered table of contents not loaded yet and adds the assets it lists to the asset
         manager (an asset listed again keeps its info; one listed with other sizes is reported).
*/
// 0x82898AA8
#line 25
void cAssetTocLoader::SyncLoadAssetToc()
{
    for (tAssetTocVector::iterator it = mAssetToc.begin(); it != mAssetToc.end(); ++it)
    {


        if (!it->mLoaded)
        {
            rw::core::filesys::AsyncOp asyncop;
            asyncop.Open(it->mFilename, 0, NULL, NULL, 0);

            rw::core::filesys::Handle *handle = asyncop.GetResultHandle();
            if (handle != NULL)
            {

                unsigned __int64 size = rw::core::filesys::GetSize(handle);


                if (size < (unsigned int)(-1))
                {



                    void *data = new (kMemCategory_Asset, "ASSET_toc", EA::Allocator::MEM_TEMP) char[(unsigned int)size];

                    asyncop.Read(handle, data, 0, size, NULL, NULL, 0);
                    asyncop.Wait();

                    assman::tAssetMapHeader *header = static_cast<assman::tAssetMapHeader *>(data);
                    assman::tAssetMapEntry *entries = reinterpret_cast<assman::tAssetMapEntry *>(header + 1);
                    bool badDuplicate = false;

                    // A header, then one entry per asset; names are offsets into the name table.




                    header->m_Names.Ptr = static_cast<char *>(data) + header->m_Names.Offset;
                    for (unsigned int i = 0; i < header->m_uiNumAssets; ++i)
                    {
                        assman::tAssetMapEntry &entry = entries[i];
                        entry.m_Name.Ptr = header->m_Names.Ptr + entry.m_Name.Offset;

                        assman::cAssetInfo info(assman::cAssetType(entry.m_Type), entry.m_ResourceDescriptor);

                        const assman::cAssetInfo *oldInfo = mAssetManager->GetAssetInfo(entry.m_Id);
                        if (oldInfo != NULL)
                        {
                            for (unsigned int j = 0; j < rw::ResourceDescriptor::GetNumberOfBaseResourceTypes(); ++j)
                            {
                                unsigned int oldSize = oldInfo->AssetResourceDescriptor().GetBaseResourceDescriptor(j).GetSize();
                                unsigned int newSize = entry.m_ResourceDescriptor.GetBaseResourceDescriptor(j).GetSize();
                                if (oldSize != newSize)
                                {
                                    XCORE_SPAM("Duplicate asset, invalid size '%s', %d, %d\n", entry.m_Name.Ptr, oldSize, newSize);
                                    badDuplicate = true;
                                    break;
                                }
                            }
                        }


                        mAssetManager->AddAssetInfo(entry.m_Id, info);
                    }


                    if (kEnableBadDuplicateAssetAssert)
                    {
                        XCORE_ASSERT_MSG(!badDuplicate, "Bad duplicate asset data.\n");
                    }

                    it->mLoaded = true;  // a table is loaded once


                    delete[] static_cast<char *>(data);
                }

                asyncop.Close(handle, NULL, NULL, 0);
                asyncop.Wait();
            }
        }
    }
}

/**
  \brief Adds a folder to a table of contents file.
  \param assetTocID  The file (AddAssetTocFile's result).
  \param folder      The folder.
*/
// 0x828A8B78
#line 109
void cAssetTocLoader::AddAssetTocFolder(unsigned int assetTocID, const char *folder)
{
    XCORE_ASSERT(assetTocID < mAssetToc.size());
    tAssetTocEntry &entry = mAssetToc[assetTocID];

    tAssetTocFolderEntry folderEntry;
    strcpy(folderEntry.mFolder, folder);

    entry.mFolders.push_back(folderEntry);
}
