// crash_posix.cpp - the crash handler (sk8pc/crash.h) on Linux / POSIX. docs/linux_port.md.
//
// What the Windows handler does with vectored handlers, dbghelp and minidumps, here with signals:
//   * SIGSEGV / SIGBUS / SIGILL / SIGFPE / SIGABRT: the signal, the faulting address, the registers and the
//     stack (unwound from the signal frame with the .eh_frame tables: backtrace()) go to the log and to a text
//     report <dump dir>/sk8_<date>_<time>_<pid>.txt, then the process ends (exit code 3). No minidumps: the
//     report names each frame as module+offset (and the symbol when the module exports it); `llvm-symbolizer
//     --obj=sk8 <offset>` or addr2line turns the offsets of sk8 into source lines.
//   * SIGTRAP (a game assert's DebugBreak / __debugbreak without a debugger): logged with the site and the
//     probable callers (the first 2 hits per site), then execution continues after the int3, as the Windows
//     build's vectored breakpoint handler does (docs/boot_log.md, blocker 1).
//   * CrashDumpAllThreads (hang watchdog, SK8_LOCK_TRACE): every thread of the process is asked by a real-time
//     signal to unwind its own stack; the answers are logged with the threads' names.
// The handlers run on an alternate signal stack (sigaltstack) so a stack overflow is still reported; the platform
// layer gives every thread one (CrashThreadInit, called for each thread the compat layer starts).
#if !defined(_WIN32)

#include "sk8pc/crash.h"
#include "sk8pc/log.h"
#include "sk8pc/paths.h"

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <execinfo.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#include <atomic>
#include <initializer_list>

// The compat layer's per-thread start hook (port/compat/win32/src/threads.cpp): every thread it starts calls it.
extern "C" void (*sk8w_thread_start_hook)(void);
// OutputDebugString (port/compat/win32/src/kernel.cpp): the game's debug output, into the log.
extern "C" void (*sk8w_debug_output_hook)(const char* text);

