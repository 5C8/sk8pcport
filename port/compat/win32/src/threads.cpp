// threads.cpp - Win32 threads, handles, process and system information on POSIX (port/compat/win32).
#include "handles.h"

#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <unistd.h>

#include <deque>
#include <functional>
#include <unordered_map>

namespace sk8w {

struct ThreadObj : Object
{
    pthread_t pt{};
    DWORD tid = 0;
    bool started = false;      // left CREATE_SUSPENDED
    bool finished = false;     // under gSync
    bool adopted = false;      // a thread CreateThread did not start
    DWORD exitCode = STILL_ACTIVE;
    LPTHREAD_START_ROUTINE start = nullptr;
    void* arg = nullptr;
    int priority = 0;
    std::mutex startLock;
    std::condition_variable startCv;
    Deque<std::pair<PAPCFUNC, ULONG_PTR>> apcs;   // under gSync
    ThreadObj() : Object(Kind::Thread) {}
};

static thread_local ThreadObj* tSelf = nullptr;
static thread_local DWORD tTid = 0;
static std::mutex gThreadsLock;
#define gThreads (Persistent<HashMap<DWORD, ThreadObj*>>())   // live threads by id (refs held by the map)

DWORD ThreadIdOf(ThreadObj* t)
{
    return t ? t->tid : 0;
}

bool ThreadSignaled(ThreadObj* t)
{
    return t->finished;
}

bool HasApcs(ThreadObj* t)
{
    return !t->apcs.empty();
}

void RunApcs(ThreadObj* t)
{
    for (;;)
    {
        std::pair<PAPCFUNC, ULONG_PTR> a;
        {
            std::lock_guard<std::mutex> l(gSync);
            if (t->apcs.empty())
                return;
            a = t->apcs.front();
            t->apcs.pop_front();
        }
        a.first(a.second);
    }
}

static void FinishThread(ThreadObj* t, DWORD code);

// Threads this layer did not start (main, SDL's, std::thread ...) get an object on first use; a key destructor
// marks it finished when the thread ends, so waits on it and GetExitCodeThread see the end (eathread keeps a table
// of duplicated thread handles and frees an entry only once its thread has exited).
static pthread_key_t gAdoptedKey;
static pthread_once_t gAdoptedOnce = PTHREAD_ONCE_INIT;
static void AdoptedThreadEnded(void* p)
{
    FinishThread(static_cast<ThreadObj*>(p), 0);
}
static void MakeAdoptedKey()
{
    pthread_key_create(&gAdoptedKey, AdoptedThreadEnded);
}

ThreadObj* CurrentThreadObj(bool create)
{
    if (tSelf || !create)
        return tSelf;
    ThreadObj* t = new ThreadObj;
    t->pt = pthread_self();
    t->tid = GetCurrentThreadId();
    t->started = true;
    t->adopted = true;
    tSelf = t;
    {
        std::lock_guard<std::mutex> l(gThreadsLock);
        t->refs++;
        gThreads[t->tid] = t;
    }
    pthread_once(&gAdoptedOnce, MakeAdoptedKey);
    pthread_setspecific(gAdoptedKey, t);
    return t;
}

void NameThread(DWORD threadId, const char* name)
{
    if (!name)
        return;
    char n[16];
    strncpy(n, name, 15);
    n[15] = 0;
    if (threadId == (DWORD)-1 || threadId == 0 || threadId == GetCurrentThreadId())
    {
        pthread_setname_np(pthread_self(), n);
        return;
    }
    std::lock_guard<std::mutex> l(gThreadsLock);
    auto it = gThreads.find(threadId);
    if (it != gThreads.end() && !it->second->finished)
        pthread_setname_np(it->second->pt, n);
}

}  // namespace sk8w

// Called first on every thread CreateThread starts (the platform's crash handler: its alternate signal stack).
extern "C" void (*sk8w_thread_start_hook)(void) = nullptr;

namespace sk8w {

static void* ThreadMain(void* p)
{
    ThreadObj* t = (ThreadObj*)p;
    tSelf = t;
    if (sk8w_thread_start_hook)
        sk8w_thread_start_hook();
    t->tid = GetCurrentThreadId();
    {
        std::unique_lock<std::mutex> l(t->startLock);
        t->startCv.notify_all();   // CreateThread waits for the id
        t->startCv.wait(l, [t] { return t->started; });
    }
    DWORD code = t->start(t->arg);
    ExitThread(code);
    return nullptr;
}

static void FinishThread(ThreadObj* t, DWORD code)
{
    {
        std::lock_guard<std::mutex> l(gSync);
        t->exitCode = code;
        t->finished = true;
        SignalLocked(t);
    }
    std::lock_guard<std::mutex> l(gThreadsLock);
    gThreads.erase(t->tid);
    Release(t);
}

}  // namespace sk8w

