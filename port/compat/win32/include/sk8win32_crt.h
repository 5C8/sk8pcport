// sk8win32_crt.h - the Microsoft C runtime names the game uses, on glibc (POSIX hosts). docs/linux_port.md.
// Force-included (port/xdk_shim/sk8_platform_prelude.h) into every game TU of the Linux build, as the MSVC CRT
// headers declare them on Windows. Wide-character functions work on 16-bit wchar_t (-fshort-wchar): glibc's
// wcs* functions take 32-bit characters, so every one the tree calls is renamed here to sk8w_* (src/crt.cpp).
#ifndef SK8_WIN32_CRT_H
#define SK8_WIN32_CRT_H

#if defined(_WIN32)
#error "sk8win32_crt.h is for POSIX hosts only"
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include <errno.h>
#include <wchar.h>
#include <wctype.h>
#include <alloca.h>
#include <float.h>
#include <limits.h>
#ifdef __cplusplus
// libstdc++.so's explicit instantiations of std::basic_string<wchar_t> are built for 32-bit wchar_t; with
// -fshort-wchar every TU must instantiate std::wstring itself (-1: no extern templates for basic_string only).
#include <bits/c++config.h>
#undef _GLIBCXX_EXTERN_TEMPLATE
#define _GLIBCXX_EXTERN_TEMPLATE -1
#include <cwchar>
#include <cstdio>   // its #undefs of the printf family must come before our macros
#include <cwctype>
#include <cstdlib>
#include <cstring>
#include <cmath>
#endif

#ifdef __cplusplus
#define SK8C_BEGIN extern "C" {
#define SK8C_END }
#else
#define SK8C_BEGIN
#define SK8C_END
#endif
#define SK8C_INLINE static __inline__ __attribute__((always_inline, unused))

typedef int errno_t;
SK8C_BEGIN
// The printf / scanf family with the MSVC length prefixes (%I64d, %I32x, %Iu): rewritten to C99 (ll / none / z)
// before glibc sees them (src/crt.cpp). Without it a %I64x takes 4 bytes and every later argument is off.
int sk8c_vsnprintf(char* b, size_t n, const char* f, va_list a);
int sk8c_snprintf(char* b, size_t n, const char* f, ...);
int sk8c_vsprintf(char* b, const char* f, va_list a);
int sk8c_sprintf(char* b, const char* f, ...);
int sk8c_vfprintf(FILE* fp, const char* f, va_list a);
int sk8c_fprintf(FILE* fp, const char* f, ...);
int sk8c_vprintf(const char* f, va_list a);
int sk8c_printf(const char* f, ...);
int sk8c_vsscanf(const char* s, const char* f, va_list a);
int sk8c_sscanf(const char* s, const char* f, ...);
SK8C_END
#ifndef _RSIZE_T_DEFINED
#define _RSIZE_T_DEFINED
typedef size_t rsize_t;
#endif
typedef long long __time64_t;
typedef long __time32_t;
typedef unsigned short wint16_t_sk8;
#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif

#define _MAX_PATH 260
// The MSVC FILE is `struct _iobuf`; code that names it gets glibc's.
#define _iobuf _IO_FILE
#ifndef EXTERN_C
#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif
#endif
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256

#ifndef _alloca
#define _alloca alloca
#endif
#ifndef __noop
#define __noop(...) ((void)0)
#endif
// Structured exception handling does not exist here. The tree's only __try blocks wrap RaiseException(0x406D1388)
// (naming a thread for the debugger), which the compat RaiseException handles by naming the thread and returning:
// the guarded block runs, the handler never does.
// (Not where C++ exceptions are on: libstdc++ spells try / catch as __try / __catch there.)
#if !defined(SK8W_IMPL) && !defined(__cpp_exceptions)
#undef __try
#define __try if (1)
#define __except(filter) else if (0)
#define __finally if (1)
#define __leave ((void)0)
#endif
#define _CRTIMP
#define _CRTAPI1
#define _CRTAPI2
#define __CRTDECL __cdecl
#define _CRT_ALIGN(x) __declspec(align(x))
#ifndef _countof
#define _countof(A) (sizeof(A) / sizeof((A)[0]))
#endif

SK8C_BEGIN

