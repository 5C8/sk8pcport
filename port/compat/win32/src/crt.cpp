// crt.cpp - the MSVC C runtime functions glibc lacks, and the wide-string functions on 16-bit wchar_t
// (port/compat/win32, docs/linux_port.md).
#include "handles.h"

#include <fenv.h>
#include <malloc.h>
#include <termios.h>
#include <unistd.h>
#include <xmmintrin.h>

#include <string>

using namespace sk8w;

extern "C" {

// ---- narrow strings ------------------------------------------------------------------------------------
char* _strlwr(char* s)
{
    for (char* p = s; p && *p; ++p)
        *p = (char)tolower((unsigned char)*p);
    return s;
}
char* _strupr(char* s)
{
    for (char* p = s; p && *p; ++p)
        *p = (char)toupper((unsigned char)*p);
    return s;
}
char* strlwr(char* s)
{
    return _strlwr(s);
}
char* strupr(char* s)
{
    return _strupr(s);
}
char* _strrev(char* s)
{
    size_t n = strlen(s);
    for (size_t i = 0; i < n / 2; ++i)
    {
        char t = s[i];
        s[i] = s[n - 1 - i];
        s[n - 1 - i] = t;
    }
    return s;
}
char* strrev(char* s)
{
    return _strrev(s);
}
char* _strset(char* s, int c)
{
    for (char* p = s; *p; ++p)
        *p = (char)c;
    return s;
}
char* _strnset(char* s, int c, size_t n)
{
    for (size_t i = 0; i < n && s[i]; ++i)
        s[i] = (char)c;
    return s;
}
static char* ToA(unsigned long long v, bool neg, char* buf, int radix)
{
    char tmp[72];
    int n = 0;
    if (radix < 2 || radix > 36)
        radix = 10;
    do
    {
        int d = (int)(v % (unsigned)radix);
        tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        v /= (unsigned)radix;
    } while (v);
    char* p = buf;
    if (neg)
        *p++ = '-';
    while (n)
        *p++ = tmp[--n];
    *p = 0;
    return buf;
}
char* _itoa(int v, char* b, int r)
{
    return r == 10 && v < 0 ? ToA((unsigned long long)(-(long long)v), true, b, r) : ToA((unsigned)v, false, b, r);
}
char* itoa(int v, char* b, int r)
{
    return _itoa(v, b, r);
}
char* _ltoa(long v, char* b, int r)
{
    return _itoa((int)v, b, r);
}
char* ltoa(long v, char* b, int r)
{
    return _itoa((int)v, b, r);
}
char* _ultoa(unsigned long v, char* b, int r)
{
    return ToA(v, false, b, r);
}
char* ultoa(unsigned long v, char* b, int r)
{
    return ToA(v, false, b, r);
}
char* _i64toa(long long v, char* b, int r)
{
    return r == 10 && v < 0 ? ToA((unsigned long long)(-v), true, b, r) : ToA((unsigned long long)v, false, b, r);
}
char* _ui64toa(unsigned long long v, char* b, int r)
{
    return ToA(v, false, b, r);
}
errno_t _itoa_s(int v, char* b, size_t n, int r)
{
    char tmp[40];
    _itoa(v, tmp, r);
    return strcpy_s(b, n, tmp);
}
void _splitpath(const char* path, char* drive, char* dir, char* fname, char* ext)
{
    const char* p = path;
    if (drive)
        drive[0] = 0;
    if (p[0] && p[1] == ':')
    {
        if (drive)
        {
            drive[0] = p[0];
            drive[1] = ':';
            drive[2] = 0;
        }
        p += 2;
    }
    const char* slash = nullptr;
    for (const char* q = p; *q; ++q)
        if (*q == '\\' || *q == '/')
            slash = q;
    const char* base = slash ? slash + 1 : p;
    if (dir)
    {
        size_t n = (size_t)(base - p);
        memcpy(dir, p, n);
        dir[n] = 0;
    }
    const char* dot = strrchr(base, '.');
    if (fname)
    {
        size_t n = dot ? (size_t)(dot - base) : strlen(base);
        memcpy(fname, base, n);
        fname[n] = 0;
    }
    if (ext)
        strcpy(ext, dot ? dot : "");
}
void _makepath(char* path, const char* drive, const char* dir, const char* fname, const char* ext)
{
    path[0] = 0;
    if (drive && *drive)
    {
        strncat(path, drive, 1);
        strcat(path, ":");
    }
    if (dir && *dir)
    {
        strcat(path, dir);
        char last = dir[strlen(dir) - 1];
        if (last != '\\' && last != '/')
            strcat(path, "\\");
    }
    if (fname)
        strcat(path, fname);
    if (ext && *ext)
    {
        if (*ext != '.')
            strcat(path, ".");
        strcat(path, ext);
    }
}
char* _fullpath(char* out, const char* rel, size_t n)
{
    char tmp[4096];
    DWORD r = GetFullPathNameA(rel, sizeof(tmp), tmp, nullptr);
    if (!r || r >= sizeof(tmp))
        return nullptr;
    if (!out)
        return strdup(tmp);
    if (strlen(tmp) + 1 > n)
        return nullptr;
    strcpy(out, tmp);
    return out;
}

// ---- memory --------------------------------------------------------------------------------------------
void* _aligned_malloc(size_t size, size_t align)
{
    void* p = nullptr;
    if (align < sizeof(void*))
        align = sizeof(void*);
    if (posix_memalign(&p, align, size ? size : 1) != 0)
        return nullptr;
    return p;
}
void _aligned_free(void* p)
{
    free(p);
}
void* _aligned_realloc(void* p, size_t size, size_t align)
{
    if (!p)
        return _aligned_malloc(size, align);
    if (!size)
    {
        free(p);
        return nullptr;
    }
    void* n = _aligned_malloc(size, align);
    if (!n)
        return nullptr;
    size_t old = malloc_usable_size(p);
    memcpy(n, p, old < size ? old : size);
    free(p);
    return n;
}
size_t _aligned_msize(void* p, size_t, size_t)
{
    return malloc_usable_size(p);
}
void* _aligned_offset_malloc(size_t size, size_t align, size_t offset)
{
    // p + offset aligned: allocate with room and keep the base before the block
    size_t total = size + align + sizeof(void*);
    char* raw = (char*)malloc(total);
    if (!raw)
        return nullptr;
    uintptr_t u = (uintptr_t)(raw + sizeof(void*) + offset + align - 1) & ~(uintptr_t)(align - 1);
    char* p = (char*)(u - offset);
    ((void**)p)[-1] = raw;
    return p;
}
size_t _msize(void* p)
{
    return malloc_usable_size(p);
}
SIZE_T WINAPI HeapSize(HANDLE, DWORD, LPCVOID p)
{
    return malloc_usable_size((void*)p);
}

// ---- numbers -------------------------------------------------------------------------------------------
int _fpclass(double x)
{
    switch (__builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x))
    {
        case FP_NAN: return _FPCLASS_QNAN;
        case FP_INFINITE: return __builtin_signbit(x) ? _FPCLASS_NINF : _FPCLASS_PINF;
        case FP_NORMAL: return __builtin_signbit(x) ? _FPCLASS_NN : _FPCLASS_PN;
        case FP_SUBNORMAL: return __builtin_signbit(x) ? _FPCLASS_ND : _FPCLASS_PD;
        default: return __builtin_signbit(x) ? _FPCLASS_NZ : _FPCLASS_PZ;
    }
}
// Floating-point control: the build does all float math in SSE (no x87), so only rounding and denormal
// flushing (MXCSR) have an effect; precision control is reported as 53 bits.
static unsigned int ReadControl()
{
    unsigned int csr = _mm_getcsr();
    unsigned int v = _PC_53;
    switch ((csr >> 13) & 3)
    {
        case 0: v |= _RC_NEAR; break;
        case 3: v |= _RC_CHOP; break;
        case 1: v |= 0x100; break;   // _RC_DOWN
        case 2: v |= 0x200; break;   // _RC_UP
    }
    if (csr & 0x8000)
        v |= _DN_FLUSH;
    v |= (csr >> 7) & 0x3f ? _MCW_EM & 0x1f : 0;
    return v | _EM_INVALID | _EM_DENORMAL | _EM_ZERODIVIDE | _EM_OVERFLOW | _EM_UNDERFLOW | _EM_INEXACT;
}
unsigned int _controlfp(unsigned int val, unsigned int mask)
{
    unsigned int csr = _mm_getcsr();
    if (mask & _MCW_RC)
    {
        unsigned rc = val & _MCW_RC;
        unsigned m = rc == _RC_CHOP ? 3 : rc == 0x100 ? 1 : rc == 0x200 ? 2 : 0;
        csr = (csr & ~(3u << 13)) | (m << 13);
    }
    if (mask & _MCW_DN)
        csr = (val & _DN_FLUSH) ? (csr | 0x8040) : (csr & ~0x8040u);
    _mm_setcsr(csr);
    return ReadControl();
}
unsigned int _control87(unsigned int val, unsigned int mask)
{
    return _controlfp(val, mask);
}
errno_t _controlfp_s(unsigned int* cur, unsigned int val, unsigned int mask)
{
    unsigned int r = mask ? _controlfp(val, mask) : ReadControl();
    if (cur)
        *cur = r;
    return 0;
}
unsigned int _clearfp(void)
{
    unsigned int csr = _mm_getcsr();
    _mm_setcsr(csr & ~0x3fu);
    return csr & 0x3f;
}
unsigned int _statusfp(void)
{
    return _mm_getcsr() & 0x3f;
}

