// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA system-wide (OS) globals, shared between all modules of the process. Ripped from UTF.

// EAOSGlobal.cpp, maintained by Avery Lee and Paul Pedriana, Maxis: a copy of the EAOSGlobal
// mechanism found in the UTF Foundation package.
//
// OS globals are process-wide globals and are shared between an EXE and DLLs. The OS global system
// works at the operating system level and has auto-discovery logic so that no pointers or init
// calls need to be made between modules for them to link their OS global systems together.
//
// Note that the interface to OS globals is a bit convoluted because the core system needs to be
// thread-safe, cross-module, and independent of app-level allocators. For objects for which order
// of initialization is clearer, EASingleton is probably a better choice.

#include "rw/core/sharedglobal/detail/eaosglobal.h"

#include <new>

#pragma warning(push, 1)
#include <tchar.h>
#include <xtl.h>
#if defined(SK8_PC)
#include <stdio.h>
#endif
#pragma warning(pop)

#pragma warning(push)
#pragma warning(disable: 4355)          // warning C4355: 'this' : used in base member initializer list

namespace {
    // For Win32, we need a custom mutex because the OSGlobal system is used
    // by the shared allocator system before static ctors run, and that is too
    // early to use EAThread's mutex (it uses some static structures in debug).
    /// Critical-section mutex of the OS global manager.
    class Win32Mutex {
    public:
        // 0x833BC820
#line 64
        Win32Mutex() {
            InitializeCriticalSection(&mLock);
        }

        // 0x833BC850
#line 68
        ~Win32Mutex() {
            DeleteCriticalSection(&mLock);  // a no-op on Xbox 360
        }

        // 0x833BC858
#line 72
        void Lock() {
            EnterCriticalSection(&mLock);
        }

        // 0x833BC860
#line 76
        void Unlock() {
            LeaveCriticalSection(&mLock);
        }

    private:
        CRITICAL_SECTION mLock;
    };

    typedef Win32Mutex OSGlobalListMutex;
}

namespace rw {
namespace shared_globals {
namespace internal {

// 0x833BC868
#line 96
EA::Thread::AtomicInt<unsigned int>& OSGlobalNode::OSGlobalRefCount()
{
    return *reinterpret_cast<EA::Thread::AtomicInt<unsigned int>*>(&mOSGlobalRefCount);
}

namespace {
    /// The process-wide list of OS globals, its reference count and its lock (48 bytes, allocated
    /// from the system heap by CreateOSGlobalManager).
    struct OSGlobalManager {

        // A mini implimentation of intrusive_list
        class OSGlobalList
        {
        public:
            class iterator
            {
            public:
                typedef OSGlobalNode* pointer;
                typedef OSGlobalNode& reference;

                iterator()
                {
                    // Empty
                }

                // 0x833BC870
#line 120
                explicit iterator(pointer pNode)
                    : mpNode(pNode)
                {
                    // Empty
                }

                iterator(const iterator& x)
                    : mpNode(x.mpNode)
                {
                    // Empty
                }

                // 0x833BC878
#line 132
                reference operator*() const
                {
                    return *mpNode;
                }

                pointer   operator->() const
                {
                    return mpNode;
                }

                // 0x833BC880
#line 142
                iterator& operator++()
                {
                    mpNode = mpNode->mpNext;
                    return *this;
                }

                iterator& operator--()
                {
                    mpNode = mpNode->mpPrev;
                    return *this;
                }

                bool operator==(const iterator& other) const
                {
                    return mpNode == other.mpNode;
                }

                // 0x833BC890
#line 159
                bool operator!=(const iterator& other) const
                {
                    return mpNode != other.mpNode;
                }

                pointer mpNode;
            };

            // 0x833BC8B0
#line 166
            OSGlobalList()
            {
                mAnchor.mpNext = &mAnchor;
                mAnchor.mpPrev = &mAnchor;
            }

            // 0x833BC8C0
#line 173
            void push_front(OSGlobalNode& x)
            {
                x.mpNext = mAnchor.mpNext;
                x.mpPrev = &mAnchor;
                mAnchor.mpNext = &x;
                x.mpNext->mpPrev = &x;
            }

            // 0x833BC8E0
#line 181
            iterator begin()
            {
                return iterator(mAnchor.mpNext);
            }

            // 0x833BC8F0
#line 186
            iterator end()
            {
                return iterator(&mAnchor);
            }

            // 0x833BC8F8
#line 191
            iterator locate(OSGlobalNode& x)
            {
                for(OSGlobalNode* p = mAnchor.mpNext; p != &mAnchor; p = p->mpNext)
                {
                    if(p == &x)
                        return iterator(p);
                }

                return iterator(&mAnchor);
            }

            // 0x833BC928
#line 202
            iterator erase(iterator pos)
            {
                OSGlobalNode& prev = *pos.mpNode->mpPrev;
                OSGlobalNode& next = *pos.mpNode->mpNext;
                prev.mpNext = &next;
                next.mpPrev = &prev;
                return iterator(&next);
            }

