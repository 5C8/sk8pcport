// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's file hooks for the Lua library: script names resolved to paths under data\, script
/// files loaded whole into buffers from the Lua memory category, and those buffers freed.
///
/// GameLuaLoadFile's XCORE_SPAM passes __LINE__ (28 in the binary): a #line directive puts the
/// function on its lines of the original file.

#include "lualoadfile.h"

#include "scaffold/core/memory/memcategories.h"   // eMemCategoryIndex
#include "rw/core/stdc/string.h"
#include "singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

/**
  \brief The full path of a Lua script: the name with '/' turned into '\', under data\ unless it
         is there already.
  \param filename    The script name.
  \param szFullPath  Receives the path.
*/
// 0x83733B60
void GameLuaGetFullPath(const char *filename, char *szFullPath)
{
    char convertBuffer[256];
    xcore::ConvertSlashes(filename, convertBuffer);

    szFullPath[0] = '\0';
    if (rw::core::stdc::StringnCompare(convertBuffer, "data\\", rw::core::stdc::StringLength("data\\")) != 0)
    {
        rw::core::stdc::StringCopy(szFullPath, "data\\");
    }
    rw::core::stdc::StringCat(szFullPath, convertBuffer);
}

/**
  \brief Loads a whole Lua script file into a buffer from the Lua memory category.
  \param filename  The file to load.
  \param filesize  Receives the size of the file.
  \return          The buffer (free it with GameLuaDeleteFileBuffer), or NULL when the load failed.
*/
// 0x8373FF80
char *GameLuaLoadFile(char *filename, unsigned int *filesize)
#line 22
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *buffer = static_cast<char *>(fileLoader.SyncLoad(filename, filesize, 0, 16, &xallocator.GetCoreAllocator(kMemCategory_Lua)));
    if (buffer == NULL)
    {
        XCORE_SPAM("Lua Load of %s failed!\n", filename);
    }
    return buffer;
}

/**
  \brief Frees a buffer returned by GameLuaLoadFile.
*/
// 0x83733BE0
void GameLuaDeleteFileBuffer(char *buffer)
{
    delete buffer;
}