// ---- time ----------------------------------------------------------------------------------------------
__time64_t _time64(__time64_t* t)
{
    __time64_t v = (__time64_t)time(nullptr);
    if (t)
        *t = v;
    return v;
}
struct tm* _localtime64(const __time64_t* t)
{
    static thread_local struct tm r;
    time_t s = (time_t)*t;
    return localtime_r(&s, &r);
}
struct tm* _gmtime64(const __time64_t* t)
{
    static thread_local struct tm r;
    time_t s = (time_t)*t;
    return gmtime_r(&s, &r);
}
__time64_t _mktime64(struct tm* t)
{
    return (__time64_t)mktime(t);
}
__time64_t _mkgmtime64(struct tm* t)
{
    return (__time64_t)timegm(t);
}
double _difftime64(__time64_t a, __time64_t b)
{
    return (double)(a - b);
}
errno_t _localtime64_s(struct tm* r, const __time64_t* t)
{
    time_t s = (time_t)*t;
    return localtime_r(&s, r) ? 0 : EINVAL;
}
errno_t _gmtime64_s(struct tm* r, const __time64_t* t)
{
    time_t s = (time_t)*t;
    return gmtime_r(&s, r) ? 0 : EINVAL;
}
char* _strtime(char* buf)
{
    time_t s = time(nullptr);
    struct tm t;
    localtime_r(&s, &t);
    strftime(buf, 9, "%H:%M:%S", &t);
    return buf;
}
char* _strdate(char* buf)
{
    time_t s = time(nullptr);
    struct tm t;
    localtime_r(&s, &t);
    strftime(buf, 9, "%m/%d/%y", &t);
    return buf;
}
void _tzset(void)
{
    tzset();
}

