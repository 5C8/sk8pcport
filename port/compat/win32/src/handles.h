// handles.h - kernel objects of the POSIX Win32 subset (port/compat/win32). Internal.
#pragma once
#include <sk8win32.h>

#include <atomic>
#include <new>
#include <condition_variable>
#include <deque>
#include <list>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace sk8w {

// Everything this layer allocates comes from malloc, never from operator new: the game replaces the global
// operator new with its own allocator (scaffold memory.cpp), whose set-up calls VirtualAlloc, CreateMutex ... here.
// (On Windows kernel32 does not allocate through the program's operator new either.)
template <class T>
struct MallocAlloc
{
    typedef T value_type;
    MallocAlloc() = default;
    template <class U>
    MallocAlloc(const MallocAlloc<U>&) {}
    T* allocate(size_t n)
    {
        void* p = malloc(n * sizeof(T));
        if (!p)
            abort();
        return static_cast<T*>(p);
    }
    void deallocate(T* p, size_t) { free(p); }
    template <class U>
    bool operator==(const MallocAlloc<U>&) const { return true; }
    template <class U>
    bool operator!=(const MallocAlloc<U>&) const { return false; }
};
typedef std::basic_string<char, std::char_traits<char>, MallocAlloc<char>> String;
typedef std::basic_string<char16_t, std::char_traits<char16_t>, MallocAlloc<char16_t>> U16String;
template <class T>
using Vec = std::vector<T, MallocAlloc<T>>;
template <class T>
using List = std::list<T, MallocAlloc<T>>;
template <class T>
using Deque = std::deque<T, MallocAlloc<T>>;
template <class K, class V>
using Map = std::map<K, V, std::less<K>, MallocAlloc<std::pair<const K, V>>>;
template <class K, class V>
using HashMap = std::unordered_map<K, V, std::hash<K>, std::equal_to<K>, MallocAlloc<std::pair<const K, V>>>;

// Globals of this layer that need a constructor: made on first use and never destroyed (the game calls in here from
// its own static initialisers, before or after this layer's, and from threads still running at exit).
template <class T>
T& Persistent()
{
    alignas(T) static unsigned char storage[sizeof(T)];
    static T* p = new (storage) T();
    return *p;
}

// Kernel objects: malloc'ed too.
struct MallocNew
{
    static void* operator new(size_t n)
    {
        void* p = malloc(n);
        if (!p)
            abort();
        return p;
    }
    static void operator delete(void* p) { free(p); }
};

enum class Kind : uint32_t { Event = 0x45564E54, Mutex, Semaphore, Timer, Thread, File, Find, Module };

struct Waiter;

// Every waitable or closable object. Waitable state lives under gSync (sync.cpp).
struct Object : MallocNew
{
    Kind kind;
    std::atomic<int> refs{1};
    Vec<Waiter*> waiters;   // under gSync
    explicit Object(Kind k) : kind(k) {}
    virtual ~Object() {}
};

struct Event : Object
{
    bool manual = false, signaled = false;
    Event() : Object(Kind::Event) {}
};
struct MutexObj : Object
{
    DWORD owner = 0;
    unsigned count = 0;
    MutexObj() : Object(Kind::Mutex) {}
};
struct Semaphore : Object
{
    LONG count = 0, max = 1;
    Semaphore() : Object(Kind::Semaphore) {}
};
struct Timer : Object
{
    bool manual = false, signaled = false, armed = false;
    long long due = 0;          // monotonic ns
    long long period = 0;       // ns
    Timer() : Object(Kind::Timer) {}
};
struct ThreadObj;   // threads.cpp

// The global object lock (all waitable state) and the helpers of sync.cpp that threads.cpp and files.cpp use.
extern std::mutex gSync;
void SignalLocked(Object* o);           // wake the waiters of o (gSync held)
long long NowNs();                      // CLOCK_MONOTONIC
Object* FromHandle(HANDLE h, Kind k);   // NULL for another kind / pseudo handle
HANDLE ToHandle(Object* o);
void Release(Object* o);

// Thread bookkeeping (threads.cpp)
ThreadObj* CurrentThreadObj(bool create);
bool ThreadSignaled(ThreadObj* t);      // gSync held
void RunApcs(ThreadObj* t);             // alertable waits
bool HasApcs(ThreadObj* t);             // gSync held
DWORD ThreadIdOf(ThreadObj* t);
void NameThread(DWORD threadId, const char* name);

// Errors (errors.cpp)
DWORD ErrnoToWin32(int e);
void SetErrnoError(int e);

// Paths (files.cpp): a game path to the host path (filter, '\\' -> '/', case resolution)
bool MapPath(const char* in, bool write, String* out);
String WideToUtf8(const wchar_t* w);
U16String Utf8ToWide(const char* s);

}  // namespace sk8w