using namespace sk8w;

BOOL sk8w_CloseFileObject(Object* o);   // files.cpp

extern "C" {

DWORD WINAPI GetCurrentThreadId(void)
{
    if (!tTid)
        tTid = (DWORD)syscall(SYS_gettid);
    return tTid;
}

HANDLE WINAPI GetCurrentThread(void)
{
    return (HANDLE)(LONG_PTR)-2;
}

HANDLE WINAPI GetCurrentProcess(void)
{
    return (HANDLE)(LONG_PTR)-1;
}

DWORD WINAPI GetCurrentProcessId(void)
{
    return (DWORD)getpid();
}

DWORD WINAPI GetCurrentProcessorNumber(void)
{
    int c = sched_getcpu();
    return c < 0 ? 0 : (DWORD)c;
}

static ThreadObj* ThreadFrom(HANDLE h)
{
    if (h == (HANDLE)(LONG_PTR)-2)
        return CurrentThreadObj(true);
    return (ThreadObj*)FromHandle(h, Kind::Thread);
}

HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES, SIZE_T stack, LPTHREAD_START_ROUTINE start, LPVOID arg, DWORD flags,
                           LPDWORD id)
{
    ThreadObj* t = new ThreadObj;
    t->start = start;
    t->arg = arg;
    t->started = (flags & CREATE_SUSPENDED) == 0;
    t->refs = 2;   // the handle + the running thread
    pthread_attr_t a;
    pthread_attr_init(&a);
    // Win32: dwStackSize is the initial commit and the reservation is at least the executable's default (1 MB),
    // unless STACK_SIZE_PARAM_IS_A_RESERVATION; the game's threads ask for small sizes (16-64 KB) and use more than
    // that (large locals: a buffer past the single guard page of a small pthread stack corrupts the neighbour).
    const size_t kDefaultReserve = 1024 * 1024;
    size_t size = (flags & STACK_SIZE_PARAM_IS_A_RESERVATION) ? stack : (stack > kDefaultReserve ? stack : kDefaultReserve);
    if (size == 0)
        size = kDefaultReserve;
    if (size < PTHREAD_STACK_MIN)
        size = PTHREAD_STACK_MIN;
    size = (size + 65535) & ~(size_t)65535;
    pthread_attr_setstacksize(&a, size);
    std::unique_lock<std::mutex> l(t->startLock);
    if (pthread_create(&t->pt, &a, ThreadMain, t) != 0)
    {
        pthread_attr_destroy(&a);
        l.unlock();
        delete t;
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    pthread_attr_destroy(&a);
    pthread_detach(t->pt);
    t->startCv.wait(l, [t] { return t->tid != 0; });
    {
        std::lock_guard<std::mutex> g(gThreadsLock);
        t->refs++;
        gThreads[t->tid] = t;
    }
    if (id)
        *id = t->tid;
    return ToHandle(t);
}

DECLSPEC_NORETURN VOID WINAPI ExitThread(DWORD code)
{
    ThreadObj* t = CurrentThreadObj(true);
    if (t->adopted)
        pthread_setspecific(gAdoptedKey, nullptr);   // finished here, not again by the key destructor
    FinishThread(t, code);
    if (!t->adopted)
        Release(t);   // the running thread's reference
    pthread_exit(nullptr);
}

BOOL WINAPI TerminateThread(HANDLE, DWORD)
{
    SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
    return FALSE;
}

DWORD WINAPI GetThreadId(HANDLE h)
{
    ThreadObj* t = ThreadFrom(h);
    return t ? t->tid : 0;
}

DWORD WINAPI ResumeThread(HANDLE h)
{
    ThreadObj* t = ThreadFrom(h);
    if (!t)
        return (DWORD)-1;
    std::lock_guard<std::mutex> l(t->startLock);
    if (t->started)
        return 0;
    t->started = true;
    t->startCv.notify_all();
    return 1;
}

DWORD WINAPI SuspendThread(HANDLE h)
{
    // Only threads that have not started can be held (CREATE_SUSPENDED); a running thread is not stopped.
    ThreadObj* t = ThreadFrom(h);
    if (!t)
        return (DWORD)-1;
    return t->started ? 0 : 1;
}

BOOL WINAPI GetExitCodeThread(HANDLE h, LPDWORD code)
{
    ThreadObj* t = ThreadFrom(h);
    if (!t || !code)
        return FALSE;
    std::lock_guard<std::mutex> l(gSync);
    *code = t->exitCode;
    return TRUE;
}

BOOL WINAPI SetThreadPriority(HANDLE h, int prio)
{
    // Linux threads share the process' scheduling class; a normal user cannot raise a nice value, so the
    // priority is remembered (GetThreadPriority) and lowered ones are applied as nice values.
    ThreadObj* t = ThreadFrom(h);
    if (!t)
        return FALSE;
    t->priority = prio;
    if (prio < 0 && t->tid)
        setpriority(PRIO_PROCESS, t->tid, prio <= THREAD_PRIORITY_IDLE ? 19 : -prio * 2);
    return TRUE;
}

int WINAPI GetThreadPriority(HANDLE h)
{
    ThreadObj* t = ThreadFrom(h);
    return t ? t->priority : THREAD_PRIORITY_ERROR_RETURN;
}

BOOL WINAPI SetThreadPriorityBoost(HANDLE, BOOL)
{
    return TRUE;
}

DWORD WINAPI SetThreadIdealProcessor(HANDLE h, DWORD cpu)
{
    (void)h;
    (void)cpu;
    return 0;   // a hint only (Windows too); the scheduler places threads
}

DWORD_PTR WINAPI SetThreadAffinityMask(HANDLE h, DWORD_PTR mask)
{
    ThreadObj* t = ThreadFrom(h);
    if (!t)
        return 0;
    cpu_set_t set;
    CPU_ZERO(&set);
    for (int i = 0; i < 32; ++i)
        if (mask & (1u << i))
            CPU_SET(i, &set);
    cpu_set_t old;
    CPU_ZERO(&old);
    pthread_getaffinity_np(t->pt, sizeof(old), &old);
    if (pthread_setaffinity_np(t->pt, sizeof(set), &set) != 0)
        return 0;
    DWORD_PTR prev = 0;
    for (int i = 0; i < 32; ++i)
        if (CPU_ISSET(i, &old))
            prev |= 1u << i;
    return prev ? prev : 1;
}

BOOL WINAPI GetThreadTimes(HANDLE h, LPFILETIME created, LPFILETIME exited, LPFILETIME kernel, LPFILETIME user)
{
    ThreadObj* t = ThreadFrom(h);
    if (!t)
        return FALSE;
    clockid_t cid;
    timespec ts{};
    if (pthread_getcpuclockid(t->pt, &cid) == 0)
        clock_gettime(cid, &ts);
    unsigned long long v = (unsigned long long)ts.tv_sec * 10000000ULL + ts.tv_nsec / 100;
    if (created)
        created->dwLowDateTime = created->dwHighDateTime = 0;
    if (exited)
        exited->dwLowDateTime = exited->dwHighDateTime = 0;
    if (kernel)
        kernel->dwLowDateTime = kernel->dwHighDateTime = 0;
    if (user)
    {
        user->dwLowDateTime = (DWORD)v;
        user->dwHighDateTime = (DWORD)(v >> 32);
    }
    return TRUE;
}

VOID WINAPI GetCurrentThreadStackLimits(PULONG_PTR low, PULONG_PTR high)
{
    pthread_attr_t a;
    void* addr = nullptr;
    size_t size = 0;
    if (pthread_getattr_np(pthread_self(), &a) == 0)
    {
        pthread_attr_getstack(&a, &addr, &size);
        pthread_attr_destroy(&a);
    }
    *low = (ULONG_PTR)addr;
    *high = (ULONG_PTR)addr + size;
}

HRESULT WINAPI SetThreadDescription(HANDLE h, PCWSTR desc)
{
    String n = WideToUtf8(desc);
    ThreadObj* t = ThreadFrom(h);
    NameThread(t ? t->tid : 0, n.c_str());
    return S_OK;
}

DWORD WINAPI QueueUserAPC(PAPCFUNC fn, HANDLE h, ULONG_PTR data)
{
    ThreadObj* t = ThreadFrom(h);
    if (!t)
        return 0;
    std::lock_guard<std::mutex> l(gSync);
    t->apcs.emplace_back(fn, data);
    SignalLocked(t);   // only alertable waits on the thread itself notice; others pick it up at their next wait
    return 1;
}

VOID WINAPI Sleep(DWORD ms)
{
    if (ms == 0)
    {
        sched_yield();
        return;
    }
    if (ms == INFINITE)
        for (;;)
            pause();
    timespec ts{(time_t)(ms / 1000), (long)(ms % 1000) * 1000000L};
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
    {
    }
}

DWORD WINAPI SleepEx(DWORD ms, BOOL alertable)
{
    if (!alertable)
    {
        Sleep(ms);
        return 0;
    }
    ThreadObj* self = CurrentThreadObj(true);
    HANDLE h = ToHandle(self);
    // Wait on oneself: it ends only by the timeout or an APC.
    DWORD r = WaitForSingleObjectEx(h, ms, TRUE);
    return r == WAIT_IO_COMPLETION ? WAIT_IO_COMPLETION : 0;
}

BOOL WINAPI SwitchToThread(void)
{
    sched_yield();
    return TRUE;
}

BOOL WINAPI SetPriorityClass(HANDLE, DWORD)
{
    return TRUE;
}

// ---- handles -----------------------------------------------------------------------------------------

BOOL WINAPI CloseHandle(HANDLE h)
{
    if (h == NULL || h == INVALID_HANDLE_VALUE || h == (HANDLE)(LONG_PTR)-2)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return h == (HANDLE)(LONG_PTR)-2;
    }
    Object* o = (Object*)h;
    if (o->kind == Kind::File || o->kind == Kind::Find)
        return sk8w_CloseFileObject(o);
    Release(o);
    return TRUE;
}