// ---- narrow strings ------------------------------------------------------------------------------
SK8C_INLINE int _stricmp(const char* a, const char* b) { return strcasecmp(a, b); }
SK8C_INLINE int _strnicmp(const char* a, const char* b, size_t n) { return strncasecmp(a, b, n); }
SK8C_INLINE int _stricoll(const char* a, const char* b) { return strcasecmp(a, b); }
SK8C_INLINE int _strcmpi(const char* a, const char* b) { return strcasecmp(a, b); }
SK8C_INLINE int stricmp(const char* a, const char* b) { return strcasecmp(a, b); }
SK8C_INLINE int strnicmp(const char* a, const char* b, size_t n) { return strncasecmp(a, b, n); }
SK8C_INLINE int strcmpi(const char* a, const char* b) { return strcasecmp(a, b); }
SK8C_INLINE int _memicmp(const void* a, const void* b, size_t n)
{
    const unsigned char* x = (const unsigned char*)a;
    const unsigned char* y = (const unsigned char*)b;
    for (size_t i = 0; i < n; ++i) {
        int d = tolower(x[i]) - tolower(y[i]);
        if (d)
            return d;
    }
    return 0;
}
SK8C_INLINE int memicmp(const void* a, const void* b, size_t n) { return _memicmp(a, b, n); }
SK8C_INLINE char* _strdup(const char* s) { return strdup(s); }
char* _strlwr(char* s);
char* _strupr(char* s);
char* strlwr(char* s);
char* strupr(char* s);
char* _strrev(char* s);
char* strrev(char* s);
char* _strset(char* s, int c);
char* _strnset(char* s, int c, size_t n);
char* _itoa(int value, char* buf, int radix);
char* itoa(int value, char* buf, int radix);
char* _ltoa(long value, char* buf, int radix);
char* ltoa(long value, char* buf, int radix);
char* _ultoa(unsigned long value, char* buf, int radix);
char* ultoa(unsigned long value, char* buf, int radix);
char* _i64toa(long long value, char* buf, int radix);
char* _ui64toa(unsigned long long value, char* buf, int radix);
errno_t _itoa_s(int value, char* buf, size_t size, int radix);
SK8C_INLINE long long _atoi64(const char* s) { return atoll(s); }
SK8C_INLINE long long _strtoi64(const char* s, char** e, int b) { return strtoll(s, e, b); }
SK8C_INLINE unsigned long long _strtoui64(const char* s, char** e, int b) { return strtoull(s, e, b); }
SK8C_INLINE int _snprintf(char* b, size_t n, const char* f, ...)
    __attribute__((format(printf, 3, 4)));