// ---- process -------------------------------------------------------------------------------------------
int _kbhit(void)
{
    return 0;
}
int* _errno(void)
{
    return &errno;
}
void _invalid_parameter_noinfo(void)
{
}

// ---- wide strings (16-bit wchar_t) ----------------------------------------------------------------------
static inline unsigned short U(wchar_t c)
{
    return (unsigned short)c;
}
size_t sk8w_wcslen(const wchar_t* s)
{
    size_t n = 0;
    while (s[n])
        ++n;
    return n;
}
size_t sk8w_wcsnlen(const wchar_t* s, size_t m)
{
    size_t n = 0;
    while (n < m && s[n])
        ++n;
    return n;
}
wchar_t* sk8w_wcscpy(wchar_t* d, const wchar_t* s)
{
    wchar_t* r = d;
    while ((*d++ = *s++))
    {
    }
    return r;
}
wchar_t* sk8w_wcsncpy(wchar_t* d, const wchar_t* s, size_t n)
{
    size_t i = 0;
    for (; i < n && s[i]; ++i)
        d[i] = s[i];
    for (; i < n; ++i)
        d[i] = 0;
    return d;
}
wchar_t* sk8w_wcscat(wchar_t* d, const wchar_t* s)
{
    sk8w_wcscpy(d + sk8w_wcslen(d), s);
    return d;
}
wchar_t* sk8w_wcsncat(wchar_t* d, const wchar_t* s, size_t n)
{
    wchar_t* p = d + sk8w_wcslen(d);
    size_t i = 0;
    for (; i < n && s[i]; ++i)
        p[i] = s[i];
    p[i] = 0;
    return d;
}
int sk8w_wcscmp(const wchar_t* a, const wchar_t* b)
{
    while (*a && *a == *b)
        ++a, ++b;
    return (int)U(*a) - (int)U(*b);
}
int sk8w_wcsncmp(const wchar_t* a, const wchar_t* b, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (a[i] != b[i] || !a[i])
            return (int)U(a[i]) - (int)U(b[i]);
    }
    return 0;
}
unsigned sk8w_towlower(unsigned c)
{
    c &= 0xffff;
    if (c < 0x80)
        return (unsigned)tolower((int)c);
    return (unsigned)::towlower((wint_t)c);
}
unsigned sk8w_towupper(unsigned c)
{
    c &= 0xffff;
    if (c < 0x80)
        return (unsigned)toupper((int)c);
    return (unsigned)::towupper((wint_t)c);
}
int sk8w_wcsicmp(const wchar_t* a, const wchar_t* b)
{
    for (;; ++a, ++b)
    {
        unsigned x = sk8w_towlower(U(*a)), y = sk8w_towlower(U(*b));
        if (x != y || !x)
            return (int)x - (int)y;
    }
}
int sk8w_wcsnicmp(const wchar_t* a, const wchar_t* b, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        unsigned x = sk8w_towlower(U(a[i])), y = sk8w_towlower(U(b[i]));
        if (x != y || !x)
            return (int)x - (int)y;
    }
    return 0;
}
int sk8w_wcscoll(const wchar_t* a, const wchar_t* b)
{
    return sk8w_wcscmp(a, b);
}
wchar_t* sk8w_wcschr(const wchar_t* s, wchar_t c)
{
    for (;; ++s)
    {
        if (*s == c)
            return (wchar_t*)s;
        if (!*s)
            return nullptr;
    }
}
wchar_t* sk8w_wcsrchr(const wchar_t* s, wchar_t c)
{
    const wchar_t* r = nullptr;
    for (;; ++s)
    {
        if (*s == c)
            r = s;
        if (!*s)
            return (wchar_t*)r;
    }
}
wchar_t* sk8w_wcsstr(const wchar_t* s, const wchar_t* f)
{
    size_t n = sk8w_wcslen(f);
    if (!n)
        return (wchar_t*)s;
    for (; *s; ++s)
        if (!sk8w_wcsncmp(s, f, n))
            return (wchar_t*)s;
    return nullptr;
}
wchar_t* sk8w_wcspbrk(const wchar_t* s, const wchar_t* set)
{
    for (; *s; ++s)
        if (sk8w_wcschr(set, *s))
            return (wchar_t*)s;
    return nullptr;
}
size_t sk8w_wcsspn(const wchar_t* s, const wchar_t* set)
{
    size_t n = 0;
    while (s[n] && sk8w_wcschr(set, s[n]))
        ++n;
    return n;
}
size_t sk8w_wcscspn(const wchar_t* s, const wchar_t* set)
{
    size_t n = 0;
    while (s[n] && !sk8w_wcschr(set, s[n]))
        ++n;
    return n;
}
wchar_t* sk8w_wcstok(wchar_t* s, const wchar_t* d, wchar_t** ctx)
{
    static thread_local wchar_t* save;
    wchar_t** c = ctx ? ctx : &save;
    if (!s)
        s = *c;
    if (!s)
        return nullptr;
    s += sk8w_wcsspn(s, d);
    if (!*s)
    {
        *c = nullptr;
        return nullptr;
    }
    wchar_t* e = s + sk8w_wcscspn(s, d);
    if (*e)
    {
        *e = 0;
        *c = e + 1;
    }
    else
        *c = nullptr;
    return s;
}
wchar_t* sk8w_wcsdup(const wchar_t* s)
{
    size_t n = sk8w_wcslen(s) + 1;
    wchar_t* d = (wchar_t*)malloc(n * sizeof(wchar_t));
    if (d)
        memcpy(d, s, n * sizeof(wchar_t));
    return d;
}
wchar_t* sk8w_wcslwr(wchar_t* s)
{
    for (wchar_t* p = s; *p; ++p)
        *p = (wchar_t)sk8w_towlower(U(*p));
    return s;
}
wchar_t* sk8w_wcsupr(wchar_t* s)
{
    for (wchar_t* p = s; *p; ++p)
        *p = (wchar_t)sk8w_towupper(U(*p));
    return s;
}
wchar_t* sk8w_wcsrev(wchar_t* s)
{
    size_t n = sk8w_wcslen(s);
    for (size_t i = 0; i < n / 2; ++i)
    {
        wchar_t t = s[i];
        s[i] = s[n - 1 - i];
        s[n - 1 - i] = t;
    }
    return s;
}
wchar_t* sk8w_wcsset(wchar_t* s, wchar_t c)
{
    for (wchar_t* p = s; *p; ++p)
        *p = c;
    return s;
}
wchar_t* sk8w_wcsnset(wchar_t* s, wchar_t c, size_t n)
{
    for (size_t i = 0; i < n && s[i]; ++i)
        s[i] = c;
    return s;
}
size_t sk8w_wcsncnt(const wchar_t* s, size_t n)
{
    return sk8w_wcsnlen(s, n);
}
static String Narrow(const wchar_t* s, size_t max = (size_t)-1)
{
    String o;
    for (size_t i = 0; i < max && s[i]; ++i)
        o += U(s[i]) < 0x80 ? (char)s[i] : '?';
    return o;
}
long sk8w_wcstol(const wchar_t* s, wchar_t** e, int b)
{
    String n = Narrow(s);
    char* end;
    long v = strtol(n.c_str(), &end, b);
    if (e)
        *e = (wchar_t*)s + (end - n.c_str());
    return v;
}
unsigned long sk8w_wcstoul(const wchar_t* s, wchar_t** e, int b)
{
    String n = Narrow(s);
    char* end;
    unsigned long v = strtoul(n.c_str(), &end, b);
    if (e)
        *e = (wchar_t*)s + (end - n.c_str());
    return v;
}
double sk8w_wcstod(const wchar_t* s, wchar_t** e)
{
    String n = Narrow(s);
    char* end;
    double v = strtod(n.c_str(), &end);
    if (e)
        *e = (wchar_t*)s + (end - n.c_str());
    return v;
}
int sk8w_wtoi(const wchar_t* s)
{
    return (int)sk8w_wcstol(s, nullptr, 10);
}
long sk8w_wtol(const wchar_t* s)
{
    return sk8w_wcstol(s, nullptr, 10);
}
double sk8w_wtof(const wchar_t* s)
{
    return sk8w_wcstod(s, nullptr);
}
wchar_t* sk8w_itow(int v, wchar_t* b, int radix)
{
    char tmp[40];
    _itoa(v, tmp, radix);
    size_t i = 0;
    for (; tmp[i]; ++i)
        b[i] = (wchar_t)tmp[i];
    b[i] = 0;
    return b;
}
wchar_t* sk8w_wmemcpy(wchar_t* d, const wchar_t* s, size_t n)
{
    return (wchar_t*)memcpy(d, s, n * sizeof(wchar_t));
}
wchar_t* sk8w_wmemmove(wchar_t* d, const wchar_t* s, size_t n)
{
    return (wchar_t*)memmove(d, s, n * sizeof(wchar_t));
}
wchar_t* sk8w_wmemset(wchar_t* d, wchar_t c, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        d[i] = c;
    return d;
}
int sk8w_wmemcmp(const wchar_t* a, const wchar_t* b, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        if (a[i] != b[i])
            return (int)U(a[i]) - (int)U(b[i]);
    return 0;
}
wchar_t* sk8w_wmemchr(const wchar_t* s, wchar_t c, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        if (s[i] == c)
            return (wchar_t*)s + i;
    return nullptr;
}