BOOL WINAPI DuplicateHandle(HANDLE, HANDLE src, HANDLE, LPHANDLE out, DWORD, BOOL, DWORD options)
{
    if (!out)
        return FALSE;
    Object* o;
    if (src == (HANDLE)(LONG_PTR)-2)
        o = CurrentThreadObj(true);
    else if (src == (HANDLE)(LONG_PTR)-1)
    {
        *out = src;
        return TRUE;
    }
    else
        o = (Object*)src;
    if (!o)
        return FALSE;
    o->refs++;
    *out = ToHandle(o);
    if (options & DUPLICATE_CLOSE_SOURCE)
        CloseHandle(src);
    return TRUE;
}

// ---- system ------------------------------------------------------------------------------------------
VOID WINAPI GetSystemInfo(LPSYSTEM_INFO si)
{
    memset(si, 0, sizeof(*si));
    si->wProcessorArchitecture = PROCESSOR_ARCHITECTURE_INTEL;
    si->dwPageSize = 4096;
    si->lpMinimumApplicationAddress = (LPVOID)0x10000;
    si->lpMaximumApplicationAddress = (LPVOID)0xFFFEFFFF;
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    si->dwNumberOfProcessors = n > 0 ? (DWORD)n : 1;
    si->dwActiveProcessorMask = si->dwNumberOfProcessors >= 32 ? 0xffffffffu : ((1u << si->dwNumberOfProcessors) - 1);
    si->dwProcessorType = 586;
    si->dwAllocationGranularity = 65536;
    si->wProcessorLevel = 6;
}

