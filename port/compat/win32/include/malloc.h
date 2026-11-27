// <malloc.h> on POSIX hosts: glibc's plus the MSVC names (_alloca, _aligned_malloc ...: sk8win32_crt.h)
#pragma once
#include_next <malloc.h>
#include <sk8win32_crt.h>