namespace sk8pc {

namespace {

char gDumpDir[600];
bool gInstalled = false;
int gReportFd = -1;
const int kDumpSignal = SIGRTMIN + 3;

// ---- async-signal-safe output -----------------------------------------------------------------------------
void Out(const char* s)
{
    // The log (Logf is not async-signal-safe, but the process is ending or the thread is the one that
    // broke; the log's own lock is a risk accepted by the Windows handler too) and the report file.
    Logf("%s", s);
    if (gReportFd >= 0)
        (void)!write(gReportFd, s, strlen(s));
}

void Outf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void Outf(const char* fmt, ...)
{
    char buf[1024];
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf, sizeof(buf), fmt, a);
    va_end(a);
    Out(buf);
}

const char* SignalName(int sig)
{
    switch (sig)
    {
        case SIGSEGV: return "SIGSEGV (access violation)";
        case SIGBUS: return "SIGBUS (bus error)";
        case SIGILL: return "SIGILL (illegal instruction)";
        case SIGFPE: return "SIGFPE (arithmetic exception)";
        case SIGABRT: return "SIGABRT (abort)";
        case SIGTRAP: return "SIGTRAP (breakpoint)";
        default: return "signal";
    }
}

void ThreadName(char* out, size_t n)
{
    out[0] = 0;
    pthread_getname_np(pthread_self(), out, n);
}

void LogFrames(void* const* frames, int n, const char* prefix)
{
    for (int i = 0; i < n; ++i)
    {
        char line[700];
        CrashDescribeAddress(frames[i], line, sizeof(line));
        Outf("%s#%02d %s\n", prefix, i, line);
    }
}

void OpenReport(const char* tag)
{
    if (!gDumpDir[0])
        return;
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    char path[700];
    snprintf(path, sizeof(path), "%s/sk8_%04d%02d%02d_%02d%02d%02d_%d%s%s.txt", gDumpDir, t.tm_year + 1900,
             t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, (int)getpid(), tag ? "_" : "", tag ? tag : "");
    CreateParentDirectories(path);
    gReportFd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (gReportFd >= 0)
        Logf("[crash] report: %s\n", path);
}

void CloseReport()
{
    if (gReportFd >= 0)
        close(gReportFd);
    gReportFd = -1;
}

// ---- fatal signals ----------------------------------------------------------------------------------------
std::atomic<int> gInCrash{0};

void FatalHandler(int sig, siginfo_t* info, void* ctx)
{
    if (gInCrash.fetch_add(1) != 0)
    {
        // a second fault while reporting (or in another thread): end now
        _exit(3);
    }
    OpenReport(nullptr);
    char name[32];
    ThreadName(name, sizeof(name));
    Outf("[crash] %s in thread %ld '%s'", SignalName(sig), (long)syscall(SYS_gettid), name);
    if (sig == SIGSEGV || sig == SIGBUS)
        Outf(", fault address %p (code %d)", info->si_addr, info->si_code);
    Out("\n");
#if defined(__i386__)
    const ucontext_t* uc = static_cast<const ucontext_t*>(ctx);
    const greg_t* r = uc->uc_mcontext.gregs;
    Outf("[crash] eip %08x esp %08x ebp %08x eax %08x ebx %08x ecx %08x edx %08x esi %08x edi %08x\n",
         (unsigned)r[REG_EIP], (unsigned)r[REG_ESP], (unsigned)r[REG_EBP], (unsigned)r[REG_EAX], (unsigned)r[REG_EBX],
         (unsigned)r[REG_ECX], (unsigned)r[REG_EDX], (unsigned)r[REG_ESI], (unsigned)r[REG_EDI]);
    char at[700];
    CrashDescribeAddress((const void*)r[REG_EIP], at, sizeof(at));
    Outf("[crash] at %s\n", at);
#else
    (void)ctx;
#endif
    void* frames[64];
    const int n = backtrace(frames, 64);
    Out("[crash] stack (innermost first; the first frames are the signal handler):\n");
    LogFrames(frames, n, "[crash]   ");
    CloseReport();
    CrashDumpAllThreads("crash: the other threads");
    LogClose();
    _exit(3);
}

// ---- breakpoints (asserts) --------------------------------------------------------------------------------
struct TrapSite
{
    std::atomic<uintptr_t> eip{0};
    std::atomic<int> hits{0};
};
TrapSite gTrapSites[256];
std::atomic<unsigned> gTrapsTotal{0};

void TrapHandler(int, siginfo_t*, void* ctx)
{
    uintptr_t eip = 0;
#if defined(__i386__)
    eip = (uintptr_t)static_cast<const ucontext_t*>(ctx)->uc_mcontext.gregs[REG_EIP];
#else
    (void)ctx;
#endif
    gTrapsTotal.fetch_add(1);
    TrapSite* site = nullptr;
    for (TrapSite& s : gTrapSites)
    {
        uintptr_t cur = s.eip.load();
        if (cur == eip)
        {
            site = &s;
            break;
        }
        if (cur == 0)
        {
            uintptr_t expected = 0;
            if (s.eip.compare_exchange_strong(expected, eip) || expected == eip)
            {
                site = &s;
                break;
            }
        }
    }
    const int hit = site ? site->hits.fetch_add(1) : 99;
    if (hit >= 2)
        return;   // continue after the int3
    char at[700];
    CrashDescribeAddress((const void*)(eip ? eip - 1 : 0), at, sizeof(at));
    char name[32];
    ThreadName(name, sizeof(name));
    Logf("[assert] breakpoint at %s (thread '%s', hit %d of this site; execution continues)\n", at, name, hit + 1);
    void* frames[24];
    const int n = backtrace(frames, 24);
    for (int i = 3; i < n; ++i)
    {
        CrashDescribeAddress(frames[i], at, sizeof(at));
        Logf("[assert]   #%02d %s\n", i - 3, at);
    }
}

// ---- all-thread dumps -------------------------------------------------------------------------------------
std::atomic<int> gDumpAcks{0};
pthread_mutex_t gDumpLock = PTHREAD_MUTEX_INITIALIZER;

void DumpHandler(int, siginfo_t*, void*)
{
    void* frames[48];
    const int n = backtrace(frames, 48);
    char name[32];
    ThreadName(name, sizeof(name));
    pthread_mutex_lock(&gDumpLock);
    Outf("[hang] thread %ld '%s':\n", (long)syscall(SYS_gettid), name);
    LogFrames(frames + 2 < frames + n ? frames + 2 : frames, n > 2 ? n - 2 : n, "[hang]   ");
    pthread_mutex_unlock(&gDumpLock);
    gDumpAcks.fetch_add(1);
}

void InstallAltStack()
{
    stack_t ss{};
    ss.ss_size = 64 * 1024;
    ss.ss_sp = malloc(ss.ss_size);
    if (ss.ss_sp)
        sigaltstack(&ss, nullptr);
}

void DebugOutput(const char* text)
{
    Logf("%s", text);
}

} // namespace