SK8C_INLINE int _snprintf(char* b, size_t n, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vsnprintf(b, n, f, a);
    va_end(a);
    return (r >= 0 && (size_t)r >= n) ? -1 : r;   // MSVC: -1 when the text does not fit
}
SK8C_INLINE int _vsnprintf(char* b, size_t n, const char* f, va_list a)
{
    int r = sk8c_vsnprintf(b, n, f, a);
    return (r >= 0 && (size_t)r >= n) ? -1 : r;
}
SK8C_INLINE int _vscprintf(const char* f, va_list a)
{
    va_list c;
    va_copy(c, a);
    int r = sk8c_vsnprintf(0, 0, f, c);
    va_end(c);
    return r;
}
SK8C_INLINE int _scprintf(const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vsnprintf(0, 0, f, a);
    va_end(a);
    return r;
}
#define _vsprintf vsprintf
#define _sprintf sprintf
SK8C_INLINE errno_t strcpy_s(char* d, size_t n, const char* s)
{
    if (!d || !n) return EINVAL;
    size_t l = strlen(s);
    if (l >= n) { d[0] = 0; return ERANGE; }
    memcpy(d, s, l + 1);
    return 0;
}
SK8C_INLINE errno_t strncpy_s(char* d, size_t n, const char* s, size_t c)
{
    if (!d || !n) return EINVAL;
    size_t l = strnlen(s, c == _TRUNCATE ? n - 1 : c);
    if (l >= n) l = n - 1;
    memcpy(d, s, l);
    d[l] = 0;
    return 0;
}
SK8C_INLINE errno_t strcat_s(char* d, size_t n, const char* s)
{
    size_t l = strnlen(d, n);
    return l >= n ? EINVAL : strcpy_s(d + l, n - l, s);
}
SK8C_INLINE errno_t strncat_s(char* d, size_t n, const char* s, size_t c)
{
    size_t l = strnlen(d, n);
    return l >= n ? EINVAL : strncpy_s(d + l, n - l, s, c);
}
SK8C_INLINE int vsprintf_s(char* b, size_t n, const char* f, va_list a) { return sk8c_vsnprintf(b, n, f, a); }
SK8C_INLINE int sprintf_s(char* b, size_t n, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vsnprintf(b, n, f, a);
    va_end(a);
    return r;
}
SK8C_INLINE int _vsnprintf_s(char* b, size_t n, size_t c, const char* f, va_list a)
{
    (void)c;
    int r = sk8c_vsnprintf(b, n, f, a);
    return (r >= 0 && (size_t)r >= n) ? -1 : r;
}
SK8C_INLINE int _snprintf_s(char* b, size_t n, size_t c, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = _vsnprintf_s(b, n, c, f, a);
    va_end(a);
    return r;
}
SK8C_INLINE char* strtok_s(char* s, const char* d, char** ctx) { return strtok_r(s, d, ctx); }
SK8C_INLINE errno_t fopen_s(FILE** f, const char* n, const char* m)
{
    *f = fopen(n, m);
    return *f ? 0 : errno;
}
SK8C_INLINE errno_t _dupenv_s(char** buf, size_t* len, const char* name)
{
    const char* v = getenv(name);
    *buf = v ? strdup(v) : 0;
    if (len) *len = v ? strlen(v) + 1 : 0;
    return 0;
}
SK8C_INLINE errno_t memcpy_s(void* d, size_t n, const void* s, size_t c)
{
    if (c > n) return ERANGE;
    memcpy(d, s, c);
    return 0;
}
SK8C_INLINE errno_t memmove_s(void* d, size_t n, const void* s, size_t c)
{
    if (c > n) return ERANGE;
    memmove(d, s, c);
    return 0;
}
void _splitpath(const char* path, char* drive, char* dir, char* fname, char* ext);
void _makepath(char* path, const char* drive, const char* dir, const char* fname, const char* ext);
char* _fullpath(char* absPath, const char* relPath, size_t maxLength);

errno_t rand_s(unsigned int* value);

// ---- memory --------------------------------------------------------------------------------------
void* _aligned_malloc(size_t size, size_t alignment);
void* _aligned_realloc(void* p, size_t size, size_t alignment);
void _aligned_free(void* p);
size_t _aligned_msize(void* p, size_t alignment, size_t offset);
void* _aligned_offset_malloc(size_t size, size_t alignment, size_t offset);
size_t _msize(void* p);
#ifndef _malloca
#define _malloca(s) alloca(s)
#define _freea(p) ((void)0)
#endif

// ---- numbers -------------------------------------------------------------------------------------
SK8C_INLINE int _isnan(double x) { return __builtin_isnan(x); }
SK8C_INLINE int _finite(double x) { return __builtin_isfinite(x); }
SK8C_INLINE int _isnanf(float x) { return __builtin_isnan(x); }
SK8C_INLINE int _finitef(float x) { return __builtin_isfinite(x); }
SK8C_INLINE double _copysign(double a, double b) { return copysign(a, b); }
SK8C_INLINE double _hypot(double a, double b) { return hypot(a, b); }
SK8C_INLINE float _hypotf(float a, float b) { return hypotf(a, b); }
SK8C_INLINE double _logb(double a) { return logb(a); }
SK8C_INLINE double _chgsign(double a) { return -a; }
#define _FPCLASS_SNAN 0x0001
#define _FPCLASS_QNAN 0x0002
#define _FPCLASS_NINF 0x0004
#define _FPCLASS_NN 0x0008
#define _FPCLASS_ND 0x0010
#define _FPCLASS_NZ 0x0020
#define _FPCLASS_PZ 0x0040
#define _FPCLASS_PD 0x0080
#define _FPCLASS_PN 0x0100
#define _FPCLASS_PINF 0x0200
int _fpclass(double x);
unsigned int _controlfp(unsigned int newval, unsigned int mask);
unsigned int _control87(unsigned int newval, unsigned int mask);
errno_t _controlfp_s(unsigned int* current, unsigned int newval, unsigned int mask);
unsigned int _clearfp(void);
unsigned int _statusfp(void);
#define _MCW_EM 0x0008001f
#define _MCW_RC 0x00000300
#define _MCW_PC 0x00030000
#define _MCW_DN 0x03000000
#define _RC_NEAR 0x00000000
#define _RC_CHOP 0x00000300
#define _PC_24 0x00020000
#define _PC_53 0x00010000
#define _PC_64 0x00000000
#define _EM_INVALID 0x00000010
#define _EM_DENORMAL 0x00080000
#define _EM_ZERODIVIDE 0x00000008
#define _EM_OVERFLOW 0x00000004
#define _EM_UNDERFLOW 0x00000002
#define _EM_INEXACT 0x00000001
#define _DN_SAVE 0x00000000
#define _DN_FLUSH 0x01000000
// _rotl / _rotr / _lrotl / _lrotr, _byteswap_*, _BitScan*, __debugbreak: clang builtins with -fms-extensions.

