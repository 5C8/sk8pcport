// <tchar.h> on POSIX hosts: the MSVC CRT names (sk8win32_crt.h, docs/linux_port.md)
#pragma once
#include <sk8win32_crt.h>
#define _T(x) x
#define _TEXT(x) x
typedef char _TCHAR;
#define _tcslen strlen
#define _tcscpy strcpy
#define _tcsncpy strncpy
#define _tcscat strcat
#define _tcscmp strcmp
#define _tcsicmp _stricmp
#define _tcsnicmp _strnicmp
#define _tcschr strchr
#define _tcsrchr strrchr
#define _tcsstr strstr
#define _stprintf sprintf
#define _sntprintf _snprintf
#define _vsntprintf _vsnprintf
#define _tfopen fopen
#define _ttoi atoi
#define _tmain main