        private:
                OSGlobalNode mAnchor;
        };

        OSGlobalList            mOSGlobalList;
        EA::Thread::AtomicInt<unsigned int> mRefCount; //< Reference count so that the allocator persists as long as the last module that needs it.
        OSGlobalListMutex       mcsLock;

        OSGlobalManager();
        OSGlobalManager(const OSGlobalManager&);
       ~OSGlobalManager();

        OSGlobalManager& operator=(const OSGlobalManager&);

        // 0x833BC948
#line 225
        void Lock() {
            mcsLock.Lock();
        }

        // 0x833BC950
#line 229
        void Unlock() {
            mcsLock.Unlock();
        }

        OSGlobalNode *Find(unsigned int id);
        void Add(OSGlobalNode *p);
        void Remove(OSGlobalNode *p);
    };

    // 0x833C2EB0
#line 238
    OSGlobalManager::OSGlobalManager()
        : mRefCount(0)
    {
    }

    // 0x833BC958
#line 243
    OSGlobalManager::~OSGlobalManager() {
    }

    // 0x833BC960
#line 246
    OSGlobalNode *OSGlobalManager::Find(unsigned int id) {
        OSGlobalList::iterator it(mOSGlobalList.begin()), itEnd(mOSGlobalList.end());

        for(; it!=itEnd; ++it) {
            OSGlobalNode& node = *it;

            if (node.mOSGlobalID == id)
                return &node;
        }

        return NULL;
    }

    // 0x833BC998
#line 259
    void OSGlobalManager::Add(OSGlobalNode *p) {
        mOSGlobalList.push_front(*p);
    }

    // 0x833BC9B8
#line 263
    void OSGlobalManager::Remove(OSGlobalNode *p) {
        mOSGlobalList.erase(mOSGlobalList.locate(*p));
    }

    OSGlobalManager        *gpOSGlobalManager;
    EA::Thread::AtomicInt<unsigned int> gOSGlobalRefs;
}

namespace {

    HANDLE ghOSGlobalManagerPtrSemaphore;

    bool InitOSGlobalSystem();
    void ShutdownOSGlobalSystem();

    /**
      \brief Creates the OS global manager in the operating system heap (16-byte aligned; the
             pointer HeapAlloc returned is kept in the word before it, for HeapFree).
    */
    // 0x833C2F10
#line 285
    OSGlobalManager * CreateOSGlobalManager() {
        // Allocate the OSGlobal manager in the heap. We use the heap so that it can
        // hop between DLLs if the EXE itself doesn't use the manager. Note that this
        // must be the operating system heap and not an app-level heap (i.e. PPMalloc).
        const size_t kAlignment = 16;

        void *p = HeapAlloc(GetProcessHeap(), 0, sizeof(OSGlobalManager) + kAlignment - 1 + sizeof(void *));
        void *pAligned = (void *)(((size_t)p + sizeof(void *) + kAlignment - 1) & ~(kAlignment-1));
        ((void **)pAligned)[-1] = p;

        // Placement-new the global manager into the new memory.
        return new(pAligned) OSGlobalManager;
    }


