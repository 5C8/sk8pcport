// <crtdbg.h> on POSIX hosts: the MSVC CRT names (sk8win32_crt.h, docs/linux_port.md)
#pragma once
#include <sk8win32_crt.h>
#define _ASSERT(e) ((void)0)
#define _ASSERTE(e) ((void)0)
#define _RPT0(t, m) ((void)0)
#define _RPT1(t, m, a) ((void)0)
#define _RPT2(t, m, a, b) ((void)0)
#define _CrtCheckMemory() 1
#define _CrtSetDbgFlag(f) 0
#define _CrtDumpMemoryLeaks() 0
#define _CRT_WARN 0
#define _CRT_ERROR 1
#define _CRT_ASSERT 2
#define _NORMAL_BLOCK 1
#define _CRT_BLOCK 2
#define _CLIENT_BLOCK 4
#define _malloc_dbg(s, t, f, l) malloc(s)
#define _free_dbg(p, t) free(p)
#define _realloc_dbg(p, s, t, f, l) realloc(p, s)
#define _aligned_malloc_dbg(s, a, f, l) _aligned_malloc(s, a)
#define _aligned_realloc_dbg(p, s, a, f, l) _aligned_realloc(p, s, a)
#define _aligned_free_dbg(p) _aligned_free(p)