void CrashInstall(const char* dumpDir)
{
    snprintf(gDumpDir, sizeof(gDumpDir), "%s", dumpDir ? dumpDir : "");
    if (gInstalled)
        return;
    gInstalled = true;
    InstallAltStack();
    sk8w_thread_start_hook = &InstallAltStack;
    if (!getenv("SK8_NO_DEBUG_OUTPUT_LOG"))
        sk8w_debug_output_hook = &DebugOutput;
    struct sigaction sa{};
    sa.sa_sigaction = FatalHandler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (int sig : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT})
        sigaction(sig, &sa, nullptr);
    struct sigaction trap{};
    trap.sa_sigaction = TrapHandler;
    trap.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
    sigemptyset(&trap.sa_mask);
    if (!getenv("SK8_TRAP_DEFAULT"))   // SK8_TRAP_DEFAULT=1: let a debugger / the kernel see the breakpoints
        sigaction(SIGTRAP, &trap, nullptr);
    struct sigaction dump{};
    dump.sa_sigaction = DumpHandler;
    dump.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
    sigemptyset(&dump.sa_mask);
    sigaction(kDumpSignal, &dump, nullptr);
    signal(SIGPIPE, SIG_IGN);   // sockets / pipes: an error return instead of the end of the process
    Logf("[sk8pc] crash handler: signals, reports in %s\n", gDumpDir[0] ? gDumpDir : "(none)");
}

void CrashDescribeAddress(const void* address, char* out, unsigned outSize)
{
    Dl_info info{};
    if (dladdr(address, &info) && info.dli_fname)
    {
        const char* mod = strrchr(info.dli_fname, '/');
        mod = mod ? mod + 1 : info.dli_fname;
        // The executable is not position independent: its addresses are file addresses.
        const uintptr_t base = (uintptr_t)info.dli_fbase;
        const bool exe = base == 0x08048000u || base < 0x10000000u;
        const uintptr_t off = exe ? (uintptr_t)address : (uintptr_t)address - base;
        if (info.dli_sname)
            snprintf(out, outSize, "%p %s+0x%lx (%s!%s+0x%lx)", address, mod, (unsigned long)off, mod, info.dli_sname,
                     (unsigned long)((uintptr_t)address - (uintptr_t)info.dli_saddr));
        else
            snprintf(out, outSize, "%p %s+0x%lx", address, mod, (unsigned long)off);
        return;
    }
    snprintf(out, outSize, "%p", address);
}

void CrashLogStack(const char* what)
{
    void* frames[48];
    const int n = backtrace(frames, 48);
    Logf("[crash] %s\n", what);
    for (int i = 1; i < n; ++i)
    {
        char line[700];
        CrashDescribeAddress(frames[i], line, sizeof(line));
        Logf("[crash]   #%02d %s\n", i - 1, line);
    }
}

void CrashDumpAllThreads(const char* why)
{
    Logf("[hang] %s: all threads\n", why);
    DIR* d = opendir("/proc/self/task");
    if (!d)
        return;
    const pid_t self = (pid_t)syscall(SYS_gettid);
    int asked = 0;
    gDumpAcks = 0;
    while (dirent* e = readdir(d))
    {
        const pid_t tid = (pid_t)atoi(e->d_name);
        if (tid <= 0 || tid == self)
            continue;
        if (syscall(SYS_tgkill, getpid(), tid, kDumpSignal) == 0)
            ++asked;
    }
    closedir(d);
    // wait up to 2 s for the answers (a thread blocked with signals masked never answers)
    for (int i = 0; i < 200 && gDumpAcks.load() < asked; ++i)
    {
        timespec ts{0, 10 * 1000 * 1000};
        nanosleep(&ts, nullptr);
    }
    Logf("[hang] %d of %d threads answered\n", gDumpAcks.load(), asked);
    CrashLogStack("[hang] the reporting thread");
}

void CrashWriteDump(const char* why)
{
    OpenReport("dump");
    Outf("[crash] report requested: %s\n", why ? why : "");
    void* frames[48];
    const int n = backtrace(frames, 48);
    LogFrames(frames, n, "[crash]   ");
    CloseReport();
}

void CrashReportHang(const char* why, unsigned timeoutMs)
{
    Logf("[hang] no frame for %u ms: %s\n", timeoutMs, why ? why : "");
    OpenReport("hang");
    CrashDumpAllThreads(why ? why : "hang");
    CloseReport();
}

void CrashHandleException(void*)
{
    HardExit(3);
}

void HardExit(int code)
{
    Logf("[sk8pc] hard exit (%d)\n", code);
    LogClose();
    _exit(code);
}

} // namespace sk8pc

#endif // !_WIN32
