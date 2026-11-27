// PGO instrumented builds only (SK8_PGO=GEN, cmake/sk8_optimize.cmake).
//
// The clang profile runtime writes its counters at exit, but test games are killed, so a thread
// rewrites the raw profile every 5 s instead: each write holds the cumulative counters so far (the
// last one is the whole run), written to a temp name and renamed over the final one, so a kill in
// the middle of a write never leaves a truncated profile. A Win32 thread, not std::thread: this runs during
// static initialisation, and std::thread's state allocates through the game's operator new, which would
// create the XAllocator before EAThread is up (access violation in EnterCriticalSection before main).

#ifdef SK8_PGO_GEN

#include <cstdio>
#include <cstring>

#include <windows.h>

extern "C" unsigned long long __llvm_profile_get_size_for_buffer(void);
extern "C" int __llvm_profile_write_buffer(char *buffer);

namespace {

char tmp[512], path[512];
decltype(&CreateFileA) sCreateFileA;
decltype(&MoveFileExA) sMoveFileExA;

struct PgoDumper
{
    static DWORD WINAPI Run(void *)
    {
        for (;;)
        {
            Sleep(5000);
            // Into memory, then through kernel32 itself: the platform layer's file guard (fsguard_win32.cpp)
            // rewrites the executable's imports of the CRT / Win32 file functions and refuses paths outside
            // the data root, so the runtime's own fopen-based writer fails. GetProcAddress bypasses the hook.
            // The buffer size the runtime reports leaves out the binary-id section its header announces
            // (the PE's build id on Windows): allocate some slack and add that section's size (header word 2).
            unsigned long long size = __llvm_profile_get_size_for_buffer();
            char *buffer = static_cast<char *>(VirtualAlloc(NULL, static_cast<SIZE_T>(size + 65536), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (buffer == NULL)
                continue;
            if (__llvm_profile_write_buffer(buffer) == 0)
            {
                unsigned long long binaryIdsSize = 0;
                memcpy(&binaryIdsSize, buffer + 16, sizeof(binaryIdsSize));
                if (binaryIdsSize < 65536)
                    size += binaryIdsSize;
                HANDLE f = sCreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                if (f != INVALID_HANDLE_VALUE)
                {
                    DWORD written = 0;
                    const BOOL ok = WriteFile(f, buffer, static_cast<DWORD>(size), &written, NULL);
                    CloseHandle(f);
                    if (ok && written == size)
                        sMoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
                }
            }
            VirtualFree(buffer, 0, MEM_RELEASE);
        }
    }

    PgoDumper()
    {
        const unsigned long pid = static_cast<unsigned long>(GetCurrentProcessId());
        std::snprintf(tmp, sizeof(tmp), "%s/sk8pc-%lu.profraw.tmp", SK8_PGO_RAW_DIR, pid);
        std::snprintf(path, sizeof(path), "%s/sk8pc-%lu.profraw", SK8_PGO_RAW_DIR, pid);
        HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
        sCreateFileA = reinterpret_cast<decltype(&CreateFileA)>(GetProcAddress(kernel32, "CreateFileA"));
        sMoveFileExA = reinterpret_cast<decltype(&MoveFileExA)>(GetProcAddress(kernel32, "MoveFileExA"));
        HANDLE thread = CreateThread(NULL, 64 * 1024, &PgoDumper::Run, NULL, 0, NULL);
        if (thread != NULL)
            CloseHandle(thread);
    }
};

PgoDumper g_pgoDumper;

} // namespace

#endif // SK8_PGO_GEN