    /**
      \brief Brings the OS global system up: finds the process's manager or creates it, and adds
             a reference to the system.
      \return  false if the manager could not be found or created.
    */
    // 0x833CB430
#line 300
    bool InitOSGlobalSystem() {
        // The following check is not thread-safe. On most platforms this isn't an
        // issue in practice because this function is called on application startup
        // and other threads won't be active. The primary concern is if the
        // memory changes that result below are visible to other processors later.
        if (!gpOSGlobalManager) {
#if defined(SK8_PC)
            // PC: named kernel objects are shared by every process of the session (on Xenon by
            // the title only), so a second RenderWare process (another game instance, a viewer
            // or test tool) would hand this one its manager pointer. The names carry the
            // process id: one manager per process, as on the console.
            char mutexName[64], semaphoreName[64];
            sprintf(mutexName, "RwGlobalMgrMutex.%lu", (unsigned long)GetCurrentProcessId());
            sprintf(semaphoreName, "RwGlobalMgr.%lu", (unsigned long)GetCurrentProcessId());
            HANDLE hMutex = CreateMutexA(NULL, FALSE, mutexName);
#else
            HANDLE hMutex = CreateMutex(NULL, FALSE, _T("RwGlobalMgrMutex"));
#endif

            if (!hMutex)
                return false;

            if (WAIT_FAILED != WaitForSingleObject(hMutex, INFINITE)) {
                // Xenon does not have memory mapping so we can't use the same technique
                // as for Win32, and lacks GetModuleHandle() so the old "get global proc
                // from main executable" trick won't work. What we do here is create
                // a semaphore whose value is the pointer to the allocator. Semaphores
                // can't hold negative values so we shift the pointer down by 4 bits
                // before storing it (it has 16 byte alignment so this is OK). Also,
                // there is no way to read a semaphore without modifying it so a mutex
                // is needed around the operation.

                // Bomb if pointers are not 32 bits, as semphore counts are only 32 bits.
                (void)sizeof(char[sizeof(void *) == 4 ? 1 : -1]);

#if defined(SK8_PC)
                ghOSGlobalManagerPtrSemaphore = CreateSemaphoreA(NULL, 0, 0x7FFFFFFF, semaphoreName);
#else
                ghOSGlobalManagerPtrSemaphore = CreateSemaphore(NULL, 0, 0x7FFFFFFF, _T("RwGlobalMgr"));
#endif

                if (ghOSGlobalManagerPtrSemaphore) {
                    const bool bSemaphoreExists = (GetLastError() == ERROR_ALREADY_EXISTS);

                    if (bSemaphoreExists) {
                        LONG ptrValue;

                        // Read the semaphore value.
                        if (ReleaseSemaphore(ghOSGlobalManagerPtrSemaphore, 1, &ptrValue)) {
                            // Undo the +1 we added to the semaphore.
                            WaitForSingleObject(ghOSGlobalManagerPtrSemaphore, INFINITE);

                            // Recover the allocator pointer from the semaphore's original value.
                            gpOSGlobalManager = (OSGlobalManager *)((size_t)ptrValue << 4);
                        }
                    } else {
                        gpOSGlobalManager = CreateOSGlobalManager();

                        // Set the semaphore to the pointer value. It was created with
                        // zero as the initial value so we add the desired value here.
                        ReleaseSemaphore(ghOSGlobalManagerPtrSemaphore, (LONG)((size_t)gpOSGlobalManager >> 4), NULL);
                    }
                }

                ++gpOSGlobalManager->mRefCount;

                ReleaseMutex(hMutex);
                CloseHandle(hMutex);
            }

            if (!gpOSGlobalManager) {
                ShutdownOSGlobalSystem();
                return false;
            }
        }

        // Every successful call adds a reference to the system, also when the manager was
        // already up (in RenderWare 1.04.02 only the call that brings it up does).
        ++gOSGlobalRefs;

        return true;
    }

    /**
      \brief Releases a reference to the OS global system. The last one destroys this module's
             reference to the manager (the manager itself when no module uses it any more) and
             closes the semaphore.
    */
    // 0x833C2F88
#line 389
    void ShutdownOSGlobalSystem() {
        if (gOSGlobalRefs.Decrement() == 0) { // If the (atomic) integer decrement results in a refcount of zero...
            if (gpOSGlobalManager) {
                if (gpOSGlobalManager->mRefCount.Decrement() == 0) {
                    gpOSGlobalManager->~OSGlobalManager();
                    HeapFree(GetProcessHeap(), 0, ((void **)gpOSGlobalManager)[-1]);
                }

                gpOSGlobalManager = NULL;
            }

            if (ghOSGlobalManagerPtrSemaphore) {
                CloseHandle(ghOSGlobalManagerPtrSemaphore);
                ghOSGlobalManagerPtrSemaphore = NULL;
            }
        }
    }
}

// 0x833CB588
#line 451
OSGlobalNode *GetOSGlobal(unsigned int id, OSGlobalFactoryPtr pFactory) {
    // bring up the OSGlobal system if we are getting called before
    // static init, i.e. allocator
    if (!InitOSGlobalSystem())
        return NULL;

    gpOSGlobalManager->Lock();

    OSGlobalNode *p = gpOSGlobalManager->Find(id);

    if (!p && pFactory) {
        p = pFactory();
        p->mOSGlobalID = id;
        p->OSGlobalRefCount() = 0;
        gpOSGlobalManager->Add(p);
    }

    if (p) {
        ++p->OSGlobalRefCount();
        ++gOSGlobalRefs;
    }

    gpOSGlobalManager->Unlock();

    return p;
}

// 0x833C3060
#line 478
bool ReleaseOSGlobal(OSGlobalNode *p) {
    gpOSGlobalManager->Lock();

    const bool shouldDestroyManager  = !gOSGlobalRefs.Decrement();
    const bool shouldDestroyOSGlobal = !--p->OSGlobalRefCount();

    if (shouldDestroyOSGlobal)
        gpOSGlobalManager->Remove(p);

    gpOSGlobalManager->Unlock();

    if (shouldDestroyManager)
        ShutdownOSGlobalSystem();

    return shouldDestroyOSGlobal;
}


// Force the OSGlobal manager to be available for the life of the app.
// It's OK if this comes up too late for some uses because GetOSGlobal()
// will bring it online earlier in that case.
namespace {
    /// Brings the OS global system up at static initialization and releases it at exit.
    struct AutoinitOSGlobalManager {
        // 0x833CB6A8
#line 501
        AutoinitOSGlobalManager() {
            InitOSGlobalSystem();
        }

        // 0x833C3148
#line 505
        ~AutoinitOSGlobalManager() {
            ShutdownOSGlobalSystem();
        }
    } gAutoinitOSGlobalManager;  // 0x841FAF18: dynamic initializer
}

} // namespace internal
} // namespace shared_globals
} // namespace rw

#pragma warning(pop)