// ---- time (the 64-bit MSVC time_t family) --------------------------------------------------------
__time64_t _time64(__time64_t* t);
struct tm* _localtime64(const __time64_t* t);
struct tm* _gmtime64(const __time64_t* t);
__time64_t _mktime64(struct tm* t);
__time64_t _mkgmtime64(struct tm* t);
double _difftime64(__time64_t a, __time64_t b);
errno_t _localtime64_s(struct tm* r, const __time64_t* t);
errno_t _gmtime64_s(struct tm* r, const __time64_t* t);
SK8C_INLINE errno_t localtime_s(struct tm* r, const time_t* t) { return localtime_r(t, r) ? 0 : EINVAL; }
SK8C_INLINE errno_t gmtime_s(struct tm* r, const time_t* t) { return gmtime_r(t, r) ? 0 : EINVAL; }
char* _strtime(char* buf);
char* _strdate(char* buf);
void _tzset(void);
#define _timezone timezone
#define _daylight daylight
#define _tzname tzname

// ---- files (io.h / direct.h / stat) --------------------------------------------------------------
int _access(const char* path, int mode);
int _mkdir(const char* path);
int _rmdir(const char* path);
int _chdir(const char* path);
char* _getcwd(char* buf, int size);
int _unlink(const char* path);
int _open(const char* path, int flags, ...);
int _sopen(const char* path, int flags, int share, ...);
int _read(int fd, void* buf, unsigned int n);
int _write(int fd, const void* buf, unsigned int n);
int _close(int fd);
long _lseek(int fd, long off, int whence);
long long _lseeki64(int fd, long long off, int whence);
long _tell(int fd);
long _filelength(int fd);
int _eof(int fd);
int _fileno(FILE* f);
FILE* _fdopen(int fd, const char* mode);
FILE* _fsopen(const char* path, const char* mode, int share);
int _fseeki64(FILE* f, long long off, int whence);
long long _ftelli64(FILE* f);
int _getpid(void);
FILE* _sk8_fopen(const char* path, const char* mode);
#define _SH_DENYNO 0x40
#define _SH_DENYRW 0x10
#define _SH_DENYWR 0x20
#define _SH_DENYRD 0x30
#define _O_RDONLY 0x0000
#define _O_WRONLY 0x0001
#define _O_RDWR 0x0002
#define _O_APPEND 0x0008
#define _O_CREAT 0x0100
#define _O_TRUNC 0x0200
#define _O_EXCL 0x0400
#define _O_TEXT 0x4000
#define _O_BINARY 0x8000
#define _O_SEQUENTIAL 0x0020
#define _O_RANDOM 0x0010
#ifndef O_BINARY
#define O_BINARY _O_BINARY
#endif
#ifndef O_TEXT
#define O_TEXT _O_TEXT
#endif
#define _S_IREAD 0x0100
#define _S_IWRITE 0x0080
#define _S_IFDIR 0x4000
#define _S_IFREG 0x8000
#define _S_IFMT 0xF000
// glibc spells st_atime / st_mtime / st_ctime as macros for its timespec members; the MSVC structures below use
// the plain names.
#include <sys/stat.h>
#undef st_atime
#undef st_mtime
#undef st_ctime
struct _stat32 {
    unsigned int st_dev;
    unsigned short st_ino;
    unsigned short st_mode;
    short st_nlink;
    short st_uid;
    short st_gid;
    unsigned int st_rdev;
    long st_size;
    __time32_t st_atime;
    __time32_t st_mtime;
    __time32_t st_ctime;
};
struct _stat64i32 {
    unsigned int st_dev;
    unsigned short st_ino;
    unsigned short st_mode;
    short st_nlink;
    short st_uid;
    short st_gid;
    unsigned int st_rdev;
    long st_size;
    __time64_t st_atime;
    __time64_t st_mtime;
    __time64_t st_ctime;
};
int _sk8_stat(const char* path, struct _stat64i32* st);
int _stat64i32(const char* path, struct _stat64i32* st) __asm__("_sk8_stat");
#define _stat _stat64i32
int _sk8_fstat(int fd, struct _stat64i32* st);
#define _fstat _sk8_fstat