// Wide printf with the MSVC meaning of the conversions: %s / %c take wide arguments, %S / %C narrow ones,
// %hs / %ls explicit. Each conversion is formatted by vsnprintf on the narrow side.
static int WideFormat(U16String* out, const wchar_t* f, va_list ap)
{
    out->clear();
    String spec;
    char buf[512];
    while (*f)
    {
        if (*f != L'%')
        {
            out->push_back((char16_t)*f++);
            continue;
        }
        if (f[1] == L'%')
        {
            out->push_back(u'%');
            f += 2;
            continue;
        }
        spec = "%";
        ++f;
        // flags, width, precision (with '*')
        int width = -1, prec = -1;
        while (*f && strchr("-+ #0", (char)*f))
            spec += (char)*f++;
        if (*f == L'*')
        {
            width = va_arg(ap, int);
            { char nb[16]; snprintf(nb, sizeof(nb), "%d", width); spec += nb; }
            ++f;
        }
        else
            while (*f >= L'0' && *f <= L'9')
                spec += (char)*f++;
        if (*f == L'.')
        {
            spec += '.';
            ++f;
            if (*f == L'*')
            {
                prec = va_arg(ap, int);
                { char nb[16]; snprintf(nb, sizeof(nb), "%d", prec); spec += nb; }
                ++f;
            }
            else
                while (*f >= L'0' && *f <= L'9')
                    spec += (char)*f++;
        }
        // length
        String len;
        bool wideArg = true;   // %s %c default: wide (MSVC)
        bool lenH = false, lenL = false;
        while (*f && strchr("hlLqjztwI", (char)*f))
        {
            if (*f == L'I')
            {
                if (f[1] == L'6' && f[2] == L'4')
                {
                    len += "ll";
                    f += 3;
                    continue;
                }
                if (f[1] == L'3' && f[2] == L'2')
                {
                    f += 3;
                    continue;
                }
                ++f;
                continue;
            }
            if (*f == L'h')
                lenH = true;
            if (*f == L'l' || *f == L'w')
                lenL = true;
            if (*f != L'w')
                len += (char)*f;
            ++f;
        }
        wchar_t conv = *f ? *f++ : 0;
        String s;
        switch (conv)
        {
            case L's':
            case L'S':
            {
                bool wide = conv == L's' ? !lenH : lenL;
                (void)wideArg;
                U16String arg;
                if (wide)
                {
                    const wchar_t* w = va_arg(ap, const wchar_t*);
                    if (!w)
                        w = L"(null)";
                    for (; *w; ++w)
                        arg.push_back((char16_t)*w);
                }
                else
                {
                    const char* n = va_arg(ap, const char*);
                    if (!n)
                        n = "(null)";
                    for (; *n; ++n)
                        arg.push_back((char16_t)(unsigned char)*n);
                }
                // apply precision / width / '-' by hand
                size_t p = spec.find('.');
                if (p != String::npos)
                {
                    size_t pr = (size_t)atoi(spec.c_str() + p + 1);
                    if (arg.size() > pr)
                        arg.resize(pr);
                }
                bool left = spec.find('-') != String::npos;
                int w = atoi(spec.c_str() + 1 + strspn(spec.c_str() + 1, "-+ #0"));
                if ((int)arg.size() < w)
                {
                    U16String pad((size_t)w - arg.size(), u' ');
                    arg = left ? arg + pad : pad + arg;
                }
                *out += arg;
                continue;
            }
            case L'c':
            case L'C':
            {
                int c = va_arg(ap, int);
                bool wide = conv == L'c' ? !lenH : lenL;
                out->push_back(wide ? (char16_t)(c & 0xffff) : (char16_t)(unsigned char)c);
                continue;
            }
            case L'n':
            {
                int* n = va_arg(ap, int*);
                if (n)
                    *n = (int)out->size();
                continue;
            }
            case L'd':
            case L'i':
            case L'u':
            case L'x':
            case L'X':
            case L'o':
            {
                spec += len;
                spec += (char)conv;
                if (len.find("ll") != String::npos || len == "q" || len == "j")
                    snprintf(buf, sizeof(buf), spec.c_str(), va_arg(ap, long long));
                else
                    snprintf(buf, sizeof(buf), spec.c_str(), va_arg(ap, int));
                break;
            }
            case L'e':
            case L'E':
            case L'f':
            case L'F':
            case L'g':
            case L'G':
            case L'a':
            case L'A':
                spec += (char)conv;
                snprintf(buf, sizeof(buf), spec.c_str(), va_arg(ap, double));
                break;
            case L'p':
                spec += 'p';
                snprintf(buf, sizeof(buf), spec.c_str(), va_arg(ap, void*));
                break;
            default:
                buf[0] = 0;
                break;
        }
        for (const char* c = buf; *c; ++c)
            out->push_back((char16_t)(unsigned char)*c);
    }
    return (int)out->size();
}
int sk8w_vswprintf(wchar_t* b, size_t n, const wchar_t* f, va_list a)
{
    U16String s;
    WideFormat(&s, f, a);
    if (!b || n == 0)
        return (int)s.size();
    size_t k = s.size() < n ? s.size() : n - 1;
    memcpy(b, s.data(), k * sizeof(wchar_t));
    b[k] = 0;
    return s.size() < n ? (int)s.size() : -1;
}
int sk8w_swprintf(wchar_t* b, size_t n, const wchar_t* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8w_vswprintf(b, n, f, a);
    va_end(a);
    return r;
}
int sk8w_vswprintf_nolen(wchar_t* b, const wchar_t* f, va_list a)
{
    return sk8w_vswprintf(b, 0x7fffffff, f, a);
}
int sk8w_swprintf_nolen(wchar_t* b, const wchar_t* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8w_vswprintf(b, 0x7fffffff, f, a);
    va_end(a);
    return r;
}
int sk8w_vwprintf(const wchar_t* f, va_list a)
{
    U16String s;
    WideFormat(&s, f, a);
    String n;
    for (char16_t c : s)
        n += c < 0x80 ? (char)c : '?';
    fputs(n.c_str(), stdout);
    return (int)s.size();
}
int sk8w_wprintf(const wchar_t* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8w_vwprintf(f, a);
    va_end(a);
    return r;
}
int sk8w_fwprintf(FILE* fp, const wchar_t* f, ...)
{
    va_list a;
    va_start(a, f);
    U16String s;
    WideFormat(&s, f, a);
    va_end(a);
    String n;
    for (char16_t c : s)
        n += c < 0x80 ? (char)c : '?';
    fputs(n.c_str(), fp);
    return (int)s.size();
}
int sk8w_swscanf(const wchar_t* s, const wchar_t* f, ...)
{
    // Numbers and narrow-convertible text only: convert both to narrow and scan (no %s / %c targets of wide type).
    String ns = Narrow(s), nf = Narrow(f);
    va_list a;
    va_start(a, f);
    int r = vsscanf(ns.c_str(), nf.c_str(), a);
    va_end(a);
    return r;
}
FILE* sk8w_wfopen(const wchar_t* path, const wchar_t* mode)
{
    return _sk8_fopen(sk8w::WideToUtf8(path).c_str(), Narrow(mode).c_str());
}
size_t sk8w_wcstombs(char* d, const wchar_t* s, size_t n)
{
    String u = sk8w::WideToUtf8(s);
    if (!d)
        return u.size();
    size_t k = u.size() < n ? u.size() : n;
    memcpy(d, u.data(), k);
    if (k < n)
        d[k] = 0;
    return k;
}
size_t sk8w_mbstowcs(wchar_t* d, const char* s, size_t n)
{
    U16String w = sk8w::Utf8ToWide(s);
    if (!d)
        return w.size();
    size_t k = w.size() < n ? w.size() : n;
    memcpy(d, w.data(), k * sizeof(wchar_t));
    if (k < n)
        d[k] = 0;
    return k;
}
int sk8w_iswalpha(unsigned c)
{
    return ::iswalpha((wint_t)(c & 0xffff));
}
int sk8w_iswdigit(unsigned c)
{
    c &= 0xffff;
    return c >= '0' && c <= '9';
}
int sk8w_iswspace(unsigned c)
{
    return ::iswspace((wint_t)(c & 0xffff));
}
int sk8w_iswalnum(unsigned c)
{
    return ::iswalnum((wint_t)(c & 0xffff));
}
int sk8w_iswupper(unsigned c)
{
    return ::iswupper((wint_t)(c & 0xffff));
}
int sk8w_iswlower(unsigned c)
{
    return ::iswlower((wint_t)(c & 0xffff));
}
int sk8w_iswpunct(unsigned c)
{
    return ::iswpunct((wint_t)(c & 0xffff));
}
int sk8w_iswprint(unsigned c)
{
    return ::iswprint((wint_t)(c & 0xffff));
}
int sk8w_iswxdigit(unsigned c)
{
    return ::iswxdigit((wint_t)(c & 0xffff));
}
int sk8w_iswcntrl(unsigned c)
{
    return ::iswcntrl((wint_t)(c & 0xffff));
}

}  // extern "C"

