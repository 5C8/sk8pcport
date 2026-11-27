// stub.cpp - SK8_STUB() logging (see include/sk8pc/stub.h).
#include "sk8pc/stub.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(_WIN32)
#include <windows.h>
#endif

static bool StubLogEnabled()
{
    static int enabled = -1;
    if (enabled < 0)
    {
        const char* e = std::getenv("SK8_STUB_LOG");
        enabled = (e && e[0] == '0') ? 0 : 1;
    }
    return enabled != 0;
}

extern "C" void sk8_stub_hit(volatile long* once, const char* function, const char* file, int line,
                             const char* note)
{
    // One log line per call site, whichever thread gets there first.
    std::atomic<long>* flag = reinterpret_cast<std::atomic<long>*>(const_cast<long*>(once));
    if (flag->exchange(1) != 0)
        return;
    if (!StubLogEnabled())
        return;

    const char* base = file;
    for (const char* p = file; *p; ++p)
        if (*p == '/' || *p == '\\')
            base = p + 1;

    char text[512];
    std::snprintf(text, sizeof(text), "[sk8 stub] %s (%s:%d)%s%s\n", function, base, line,
                  note ? ": " : "", note ? note : "");
    std::fputs(text, stderr);
#if defined(_WIN32)
    OutputDebugStringA(text);
#endif
}