// ---- threads / process ---------------------------------------------------------------------------
uintptr_t _beginthreadex(void* security, unsigned stack_size, unsigned(__stdcall* start)(void*), void* arg,
                         unsigned initflag, unsigned* thrdaddr);
void _endthreadex(unsigned retval);
uintptr_t _beginthread(void(__cdecl* start)(void*), unsigned stack_size, void* arg);
void _endthread(void);
#define _getch getchar
int _kbhit(void);
int* _errno(void);
void _invalid_parameter_noinfo(void);
SK8C_INLINE int _putenv(const char* s) { return putenv((char*)s); }
SK8C_INLINE errno_t _putenv_s(const char* n, const char* v) { return setenv(n, v, 1); }

// ---- wide strings on 16-bit wchar_t --------------------------------------------------------------
size_t sk8w_wcslen(const wchar_t* s);
size_t sk8w_wcsnlen(const wchar_t* s, size_t n);
wchar_t* sk8w_wcscpy(wchar_t* d, const wchar_t* s);
wchar_t* sk8w_wcsncpy(wchar_t* d, const wchar_t* s, size_t n);
wchar_t* sk8w_wcscat(wchar_t* d, const wchar_t* s);
wchar_t* sk8w_wcsncat(wchar_t* d, const wchar_t* s, size_t n);
int sk8w_wcscmp(const wchar_t* a, const wchar_t* b);
int sk8w_wcsncmp(const wchar_t* a, const wchar_t* b, size_t n);
int sk8w_wcsicmp(const wchar_t* a, const wchar_t* b);
int sk8w_wcsnicmp(const wchar_t* a, const wchar_t* b, size_t n);
int sk8w_wcscoll(const wchar_t* a, const wchar_t* b);
wchar_t* sk8w_wcschr(const wchar_t* s, wchar_t c);
wchar_t* sk8w_wcsrchr(const wchar_t* s, wchar_t c);
wchar_t* sk8w_wcsstr(const wchar_t* s, const wchar_t* f);
wchar_t* sk8w_wcspbrk(const wchar_t* s, const wchar_t* set);
size_t sk8w_wcsspn(const wchar_t* s, const wchar_t* set);
size_t sk8w_wcscspn(const wchar_t* s, const wchar_t* set);
wchar_t* sk8w_wcstok(wchar_t* s, const wchar_t* d, wchar_t** ctx);
wchar_t* sk8w_wcsdup(const wchar_t* s);
wchar_t* sk8w_wcslwr(wchar_t* s);
wchar_t* sk8w_wcsupr(wchar_t* s);
wchar_t* sk8w_wcsrev(wchar_t* s);
wchar_t* sk8w_wcsset(wchar_t* s, wchar_t c);
wchar_t* sk8w_wcsnset(wchar_t* s, wchar_t c, size_t n);
size_t sk8w_wcsncnt(const wchar_t* s, size_t n);
long sk8w_wcstol(const wchar_t* s, wchar_t** e, int b);
unsigned long sk8w_wcstoul(const wchar_t* s, wchar_t** e, int b);
double sk8w_wcstod(const wchar_t* s, wchar_t** e);
int sk8w_wtoi(const wchar_t* s);
long sk8w_wtol(const wchar_t* s);
double sk8w_wtof(const wchar_t* s);
wchar_t* sk8w_itow(int v, wchar_t* b, int radix);
wchar_t* sk8w_wmemcpy(wchar_t* d, const wchar_t* s, size_t n);
wchar_t* sk8w_wmemmove(wchar_t* d, const wchar_t* s, size_t n);
wchar_t* sk8w_wmemset(wchar_t* d, wchar_t c, size_t n);
int sk8w_wmemcmp(const wchar_t* a, const wchar_t* b, size_t n);
wchar_t* sk8w_wmemchr(const wchar_t* s, wchar_t c, size_t n);
int sk8w_vswprintf(wchar_t* b, size_t n, const wchar_t* f, va_list a);
int sk8w_swprintf(wchar_t* b, size_t n, const wchar_t* f, ...);
int sk8w_swprintf_nolen(wchar_t* b, const wchar_t* f, ...);
int sk8w_vswprintf_nolen(wchar_t* b, const wchar_t* f, va_list a);
int sk8w_vwprintf(const wchar_t* f, va_list a);
int sk8w_wprintf(const wchar_t* f, ...);
int sk8w_swscanf(const wchar_t* s, const wchar_t* f, ...);
int sk8w_fwprintf(FILE* fp, const wchar_t* f, ...);
FILE* sk8w_wfopen(const wchar_t* path, const wchar_t* mode);
size_t sk8w_wcstombs(char* d, const wchar_t* s, size_t n);
size_t sk8w_mbstowcs(wchar_t* d, const char* s, size_t n);
int sk8w_iswalpha(unsigned c);
int sk8w_iswdigit(unsigned c);
int sk8w_iswspace(unsigned c);
int sk8w_iswalnum(unsigned c);
int sk8w_iswupper(unsigned c);
int sk8w_iswlower(unsigned c);
int sk8w_iswpunct(unsigned c);
int sk8w_iswprint(unsigned c);
int sk8w_iswxdigit(unsigned c);
int sk8w_iswcntrl(unsigned c);
unsigned sk8w_towupper(unsigned c);
unsigned sk8w_towlower(unsigned c);

