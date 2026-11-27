// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's memory categories: their indices, the xcore::MemCategoryID constants for them, and
/// the operator new overloads that allocate from a category (defined in scaffoldxallocator.cpp).

#ifndef SCAFFOLD_CORE_MEMORY_MEMCATEGORIES_H
#define SCAFFOLD_CORE_MEMORY_MEMCATEGORIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/xcore.h"

/// The index of each game memory category: its xcore category index, and its record in
/// MemCategoryMap's category setup table (scaffoldxallocator.cpp).
enum eMemCategoryIndex
{
    _kCategoryIndex_Default = 0,
    _kCategoryIndex_AI = 1,
    _kCategoryIndex_Anim = 2,
    _kCategoryIndex_Asset = 3,
    _kCategoryIndex_AssMan = 4,
    _kCategoryIndex_Attrib = 5,
    _kCategoryIndex_Audio = 6,
    _kCategoryIndex_BE = 7,
    _kCategoryIndex_BigFile = 8,
    _kCategoryIndex_CAC = 9,
    _kCategoryIndex_Camera = 10,
    _kCategoryIndex_Challenge = 11,
    _kCategoryIndex_CharMarquee = 12,
    _kCategoryIndex_CharLW = 13,
    _kCategoryIndex_CharVehicle = 14,
    _kCategoryIndex_CharCAC = 15,
    _kCategoryIndex_CharUnknown = 16,
    _kCategoryIndex_DataMan = 17,
    _kCategoryIndex_Debug = 18,
    _kCategoryIndex_EASTL = 19,
    _kCategoryIndex_FE = 20,
    _kCategoryIndex_GameTalk = 21,
    _kCategoryIndex_GTexPack = 22,
    _kCategoryIndex_ICE = 23,
    _kCategoryIndex_JobManager = 24,
    _kCategoryIndex_Juice = 25,
    _kCategoryIndex_LivingWorld = 26,
    _kCategoryIndex_Localizer = 27,
    _kCategoryIndex_Lua = 28,
    _kCategoryIndex_Memcard = 29,
    _kCategoryIndex_MoviePlayer = 30,
    _kCategoryIndex_NonLocal = 31,
    _kCategoryIndex_Online = 32,
    _kCategoryIndex_Particles = 33,
    _kCategoryIndex_Physics = 34,
    _kCategoryIndex_PostFX = 35,
    _kCategoryIndex_RecEffects = 36,
    _kCategoryIndex_Render = 37,
    _kCategoryIndex_Recipe = 38,
    _kCategoryIndex_Scene = 39,
    _kCategoryIndex_Scope = 40,
    _kCategoryIndex_Shadow = 41,
    _kCategoryIndex_Sim = 42,
    _kCategoryIndex_Singleton = 43,
    _kCategoryIndex_SmallBlock = 44,
    _kCategoryIndex_StateGraph = 45,
    _kCategoryIndex_System = 46,
    _kCategoryIndex_WorldStream = 47,
    _kCategoryIndex_Num = 48,
};

/// The index of each record in MemCategoryMap's category setup table (the same order as
/// eMemCategoryIndex).
enum eMemCategorySetupIndex
{
    kCategorySetupIndex_Default = 0,
    kCategorySetupIndex_AI = 1,
    kCategorySetupIndex_Anim = 2,
    kCategorySetupIndex_Asset = 3,
    kCategorySetupIndex_AssMan = 4,
    kCategorySetupIndex_Attrib = 5,
    kCategorySetupIndex_Audio = 6,
    kCategorySetupIndex_BE = 7,
    kCategorySetupIndex_BigFile = 8,
    kCategorySetupIndex_CAC = 9,
    kCategorySetupIndex_Camera = 10,
    kCategorySetupIndex_Challenge = 11,
    kCategorySetupIndex_CharMarquee = 12,
    kCategorySetupIndex_CharLW = 13,
    kCategorySetupIndex_CharVehicle = 14,
    kCategorySetupIndex_CharCAC = 15,
    kCategorySetupIndex_CharUnknown = 16,
    kCategorySetupIndex_DataMan = 17,
    kCategorySetupIndex_Debug = 18,
    kCategorySetupIndex_EASTL = 19,
    kCategorySetupIndex_FE = 20,
    kCategorySetupIndex_GameTalk = 21,
    kCategorySetupIndex_GTexPack = 22,
    kCategorySetupIndex_ICE = 23,
    kCategorySetupIndex_JobManager = 24,
    kCategorySetupIndex_Juice = 25,
    kCategorySetupIndex_LivingWorld = 26,
    kCategorySetupIndex_Localizer = 27,
    kCategorySetupIndex_Lua = 28,
    kCategorySetupIndex_Memcard = 29,
    kCategorySetupIndex_MoviePlayer = 30,
    kCategorySetupIndex_NonLocal = 31,
    kCategorySetupIndex_Online = 32,
    kCategorySetupIndex_Particles = 33,
    kCategorySetupIndex_Physics = 34,
    kCategorySetupIndex_PostFX = 35,
    kCategorySetupIndex_RecEffects = 36,
    kCategorySetupIndex_Render = 37,
    kCategorySetupIndex_Recipe = 38,
    kCategorySetupIndex_Scene = 39,
    kCategorySetupIndex_Scope = 40,
    kCategorySetupIndex_Shadow = 41,
    kCategorySetupIndex_Sim = 42,
    kCategorySetupIndex_Singleton = 43,
    kCategorySetupIndex_SmallBlock = 44,
    kCategorySetupIndex_StateGraph = 45,
    kCategorySetupIndex_System = 46,
    kCategorySetupIndex_WorldStream = 47,
    kCategorySetupIndex_Num = 48,
};

