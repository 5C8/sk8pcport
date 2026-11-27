// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The heap and memory category setup of the game's xcore allocator: MemCategoryMap's heap and
/// category setup tables (included once, by scaffoldxallocator.cpp, after MemCategoryMap; xcore
/// reads them through xcore::GetNextHeapSetup and xcore::GetNextCategorySetup).

#ifndef SCAFFOLD_CORE_MEMORY_MEMCATEGORIESSETUP_H
#define SCAFFOLD_CORE_MEMORY_MEMCATEGORIESSETUP_H

#if defined _MSC_VER
    #pragma once
#endif

/// The heaps, in eHeapIDs order: name, xcore heap ID, heap type and size in bytes (0xFFFFFFFF for
/// the main graphics heap: no fixed size).
xcore::tHeapSetup MemCategoryMap::memHeapSetups[kHeapIndex_Num] = {
    { "MainGFX",   kHeapIndex_MainGFX,   xcore::kHeapType_Physical,        0xFFFFFFFFu },
    { "WorldGFX",  kHeapIndex_WorldGFX,  xcore::kHeapType_Physical,        0x7800000u },
    { "CharGFX",   kHeapIndex_CharGFX,   xcore::kHeapType_Physical,        0x2600000u },
#if defined(SK8_PC)
    // PC: 206 MB instead of 142. The port's own containers (RHI / renderer maps and vectors, ~39 MB in the
    // "Default" category) come out of this heap too; with the console size BAM free skate kept ~1 MB free and
    // uncapped runs at 400+ fps died in StompAllocatorLite::MallocAligned (NULL block) after 50-95 s
    // (docs/perf_profile.md, round 5).
    { "MainHeap",  kHeapIndex_MainHeap,  xcore::kHeapType_StompDetectLite, 0xCE00000u SK8_MOD_offboard(+ 0x1800000u) },  // MOD(offboard) HC5: +24 MB (mods/offboard/README.md, Memory)
#else
    { "MainHeap",  kHeapIndex_MainHeap,  xcore::kHeapType_StompDetectLite, 0x8E00000u SK8_MOD_offboard(+ 0x1800000u) },  // MOD(offboard) HC5: +24 MB (mods/offboard/README.md, Memory)
#endif
#if defined(SK8_PC)
    // PC: 48 MB instead of 32. The PS3 disc's sound banks (EA Layer 3) are larger than the Xbox ones (EA-XMA): with
    // PS3-derived data the console-sized heap ran out at the career game load (Treatments.abk, docs/ps3_source.md).
    { "AudioHeap", kHeapIndex_AudioHeap, xcore::kHeapType_StompDetectLite, 0x3000000u },
#else
    { "AudioHeap", kHeapIndex_AudioHeap, xcore::kHeapType_StompDetectLite, 0x2000000u },
#endif
    { "DebugHeap", kHeapIndex_DebugHeap, xcore::kHeapType_StompDetectLite, 0xC00000u }
};

/// The memory categories, in eMemCategoryIndex order: name, budget in bytes (0: none), the heap of
/// each memory type (xcore::kMemType_Heap, then xcore::kMemType_Physical), and the mask and bits
/// applied to the allocation flags of its blocks (CharLW and CharVehicle clear MEM_PERM).
xcore::tCategorySetup MemCategoryMap::memCategorySetups[_kCategoryIndex_Num] = {
    { "Default",     0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "AI",          0x100000u,  { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Anim",        0x1980000u SK8_MOD_offboard(+ 0xD00000u), { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },  // MOD(offboard) HC5: +13 MB (SkaterOffBoardDB)
    { "Asset",       0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "AssMan",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Attrib",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
#if defined(SK8_PC)
    { "Audio",       0x3000000u, { kHeapIndex_AudioHeap, kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
#else
    { "Audio",       0x2000000u, { kHeapIndex_AudioHeap, kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
#endif
    { "BE",          0x100000u,  { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "BigFile",     0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "CAC",         0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Camera",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Challenge",   0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "CharMarquee", 0,          { kHeapIndex_MainHeap,  kHeapIndex_CharGFX  }, 0xFFFFFFFFu, 0 },
    { "CharLW",      0,          { kHeapIndex_MainHeap,  kHeapIndex_WorldGFX }, 0xFFFFFFFEu, 0 },
    { "CharVehicle", 0,          { kHeapIndex_MainHeap,  kHeapIndex_WorldGFX }, 0xFFFFFFFEu, 0 },
    { "CharCAC",     0,          { kHeapIndex_MainHeap,  kHeapIndex_CharGFX  }, 0xFFFFFFFFu, 0 },
    { "CharUnknown", 0,          { kHeapIndex_MainHeap,  kHeapIndex_CharGFX  }, 0xFFFFFFFFu, 0 },
    { "DataMan",     0x1A00000u, { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Debug",       0xA00000u,  { kHeapIndex_DebugHeap, kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0x400u },
    { "EASTL",       0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "FE",          0xA00000u,  { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "GameTalk",    0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "GTexPack",    0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "ICE",         0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "JobManager",  0x80000u,   { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Juice",       0x800u,     { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "LivingWorld", 0x400000u,  { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Localizer",   0x33333u,   { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Lua",         0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Memcard",     0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "MoviePlayer", 0xC00000u,  { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "NonLocal",    0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Online",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Particles",   0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Physics",     0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "PostFX",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "RecEffects",  0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Render",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Recipe",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Scene",       0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Scope",       0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Shadow",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Sim",         0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "Singleton",   0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0x400u },
    { "SmallBlock",  0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "StateGraph",  0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "System",      0,          { kHeapIndex_MainHeap,  kHeapIndex_MainGFX  }, 0xFFFFFFFFu, 0 },
    { "WorldStream", 0x6400000u, { kHeapIndex_MainHeap,  kHeapIndex_WorldGFX }, 0xFFFFFFFFu, 0 }
};

#endif // SCAFFOLD_CORE_MEMORY_MEMCATEGORIESSETUP_H
