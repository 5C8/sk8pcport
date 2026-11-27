// sync.cpp - Win32 waitable objects, waits, critical sections, SRW locks, condition variables, init once and
// TLS on POSIX (port/compat/win32, docs/linux_port.md).
//
// Waitable state (events, mutexes, semaphores, waitable timers, thread ends) lives under one lock (gSync); each
// waiting thread has its own condition variable and registers it with the objects it waits for, so a signal wakes
// only their waiters. Critical sections are recursive futex locks (no allocation, Win32 x86 size).
#include "handles.h"

#include <linux/futex.h>
#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>

namespace sk8w {

std::mutex gSync;

struct Waiter
{
    std::condition_variable cv;
};

static thread_local Waiter tWaiter;

long long NowNs()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

HANDLE ToHandle(Object* o)
{
    return (HANDLE)o;
}

static bool IsPseudo(HANDLE h)
{
    return h == NULL || h == INVALID_HANDLE_VALUE || h == (HANDLE)(LONG_PTR)-2;
}

Object* FromHandle(HANDLE h, Kind k)
{
    if (IsPseudo(h))
        return nullptr;
    Object* o = (Object*)h;
    return o->kind == k ? o : nullptr;
}

void Release(Object* o)
{
    if (o && o->refs.fetch_sub(1) == 1)
        delete o;
}

void SignalLocked(Object* o)
{
    for (Waiter* w : o->waiters)
        w->cv.notify_one();
}

static DWORD CurrentTid()
{
    return GetCurrentThreadId();
}

// ---- wait core ---------------------------------------------------------------------------------------

// Is o signalled for the calling thread? (gSync held)
static bool Ready(Object* o, DWORD tid, long long now)
{
    switch (o->kind)
    {
        case Kind::Event:
            return static_cast<Event*>(o)->signaled;
        case Kind::Mutex:
        {
            MutexObj* m = static_cast<MutexObj*>(o);
            return m->count == 0 || m->owner == tid;
        }
        case Kind::Semaphore:
            return static_cast<Semaphore*>(o)->count > 0;
        case Kind::Timer:
        {
            Timer* t = static_cast<Timer*>(o);
            if (t->armed && now >= t->due)
            {
                t->signaled = true;
                if (t->period > 0)
                    while (t->due <= now)
                        t->due += t->period;
                else
                    t->armed = false;
            }
            return t->signaled;
        }
        case Kind::Thread:
            return ThreadSignaled((ThreadObj*)o);
        default:
            return true;   // files etc.: always signalled
    }
}

// Take o after a successful wait (gSync held)
static void Consume(Object* o, DWORD tid)
{
    switch (o->kind)
    {
        case Kind::Event:
        {
            Event* e = static_cast<Event*>(o);
            if (!e->manual)
                e->signaled = false;
            break;
        }
        case Kind::Mutex:
        {
            MutexObj* m = static_cast<MutexObj*>(o);
            m->owner = tid;
            m->count++;
            break;
        }
        case Kind::Semaphore:
            static_cast<Semaphore*>(o)->count--;
            break;
        case Kind::Timer:
        {
            Timer* t = static_cast<Timer*>(o);
            if (!t->manual)
                t->signaled = false;
            break;
        }
        default:
            break;
    }
}

static long long NextTimerDue(Object* const* objs, DWORD n)
{
    long long d = 0;
    for (DWORD i = 0; i < n; ++i)
        if (objs[i]->kind == Kind::Timer)
        {
            Timer* t = static_cast<Timer*>(objs[i]);
            if (t->armed && (d == 0 || t->due < d))
                d = t->due;
        }
    return d;
}

static DWORD WaitCore(DWORD n, const HANDLE* handles, bool all, DWORD ms, bool alertable)
{
    if (n == 0 || n > MAXIMUM_WAIT_OBJECTS)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return WAIT_FAILED;
    }
    Object* objs[MAXIMUM_WAIT_OBJECTS];
    ThreadObj* self = alertable ? CurrentThreadObj(true) : nullptr;
    for (DWORD i = 0; i < n; ++i)
    {
        HANDLE h = handles[i];
        if (h == (HANDLE)(LONG_PTR)-2)
            h = (HANDLE)CurrentThreadObj(true);   // waiting on oneself never ends
        if (IsPseudo(h))
        {
            SetLastError(ERROR_INVALID_HANDLE);
            return WAIT_FAILED;
        }
        objs[i] = (Object*)h;
    }
    const DWORD tid = CurrentTid();
    const long long deadline = ms == INFINITE ? 0 : NowNs() + (long long)ms * 1000000LL;
    std::unique_lock<std::mutex> lock(gSync);
    for (;;)
    {
        const long long now = NowNs();
        if (all)
        {
            bool ok = true;
            for (DWORD i = 0; i < n && ok; ++i)
                ok = Ready(objs[i], tid, now);
            if (ok)
            {
                for (DWORD i = 0; i < n; ++i)
                    Consume(objs[i], tid);
                return WAIT_OBJECT_0;
            }
        }
        else
        {
            for (DWORD i = 0; i < n; ++i)
                if (Ready(objs[i], tid, now))
                {
                    Consume(objs[i], tid);
                    return WAIT_OBJECT_0 + i;
                }
        }
        if (self && HasApcs(self))
        {
            lock.unlock();
            RunApcs(self);
            return WAIT_IO_COMPLETION;
        }
        if (ms == 0 || (deadline && now >= deadline))
            return WAIT_TIMEOUT;
        for (DWORD i = 0; i < n; ++i)
            objs[i]->waiters.push_back(&tWaiter);
        long long wake = deadline;
        const long long timer = NextTimerDue(objs, n);
        if (timer && (!wake || timer < wake))
            wake = timer;
        if (wake)
            tWaiter.cv.wait_for(lock, std::chrono::nanoseconds(std::max(0LL, wake - now)));
        else
            tWaiter.cv.wait(lock);
        for (DWORD i = 0; i < n; ++i)
        {
            auto& v = objs[i]->waiters;
            auto it = std::find(v.begin(), v.end(), &tWaiter);
            if (it != v.end())
                v.erase(it);
        }
    }
}

}  // namespace sk8w