// ---- printf / scanf with MSVC length prefixes ------------------------------------------------------------------
// %I64 -> ll, %I32 -> (none), %I -> z (size_t): the only difference of the MSVC formats the tree relies on.
namespace {
struct Fmt
{
    char small[512];
    char* big = nullptr;
    const char* p;
    explicit Fmt(const char* f) : p(f)
    {
        if (!f || !strstr(f, "I"))
            return;
        size_t n = strlen(f) + 1;
        char* out = n * 2 <= sizeof(small) ? small : (big = (char*)malloc(n * 2));
        if (!out)
            return;
        char* o = out;
        for (const char* c = f; *c;)
        {
            if (*c != '%')
            {
                *o++ = *c++;
                continue;
            }
            *o++ = *c++;
            if (*c == '%')
            {
                *o++ = *c++;
                continue;
            }
            while (*c && strchr("-+ #0123456789.*'", *c))
                *o++ = *c++;
            if (c[0] == 'I' && c[1] == '6' && c[2] == '4')
            {
                *o++ = 'l';
                *o++ = 'l';
                c += 3;
            }
            else if (c[0] == 'I' && c[1] == '3' && c[2] == '2')
                c += 3;
            else if (c[0] == 'I' && c[1] && strchr("diouxX", c[1]))
            {
                *o++ = 'z';
                c += 1;
            }
        }
        *o = 0;
        p = out;
    }
    ~Fmt() { free(big); }
};
}  // namespace