VOID WINAPI GetNativeSystemInfo(LPSYSTEM_INFO si)
{
    GetSystemInfo(si);
}

VOID WINAPI ExitProcess(UINT code)
{
    exit((int)code);
}

BOOL WINAPI TerminateProcess(HANDLE h, UINT code)
{
    if (h == (HANDLE)(LONG_PTR)-1)
        _exit((int)code);
    return FALSE;
}

// ---- CRT threads -------------------------------------------------------------------------------------
struct BeginThreadArgs : MallocNew
{
    unsigned(__stdcall* start)(void*);
    void (*start2)(void*);
    void* arg;
};
static DWORD WINAPI BeginThreadEntry(LPVOID p)
{
    BeginThreadArgs a = *(BeginThreadArgs*)p;
    delete (BeginThreadArgs*)p;
    if (a.start2)
    {
        a.start2(a.arg);
        return 0;
    }
    return a.start(a.arg);
}
uintptr_t _beginthreadex(void*, unsigned stack, unsigned(__stdcall* start)(void*), void* arg, unsigned flags,
                         unsigned* id)
{
    BeginThreadArgs* a = new BeginThreadArgs{{}, start, nullptr, arg};
    DWORD tid = 0;
    HANDLE h = CreateThread(nullptr, stack, BeginThreadEntry, a, flags, &tid);
    if (id)
        *id = tid;
    return (uintptr_t)h;
}
void _endthreadex(unsigned code)
{
    ExitThread(code);
}
uintptr_t _beginthread(void(__cdecl* start)(void*), unsigned stack, void* arg)
{
    BeginThreadArgs* a = new BeginThreadArgs{{}, nullptr, start, arg};
    HANDLE h = CreateThread(nullptr, stack, BeginThreadEntry, a, 0, nullptr);
    return h ? (uintptr_t)h : (uintptr_t)-1;
}
void _endthread(void)
{
    ExitThread(0);
}
int _getpid(void)
{
    return getpid();
}

}  // extern "C"