/// The game's heaps: the index of each heap's record in MemCategoryMap's heap setup table, which
/// is also its xcore heap ID.
enum eHeapIDs
{
    kHeapIndex_MainGFX = 0,
    kHeapIndex_WorldGFX = 1,
    kHeapIndex_CharGFX = 2,
    kHeapIndex_MainHeap = 3,
    kHeapIndex_AudioHeap = 4,
    kHeapIndex_DebugHeap = 5,
    kHeapIndex_Num = 6,
};

// The game's memory categories (one per setup record in MemCategoryMap::memCategorySetups),
// defined in memcategories.cpp.
extern const xcore::MemCategoryID kMemCategory_AI;
extern const xcore::MemCategoryID kMemCategory_Anim;
extern const xcore::MemCategoryID kMemCategory_AssMan;
extern const xcore::MemCategoryID kMemCategory_Asset;
extern const xcore::MemCategoryID kMemCategory_Attrib;
extern const xcore::MemCategoryID kMemCategory_Audio;
extern const xcore::MemCategoryID kMemCategory_BE;
extern const xcore::MemCategoryID kMemCategory_BigFile;
extern const xcore::MemCategoryID kMemCategory_CAC;
extern const xcore::MemCategoryID kMemCategory_Camera;
extern const xcore::MemCategoryID kMemCategory_Challenge;
extern const xcore::MemCategoryID kMemCategory_CharCAC;
extern const xcore::MemCategoryID kMemCategory_CharLW;
extern const xcore::MemCategoryID kMemCategory_CharMarquee;
extern const xcore::MemCategoryID kMemCategory_CharUnknown;
extern const xcore::MemCategoryID kMemCategory_CharVehicle;
extern const xcore::MemCategoryID kMemCategory_DataMan;
extern const xcore::MemCategoryID kMemCategory_Debug;
extern const xcore::MemCategoryID kMemCategory_Default;
extern const xcore::MemCategoryID kMemCategory_EASTL;
extern const xcore::MemCategoryID kMemCategory_FE;
extern const xcore::MemCategoryID kMemCategory_GTexPack;
extern const xcore::MemCategoryID kMemCategory_GameTalk;
extern const xcore::MemCategoryID kMemCategory_ICE;
extern const xcore::MemCategoryID kMemCategory_JobManager;
extern const xcore::MemCategoryID kMemCategory_Juice;
extern const xcore::MemCategoryID kMemCategory_LivingWorld;
extern const xcore::MemCategoryID kMemCategory_Localizer;
extern const xcore::MemCategoryID kMemCategory_Lua;
extern const xcore::MemCategoryID kMemCategory_Memcard;
extern const xcore::MemCategoryID kMemCategory_MoviePlayer;
extern const xcore::MemCategoryID kMemCategory_NonLocal;
extern const xcore::MemCategoryID kMemCategory_Online;
extern const xcore::MemCategoryID kMemCategory_Particles;
extern const xcore::MemCategoryID kMemCategory_Physics;
extern const xcore::MemCategoryID kMemCategory_PostFX;
extern const xcore::MemCategoryID kMemCategory_RecEffects;
extern const xcore::MemCategoryID kMemCategory_Recipe;
extern const xcore::MemCategoryID kMemCategory_Render;
extern const xcore::MemCategoryID kMemCategory_Scene;
extern const xcore::MemCategoryID kMemCategory_Scope;
extern const xcore::MemCategoryID kMemCategory_Shadow;
extern const xcore::MemCategoryID kMemCategory_Sim;
extern const xcore::MemCategoryID kMemCategory_Singleton;
extern const xcore::MemCategoryID kMemCategory_SmallBlock;
extern const xcore::MemCategoryID kMemCategory_StateGraph;
extern const xcore::MemCategoryID kMemCategory_System;
extern const xcore::MemCategoryID kMemCategory_WorldStream;

namespace xcore {

/// The setup record of heap heapId (scaffoldxallocator.cpp), NULL past the last heap.
tHeapSetup *GetHeapSetup(unsigned int heapId);

} // namespace xcore

// Allocation from a memory category (scaffoldxallocator.cpp): size bytes from the category's core
// allocator, with the debug name, allocation flags (EA::Allocator::MEM_PERM etc.) and alignment given.
void *operator new(size_t size, xcore::MemCategoryID catID, unsigned int flags);
void *operator new[](size_t size, xcore::MemCategoryID catID, unsigned int flags);
void *operator new(size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags);
void *operator new[](size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags);
void *operator new(size_t size, xcore::MemCategoryID catID, unsigned int flags, int alignment, int alignOffset);
void *operator new[](size_t size, xcore::MemCategoryID catID, unsigned int flags, int alignment, int alignOffset);
void *operator new(size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags, int alignment, int alignOffset);
void *operator new[](size_t size, xcore::MemCategoryID catID, const char *debug_name, unsigned int flags, int alignment, int alignOffset);

#endif // SCAFFOLD_CORE_MEMORY_MEMCATEGORIES_H