extern "C" {
int sk8c_vsnprintf(char* b, size_t n, const char* f, va_list a)
{
    Fmt x(f);
    return vsnprintf(b, n, x.p, a);
}
int sk8c_snprintf(char* b, size_t n, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vsnprintf(b, n, f, a);
    va_end(a);
    return r;
}
int sk8c_vsprintf(char* b, const char* f, va_list a)
{
    Fmt x(f);
    return vsprintf(b, x.p, a);
}
int sk8c_sprintf(char* b, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vsprintf(b, f, a);
    va_end(a);
    return r;
}
int sk8c_vfprintf(FILE* fp, const char* f, va_list a)
{
    Fmt x(f);
    return vfprintf(fp, x.p, a);
}
int sk8c_fprintf(FILE* fp, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vfprintf(fp, f, a);
    va_end(a);
    return r;
}
int sk8c_vprintf(const char* f, va_list a)
{
    Fmt x(f);
    return vprintf(x.p, a);
}
int sk8c_printf(const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vprintf(f, a);
    va_end(a);
    return r;
}
int sk8c_vsscanf(const char* s, const char* f, va_list a)
{
    Fmt x(f);
    return vsscanf(s, x.p, a);
}
int sk8c_sscanf(const char* s, const char* f, ...)
{
    va_list a;
    va_start(a, f);
    int r = sk8c_vsscanf(s, f, a);
    va_end(a);
    return r;
}
}  // extern "C"
