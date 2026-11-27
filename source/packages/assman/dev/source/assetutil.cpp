// (c) Electronic Arts. All Rights Reserved.

/// \file
/// assman asset utilities: resource descriptors and resources for an asset memory type, arena asset info and file name to
/// asset id.

#include "assman/assetutil.h"

#include <string.h>
#include "assman/assetid.h"
#include "assman/assetinfo.h"
#include "assmanex/assettypes.h"
#include "rw/core/arena/arena.h"
#include "rw/core/filesys/async.h"
#include "rw/core/filesys/directory.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace assman {

/**
  \brief Describes the memory an asset needs: size and alignment in the resource kind of its memory type.
  \param memType    Where the asset lives (heap or physical memory).
  \param size       Bytes needed.
  \param alignment  Alignment needed.
  \return           A resource descriptor asking for nothing but that block (an unknown memory type breaks into the
                    debugger and asks for nothing).
*/
// 0x831FA3C8
rw::ResourceDescriptor GetResourceDescriptor(eAssetMemory memType, int size, int alignment)
{
    rw::ResourceDescriptor resourceDescriptor;

    switch (memType)
    {
    case kAssetMemory_Heap:
        resourceDescriptor.GetMemoryResourceDescriptor() = rw::MemoryResourceDescriptor(size, alignment);
        break;

    case kAssetMemory_Physical:
        // Physical memory is asked for as main memory too.
        resourceDescriptor.GetMemoryResourceDescriptor() = rw::MemoryResourceDescriptor(size, alignment);
        break;

    default:
        DebugBreak();
        break;
    }

    return resourceDescriptor;
}

/**
  \brief Wraps an asset's memory block in a resource of the resource kind of its memory type.
  \param object   The asset's memory.
  \param memType  Where the asset lives (heap or physical memory).
  \return         A resource holding only that block (an unknown memory type breaks into the debugger and gives an
                  empty resource).
*/
// 0x831F9460
rw::Resource GetResource(void *object, eAssetMemory memType)
{
    rw::Resource resource;

    switch (memType)
    {
    case kAssetMemory_Heap:
        resource.GetMemoryResource() = object;
        break;

    case kAssetMemory_Physical:
        // Physical memory is a main memory resource too, as in GetResourceDescriptor.
        resource.GetMemoryResource() = object;
        break;

    default:
        DebugBreak();
        break;
    }

    return resource;
}

/**
  \brief Makes the asset info of an arena file, reading the arena header at the start of the file (synchronously).
  \param filename   The arena file.
  \param assetInfo  Receives the info: asset type Arena and the memory the arena's body needs.
  \return           true on success; false when the file cannot be opened or its size does not fit in 32 bits.
*/
#line 52
// 0x831FADE0
bool SyncCreateArenaAssetInfo(const char *const filename, cAssetInfo &assetInfo)
{
    rw::core::arena::Arena header;
    rw::core::filesys::AsyncOp asyncOp;

    // Without a completion callback the open is done when Open returns.
    asyncOp.Open(filename, rw::core::filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
    rw::core::filesys::Handle *handle = asyncOp.GetResultHandle();
    if (handle == NULL)
    {
        XCORE_PRINT("Asset", "SyncCreateArenaAssetInfo(%s) failed.\n", filename);
        return false;
    }

    if (rw::core::filesys::GetSize(handle) >= 0xFFFFFFFFu)
    {
        asyncOp.Close(handle, NULL, NULL, 0);
        asyncOp.Wait();
        return false;
    }

    // The file starts with the Arena object itself; its resource descriptor is the memory the arena needs.
    asyncOp.Read(handle, &header, 0, sizeof(header), NULL, NULL, 0);
    asyncOp.Wait();
    asyncOp.Close(handle, NULL, NULL, 0);
    asyncOp.Wait();

    rw::ResourceDescriptor arenaResourceDescriptor = header.GetResourceDescriptor();
    assetInfo = cAssetInfo(kAssetType_Arena, arenaResourceDescriptor);
    return true;
}

/**
  \brief Turns an asset file name into its asset ID. The directory part of the path is ignored; a name of the form
         "0x<hex digits>[.ext]" is the ID itself, any other name is hashed (rw::RwHash64String of the whole name,
         extension included).
  \param filename  The file name, with or without a path.
  \return          The asset ID.
*/
#line 89
// 0x831F8608
cAssetID FilenameToAssetID(const char *filename)
{
    // Find the start of the name: just after the last '\' or '/' (or the whole string if there is none).
    const char *name = filename + strlen(filename);
    while (name > filename)
    {
        if (*name == '\\' || *name == '/')
        {
            ++name;
            break;
        }

        --name;
    }

    // "0x..." names spell the ID in hexadecimal, up to the end of the name or the extension's '.'.
    if (name[0] == '0' && (name[1] == 'x' || name[1] == 'X'))
    {
        unsigned __int64 assetID = 0;

        for (const char *digit = name + 2; *digit != '\0' && *digit != '.'; ++digit)
        {
            assetID <<= 4;

            if (*digit >= '0' && *digit <= '9')
            {
                assetID += *digit - '0';
            }
            else if (*digit >= 'a' && *digit <= 'f')
            {
                assetID += *digit - 'a' + 10;
            }
            else if (*digit >= 'A' && *digit <= 'F')
            {
                assetID += *digit - 'A' + 10;
            }
            else
            {
                // Not a hex digit: the digit adds nothing once the assert is ignored.
                XCORE_ASSERT(0);
            }
        }

        return cAssetID(assetID);
    }

    return cAssetID(name);
}

} // namespace assman