SK8C_END

#ifndef SK8W_IMPL   // the compat implementation itself calls glibc by its own names
// Paths of the CRT file functions go through the compat path mapping (Xbox devices, case, the file guard).
FILE* _sk8_fopen(const char* path, const char* mode);
int _sk8_remove(const char* path);
int _sk8_rename(const char* from, const char* to);
#define fopen _sk8_fopen
#define vsnprintf sk8c_vsnprintf
#define snprintf sk8c_snprintf
#define vsprintf sk8c_vsprintf
#define sprintf sk8c_sprintf
#define vfprintf sk8c_vfprintf
#define fprintf sk8c_fprintf
#define vprintf sk8c_vprintf
#define printf sk8c_printf
#define vsscanf sk8c_vsscanf
#define sscanf sk8c_sscanf
#define remove _sk8_remove
#define rename _sk8_rename
#define wcslen sk8w_wcslen
#define wcsnlen sk8w_wcsnlen
#define wcscpy sk8w_wcscpy
#define wcsncpy sk8w_wcsncpy
#define wcscat sk8w_wcscat
#define wcsncat sk8w_wcsncat
#define wcscmp sk8w_wcscmp
#define wcsncmp sk8w_wcsncmp
#define _wcsicmp sk8w_wcsicmp
#define wcsicmp sk8w_wcsicmp
#define _wcsnicmp sk8w_wcsnicmp
#define wcsnicmp sk8w_wcsnicmp
#define wcscoll sk8w_wcscoll
#define _wcsicoll sk8w_wcsicmp
#define _wcsncoll sk8w_wcsncmp
#define _wcsnicoll sk8w_wcsnicmp
#define wcschr sk8w_wcschr
#define wcsrchr sk8w_wcsrchr
#define wcsstr sk8w_wcsstr
#define wcspbrk sk8w_wcspbrk
#define wcsspn sk8w_wcsspn
#define wcscspn sk8w_wcscspn
#define wcstok sk8w_wcstok
#define wcsdup sk8w_wcsdup
#define _wcsdup sk8w_wcsdup
#define _wcslwr sk8w_wcslwr
#define _wcsupr sk8w_wcsupr
#define _wcsrev sk8w_wcsrev
#define _wcsset sk8w_wcsset
#define _wcsnset sk8w_wcsnset
#define _wcsncnt sk8w_wcsncnt
#define wcstol sk8w_wcstol
#define wcstoul sk8w_wcstoul
#define wcstod sk8w_wcstod
#define _wtoi sk8w_wtoi
#define _wtol sk8w_wtol
#define _wtof sk8w_wtof
#define _itow sk8w_itow
#define wmemcpy sk8w_wmemcpy
#define wmemmove sk8w_wmemmove
#define wmemset sk8w_wmemset
#define wmemcmp sk8w_wmemcmp
#define wmemchr sk8w_wmemchr
#define vswprintf sk8w_vswprintf
#define swprintf sk8w_swprintf
#define _snwprintf sk8w_swprintf
#define _vsnwprintf sk8w_vswprintf
#define _swprintf sk8w_swprintf_nolen
#define _vswprintf sk8w_vswprintf_nolen
#define wprintf sk8w_wprintf
#define vwprintf sk8w_vwprintf
#define fwprintf sk8w_fwprintf
#define swscanf sk8w_swscanf
#define _wfopen sk8w_wfopen
#define wcstombs sk8w_wcstombs
#define mbstowcs sk8w_mbstowcs
#define iswalpha sk8w_iswalpha
#define iswdigit sk8w_iswdigit
#define iswspace sk8w_iswspace
#define iswalnum sk8w_iswalnum
#define iswupper sk8w_iswupper
#define iswlower sk8w_iswlower
#define iswpunct sk8w_iswpunct
#define iswprint sk8w_iswprint
#define iswxdigit sk8w_iswxdigit
#define iswcntrl sk8w_iswcntrl
#define towupper sk8w_towupper
#define towlower sk8w_towlower

