// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's memory category constants: one xcore::MemCategoryID per eMemCategoryIndex entry.
///
/// Recreated: the PDB's scaffold_lib module lists this file, the generator never wrote it. The
/// binary keeps the 47 non-zero constants as one block of .data (0x8449F43C..0x8449F4F4) in index
/// order; kMemCategory_Default (index 0) is zero and sits in .bss (0x845F0C64).

#include "memcategories.h"

/// The default category (index 0).
const xcore::MemCategoryID kMemCategory_Default(_kCategoryIndex_Default);

/// The named categories, in index order. Each holds its index in eMemCategoryIndex, which is also
/// its record in MemCategoryMap's category setup table.
const xcore::MemCategoryID kMemCategory_AI(_kCategoryIndex_AI);
const xcore::MemCategoryID kMemCategory_Anim(_kCategoryIndex_Anim);
const xcore::MemCategoryID kMemCategory_Asset(_kCategoryIndex_Asset);
const xcore::MemCategoryID kMemCategory_AssMan(_kCategoryIndex_AssMan);
const xcore::MemCategoryID kMemCategory_Attrib(_kCategoryIndex_Attrib);
const xcore::MemCategoryID kMemCategory_Audio(_kCategoryIndex_Audio);
const xcore::MemCategoryID kMemCategory_BE(_kCategoryIndex_BE);
const xcore::MemCategoryID kMemCategory_BigFile(_kCategoryIndex_BigFile);
const xcore::MemCategoryID kMemCategory_CAC(_kCategoryIndex_CAC);
const xcore::MemCategoryID kMemCategory_Camera(_kCategoryIndex_Camera);
const xcore::MemCategoryID kMemCategory_Challenge(_kCategoryIndex_Challenge);
const xcore::MemCategoryID kMemCategory_CharMarquee(_kCategoryIndex_CharMarquee);
const xcore::MemCategoryID kMemCategory_CharLW(_kCategoryIndex_CharLW);
const xcore::MemCategoryID kMemCategory_CharVehicle(_kCategoryIndex_CharVehicle);
const xcore::MemCategoryID kMemCategory_CharCAC(_kCategoryIndex_CharCAC);
const xcore::MemCategoryID kMemCategory_CharUnknown(_kCategoryIndex_CharUnknown);
const xcore::MemCategoryID kMemCategory_DataMan(_kCategoryIndex_DataMan);
const xcore::MemCategoryID kMemCategory_Debug(_kCategoryIndex_Debug);
const xcore::MemCategoryID kMemCategory_EASTL(_kCategoryIndex_EASTL);
const xcore::MemCategoryID kMemCategory_FE(_kCategoryIndex_FE);
const xcore::MemCategoryID kMemCategory_GameTalk(_kCategoryIndex_GameTalk);
const xcore::MemCategoryID kMemCategory_GTexPack(_kCategoryIndex_GTexPack);
const xcore::MemCategoryID kMemCategory_ICE(_kCategoryIndex_ICE);
const xcore::MemCategoryID kMemCategory_JobManager(_kCategoryIndex_JobManager);
const xcore::MemCategoryID kMemCategory_Juice(_kCategoryIndex_Juice);
const xcore::MemCategoryID kMemCategory_LivingWorld(_kCategoryIndex_LivingWorld);
const xcore::MemCategoryID kMemCategory_Localizer(_kCategoryIndex_Localizer);
const xcore::MemCategoryID kMemCategory_Lua(_kCategoryIndex_Lua);
const xcore::MemCategoryID kMemCategory_Memcard(_kCategoryIndex_Memcard);
const xcore::MemCategoryID kMemCategory_MoviePlayer(_kCategoryIndex_MoviePlayer);
const xcore::MemCategoryID kMemCategory_NonLocal(_kCategoryIndex_NonLocal);
const xcore::MemCategoryID kMemCategory_Online(_kCategoryIndex_Online);
const xcore::MemCategoryID kMemCategory_Particles(_kCategoryIndex_Particles);
const xcore::MemCategoryID kMemCategory_Physics(_kCategoryIndex_Physics);
const xcore::MemCategoryID kMemCategory_PostFX(_kCategoryIndex_PostFX);
const xcore::MemCategoryID kMemCategory_RecEffects(_kCategoryIndex_RecEffects);
const xcore::MemCategoryID kMemCategory_Render(_kCategoryIndex_Render);
const xcore::MemCategoryID kMemCategory_Recipe(_kCategoryIndex_Recipe);
const xcore::MemCategoryID kMemCategory_Scene(_kCategoryIndex_Scene);
const xcore::MemCategoryID kMemCategory_Scope(_kCategoryIndex_Scope);
const xcore::MemCategoryID kMemCategory_Shadow(_kCategoryIndex_Shadow);
const xcore::MemCategoryID kMemCategory_Sim(_kCategoryIndex_Sim);
const xcore::MemCategoryID kMemCategory_Singleton(_kCategoryIndex_Singleton);
const xcore::MemCategoryID kMemCategory_SmallBlock(_kCategoryIndex_SmallBlock);
const xcore::MemCategoryID kMemCategory_StateGraph(_kCategoryIndex_StateGraph);
const xcore::MemCategoryID kMemCategory_System(_kCategoryIndex_System);
const xcore::MemCategoryID kMemCategory_WorldStream(_kCategoryIndex_WorldStream);
