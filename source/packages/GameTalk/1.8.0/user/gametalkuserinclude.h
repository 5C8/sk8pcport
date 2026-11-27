// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The game's GameTalk configuration: the memory, memory-copy and assert hooks the GameTalk 1.8.0
/// library uses (gametalk.h includes this header).
///
/// Recreated: the PDB module file lists name this header (every game module that includes
/// gametalk.h), but the tree had no copy and GameTalk shipped without debug info. Its contents are
/// what the library's code shows: EA::GameTalk::Alloc/Free (0x830F5778, 0x830F5790) tail-call the
/// game's Sk8::UserGameTalkAlloc/UserGameTalkFree (sk8\code\main\skater_attribsys.cpp), GameTalk
/// copies and clears memory with rw::core::stdc::MemCopy/MemFill8 and EasyTCP asserts through
/// xcore::FmtAssertMessage/FailAssert. The USER_GAMETALK_* macro names are GameTalk 4.5.4's
/// (GameTalkBase.h), UNPROVEN for 1.8.0.
///
/// Skate 2's copy (GameTalk 2.5.8) included xcore/xcore.h; this one cannot have: xcore.h reaches
/// <new> (through EASTL), whose <exception> header data ("bad allocation") every including unit
/// emits, and Nicotine's NFSLiveLink.obj, which includes gametalk.h, has none. (The "bad
/// allocation" at 0x822A5244 / pointer 0x8447F598 is NFSMixMap.obj's, from its <new.h>: PDB section
/// contributions 0x822A51E0+1360 and 0x8447F598+16.)

#ifndef GAMETALK_USER_GAMETALKUSERINCLUDE_H
#define GAMETALK_USER_GAMETALKUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

// The game's GameTalk allocator (sk8\code\main\skater_attribsys.cpp).
void *UserGameTalkAlloc(unsigned int size, const char *debug_name);
void UserGameTalkFree(void *ptr);

} // namespace Sk8

/// Allocates bytes for GameTalk object name (EA::GameTalk::Alloc, after its zero-size check).
#define USER_GAMETALK_ALLOC(bytes, name) Sk8::UserGameTalkAlloc((bytes), (name))

/// Frees memory from USER_GAMETALK_ALLOC (EA::GameTalk::Free, after its NULL check).
#define USER_GAMETALK_FREE(ptr) Sk8::UserGameTalkFree(ptr)

/// Copies count bytes from src to dst.
#define USER_GAMETALK_MEMCPY(dst, src, count) rw::core::stdc::MemCopy((dst), (src), (count))

/// Sets count bytes at dst to value.
#define USER_GAMETALK_MEMSET(dst, value, count) rw::core::stdc::MemFill8((dst), (unsigned char)(value), (count))

/// Asserts cond with message msg (xcore's assert: FmtAssertMessage, FailAssert, DebugBreak).
#define USER_GAMETALK_ASSERT(cond, msg) XCORE_ASSERT_MSG(cond, msg)

#endif // GAMETALK_USER_GAMETALKUSERINCLUDE_H
