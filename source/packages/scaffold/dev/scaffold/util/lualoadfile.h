// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's file hooks for Lua: loading a script file into a buffer, freeing it, and resolving a
/// script name to its full path (called by the Lua library's lauxlib.c and lbaselib.c).

#ifndef SCAFFOLD_UTIL_LUALOADFILE_H
#define SCAFFOLD_UTIL_LUALOADFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/memory.h"

// C linkage: the Lua library (C code) declares and calls these itself; the binary has their plain
// names (GameLuaGetFullPath, GameLuaLoadFile, GameLuaDeleteFileBuffer).
#ifdef __cplusplus
extern "C" {
#endif

void GameLuaGetFullPath(const char *filename, char *szFullPath);

char *GameLuaLoadFile(char *filename, unsigned int *filesize);

void GameLuaDeleteFileBuffer(char *ptr);

#ifdef __cplusplus
}
#endif

extern const xcore::MemCategoryID kMemCategory_Lua;

#endif // SCAFFOLD_UTIL_LUALOADFILE_H