using namespace sk8w;

extern "C" {

DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD ms)
{
    return WaitCore(1, &h, false, ms, false);
}
DWORD WINAPI WaitForSingleObjectEx(HANDLE h, DWORD ms, BOOL alertable)
{
    return WaitCore(1, &h, false, ms, alertable != 0);
}
DWORD WINAPI WaitForMultipleObjects(DWORD n, const HANDLE* h, BOOL all, DWORD ms)
{
    return WaitCore(n, h, all != 0, ms, false);
}
DWORD WINAPI WaitForMultipleObjectsEx(DWORD n, const HANDLE* h, BOOL all, DWORD ms, BOOL alertable)
{
    return WaitCore(n, h, all != 0, ms, alertable != 0);
}

// ---- events ------------------------------------------------------------------------------------------
HANDLE WINAPI CreateEventA(LPSECURITY_ATTRIBUTES, BOOL manual, BOOL initial, LPCSTR)
{
    Event* e = new Event;
    e->manual = manual != 0;
    e->signaled = initial != 0;
    return ToHandle(e);
}
HANDLE WINAPI CreateEventW(LPSECURITY_ATTRIBUTES sa, BOOL manual, BOOL initial, LPCWSTR)
{
    return CreateEventA(sa, manual, initial, nullptr);
}
HANDLE WINAPI CreateEventExA(LPSECURITY_ATTRIBUTES sa, LPCSTR, DWORD flags, DWORD)
{
    return CreateEventA(sa, (flags & CREATE_EVENT_MANUAL_RESET) != 0, (flags & CREATE_EVENT_INITIAL_SET) != 0, nullptr);
}
BOOL WINAPI SetEvent(HANDLE h)
{
    Event* e = (Event*)FromHandle(h, Kind::Event);
    if (!e)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    std::lock_guard<std::mutex> l(gSync);
    e->signaled = true;
    SignalLocked(e);
    return TRUE;
}
BOOL WINAPI ResetEvent(HANDLE h)
{
    Event* e = (Event*)FromHandle(h, Kind::Event);
    if (!e)
    {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    std::lock_guard<std::mutex> l(gSync);
    e->signaled = false;
    return TRUE;
}
BOOL WINAPI PulseEvent(HANDLE h)
{
    // Approximation: wake the current waiters (they see the event set), then reset.
    Event* e = (Event*)FromHandle(h, Kind::Event);
    if (!e)
        return FALSE;
    {
        std::lock_guard<std::mutex> l(gSync);
        e->signaled = true;
        SignalLocked(e);
    }
    sched_yield();
    std::lock_guard<std::mutex> l(gSync);
    e->signaled = false;
    return TRUE;
}

// ---- mutexes -----------------------------------------------------------------------------------------
HANDLE WINAPI CreateMutexA(LPSECURITY_ATTRIBUTES, BOOL owner, LPCSTR)
{
    MutexObj* m = new MutexObj;
    if (owner)
    {
        m->owner = CurrentTid();
        m->count = 1;
    }
    return ToHandle(m);
}
HANDLE WINAPI CreateMutexW(LPSECURITY_ATTRIBUTES sa, BOOL owner, LPCWSTR)
{
    return CreateMutexA(sa, owner, nullptr);
}
HANDLE WINAPI OpenMutexA(DWORD, BOOL, LPCSTR)
{
    SetLastError(ERROR_FILE_NOT_FOUND);
    return NULL;
}
BOOL WINAPI ReleaseMutex(HANDLE h)
{
    MutexObj* m = (MutexObj*)FromHandle(h, Kind::Mutex);
    if (!m)
        return FALSE;
    std::lock_guard<std::mutex> l(gSync);
    if (m->count == 0 || m->owner != CurrentTid())
    {
        SetLastError(ERROR_NOT_OWNER);
        return FALSE;
    }
    if (--m->count == 0)
    {
        m->owner = 0;
        SignalLocked(m);
    }
    return TRUE;
}

// ---- semaphores --------------------------------------------------------------------------------------
HANDLE WINAPI CreateSemaphoreA(LPSECURITY_ATTRIBUTES, LONG initial, LONG maximum, LPCSTR)
{
    Semaphore* s = new Semaphore;
    s->count = initial;
    s->max = maximum;
    return ToHandle(s);
}
HANDLE WINAPI CreateSemaphoreW(LPSECURITY_ATTRIBUTES sa, LONG initial, LONG maximum, LPCWSTR)
{
    return CreateSemaphoreA(sa, initial, maximum, nullptr);
}
HANDLE WINAPI OpenSemaphoreA(DWORD, BOOL, LPCSTR)
{
    SetLastError(ERROR_FILE_NOT_FOUND);
    return NULL;
}
BOOL WINAPI ReleaseSemaphore(HANDLE h, LONG n, LPLONG prev)
{
    Semaphore* s = (Semaphore*)FromHandle(h, Kind::Semaphore);
    if (!s || n <= 0)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    std::lock_guard<std::mutex> l(gSync);
    if (prev)
        *prev = s->count;
    if (s->count + n > s->max)
    {
        SetLastError(ERROR_TOO_MANY_POSTS);
        return FALSE;
    }
    s->count += n;
    SignalLocked(s);
    return TRUE;
}

// ---- waitable timers ---------------------------------------------------------------------------------
HANDLE WINAPI CreateWaitableTimerA(LPSECURITY_ATTRIBUTES, BOOL manual, LPCSTR)
{
    Timer* t = new Timer;
    t->manual = manual != 0;
    return ToHandle(t);
}
HANDLE WINAPI CreateWaitableTimerExW(LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD flags, DWORD)
{
    Timer* t = new Timer;
    t->manual = (flags & CREATE_WAITABLE_TIMER_MANUAL_RESET) != 0;
    return ToHandle(t);
}
BOOL WINAPI SetWaitableTimer(HANDLE h, const LARGE_INTEGER* due, LONG period, PTIMERAPCROUTINE, LPVOID, BOOL)
{
    Timer* t = (Timer*)FromHandle(h, Kind::Timer);
    if (!t || !due)
        return FALSE;
    long long when;
    if (due->QuadPart < 0)
        when = NowNs() + (-due->QuadPart) * 100;   // relative, 100 ns units
    else
    {
        // absolute FILETIME (UTC): convert through the realtime clock
        timespec rt;
        clock_gettime(CLOCK_REALTIME, &rt);
        const long long nowFt = ((long long)rt.tv_sec * 10000000LL + rt.tv_nsec / 100) + 116444736000000000LL;
        when = NowNs() + (due->QuadPart - nowFt) * 100;
    }
    std::lock_guard<std::mutex> l(gSync);
    t->due = when;
    t->period = (long long)period * 1000000LL;
    t->armed = true;
    t->signaled = false;
    SignalLocked(t);   // waiters recompute their wake-up time
    return TRUE;
}
BOOL WINAPI CancelWaitableTimer(HANDLE h)
{
    Timer* t = (Timer*)FromHandle(h, Kind::Timer);
    if (!t)
        return FALSE;
    std::lock_guard<std::mutex> l(gSync);
    t->armed = false;
    return TRUE;
}

// ---- critical sections: recursive futex locks --------------------------------------------------------
static inline long Futex(volatile LONG* addr, int op, int val, const timespec* ts = nullptr)
{
    return syscall(SYS_futex, (int*)addr, op | FUTEX_PRIVATE_FLAG, val, ts, nullptr, 0);
}

VOID WINAPI InitializeCriticalSection(LPCRITICAL_SECTION cs)
{
    memset(cs, 0, sizeof(*cs));
    cs->SpinCount = 400;
}
BOOL WINAPI InitializeCriticalSectionAndSpinCount(LPCRITICAL_SECTION cs, DWORD spin)
{
    InitializeCriticalSection(cs);
    cs->SpinCount = spin & 0xffffff;
    return TRUE;
}
BOOL WINAPI InitializeCriticalSectionEx(LPCRITICAL_SECTION cs, DWORD spin, DWORD)
{
    return InitializeCriticalSectionAndSpinCount(cs, spin);
}
DWORD WINAPI SetCriticalSectionSpinCount(LPCRITICAL_SECTION cs, DWORD spin)
{
    DWORD old = (DWORD)cs->SpinCount;
    cs->SpinCount = spin & 0xffffff;
    return old;
}
VOID WINAPI EnterCriticalSection(LPCRITICAL_SECTION cs)
{
    const DWORD tid = CurrentTid();
    if ((DWORD)(ULONG_PTR)cs->OwningThread == tid)
    {
        cs->RecursionCount++;
        return;
    }
    LONG c = 0;
    if (!__atomic_compare_exchange_n(&cs->LockCount, &c, 1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
    {
        for (ULONG_PTR i = 0; i < cs->SpinCount; ++i)
        {
            __builtin_ia32_pause();
            c = 0;
            if (__atomic_load_n(&cs->LockCount, __ATOMIC_RELAXED) == 0 &&
                __atomic_compare_exchange_n(&cs->LockCount, &c, 1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
                goto owned;
        }
        // Drepper's mutex: 2 = locked with waiters
        if (c != 2)
            c = __atomic_exchange_n(&cs->LockCount, 2, __ATOMIC_ACQUIRE);
        while (c != 0)
        {
            Futex(&cs->LockCount, FUTEX_WAIT, 2);
            c = __atomic_exchange_n(&cs->LockCount, 2, __ATOMIC_ACQUIRE);
        }
    }
owned:
    cs->OwningThread = (HANDLE)(ULONG_PTR)tid;
    cs->RecursionCount = 1;
}
BOOL WINAPI TryEnterCriticalSection(LPCRITICAL_SECTION cs)
{
    const DWORD tid = CurrentTid();
    if ((DWORD)(ULONG_PTR)cs->OwningThread == tid)
    {
        cs->RecursionCount++;
        return TRUE;
    }
    LONG c = 0;
    if (!__atomic_compare_exchange_n(&cs->LockCount, &c, 1, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
        return FALSE;
    cs->OwningThread = (HANDLE)(ULONG_PTR)tid;
    cs->RecursionCount = 1;
    return TRUE;
}
VOID WINAPI LeaveCriticalSection(LPCRITICAL_SECTION cs)
{
    if (--cs->RecursionCount > 0)
        return;
    cs->OwningThread = 0;
    if (__atomic_exchange_n(&cs->LockCount, 0, __ATOMIC_RELEASE) == 2)
        Futex(&cs->LockCount, FUTEX_WAKE, 1);
}
VOID WINAPI DeleteCriticalSection(LPCRITICAL_SECTION cs)
{
    (void)cs;
}

// ---- SRW locks / condition variables: pthread objects behind the pointer-sized slot -------------------
static pthread_rwlock_t* Rw(PSRWLOCK l)
{
    pthread_rwlock_t* p = (pthread_rwlock_t*)__atomic_load_n(&l->Ptr, __ATOMIC_ACQUIRE);
    if (p)
        return p;
    pthread_rwlock_t* n = (pthread_rwlock_t*)malloc(sizeof(pthread_rwlock_t));
    pthread_rwlock_init(n, nullptr);
    void* expected = nullptr;
    if (__atomic_compare_exchange_n(&l->Ptr, &expected, (void*)n, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return n;
    pthread_rwlock_destroy(n);
    free(n);
    return (pthread_rwlock_t*)expected;
}
VOID WINAPI InitializeSRWLock(PSRWLOCK l)
{
    l->Ptr = nullptr;
}
VOID WINAPI AcquireSRWLockExclusive(PSRWLOCK l)
{
    pthread_rwlock_wrlock(Rw(l));
}
VOID WINAPI ReleaseSRWLockExclusive(PSRWLOCK l)
{
    pthread_rwlock_unlock(Rw(l));
}
VOID WINAPI AcquireSRWLockShared(PSRWLOCK l)
{
    pthread_rwlock_rdlock(Rw(l));
}
VOID WINAPI ReleaseSRWLockShared(PSRWLOCK l)
{
    pthread_rwlock_unlock(Rw(l));
}
BOOLEAN WINAPI TryAcquireSRWLockExclusive(PSRWLOCK l)
{
    return pthread_rwlock_trywrlock(Rw(l)) == 0;
}

// pthread condition variables (no allocation through operator new: handles.h). Wakeups are not lost: a waiter
// takes the variable's mutex before it releases the caller's lock, a waker signals under the same mutex.
struct CondVar : MallocNew
{
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t c;
    CondVar()
    {
        pthread_condattr_t a;
        pthread_condattr_init(&a);
        pthread_condattr_setclock(&a, CLOCK_MONOTONIC);
        pthread_cond_init(&c, &a);
        pthread_condattr_destroy(&a);
    }
};
static CondVar* Cv(PCONDITION_VARIABLE c)
{
    CondVar* p = (CondVar*)__atomic_load_n(&c->Ptr, __ATOMIC_ACQUIRE);
    if (p)
        return p;
    CondVar* n = new CondVar;
    void* expected = nullptr;
    if (__atomic_compare_exchange_n(&c->Ptr, &expected, (void*)n, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return n;
    delete n;
    return (CondVar*)expected;
}
VOID WINAPI InitializeConditionVariable(PCONDITION_VARIABLE c)
{
    c->Ptr = nullptr;
}
// Waits on cv after `release` gave up the caller's lock; `reacquire` takes it back. false = timed out.
extern "C++" template <class Release, class Reacquire>
static bool CvWait(CondVar* cv, DWORD ms, Release release, Reacquire reacquire)
{
    pthread_mutex_lock(&cv->m);
    release();
    int r = 0;
    if (ms == INFINITE)
        r = pthread_cond_wait(&cv->c, &cv->m);
    else
    {
        timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        long long ns = (long long)ts.tv_nsec + (long long)(ms % 1000) * 1000000LL;
        ts.tv_sec += ms / 1000 + (time_t)(ns / 1000000000LL);
        ts.tv_nsec = (long)(ns % 1000000000LL);
        r = pthread_cond_timedwait(&cv->c, &cv->m, &ts);
    }
    pthread_mutex_unlock(&cv->m);
    reacquire();
    if (r == ETIMEDOUT)
    {
        SetLastError(ERROR_TIMEOUT);
        return false;
    }
    return true;
}
BOOL WINAPI SleepConditionVariableCS(PCONDITION_VARIABLE c, PCRITICAL_SECTION cs, DWORD ms)
{
    // A recursively held section is released fully, as Win32 does.
    LONG depth = cs->RecursionCount;
    return CvWait(
        Cv(c), ms,
        [&] {
            cs->RecursionCount = 1;
            LeaveCriticalSection(cs);
        },
        [&] {
            EnterCriticalSection(cs);
            cs->RecursionCount = depth;
        });
}
BOOL WINAPI SleepConditionVariableSRW(PCONDITION_VARIABLE c, PSRWLOCK l, DWORD ms, ULONG flags)
{
    const bool shared = (flags & 1) != 0;
    return CvWait(
        Cv(c), ms, [&] { shared ? ReleaseSRWLockShared(l) : ReleaseSRWLockExclusive(l); },
        [&] { shared ? AcquireSRWLockShared(l) : AcquireSRWLockExclusive(l); });
}
VOID WINAPI WakeConditionVariable(PCONDITION_VARIABLE c)
{
    CondVar* cv = Cv(c);
    pthread_mutex_lock(&cv->m);
    pthread_cond_signal(&cv->c);
    pthread_mutex_unlock(&cv->m);
}
VOID WINAPI WakeAllConditionVariable(PCONDITION_VARIABLE c)
{
    CondVar* cv = Cv(c);
    pthread_mutex_lock(&cv->m);
    pthread_cond_broadcast(&cv->c);
    pthread_mutex_unlock(&cv->m);
}

// ---- init once ---------------------------------------------------------------------------------------
BOOL WINAPI InitOnceExecuteOnce(PINIT_ONCE once, PINIT_ONCE_FN fn, PVOID param, LPVOID* context)
{
    // Ptr: 0 = not run, 1 = running, 2 | (context) = done (context keeps its low bits clear, as on Win32)
    static std::mutex m;
    if (((ULONG_PTR)__atomic_load_n(&once->Ptr, __ATOMIC_ACQUIRE) & 3) == 2)
    {
        if (context)
            *context = (LPVOID)((ULONG_PTR)once->Ptr & ~(ULONG_PTR)3);
        return TRUE;
    }
    std::lock_guard<std::mutex> l(m);
    if (((ULONG_PTR)once->Ptr & 3) != 2)
    {
        PVOID ctx = nullptr;
        if (!fn(once, param, &ctx))
            return FALSE;
        __atomic_store_n(&once->Ptr, (PVOID)(((ULONG_PTR)ctx & ~(ULONG_PTR)3) | 2), __ATOMIC_RELEASE);
    }
    if (context)
        *context = (LPVOID)((ULONG_PTR)once->Ptr & ~(ULONG_PTR)3);
    return TRUE;
}

// ---- TLS ---------------------------------------------------------------------------------------------
DWORD WINAPI TlsAlloc(void)
{
    pthread_key_t k;
    if (pthread_key_create(&k, nullptr) != 0)
        return TLS_OUT_OF_INDEXES;
    return (DWORD)k;
}
BOOL WINAPI TlsFree(DWORD i)
{
    return pthread_key_delete((pthread_key_t)i) == 0;
}
LPVOID WINAPI TlsGetValue(DWORD i)
{
    SetLastError(ERROR_SUCCESS);
    return pthread_getspecific((pthread_key_t)i);
}
BOOL WINAPI TlsSetValue(DWORD i, LPVOID v)
{
    return pthread_setspecific((pthread_key_t)i, v) == 0;
}

}  // extern "C"