#ifdef __cplusplus
// libstdc++ headers included after this one name them as std::wcslen ... (macro-renamed to std::sk8w_*).
namespace std {
using ::sk8w_fwprintf;
using ::sk8w_iswalnum;
using ::sk8w_iswalpha;
using ::sk8w_iswcntrl;
using ::sk8w_iswdigit;
using ::sk8w_iswlower;
using ::sk8w_iswprint;
using ::sk8w_iswpunct;
using ::sk8w_iswspace;
using ::sk8w_iswupper;
using ::sk8w_iswxdigit;
using ::sk8w_itow;
using ::sk8w_mbstowcs;
using ::sk8w_swprintf;
using ::sk8w_swprintf_nolen;
using ::sk8w_swscanf;
using ::sk8w_towlower;
using ::sk8w_towupper;
using ::sk8w_vswprintf;
using ::sk8w_vswprintf_nolen;
using ::sk8w_vwprintf;
using ::sk8w_wcscat;
using ::sk8w_wcschr;
using ::sk8w_wcscmp;
using ::sk8w_wcscoll;
using ::sk8w_wcscpy;
using ::sk8w_wcscspn;
using ::sk8w_wcsdup;
using ::sk8w_wcsicmp;
using ::sk8w_wcslen;
using ::sk8w_wcslwr;
using ::sk8w_wcsncat;
using ::sk8w_wcsncmp;
using ::sk8w_wcsncnt;
using ::sk8w_wcsncpy;
using ::sk8w_wcsnicmp;
using ::sk8w_wcsnlen;
using ::sk8w_wcsnset;
using ::sk8w_wcspbrk;
using ::sk8w_wcsrchr;
using ::sk8w_wcsrev;
using ::sk8w_wcsset;
using ::sk8w_wcsspn;
using ::sk8w_wcsstr;
using ::sk8w_wcstod;
using ::sk8w_wcstok;
using ::sk8w_wcstol;
using ::sk8w_wcstombs;
using ::sk8w_wcstoul;
using ::sk8w_wcsupr;
using ::sk8w_wfopen;
using ::sk8w_wmemchr;
using ::sk8w_wmemcmp;
using ::sk8w_wmemcpy;
using ::sk8w_wmemmove;
using ::sk8w_wmemset;
using ::sk8w_wprintf;
using ::sk8w_wtof;
using ::sk8w_wtoi;
using ::sk8w_wtol;
using ::_sk8_fopen;
using ::sk8c_vsnprintf;
using ::sk8c_snprintf;
using ::sk8c_vsprintf;
using ::sk8c_sprintf;
using ::sk8c_vfprintf;
using ::sk8c_fprintf;
using ::sk8c_vprintf;
using ::sk8c_printf;
using ::sk8c_vsscanf;
using ::sk8c_sscanf;
using ::_sk8_remove;
using ::_sk8_rename;
}
#endif
#endif // !SK8W_IMPL

#endif // SK8_WIN32_CRT_H
