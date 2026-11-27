// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::XAllocator: the game's memory manager. It sets up the heaps and memory categories the
/// application describes, routes allocations to the small block allocator, the heaps or physical
/// memory, keeps per-heap and per-category statistics, and hands out container allocators.
///
/// The asserts pass __LINE__ to FailAssert, and the binary has those numbers: the #line directives
/// in front of them put them on the lines of the shipped file.

#include "xcore/impl/xallocator.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/dynamicsoa.h"
#include "xcore/impl/imemlog.h"
#include "xcore/impl/print.h"
#include "cheap.h"
#include "nonlocalallocator.h"
#include "physicalstompallocator.h"
#include "stompallocator.h"
#include "stompallocatorlite.h"
#include "EASTL/fixed_vector.h"
#include "eathread/eathread.h"
#include "eathread/eathread_mutex.h"
#include "rw/core/memory/memoryalignedfunctions.h"
#include "rw/core/memory/memoryfunctions.h"
#include "rw/core/resource/resourceallocatorregistry.h"

#include <new>
#include <stdio.h>
#include <string.h>
#include <xtl.h>

#if defined(SK8_PC)
#include "sk8pc/guardalloc.h"
#endif

namespace xcore {

/// The state behind XAllocator: the heaps and categories the application set up, the allocators
/// handed out per category and for containers, the small block allocator and the totals.
class XAllocator::Internal
{
public:
    class CategoryAllocator : public Allocator, public rw::IResourceAllocator
    {
        MemCategoryID mMemCatID;
        unsigned int mMemFlagsMask;
        unsigned int mMemFlagsOR;
        XAllocator::Internal *mXAllocatorInternal;
        XVectorAllocator mXVectorAllocator;

    public:
        CategoryAllocator();

        void SetCatgory(MemCategoryID catID);

        void SetMemFlagMask(unsigned int flags_mask, unsigned int flags_or);

        void SetXAllocatorInternal(XAllocator::Internal *pXAllocatorInternal);

        virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags);

        virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset);

        virtual void Free(void *block, unsigned int size);

        virtual unsigned int GetBlockSize(void *ptr);

        virtual void *GetContainerId() const;

        virtual rw::Resource DoAllocate(const rw::ResourceDescriptor &rd, const char *debug_name);

        virtual void DoFree(const rw::Resource &resource);

        XVectorAllocator &GetVectorAllocator();
    };

    class ContainerAllocator : public Allocator
    {
    protected:
        char mAllocatorBuf[1320];
        EA::Allocator::GeneralAllocator *mAllocator;
        void *mContainerId;
        unsigned int mActiveAllocs;
        bool mInUse;
        unsigned int mSize;

    public:
        ContainerAllocator();

        virtual ~ContainerAllocator();

        void AllocateContainer();

        void FreeContainer();

        void SetInUse(bool inUse);

        bool InUse() const;

        unsigned int GetActiveAllocs() const;

        virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags);

        virtual void *Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset);

        virtual void Free(void *block, unsigned int size);

        virtual unsigned int GetBlockSize(void *ptr);

        virtual void *GetContainerId() const;

        virtual unsigned int GetContainerSize() const;
    };

    class LargeContainerAllocator : public XAllocator::Internal::ContainerAllocator
    {
    public:
        LargeContainerAllocator();

        virtual ~LargeContainerAllocator();
    };

    class SmallContainerAllocator : public XAllocator::Internal::ContainerAllocator
    {
    public:
        SmallContainerAllocator();

        virtual ~SmallContainerAllocator();
    };

    struct tHeapSetupData
    {
        IHeap *mHeapAllocator;
        tHeapInfo mHeapInfo;
    };

    typedef eastl::fixed_vector<XAllocator::Internal::tHeapSetupData,16,1,eastl::allocator> cHeapSetupDataList;
    struct tCategorySetupData
    {
        XAllocator::Internal::tHeapSetupData *mHeapSetupData[2];
        XAllocator::Internal::CategoryAllocator mCategoryAllocator;
        tCategoryInfo mCategoryInfo;
    };

    typedef eastl::fixed_vector<XAllocator::Internal::tCategorySetupData,64,1,eastl::allocator> cCategorySetupDataList;
private:
    // XAllocator constructs and destroys its Internal and reads the totals and the small block allocator.
    friend class XAllocator;

    eastl::fixed_vector<XAllocator::Internal::tHeapSetupData,16,1,eastl::allocator> mHeapSetupDataList;
    unsigned int mNumHeapIDs;
    eastl::fixed_vector<XAllocator::Internal::tCategorySetupData,64,1,eastl::allocator> mCategorySetupDataList;
    unsigned int mNumCategoryIDs;
    volatile unsigned int mTotalNumAllocs;
    volatile unsigned int mTotalNumFrees;
    volatile unsigned int mTotalAllocSize;
    volatile unsigned int mTotalFreeSize;
    IMemLog *mMemLog;
    void (*mpAllocFailureFunction)(const char *, unsigned int, unsigned int, unsigned int, void *);
    void *mpAllocFailureUserPtr;
    bool (*mpMemLogFilterFunction)(MemCategoryID, unsigned int, void *);
    void *mpMemLogFilterUserPtr;
    XAllocator::Internal::ContainerAllocator mDefaultContainerAllocator;
    XAllocator::Internal::SmallContainerAllocator mSmallContainerAllocator;
    XAllocator::Internal::LargeContainerAllocator mLargeContainerAllocator;
    EA::Allocator::DynamicSmallOjbectAllocator mSmallBlockAllocator;
    mutable EA::Thread::Mutex mMutex;   // locked by the const Validate/GetCategory/GetContainerSize too

public:
    MemCategoryID AddCategory(tCategorySetup *category_setup);

    MemCategoryID GetCategoryID(const char *name);

    unsigned int GetNumCategories() const;

    const tCategoryInfo *GetCategoryInfo(MemCategoryID catID) const;

    unsigned int GetNumHeaps() const;

    const tHeapInfo *GetHeapInfo(unsigned int heapID) const;

    const char *GetHeapName(unsigned int heapID) const;

    unsigned int GetHeapSize(unsigned int heapID) const;

    unsigned int GetHeapSizeAlloced(unsigned int heapID) const;

    unsigned int GetHeapHighWaterSize(unsigned int heapID) const;

    void SetMemLog(IMemLog *memLog);

    const IMemLog *GetMemLog();

    void *Alloc(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    void *Alloc(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags);

    void Free(void *block, unsigned int size);

    unsigned int GetBlockSize(void *ptr);

    rw::Resource DoAllocate(MemCategoryID catID, const rw::ResourceDescriptor &rd, const char *debug_name, unsigned int flags);

    void DoFree(const rw::Resource &resource);

    rw::IResourceAllocator &GetResourceAllocator(MemCategoryID catID);

    Allocator &GetCoreAllocator(MemCategoryID catID);

    void SetAsDefaultAllocator();

    void UnsetAsDefaultAllocator();

    Allocator *AcquireContainerAllocator();

    void ReleaseContainerAllocator();

    Allocator *AcquireSmallContainerAllocator();

    void ReleaseSmallContainerAllocator();

    Allocator *AcquireLargeContainerAllocator();

    void ReleaseLargeContainerAllocator();

    void SwapContainerAllocator();

    unsigned int GetContainerSize() const;

    XVectorAllocator &GetVectorAllocator(MemCategoryID catID);

    void SetAllocFailureFunction(void (*pAllocFailureFunction)(const char *, unsigned int, unsigned int, unsigned int, void *), void *pAllocFailureUser);

    void PrintHeapStats(bool bVerbose);

    void PrintCategoryStats(bool bVerbose);

    bool Validate(const void *ptr) const;

    bool ValidateHeap(eMemType memType);

    bool ValidateHeaps();

    MemCategoryID GetCategory(const void *ptr) const;

    void SetMemLogFilterFunction(bool (*pMemLogFilter)(MemCategoryID, unsigned int, void *), void *pContent);

private:
    Internal();

    virtual ~Internal();

    void AddHeap(const char *name, unsigned int heapID, unsigned int heapSize, eHeapType heapType);

    void InitHeaps();

    void ActivateHeaps();

    void PurgeHeaps();

    XAllocator::Internal::tCategorySetupData *GetCategorySetupData(void *mem);

    XAllocator::Internal::tCategorySetupData *GetCategorySetupData(MemCategoryID catID);

    IHeap *GetHeap(void *mem, eMemType memType);

    void *AllocHeapMem(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    void FreeHeapMem(void *mem);

    void *AllocPhysicalMem(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    void FreePhysicalMem(void *mem);

    static bool _MallocFailed(IHeap *pIHeap, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable, void *pContext);

    bool MallocFailed(IHeap *pIHeap, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable);

    static void *_RwMalloc(unsigned int size, const char *filename, int line);

    static void *_RwRealloc(void *mem, unsigned int newSize, const char *filename, int line);

    static void *_RwMallocAligned(unsigned int size, unsigned int alignment, const char *filename, int line);

    static void *_RwReallocAligned(void *mem, unsigned int newSize, unsigned int alignment, const char *filename, int line);

    static void _RwFree(void *mem);

    static void _RwFreeAligned(void *mem);

    void LogAlloc(MemCategoryID catID, eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize);

    void LogFree(MemCategoryID catID, eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize);
};

} // namespace xcore

/// Allocation flags XAllocator acts on, besides EA::Allocator::MEM_PERM and xcore::kMB_ALLOW_FAIL.
enum
{
    kMemFlagPhysical = 0x002,       ///< Physical (GPU) memory, from the category's physical heap.
    kMemFlagClear = 0x100,          ///< Clear the new block to zero.
    kMemFlagNoSmallBlock = 0x400    ///< Not from the small block allocator.
};

/// Sizes and limits of the allocator.
enum
{
    kMaxHeaps = 16,                     ///< Capacity of cHeapSetupDataList.
    kMaxCategories = 64,                ///< Capacity of cCategorySetupDataList.
    kHeapObjectSize = 1648,             ///< Room for the largest heap object (StompAllocatorLite).
    kSmallBlockHeapSize = 0x1500000,    ///< Memory of the small block allocator (21 MB).
    kSmallBlockPageSize = 0x8000,       ///< Its page size, which its memory is aligned to.
    kDefaultContainerSize = 0x1000000,  ///< Memory of the default container allocator (16 MB).
    kSmallContainerSize = 0x500000,     ///< Memory of the small container allocator (5 MB).
    kLargeContainerSize = 0xB00000,     ///< Memory of the large container allocator (11 MB).
    kPhysicalHeapAlign = 0x10000,       ///< Physical heaps start and end on 64 KB boundaries.
    kPhysicalMemoryReserve = 0xD00000,  ///< Free physical memory left to the system (13 MB).
    kPhysicalAddressMask = 0x1FFFFFFF   ///< The physical address in a physical memory pointer.
};

/// The size of a physical heap that takes all the physical memory the other heaps leave.
enum { kHeapSizeRemaining = 0xFFFFFFFF };

#if defined(EA_PLATFORM_XENON)

/// Physical memory is mapped at 0x80000000 and above, the heaps' virtual memory below.
#define XALLOCATOR_IS_PHYSICAL(ptr) ((reinterpret_cast<unsigned int>(ptr) & 0x80000000) != 0)

/// Memory of a heap in virtual memory (large pages).
#define XALLOCATOR_VIRTUAL_ALLOC(size) VirtualAllocEx(NULL, NULL, (size), MEM_LARGE_PAGES | MEM_COMMIT, PAGE_READWRITE)

#else // PC port

/// "Physical" memory is only a category off the console: it is ordinary memory handed out by
/// XPhysicalAlloc (port/platform/xmemory.cpp), which remembers its ranges. The address has no
/// tell-tale bit, so the platform layer answers.
#define XALLOCATOR_IS_PHYSICAL(ptr) (Sk8IsPhysicalAddress(ptr) != 0)

/// Memory of a heap in virtual memory. Large pages need a privilege on desktop Windows and the
/// console's VirtualAllocEx takes no process handle, so this is a plain reserve + commit of the
/// same size.
#define XALLOCATOR_VIRTUAL_ALLOC(size) VirtualAlloc(NULL, (size), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)

/// The console has 512 MB in all; what XPhysicalAlloc could give the title at this point was
/// that minus the executable, the system and the virtual heaps created above. A PC reports
/// gigabytes of available memory, which a 32-bit process cannot even address, so the amount
/// measured below is capped to keep the heap layout (fixed heaps + "remaining" heap) in the
/// console's proportions.
enum { kPCPhysicalMemoryLimit = 0x18000000 };    // 384 MB

#endif

static const unsigned int kGuardValue = 0xdeadbeefu;

/// No container (ContainerAllocator::mContainerId when it has no memory).
static void *const kInvalidContainerId = NULL;

/// Allocations made by the calling thread: their number and their total size.
static __declspec(thread) unsigned int sThreadAllocs;
static __declspec(thread) unsigned int sThreadBytesAllocated;

/// The memory XAllocator constructs its Internal in.
static __declspec(align(16)) char _staticBuffer[sizeof(xcore::XAllocator::Internal)];

/// The memory InitHeaps constructs the heap objects in, one buffer per heap.
static __declspec(align(16)) char _staticClassMemBuffers[kMaxHeaps][kHeapObjectSize];

namespace xcore {

const MemCategoryID kMemCategoryID_Undefined(kMemCategoryIndex_Undefined);
const MemCategoryID kMemCategoryID_Default(0u);

// The application describes the heaps and categories to set up (scaffold's MemCategoryMap
// implements these): each call returns the next one, NULL after the last.
tHeapSetup *GetNextHeapSetup();
tCategorySetup *GetNextCategorySetup();

} // namespace xcore

// 0x83910EF8
unsigned int &GetThreadAllocsRef()
{
    return sThreadAllocs;
}

// 0x83910F08
unsigned int &GetThreadBytesAllocatedRef()
{
    return sThreadBytesAllocated;
}

namespace xcore {

// 0x83910F18
unsigned int XAllocator::Internal::GetNumCategories() const
{
    return mNumCategoryIDs;
}

// 0x839153A0
const tCategoryInfo *XAllocator::Internal::GetCategoryInfo(MemCategoryID catID) const
{
    return &mCategorySetupDataList.at(catID.GetID()).mCategoryInfo;
}

// 0x83910F20
unsigned int XAllocator::Internal::GetNumHeaps() const
{
    return mNumHeapIDs;
}

// 0x839153C8
const tHeapInfo *XAllocator::Internal::GetHeapInfo(unsigned int heapID) const
{
    if (heapID >= mNumHeapIDs)
        return NULL;
    return &mHeapSetupDataList.at(heapID).mHeapInfo;
}

// 0x83915410
const char *XAllocator::Internal::GetHeapName(unsigned int heapID) const
{
    if (heapID >= mNumHeapIDs)
        return NULL;
    return mHeapSetupDataList.at(heapID).mHeapInfo.mName;
}

// 0x83915458
unsigned int XAllocator::Internal::GetHeapSize(unsigned int heapID) const
{
    if (heapID >= mNumHeapIDs)
        return 0;
    return mHeapSetupDataList.at(heapID).mHeapAllocator->GetHeapSize();
}

// 0x839154B0
unsigned int XAllocator::Internal::GetHeapSizeAlloced(unsigned int heapID) const
{
    if (heapID >= mNumHeapIDs)
        return 0;
    return mHeapSetupDataList.at(heapID).mHeapAllocator->GetSizeAlloced();
}

// 0x83915508
unsigned int XAllocator::Internal::GetHeapHighWaterSize(unsigned int heapID) const
{
    if (heapID >= mNumHeapIDs)
        return 0;
    return mHeapSetupDataList.at(heapID).mHeapAllocator->GetHighWaterSize();
}

// 0x83910F28
void XAllocator::Internal::SetMemLog(IMemLog *memLog)
{
    mMemLog = memLog;
}

// 0x83910F30
const IMemLog *XAllocator::Internal::GetMemLog()
{
    return mMemLog;
}

// 0x83915560
rw::IResourceAllocator &XAllocator::Internal::GetResourceAllocator(MemCategoryID catID)
{
    return mCategorySetupDataList.at(catID.GetID()).mCategoryAllocator;
}

// 0x83915598
Allocator &XAllocator::Internal::GetCoreAllocator(MemCategoryID catID)
{
    return mCategorySetupDataList.at(catID.GetID()).mCategoryAllocator;
}

// 0x839155C0
XVectorAllocator &XAllocator::Internal::GetVectorAllocator(MemCategoryID catID)
{
    return mCategorySetupDataList.at(catID.GetID()).mCategoryAllocator.GetVectorAllocator();
}

// 0x83918B98
XAllocator::Internal::CategoryAllocator::CategoryAllocator()
    : mMemCatID(kMemCategoryID_Undefined)
    , mMemFlagsMask(0xFFFFFFFF)
    , mMemFlagsOR(0)
    , mXAllocatorInternal(NULL)
{
}

// 0x83910F38
void XAllocator::Internal::CategoryAllocator::SetCatgory(MemCategoryID catID)
{
    mMemCatID = catID;
}

// 0x83910F40
void XAllocator::Internal::CategoryAllocator::SetMemFlagMask(unsigned int flags_mask, unsigned int flags_or)
{
    mMemFlagsMask = flags_mask;
    mMemFlagsOR = flags_or;
}

// 0x83910F50
void XAllocator::Internal::CategoryAllocator::SetXAllocatorInternal(XAllocator::Internal *pXAllocatorInternal)
{
    mXAllocatorInternal = pXAllocatorInternal;
}

// 0x83918BE8
void *XAllocator::Internal::CategoryAllocator::GetContainerId() const
{
    return NULL;
}

/**
  \brief The category's vector allocator, which allocates through this allocator.
  \return  The vector allocator, its core allocator (re)set to this.
*/
// 0x83910F58
XVectorAllocator &XAllocator::Internal::CategoryAllocator::GetVectorAllocator()
{
    mXVectorAllocator.SetCoreAllocator(static_cast<Allocator *>(this));
    return mXVectorAllocator;
}

// 0x83910F68
void XAllocator::Internal::ContainerAllocator::SetInUse(bool inUse)
{
    mInUse = inUse;
}

// 0x83910F70
bool XAllocator::Internal::ContainerAllocator::InUse() const
{
    return mInUse;
}

// 0x83910F78
unsigned int XAllocator::Internal::ContainerAllocator::GetActiveAllocs() const
{
    return mActiveAllocs;
}

// 0x83916B80
void *XAllocator::Internal::ContainerAllocator::GetContainerId() const
{
    return mContainerId;
}

// 0x83916B88
unsigned int XAllocator::Internal::ContainerAllocator::GetContainerSize() const
{
    return mSize;
}

// 0x839155F0
XAllocator::Internal::LargeContainerAllocator::~LargeContainerAllocator()
{
}

// 0x83915600
XAllocator::Internal::SmallContainerAllocator::~SmallContainerAllocator()
{
}

/**
  \brief Reports an allocation to the memory log, if there is one and the filter function (if
         any) accepts it. The log is called with the allocator's mutex released.
*/
// 0x83910F80
void XAllocator::Internal::LogAlloc(MemCategoryID catID, eMemType memType, const char *categoryName, const char *blockName, void *blockPtr, unsigned int blockSize, unsigned int requestedSize, unsigned int requestedAlign, unsigned int requestedAlignOffset, unsigned int allocIndex, unsigned int totalAllocatedSize, unsigned int headerSize)
{
    if (mMemLog != NULL && (mpMemLogFilterFunction == NULL || mpMemLogFilterFunction(catID, blockSize, mpMemLogFilterUserPtr)))
    {
        mMutex.Unlock();
        mMemLog->LogAlloc(memType, categoryName, blockName, blockPtr, blockSize, requestedSize, requestedAlign,
                          requestedAlignOffset, allocIndex, totalAllocatedSize, headerSize);
        mMutex.Lock();
    }
}

/**
  \brief Reports a free to the memory log, if there is one and the filter function (if any)
         accepts it. The log is called with the allocator's mutex released.
*/
// 0x83911058
void XAllocator::Internal::LogFree(MemCategoryID catID, eMemType memType, void *blockPtr, unsigned int blockSize, unsigned int allocIndex, unsigned int totalAllocatedSize)
{
    if (mMemLog != NULL && (mpMemLogFilterFunction == NULL || mpMemLogFilterFunction(catID, blockSize, mpMemLogFilterUserPtr)))
    {
        mMutex.Unlock();
        mMemLog->LogFree(memType, blockPtr, blockSize, allocIndex, totalAllocatedSize);
        mMutex.Lock();
    }
}

} // namespace xcore

/// Prints the system's memory status (GlobalMemoryStatus) in MB.
// 0x83911138
static void PrintGlobalMemoryStats()
{
    MEMORYSTATUS memoryStatus;
    GlobalMemoryStatus(&memoryStatus);

    printf("%4u total MB of virtual memory.\n", memoryStatus.dwTotalVirtual >> 20);
    printf("%4u  free MB of virtual memory.\n", memoryStatus.dwAvailVirtual >> 20);
    printf("%4u total MB of physical memory.\n", memoryStatus.dwTotalPhys >> 20);
    printf("%4u  free MB of physical memory.\n", memoryStatus.dwAvailPhys >> 20);
    printf("%4u total MB of paging file.\n", memoryStatus.dwTotalPageFile >> 20);
    printf("%4u  free MB of paging file.\n", memoryStatus.dwAvailPageFile >> 20);
    printf("%4u  percent of memory is in use.\n", memoryStatus.dwMemoryLoad);
}

namespace xcore {

/**
  \brief Prints the system's memory status, then constructs the allocator (in a static buffer:
         nothing can be allocated yet) and makes it the default allocator.
*/
// 0x8391E940
XAllocator::XAllocator()
{
    PrintGlobalMemoryStats();
    mImpl = new (_staticBuffer) Internal();
    mImpl->SetAsDefaultAllocator();
}

/// Stops being the default allocator, then destroys the Internal (its memory is static).
// 0x83915680
XAllocator::~XAllocator()
{
    mImpl->UnsetAsDefaultAllocator();
    mImpl->~Internal();
}

// 0x8391E6B8
MemCategoryID XAllocator::AddCategory(tCategorySetup *category_setup)
{
    return mImpl->AddCategory(category_setup);
}

// 0x839111D8
MemCategoryID XAllocator::GetCategoryID(const char *category_name)
{
    return MemCategoryID(category_name);
}

// 0x83911218
unsigned int XAllocator::GetNumCategories() const
{
    return mImpl->GetNumCategories();
}

// 0x83915708
const tCategoryInfo *XAllocator::GetCategoryInfo(MemCategoryID catID) const
{
    return mImpl->GetCategoryInfo(catID);
}

// 0x83911228
void XAllocator::SetMemLog(IMemLog *memLog)
{
    mImpl->SetMemLog(memLog);
}

// 0x83911238
const IMemLog *XAllocator::GetMemLog()
{
    return mImpl->GetMemLog();
}

// 0x83911248
unsigned int XAllocator::GetNumHeaps() const
{
    return mImpl->GetNumHeaps();
}

// 0x83915738
const tHeapInfo *XAllocator::GetHeapInfo(unsigned int heapID) const
{
    return mImpl->GetHeapInfo(heapID);
}

// 0x83915788
const char *XAllocator::GetHeapName(unsigned int heapID) const
{
    return mImpl->GetHeapName(heapID);
}

// 0x839157D8
unsigned int XAllocator::GetHeapSize(unsigned int heapID) const
{
    return mImpl->GetHeapSize(heapID);
}

// 0x83915838
unsigned int XAllocator::GetHeapSizeAlloced(unsigned int heapID) const
{
    return mImpl->GetHeapSizeAlloced(heapID);
}

// 0x83915898
rw::IResourceAllocator &XAllocator::GetDefaultResourceAllocator()
{
    return mImpl->GetResourceAllocator(kMemCategoryID_Default);
}

// 0x839158E0
rw::IResourceAllocator &XAllocator::GetResourceAllocator(MemCategoryID catID)
{
    return mImpl->GetResourceAllocator(catID);
}

// 0x83915920
Allocator &XAllocator::GetDefaultCoreAllocator()
{
    return mImpl->GetCoreAllocator(kMemCategoryID_Default);
}

// 0x83915958
Allocator &XAllocator::GetCoreAllocator(MemCategoryID catID)
{
    return mImpl->GetCoreAllocator(catID);
}

// 0x83918CD8
void XAllocator::SetAsDefaultAllocator()
{
    mImpl->SetAsDefaultAllocator();
}

// 0x83915988
void XAllocator::UnsetAsDefaultAllocator()
{
    mImpl->UnsetAsDefaultAllocator();
}

// 0x8391B300
Allocator *XAllocator::AcquireContainerAllocator()
{
    return mImpl->AcquireContainerAllocator();
}

// 0x839159E0
void XAllocator::ReleaseContainerAllocator()
{
    mImpl->ReleaseContainerAllocator();
}

// 0x8391B308
Allocator *XAllocator::AcquireSmallContainerAllocator()
{
    return mImpl->AcquireSmallContainerAllocator();
}

// 0x839159E8
void XAllocator::ReleaseSmallContainerAllocator()
{
    mImpl->ReleaseSmallContainerAllocator();
}

// 0x8391B310
Allocator *XAllocator::AcquireLargeContainerAllocator()
{
    return mImpl->AcquireLargeContainerAllocator();
}

// 0x839159F0
void XAllocator::ReleaseLargeContainerAllocator()
{
    mImpl->ReleaseLargeContainerAllocator();
}

// 0x839159F8
unsigned int XAllocator::GetContainerSize() const
{
    return mImpl->GetContainerSize();
}

// 0x83915A60
XVectorAllocator &XAllocator::GetVectorAllocator(MemCategoryID catID)
{
    return mImpl->GetVectorAllocator(catID);
}

// 0x83911258
unsigned int XAllocator::GetTotalAllocs() const
{
    return mImpl->mTotalNumAllocs;
}

// 0x83911268
unsigned int XAllocator::GetTotalBytesAllocated() const
{
    return mImpl->mTotalAllocSize;
}

// 0x83915A98
unsigned int XAllocator::GetSmallBlockAllocs() const
{
    return mImpl->mSmallBlockAllocator.GetMemAllocs();
}

// 0x83915AA8
unsigned int XAllocator::GetSmallBlockHighWater() const
{
    return mImpl->mSmallBlockAllocator.GetMemoryHighWater();
}

// 0x83911278
unsigned int XAllocator::GetSmallBlockTotalSizeReserved() const
{
    return mImpl->mSmallBlockAllocator.GetMemReservedSize();
}

// 0x83911290
float XAllocator::GetSmallBlockFragmentation() const
{
    return mImpl->mSmallBlockAllocator.GetFragmentationOverhead();
}

// 0x83915AB8
unsigned int XAllocator::GetBinCount(const int bin) const
{
    return mImpl->mSmallBlockAllocator.GetBinCount(bin);
}

// 0x83915B00
unsigned int XAllocator::GetMaxBinCount(const int bin) const
{
    return mImpl->mSmallBlockAllocator.GetMaxBinCount(bin);
}

// 0x839112A0
unsigned int XAllocator::GetSpillCount(const int bin) const
{
    return mImpl->mSmallBlockAllocator.GetSpillCount(bin);
}

// 0x83915B10
void XAllocator::SetAllocFailureFunction(void (*pAllocFailureFunction)(const char *, unsigned int, unsigned int, unsigned int, void *), void *pAllocFailureUser)
{
    mImpl->SetAllocFailureFunction(pAllocFailureFunction, pAllocFailureUser);
}

// 0x83918CE0
void XAllocator::PrintHeapStats(bool bVerbose)
{
    mImpl->PrintHeapStats(bVerbose);
}

// 0x83918CE8
void XAllocator::PrintCategoryStats(bool bVerbose)
{
    mImpl->PrintCategoryStats(bVerbose);
}

// 0x83918CF0
bool XAllocator::Validate(const void *ptr) const
{
    return mImpl->Validate(ptr);
}

// 0x83918CF8
bool XAllocator::ValidateHeap(eMemType memType)
{
    return mImpl->ValidateHeap(memType);
}

// 0x83918D00
bool XAllocator::ValidateHeaps()
{
    return mImpl->ValidateHeaps();
}

// 0x83918D08
MemCategoryID XAllocator::GetCategory(const void *ptr) const
{
    return mImpl->GetCategory(ptr);
}

// 0x83915B20
void XAllocator::SetMemLogFilterFunction(bool (*pMemLogFilter)(MemCategoryID, unsigned int, void *), void *pContent)
{
    mImpl->SetMemLogFilterFunction(pMemLogFilter, pContent);
}

/**
  \brief Sets up the allocator: the default container allocator, the heaps and categories the
         application describes (GetNextHeapSetup, GetNextCategorySetup), the small block
         allocator's memory, and the physical heaps' local allocator.
*/
// 0x8391E6F0
XAllocator::Internal::Internal()
    : mpAllocFailureFunction(NULL)
    , mpAllocFailureUserPtr(NULL)
{
    mpMemLogFilterFunction = NULL;
    mpMemLogFilterUserPtr = NULL;

    mDefaultContainerAllocator.AllocateContainer();

    mNumHeapIDs = 0;
    for (tHeapSetup *heapSetup = GetNextHeapSetup(); heapSetup != NULL; heapSetup = GetNextHeapSetup())
        AddHeap(heapSetup->mName, heapSetup->mID, heapSetup->mHeapSize, heapSetup->mType);
#line 739
    XCORE_ASSERT(mNumHeapIDs > 0);
    InitHeaps();

    mNumCategoryIDs = 0;
    for (tCategorySetup *categorySetup = GetNextCategorySetup(); categorySetup != NULL; categorySetup = GetNextCategorySetup())
        AddCategory(categorySetup);
#line 755
    XCORE_ASSERT(mNumCategoryIDs > 0);

    // The small block allocator's memory: permanent, from the "SmallBlock" category's heap,
    // aligned to its pages.
    void *stackAddress = Alloc("SmallBlock", kSmallBlockHeapSize, "Small Object Allocator",
                               EA::Allocator::MEM_PERM, kSmallBlockPageSize, 0);
#line 765
    XCORE_ASSERT(stackAddress);
    mSmallBlockAllocator.Init(stackAddress, kSmallBlockHeapSize);

    mTotalNumAllocs = 0;
    mTotalNumFrees = 0;
    mTotalAllocSize = 0;
    mMemLog = NULL;
    mTotalFreeSize = 0;

    ActivateHeaps();
}

/// Purges the heaps; the members' destructors do the rest.
// 0x8391C300
XAllocator::Internal::~Internal()
{
    PurgeHeaps();
}

/**
  \brief Records a heap to set up (InitHeaps creates it).
  \param name      Name of the heap.
  \param heapID    Its index: heaps are added in order, from 0.
  \param heapSize  Its size in bytes (kHeapSizeRemaining: a physical heap taking what is left).
  \param heapType  Its kind, which also gives its memory type.
*/
// 0x8391D678
void XAllocator::Internal::AddHeap(const char *heap_name, unsigned int heapID, unsigned int heapSize, eHeapType heapType)
{
#line 790
    XCORE_ASSERT_MSG(heapID == mHeapSetupDataList.size(), "Heaps must be added with IDs in sequential order starting with zero");

    tHeapSetupData heapSetupData;
    heapSetupData.mHeapInfo.mName = heap_name;
    heapSetupData.mHeapInfo.mID = heapID;
    heapSetupData.mHeapInfo.mHeapType = heapType;
    heapSetupData.mHeapInfo.mHeapBase = NULL;
    heapSetupData.mHeapInfo.mHeapSize = heapSize;
    heapSetupData.mHeapInfo.ClearStats();

    switch (heapType)
    {
    case kHeapType_Default:
    case kHeapType_StompDetectLite:
    case kHeapType_StompOverDetect:
    case kHeapType_StompUnderDetect:
        heapSetupData.mHeapInfo.mMemType = kMemType_Heap;
        break;

    case kHeapType_Physical:
    case kHeapType_PhysicalStompDetect:
        heapSetupData.mHeapInfo.mMemType = kMemType_Physical;
        break;

    default:
#line 821
        XCORE_ASSERT_MSG(false, "Unknown heaptype");
        break;
    }

    heapSetupData.mHeapAllocator = NULL;
    ++mNumHeapIDs;
    mHeapSetupDataList.push_back(heapSetupData);
}

/**
  \brief Creates the heaps that AddHeap recorded, each in its buffer of _staticClassMemBuffers.
         The heaps in virtual memory come first. Then the physical memory is measured and
         divided up: heaps of a fixed size get the lowest addresses (rounded up to 64 KB), the
         heap of size kHeapSizeRemaining what is left; then the physical heaps are created.
*/
// 0x83918D40
void XAllocator::Internal::InitHeaps()
{
    for (unsigned int heapID = 0; heapID < mHeapSetupDataList.size(); ++heapID)
    {
        tHeapInfo &heapInfo = mHeapSetupDataList[heapID].mHeapInfo;
        IHeap *heap;

        switch (heapInfo.mHeapType)
        {
        case kHeapType_Default:
            heapInfo.mHeapBase = XALLOCATOR_VIRTUAL_ALLOC(heapInfo.mHeapSize);
#line 876
            XCORE_ASSERT(heapInfo.mHeapBase);
            heap = new (_staticClassMemBuffers[heapID]) cCHeap(heapInfo.mName, heapInfo.mHeapBase, heapInfo.mHeapSize);
            break;

        case kHeapType_StompDetectLite:
            heapInfo.mHeapBase = XALLOCATOR_VIRTUAL_ALLOC(heapInfo.mHeapSize);
#line 896
            XCORE_ASSERT(heapInfo.mHeapBase);
            heap = new (_staticClassMemBuffers[heapID]) StompAllocatorLite(heapInfo.mName, heapInfo.mHeapBase, heapInfo.mHeapSize);
            break;

        case kHeapType_StompOverDetect:
            heap = new (_staticClassMemBuffers[heapID]) StompOverAllocator(heapInfo.mName);
            break;

        case kHeapType_StompUnderDetect:
            heap = new (_staticClassMemBuffers[heapID]) StompUnderAllocator(heapInfo.mName);
            break;

        case kHeapType_Physical:
        case kHeapType_PhysicalStompDetect:
            // Created below, once the physical memory is divided up.
            continue;

        default:
#line 934
            XCORE_ASSERT(0);
            continue;
        }

        heap->SetMallocFailureFunction(_MallocFailed, this);
        mHeapSetupDataList[heapID].mHeapAllocator = heap;
    }

    // How much physical memory there is: the largest block XPhysicalAlloc gives, trying from
    // what GlobalMemoryStatus reports down in 64 KB steps. kPhysicalMemoryReserve of it stays free.
    MEMORYSTATUS memoryStatus;
    GlobalMemoryStatus(&memoryStatus);

    int tries = 0;
    unsigned int physicalSize = memoryStatus.dwAvailPhys & ~(kPhysicalHeapAlign - 1);
#if !defined(EA_PLATFORM_XENON)
    if (physicalSize > kPCPhysicalMemoryLimit)
        physicalSize = kPCPhysicalMemoryLimit;
#endif
    void *physicalMemory;
    for (;;)
    {
        ++tries;
        physicalMemory = XPhysicalAlloc(physicalSize, MAXULONG_PTR, 0, MEM_LARGE_PAGES | PAGE_WRITECOMBINE | PAGE_READWRITE);
        if (physicalMemory != NULL)
            break;
        physicalSize -= kPhysicalHeapAlign;
    }
    unsigned int physicalAvailable = physicalSize - kPhysicalMemoryReserve;
    XPhysicalFree(physicalMemory);

    unsigned int physicalAddress = reinterpret_cast<unsigned int>(physicalMemory) & kPhysicalAddressMask;
    printf("Total Physical Memory acquired from Base=0x%X, Size = %4.2fMB (#Tries = %d, Avail was %4.2fMB )\n",
           physicalAddress, physicalAvailable / (1024.0f * 1024.0f), tries,
           memoryStatus.dwAvailPhys / (1024.0f * 1024.0f));

    // The physical heaps of a fixed size get the next physical addresses...
    for (unsigned int heapID = 0; heapID < mHeapSetupDataList.size(); ++heapID)
    {
        tHeapInfo &heapInfo = mHeapSetupDataList[heapID].mHeapInfo;
        if (heapInfo.mHeapType == kHeapType_Physical && heapInfo.mHeapSize != kHeapSizeRemaining)
        {
            heapInfo.mHeapSize = (heapInfo.mHeapSize + kPhysicalHeapAlign - 1) & ~(kPhysicalHeapAlign - 1);
#line 1002
            XCORE_ASSERT_MSG(heapInfo.mHeapSize <= physicalAvailable, "Not enough Physical memory for heap %s, requested %d, available %d", heapInfo.mName, heapInfo.mHeapSize, physicalAvailable);
            heapInfo.mHeapBase = reinterpret_cast<void *>(physicalAddress);
            physicalAvailable -= heapInfo.mHeapSize;
            physicalAddress += heapInfo.mHeapSize;
        }
    }

    // ...then the one of size kHeapSizeRemaining gets the rest.
    for (unsigned int heapID = 0; heapID < mHeapSetupDataList.size(); ++heapID)
    {
        tHeapInfo &heapInfo = mHeapSetupDataList[heapID].mHeapInfo;
        if (heapInfo.mHeapType == kHeapType_Physical && heapInfo.mHeapSize == kHeapSizeRemaining)
        {
#line 1029
            XCORE_ASSERT_MSG(physicalAvailable > 0, "Not enough Physical memory for heap %s, requested %d, available %d", heapInfo.mName, heapInfo.mHeapSize, physicalAvailable);
            heapInfo.mHeapBase = reinterpret_cast<void *>(physicalAddress);
            heapInfo.mHeapSize = physicalAvailable;
            physicalAddress += physicalAvailable;
            physicalAvailable = 0;
        }
    }

    // The physical heaps: each one's memory is allocated at the physical addresses worked out
    // above (mHeapBase holds the physical address until then).
    for (unsigned int heapID = 0; heapID < mHeapSetupDataList.size(); ++heapID)
    {
        tHeapInfo &heapInfo = mHeapSetupDataList[heapID].mHeapInfo;
        IHeap *heap;

        if (heapInfo.mHeapType == kHeapType_Physical)
        {
            const unsigned int heapAddress = reinterpret_cast<unsigned int>(heapInfo.mHeapBase);
            heapInfo.mHeapBase = XPhysicalAllocEx(heapInfo.mHeapSize, heapAddress, heapAddress + heapInfo.mHeapSize,
                                                  kPhysicalHeapAlign, MEM_LARGE_PAGES | PAGE_WRITECOMBINE | PAGE_READWRITE);
#line 1060
            XCORE_ASSERT(heapInfo.mHeapBase);
            heap = new (_staticClassMemBuffers[heapID]) NonLocalAllocator(heapInfo.mName, heapInfo.mHeapBase, heapInfo.mHeapSize);
        }
        else if (heapInfo.mHeapType == kHeapType_PhysicalStompDetect)
        {
            heap = new (_staticClassMemBuffers[heapID]) PhysicalStompAllocator(heapInfo.mName);
        }
        else
        {
            continue;
        }

        heap->SetMallocFailureFunction(_MallocFailed, this);
        mHeapSetupDataList[heapID].mHeapAllocator = heap;
    }
}

/**
  \brief Activates the physical heaps: each gets the "NonLocal" category's allocator for its
         bookkeeping, which needs the categories set up.
*/
// 0x83915B30
void XAllocator::Internal::ActivateHeaps()
{
    for (unsigned int heapID = 0; heapID < mHeapSetupDataList.size(); ++heapID)
    {
        if (mHeapSetupDataList[heapID].mHeapInfo.mHeapType == kHeapType_Physical)
        {
            NonLocalAllocator *heap = static_cast<NonLocalAllocator *>(mHeapSetupDataList[heapID].mHeapAllocator);
            heap->SetLocalAllocator(&GetCoreAllocator("NonLocal"));
            heap->Activate();
        }
    }
}

/**
  \brief Ends the heaps and forgets them: the heaps in virtual memory release it. (Only IHeap's
         destructor runs on the heap objects, and physical memory is not given back.)
*/
// 0x83919618
void XAllocator::Internal::PurgeHeaps()
{
    for (unsigned int heapID = 0; heapID < mHeapSetupDataList.size(); ++heapID)
    {
        const tHeapInfo heapInfo = mHeapSetupDataList[heapID].mHeapInfo;

        switch (heapInfo.mHeapType)
        {
        case kHeapType_Default:
        case kHeapType_StompDetectLite:
            mHeapSetupDataList[heapID].mHeapAllocator->IHeap::~IHeap();
            VirtualFree(heapInfo.mHeapBase, 0, MEM_RELEASE);
            break;

        case kHeapType_StompOverDetect:
        case kHeapType_StompUnderDetect:
        case kHeapType_Physical:
        case kHeapType_PhysicalStompDetect:
            mHeapSetupDataList[heapID].mHeapAllocator->IHeap::~IHeap();
            break;

        default:
#line 1148
            XCORE_ASSERT(0);
            break;
        }
    }

    mHeapSetupDataList.clear();
    mNumHeapIDs = 0;
}

/**
  \brief Adds a memory category, or updates the limit and flags of one added before.
  \param category_setup  The category: its name gives its index (GetMemCategoryIndex), which
                         must be the next one for a new category.
  \return                The category's ID.
*/
// 0x8391E190
MemCategoryID XAllocator::Internal::AddCategory(tCategorySetup *category_setup)
{
#line 1160
    XCORE_ASSERT(category_setup && category_setup->mName != 0);
    mMutex.Lock();

    const char *name = category_setup->mName;
    const unsigned int limit = category_setup->mLimit;
    const unsigned int memFlagsMask = category_setup->mMemFlagsMask;
    const unsigned int memFlagsOR = category_setup->mMemFlagsOR;
    MemCategoryID catID(name);

    if (catID.GetID() < mNumCategoryIDs)
    {
        // Added before: only the limit and the flags of its info change.
#line 1174
        XCORE_ASSERT_MSG(strcmp(mCategorySetupDataList.at(catID.GetID()).mCategoryInfo.mName, name) == 0, "Category %s already assigned to index %d", name, catID.GetID());
        tCategoryInfo &categoryInfo = mCategorySetupDataList.at(catID.GetID()).mCategoryInfo;
        categoryInfo.mLimit = limit;
        categoryInfo.mMemFlagsMask = memFlagsMask;
        categoryInfo.mMemFlagsOR = memFlagsOR;
        mMutex.Unlock();
        return catID;
    }

#line 1184
    XCORE_ASSERT_MSG(catID.GetID() == mNumCategoryIDs, "Categories must be added in sequential index order from 0 up to %d categories n", kMaxCategories);
    ++mNumCategoryIDs;

    tCategorySetupData catData;
    for (unsigned int memType = 0; memType < kMemType_Num; ++memType)
    {
        const unsigned int heapID = category_setup->mHeapID[memType];
#line 1193
        XCORE_ASSERT(heapID < mNumHeapIDs);
        catData.mHeapSetupData[memType] = &mHeapSetupDataList.at(heapID);
    }
#line 1198
    XCORE_ASSERT_MSG(catData.mHeapSetupData[kMemType_Physical]->mHeapInfo.mMemType == kMemType_Physical, "Physical Heap type is not Physical!");

    catData.mCategoryAllocator.SetXAllocatorInternal(this);
    catData.mCategoryAllocator.SetCatgory(MemCategoryID(name));
    catData.mCategoryAllocator.SetMemFlagMask(memFlagsMask, memFlagsOR);
    // (The info's own mMemFlagsMask and mMemFlagsOR are left unset here.)
    catData.mCategoryInfo.ClearStats();
    catData.mCategoryInfo.mName = name;
    catData.mCategoryInfo.mMemCategoryID = catID;
    catData.mCategoryInfo.mLimit = limit;
    mCategorySetupDataList.push_back(catData);

    mMutex.Unlock();
    return catID;
}

// 0x83915CB8
XAllocator::Internal::tCategorySetupData *XAllocator::Internal::GetCategorySetupData(MemCategoryID catID)
{
    return &mCategorySetupDataList.at(catID.GetID());
}

/// The setup data of the category a block was allocated in (from the IHeap header in front of it).
// 0x83915CC0
XAllocator::Internal::tCategorySetupData *XAllocator::Internal::GetCategorySetupData(void *mem)
{
    return &mCategorySetupDataList.at(IHeap::GetCategoryID(mem).GetID());
}

// 0x8391D078
void *XAllocator::Internal::Alloc(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags)
{
    return Alloc(catID, size, debug_name, flags, xcore::kDEFAULT_ALIGN, 0);
}

/**
  \brief Allocates from the category's physical heap (kMemFlagPhysical) or its heap memory; the
         allocation must succeed.
*/
// 0x8391C3A0
void *XAllocator::Internal::Alloc(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    void *mem;
    if (flags & kMemFlagPhysical)
        mem = AllocPhysicalMem(catID, size, debug_name, flags, align, alignOffset);
    else
        mem = AllocHeapMem(catID, size, debug_name, flags, align, alignOffset);
#line 1253
    XCORE_ASSERT(mem != 0);
    return mem;
}

/// Frees a block of either kind of memory (NULL: nothing).
// 0x8391C408
void XAllocator::Internal::Free(void *block, unsigned int size)
{
    if (block != NULL)
    {
        if (XALLOCATOR_IS_PHYSICAL(block))
            FreePhysicalMem(block);
        else
            FreeHeapMem(block);
    }
}

/// The size of a block, from the heap that holds it.
// 0x83919808
unsigned int XAllocator::Internal::GetBlockSize(void *ptr)
{
#line 1277
    XCORE_ASSERT(ptr != 0);
#if defined(SK8_PC)
    if (sk8pc::GuardAllocOwns(ptr))
        return (sk8pc::GuardAllocGetHeader(ptr)->size + xcore::kDEFAULT_ALIGN - 1) & ~(xcore::kDEFAULT_ALIGN - 1);
#endif
    mMutex.Lock();
    IHeap *heap = GetHeap(ptr, XALLOCATOR_IS_PHYSICAL(ptr) ? kMemType_Physical : kMemType_Heap);
#line 1292
    XCORE_ASSERT_MSG(heap, "GetBlockSize: heap not found for ptr %x", ptr);
    const unsigned int blockSize = heap->GetBlockSize(ptr, false);
    mMutex.Unlock();
    return blockSize;
}

/**
  \brief Allocates the blocks of a resource: physical memory for BASERESOURCE_PHYSICAL, heap
         memory for the other kinds; each must succeed.
  \param catID       Memory category.
  \param rd          Size and alignment of each block (no block for size 0).
  \param debug_name  Name of the allocation.
  \param flags       Allocation flags (kMemFlagPhysical is added for the physical block).
  \return            The resource.
*/
// 0x8391C428
rw::Resource XAllocator::Internal::DoAllocate(MemCategoryID catID, const rw::ResourceDescriptor &rd, const char *debug_name, unsigned int flags)
{
    rw::Resource resource;

    for (unsigned int i = 0; i < rw::Resource::GetNumberOfBaseResourceTypes(); ++i)
    {
        const rw::BaseResourceDescriptor resDesc = rd.GetBaseResourceDescriptor(i);
        if (resDesc.GetSize() == 0)
            continue;

        switch (i)
        {
        case rw::BASERESOURCE_MAINMEMORY:
#if defined(EA_PLATFORM_XENON)
        case rw::BASERESOURCE_DISPOSABLE:
#endif
        case rw::BASERESOURCE_UNINITIALIZED:
        case rw::BASERESOURCE_DISPOSABLE_UNINITIALIZED:
            resource.GetBaseResource(i) = AllocHeapMem(catID, resDesc.GetSize(), debug_name, flags, resDesc.GetAlignment(), 0);
            break;

        case rw::BASERESOURCE_PHYSICAL:     // PC: also BASERESOURCE_DISPOSABLE (alias), which holds the GPU data
            resource.GetBaseResource(i) = AllocPhysicalMem(catID, resDesc.GetSize(), debug_name, flags | kMemFlagPhysical, resDesc.GetAlignment(), 0);
            break;

        default:
#line 1365
            XCORE_ASSERT_MSG(false, "Unknown resource memory type %d\n", i);
            break;
        }
#line 1368
        XCORE_ASSERT_MSG(resource.GetBaseResource(i) != NULL, "Memory allocation failed.");
    }

    return resource;
}

/// Frees the blocks of a resource from DoAllocate.
// 0x8391C570
void XAllocator::Internal::DoFree(const rw::Resource &resource)
{
    for (unsigned int i = 0; i < rw::Resource::GetNumberOfBaseResourceTypes(); ++i)
    {
        void *block = resource.GetBaseResource(i);
        if (block == NULL)
            continue;

        switch (i)
        {
        case rw::BASERESOURCE_MAINMEMORY:
#if defined(EA_PLATFORM_XENON)
        case rw::BASERESOURCE_DISPOSABLE:
#endif
        case rw::BASERESOURCE_UNINITIALIZED:
        case rw::BASERESOURCE_DISPOSABLE_UNINITIALIZED:
            FreeHeapMem(block);
            break;

        case rw::BASERESOURCE_PHYSICAL:
            FreePhysicalMem(block);
            break;

        default:
#line 1415
            XCORE_ASSERT_MSG(false, "Unknown resource memory type %d\n", i);
            break;
        }
    }
}

/**
  \brief Makes the default category the default resource allocator, and this allocator
         RenderWare's memory functions.
*/
// 0x83915CD8
void XAllocator::Internal::SetAsDefaultAllocator()
{
    rw::ResourceAllocatorRegistry::SetDefaultAllocator(&GetResourceAllocator(kMemCategoryID_Default));
    RwMemSetMalloc(_RwMalloc);
    RwMemSetRealloc(_RwRealloc);
    RwMemSetFree(_RwFree);
    RwMemSetMallocAligned(_RwMallocAligned);
    RwMemSetReallocAligned(_RwReallocAligned);
    RwMemSetFreeAligned(_RwFreeAligned);
}

/// Undoes SetAsDefaultAllocator.
// 0x83911328
void XAllocator::Internal::UnsetAsDefaultAllocator()
{
    rw::ResourceAllocatorRegistry::SetDefaultAllocator(NULL);
    RwMemSetMalloc(NULL);
    RwMemSetRealloc(NULL);
    RwMemSetFree(NULL);
    RwMemSetMallocAligned(NULL);
    RwMemSetReallocAligned(NULL);
    RwMemSetFreeAligned(NULL);
}

// 0x83911380
void XAllocator::Internal::SetAllocFailureFunction(void (*pAllocFailureFunction)(const char *, unsigned int, unsigned int, unsigned int, void *), void *pAllocFailureUser)
{
    mpAllocFailureFunction = pAllocFailureFunction;
    mpAllocFailureUserPtr = pAllocFailureUser;
}

/**
  \brief Prints each heap's free memory (and in verbose mode its size and high water mark),
         then the small block allocator's.
*/
// 0x83915D68
void XAllocator::Internal::PrintHeapStats(bool bVerbose)
{
    const unsigned int numHeaps = mNumHeapIDs;

    if (bVerbose)
    {
        for (unsigned int heapID = 0; heapID < numHeaps; ++heapID)
        {
            const char *name = GetHeapName(heapID);
            const unsigned int heapSize = GetHeapSize(heapID);
            const unsigned int sizeAlloced = GetHeapSizeAlloced(heapID);
            const unsigned int highWaterSize = GetHeapHighWaterSize(heapID);
            printf("%16s = %dkB of %dkB HW = %dkB\n", name, (heapSize - sizeAlloced) >> 10, heapSize >> 10, highWaterSize >> 10);
        }

        const unsigned int smallBlockSize = mSmallBlockAllocator.GetMemReservedSize();
        printf("%16s = %dkB (%3.2f) of %dKB HW = %dkB\n", "SmallBlock",
               (smallBlockSize - mSmallBlockAllocator.GetMemAllocs()) >> 10,
               mSmallBlockAllocator.GetFragmentationOverhead(),
               smallBlockSize >> 10,
               mSmallBlockAllocator.GetMemoryHighWater() >> 10);
    }
    else
    {
        for (unsigned int heapID = 0; heapID < numHeaps; ++heapID)
        {
            const char *name = GetHeapName(heapID);
            const unsigned int heapSize = GetHeapSize(heapID);
            const unsigned int sizeAlloced = GetHeapSizeAlloced(heapID);
            printf("%16s = %dkB\n", name, (heapSize - sizeAlloced) >> 10);
        }

        printf("%16s = %dkB", "SmallBlock",
               (mSmallBlockAllocator.GetMemReservedSize() - mSmallBlockAllocator.GetMemAllocs()) >> 10);
    }
}

/**
  \brief Prints a table of the categories: memory in use and limit (in verbose mode also the
         high water marks, the heap, small block and physical memory in use and the number of
         live allocations), and the totals.
*/
// 0x83915FD8
void XAllocator::Internal::PrintCategoryStats(bool bVerbose)
{
    printf("%16s %16s %16s ", "Category", "TotalMem", "MemLimit");
    if (bVerbose)
    {
        printf("%16s ", "HighWater");
        printf("%16s ", "HighWaterPhys");
        printf("%16s %16s %16s ", "HighWaterSOA", "HeapSize", "SmallBlock");
        printf("%16s ", "PhysSize");
        printf("%16s ", "NumAllocs");
    }
    printf("\n");

    const unsigned int numCategories = mNumCategoryIDs;
    unsigned int totalHeapSize = 0;
    unsigned int totalSmallBlockSize = 0;
    unsigned int totalPhysicalSize = 0;
    unsigned int totalLimit = 0;
    unsigned int totalHighWater = 0;
    unsigned int totalPhysicalHighWater = 0;
    unsigned int totalSmallBlockHighWater = 0;
    int totalNumAllocs = 0;

    for (unsigned int catID = 0; catID < numCategories; ++catID)
    {
        const tCategoryInfo &info = mCategorySetupDataList.at(catID).mCategoryInfo;
        const tCategoryInfo::tMemStats &heapStats = info.mMemStats[kMemType_Heap];
        const tCategoryInfo::tMemStats &physicalStats = info.mMemStats[kMemType_Physical];
        const tCategoryInfo::tMemStats &smallBlockStats = info.mMemStatsSmallBlock;

        const int numAllocs = (heapStats.mNumAllocs - heapStats.mNumFrees)
                            + (physicalStats.mNumAllocs - physicalStats.mNumFrees)
                            + (smallBlockStats.mNumAllocs - smallBlockStats.mNumFrees);
        const unsigned int highWater = heapStats.mHighWaterSize + smallBlockStats.mHighWaterSize + physicalStats.mHighWaterSize;

        printf("%16s %12d kB / %12d kB ", info.mName,
               (heapStats.mAllocSize + physicalStats.mAllocSize + smallBlockStats.mAllocSize) >> 10, info.mLimit >> 10);
        if (bVerbose)
        {
            printf("%12d kB %12d kB %12d kB %12d kB %12d kB %12d kB [%12d] ",
                   highWater >> 10, physicalStats.mHighWaterSize >> 10, smallBlockStats.mHighWaterSize >> 10,
                   heapStats.mAllocSize >> 10, smallBlockStats.mAllocSize >> 10, physicalStats.mAllocSize >> 10,
                   numAllocs);
        }
        printf("\n");

        totalPhysicalHighWater += physicalStats.mHighWaterSize;
        totalSmallBlockHighWater += smallBlockStats.mHighWaterSize;
        totalHeapSize += heapStats.mAllocSize;
        totalHighWater += highWater;
        totalNumAllocs += numAllocs;
        totalSmallBlockSize += smallBlockStats.mAllocSize;
        totalPhysicalSize += physicalStats.mAllocSize;
        totalLimit += info.mLimit;
    }

    printf("%16s %12d kB / %12d kB ", "Total", (totalPhysicalSize + totalSmallBlockSize + totalHeapSize) >> 10, totalLimit >> 10);
    if (bVerbose)
    {
        printf("%12d kB %12d kB %12d kB %12d kB %12d kB %12d kB [%12d] ",
               totalHighWater >> 10, totalPhysicalHighWater >> 10, totalSmallBlockHighWater >> 10,
               totalHeapSize >> 10, totalSmallBlockSize >> 10, totalPhysicalSize >> 10,
               totalNumAllocs);
    }
    printf("\n");
}

/// Whether ptr is a block of the small block allocator or of one of the heaps.
// 0x83916250
bool XAllocator::Internal::Validate(const void *ptr) const
{
#if defined(SK8_PC)
    if (sk8pc::GuardAllocOwns(ptr))
        return true;
#endif
    mMutex.Lock();

    if (mSmallBlockAllocator.IsSmallBlock(ptr))
    {
        mMutex.Unlock();
        return true;
    }

    for (unsigned int heapID = 0; heapID < mNumHeapIDs; ++heapID)
    {
        if (mHeapSetupDataList[heapID].mHeapAllocator->Validate(ptr))
        {
            mMutex.Unlock();
            return true;
        }
    }

    mMutex.Unlock();
    return false;
}

/// Validates the heaps of one memory type; false when one of them is broken.
// 0x83916360
bool XAllocator::Internal::ValidateHeap(eMemType memType)
{
    mMutex.Lock();

    for (unsigned int heapID = 0; heapID < mNumHeapIDs; ++heapID)
    {
        const tHeapSetupData &heapSetupData = mHeapSetupDataList.at(heapID);
        if (heapSetupData.mHeapInfo.mMemType == memType && !heapSetupData.mHeapAllocator->ValidateHeap())
        {
            mMutex.Unlock();
            return false;
        }
    }

    mMutex.Unlock();
    return true;
}

/// Validates all the heaps; false when one of them is broken.
// 0x83916450
bool XAllocator::Internal::ValidateHeaps()
{
    mMutex.Lock();

    for (unsigned int heapID = 0; heapID < mNumHeapIDs; ++heapID)
    {
        if (!mHeapSetupDataList.at(heapID).mHeapAllocator->ValidateHeap())
        {
            mMutex.Unlock();
            return false;
        }
    }

    mMutex.Unlock();
    return true;
}

/// The category of a block (from its IHeap header), or kMemCategoryID_Undefined for a pointer
/// Validate does not know.
// 0x83916528
MemCategoryID XAllocator::Internal::GetCategory(const void *ptr) const
{
    if (!Validate(ptr))
        return kMemCategoryID_Undefined;

    mMutex.Lock();
    MemCategoryID catID = IHeap::GetCategoryID(ptr);
    mMutex.Unlock();
    return catID;
}

// 0x83911390
void XAllocator::Internal::SetMemLogFilterFunction(bool (*pMemLogFilter)(MemCategoryID, unsigned int, void *), void *pContent)
{
    mpMemLogFilterFunction = pMemLogFilter;
    mpMemLogFilterUserPtr = pContent;
}

/**
  \brief Hands out the default container allocator, switching back to it from the small and
         large ones if needed.
  \return  The allocator, or NULL when it is in use already.
*/
// 0x839198D0
Allocator *XAllocator::Internal::AcquireContainerAllocator()
{
    mMutex.Lock();

    if (mDefaultContainerAllocator.GetContainerId() == NULL)
        SwapContainerAllocator();

    if (mDefaultContainerAllocator.InUse())
    {
        ConsolePrintFunction("xcore::XAllocator::Internal::AcquireContainerAllocator() IN USE!!!");
        mMutex.Unlock();
        return NULL;
    }

    mDefaultContainerAllocator.SetInUse(true);
    mMutex.Unlock();
    return &mDefaultContainerAllocator;
}

/// Gives the default container allocator back; everything allocated from it must be freed.
// 0x839113A0
void XAllocator::Internal::ReleaseContainerAllocator()
{
    mMutex.Lock();
#line 1799
    XCORE_ASSERT(mDefaultContainerAllocator.InUse());
    XCORE_ASSERT_MSG(mDefaultContainerAllocator.GetActiveAllocs() == 0, "***ERROR: User has leaks in the memory container allocator, heap is corrupted!\n");
    mDefaultContainerAllocator.SetInUse(false);
    mMutex.Unlock();
}

/**
  \brief Hands out the small container allocator, switching to the small and large ones from
         the default one if needed.
  \return  The allocator, or NULL when it (or the default one) is in use.
*/
// 0x83919968
Allocator *XAllocator::Internal::AcquireSmallContainerAllocator()
{
    mMutex.Lock();

    if (mDefaultContainerAllocator.InUse())
    {
        ConsolePrintFunction("xcore::XAllocator::Internal::AcquireContainerAllocator() IN USE!!!");
        mMutex.Unlock();
        return NULL;
    }

    if (mDefaultContainerAllocator.GetContainerId() != NULL)
        SwapContainerAllocator();

    if (mSmallContainerAllocator.InUse())
    {
        ConsolePrintFunction("xcore::XAllocator::Internal::AcquireSmallContainerAllocator() IN USE!!!");
        mMutex.Unlock();
        return NULL;
    }

    mSmallContainerAllocator.SetInUse(true);
    mMutex.Unlock();
    return &mSmallContainerAllocator;
}

/// Gives the small container allocator back; everything allocated from it must be freed.
// 0x83911428
void XAllocator::Internal::ReleaseSmallContainerAllocator()
{
    mMutex.Lock();
#line 1840
    XCORE_ASSERT(mSmallContainerAllocator.InUse());
    XCORE_ASSERT_MSG(mSmallContainerAllocator.GetActiveAllocs() == 0, "***ERROR: User has leaks in the memory container allocator, heap is corrupted!\n");
    mSmallContainerAllocator.SetInUse(false);
    mMutex.Unlock();
}

/**
  \brief Hands out the large container allocator, switching to the small and large ones from
         the default one if needed.
  \return  The allocator, or NULL when it (or the default one) is in use.
*/
// 0x83919A20
Allocator *XAllocator::Internal::AcquireLargeContainerAllocator()
{
    mMutex.Lock();

    if (mDefaultContainerAllocator.InUse())
    {
        ConsolePrintFunction("xcore::XAllocator::Internal::AcquireContainerAllocator() IN USE!!!");
        mMutex.Unlock();
        return NULL;
    }

    if (mDefaultContainerAllocator.GetContainerId() != NULL)
        SwapContainerAllocator();

    if (mLargeContainerAllocator.InUse())
    {
        ConsolePrintFunction("xcore::XAllocator::Internal::AcquireLargeContainerAllocator() IN USE!!!");
        mMutex.Unlock();
        return NULL;
    }

    mLargeContainerAllocator.SetInUse(true);
    mMutex.Unlock();
    return &mLargeContainerAllocator;
}

/// Gives the large container allocator back; everything allocated from it must be freed.
// 0x839114B0
void XAllocator::Internal::ReleaseLargeContainerAllocator()
{
    mMutex.Lock();
#line 1881
    XCORE_ASSERT(mLargeContainerAllocator.InUse());
    XCORE_ASSERT_MSG(mLargeContainerAllocator.GetActiveAllocs() == 0, "***ERROR: User has leaks in the memory container allocator, heap is corrupted!\n");
    mLargeContainerAllocator.SetInUse(false);
    mMutex.Unlock();
}

/**
  \brief Switches between the default container allocator and the pair of small and large
         ones, which share its memory budget: the unused side's memory is freed, the other
         side's allocated. The side given up must not be in use or hold allocations.
*/
// 0x839165B0
void XAllocator::Internal::SwapContainerAllocator()
{
    mMutex.Lock();

    if (mDefaultContainerAllocator.GetContainerId() != NULL)
    {
#line 1895
        XCORE_ASSERT(!mDefaultContainerAllocator.InUse());
        XCORE_ASSERT_MSG(mDefaultContainerAllocator.GetActiveAllocs() == 0, "***ERROR: User has leaks in the memory container allocator, heap is corrupted!\n");
        mDefaultContainerAllocator.FreeContainer();
        mSmallContainerAllocator.AllocateContainer();
        mLargeContainerAllocator.AllocateContainer();
    }
    else
    {
#line 1905
        XCORE_ASSERT(!mSmallContainerAllocator.InUse());
        XCORE_ASSERT_MSG(mSmallContainerAllocator.GetActiveAllocs() == 0, "***ERROR: User has leaks in the memory container allocator, heap is corrupted!\n");
        XCORE_ASSERT(!mLargeContainerAllocator.InUse());
        XCORE_ASSERT_MSG(mLargeContainerAllocator.GetActiveAllocs() == 0, "***ERROR: User has leaks in the memory container allocator, heap is corrupted!\n");
        mSmallContainerAllocator.FreeContainer();
        mLargeContainerAllocator.FreeContainer();
        mDefaultContainerAllocator.AllocateContainer();
    }

    mMutex.Unlock();
}

// 0x83911538
unsigned int XAllocator::Internal::GetContainerSize() const
{
    mMutex.Lock();
    const unsigned int containerSize = mDefaultContainerAllocator.GetContainerSize();
    mMutex.Unlock();
    return containerSize;
}

/**
  \brief The heap a block of the given memory type belongs to: the heap whose memory range
         holds it, else (stomp heaps, whose blocks have pages of their own) the heap of that
         memory type of the block's category.
*/
// 0x839167A8
IHeap *XAllocator::Internal::GetHeap(void *mem, eMemType memType)
{
    tHeapSetupData *heapSetupData = NULL;
    for (cHeapSetupDataList::iterator it = mHeapSetupDataList.begin(); it != mHeapSetupDataList.end(); ++it)
    {
        const tHeapInfo &heapInfo = it->mHeapInfo;
        if (heapInfo.mMemType == memType && mem >= heapInfo.mHeapBase &&
            mem < static_cast<char *>(heapInfo.mHeapBase) + heapInfo.mHeapSize)
        {
            heapSetupData = it;
            break;
        }
    }

    if (heapSetupData != NULL)
        return heapSetupData->mHeapAllocator;

    return GetCategorySetupData(mem)->mHeapSetupData[memType]->mHeapAllocator;
}

/**
  \brief Allocates heap memory: from the small block allocator when it can, else from the
         category's heap. Updates the statistics and logs the allocation.
  \param catID        Memory category.
  \param size         Bytes wanted; not 0.
  \param debug_name   Name of the allocation.
  \param flags        kMemFlagClear clears the block; kMemFlagNoSmallBlock bypasses the small
                      block allocator; the heap gets the flags too.
  \param align        Alignment (raised to kDEFAULT_ALIGN).
  \param alignOffset  Offset of the aligned address in the block (heap allocations only).
  \return             The block.
*/
// 0x8391B318
void *XAllocator::Internal::AllocHeapMem(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
#line 1967
    XCORE_ASSERT_MSG(size != 0, "Zero byte allocation from category %d, %s\n", catID.GetID(), debug_name);
    if (align < xcore::kDEFAULT_ALIGN)
        align = xcore::kDEFAULT_ALIGN;

#if defined(SK8_PC)
    // PC debug aid (SK8_GUARD_ALLOC, sk8pc/guardalloc.h): the block gets pages of its own instead.
    if (alignOffset == 0 && sk8pc::GuardAllocEnabled() &&
        sk8pc::GuardAllocWants(size, mCategorySetupDataList.at(catID.GetID()).mCategoryInfo.mName, debug_name))
    {
        void *guarded = sk8pc::GuardAlloc(size, align, catID.GetID(), flags);
        if (guarded != NULL)
        {
            if (flags & kMemFlagClear)
                rw::core::stdc::MemClear(guarded, size);
            return guarded;
        }
    }
#endif

    if (!(flags & kMemFlagNoSmallBlock))
    {
        void *mem = mSmallBlockAllocator.Alloc(size, align, flags, catID);
        if (mem != NULL)
        {
#line 1984
            XCORE_ASSERT_MSG(align <= 1 || (reinterpret_cast<unsigned int>(mem) & (align - 1)) == 0, "SmallBlock is not aligned (%x, %d)!", mem, align);
            if (flags & kMemFlagClear)
                rw::core::stdc::MemClear(mem, size);

            mMutex.Lock();
            tCategorySetupData &categorySetupData = mCategorySetupDataList.at(catID.GetID());
            const unsigned int blockSize = mSmallBlockAllocator.GetBlockSize(mem);
            categorySetupData.mCategoryInfo.MemStatSmallBlockAlloc(blockSize);
            mTotalAllocSize += blockSize;
            ++mTotalNumAllocs;
            ++GetThreadAllocsRef();
            GetThreadBytesAllocatedRef() += blockSize;
            LogAlloc(catID, kMemType_Heap, categorySetupData.mCategoryInfo.mName, debug_name, mem, blockSize, size,
                     align, alignOffset, mTotalNumAllocs, mTotalAllocSize, blockSize - size);
            mMutex.Unlock();
            return mem;
        }
    }

    mMutex.Lock();
    tCategorySetupData &categorySetupData = mCategorySetupDataList.at(catID.GetID());
    tHeapSetupData *heapSetupData = categorySetupData.mHeapSetupData[kMemType_Heap];
    void *mem = heapSetupData->mHeapAllocator->MallocAligned(size, align, alignOffset, flags,
                                                            categorySetupData.mCategoryInfo.mMemCategoryID);
    if (flags & kMemFlagClear)
        rw::core::stdc::MemClear(mem, size);

    const unsigned int blockSize = heapSetupData->mHeapAllocator->GetBlockSize(mem, false);
    heapSetupData->mHeapInfo.MemStatAlloc(blockSize);
    categorySetupData.mCategoryInfo.MemStatAlloc(blockSize, kMemType_Heap);
    mTotalAllocSize += blockSize;
    ++mTotalNumAllocs;
    ++GetThreadAllocsRef();
    GetThreadBytesAllocatedRef() += blockSize;
    LogAlloc(catID, kMemType_Heap, categorySetupData.mCategoryInfo.mName, debug_name, mem, blockSize, size,
             align, alignOffset, mTotalNumAllocs, mTotalAllocSize, blockSize - size);
    mMutex.Unlock();
    return mem;
}

/**
  \brief Frees heap memory, to the small block allocator or to the block's heap (which must be
         its category's). Updates the statistics and logs the free.
*/
// 0x8391B678
void XAllocator::Internal::FreeHeapMem(void *mem)
{
#if defined(SK8_PC)
    if (sk8pc::GuardAllocOwns(mem))
    {
        sk8pc::GuardFree(mem);
        return;
    }
#endif

    if (mSmallBlockAllocator.IsSmallBlock(mem))
    {
        mMutex.Lock();
        tCategorySetupData *categorySetupData = GetCategorySetupData(mem);
        const unsigned int blockSize = mSmallBlockAllocator.GetBlockSize(mem);
        categorySetupData->mCategoryInfo.MemStatSmallBlockFree(blockSize);
        mTotalAllocSize -= blockSize;
        ++mTotalNumFrees;
        LogFree(categorySetupData->mCategoryInfo.mMemCategoryID, kMemType_Heap, mem, blockSize, mTotalNumAllocs, mTotalAllocSize);
        mMutex.Unlock();

        mSmallBlockAllocator.Free(mem);
        return;
    }

    mMutex.Lock();
    IHeap *pHeap = GetHeap(mem, kMemType_Heap);
    tCategorySetupData *categorySetupData = GetCategorySetupData(mem);
    tHeapSetupData *heapData = categorySetupData->mHeapSetupData[kMemType_Heap];
#line 2087
    XCORE_ASSERT(pHeap==heapData->mHeapAllocator);
    const unsigned int blockSize = pHeap->GetBlockSize(mem, false);
    heapData->mHeapInfo.MemStatFree(blockSize);
    categorySetupData->mCategoryInfo.MemStatFree(blockSize, kMemType_Heap);
    mTotalAllocSize -= blockSize;
    ++mTotalNumFrees;
    LogFree(categorySetupData->mCategoryInfo.mMemCategoryID, kMemType_Heap, mem, blockSize, mTotalNumAllocs, mTotalAllocSize);
    pHeap->Free(mem);
    mMutex.Unlock();
}

/**
  \brief Allocates physical memory from the category's physical heap. Updates the statistics
         and logs the allocation.
*/
// 0x83916888
void *XAllocator::Internal::AllocPhysicalMem(MemCategoryID catID, unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    mMutex.Lock();
    tCategorySetupData &categorySetupData = mCategorySetupDataList.at(catID.GetID());
    tHeapSetupData *heapSetupData = categorySetupData.mHeapSetupData[kMemType_Physical];
    void *mem = heapSetupData->mHeapAllocator->MallocAligned(size, align, alignOffset, flags, catID);

    const unsigned int blockSize = heapSetupData->mHeapAllocator->GetBlockSize(mem, false);
    heapSetupData->mHeapInfo.MemStatAlloc(blockSize);
    categorySetupData.mCategoryInfo.MemStatAlloc(blockSize, kMemType_Physical);
    mTotalAllocSize += blockSize;
    ++mTotalNumAllocs;
    ++GetThreadAllocsRef();
    GetThreadBytesAllocatedRef() += blockSize;
    LogAlloc(catID, kMemType_Physical, categorySetupData.mCategoryInfo.mName, debug_name, mem, blockSize, size,
             align, alignOffset, mTotalNumAllocs, mTotalAllocSize, blockSize - size);
    mMutex.Unlock();
    return mem;
}

/**
  \brief Frees physical memory to the block's heap (which must be its category's). Updates the
         statistics and logs the free.
*/
// 0x83916A00
void XAllocator::Internal::FreePhysicalMem(void *mem)
{
    mMutex.Lock();
    IHeap *pHeap = GetHeap(mem, kMemType_Physical);
    tCategorySetupData *categorySetupData = GetCategorySetupData(mem);
    tHeapSetupData *heapData = categorySetupData->mHeapSetupData[kMemType_Physical];
#line 2149
    XCORE_ASSERT(pHeap == heapData->mHeapAllocator);
    const unsigned int blockSize = pHeap->GetBlockSize(mem, false);
    heapData->mHeapInfo.MemStatFree(blockSize);
    categorySetupData->mCategoryInfo.MemStatFree(blockSize, kMemType_Physical);
    mTotalAllocSize -= blockSize;
    ++mTotalNumFrees;
    LogFree(categorySetupData->mCategoryInfo.mMemCategoryID, kMemType_Physical, mem, blockSize, mTotalNumAllocs, mTotalAllocSize);
    pHeap->Free(mem);
    mMutex.Unlock();
}

// RenderWare's memory functions (SetAsDefaultAllocator installs them): through the default
// ICoreAllocator. Reallocation is not supported.

// 0x839115A0
void *XAllocator::Internal::_RwMalloc(unsigned int size, const char *filename, int line)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(size, filename, 0, xcore::kDEFAULT_ALIGN, 0);
}

// 0x83911600
void *XAllocator::Internal::_RwRealloc(void *mem, unsigned int newSize, const char *filename, int line)
{
#line 2275
    XCORE_ASSERT(0);
    return NULL;
}

// 0x83911638
void *XAllocator::Internal::_RwMallocAligned(unsigned int size, unsigned int alignment, const char *filename, int line)
{
    return EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(size, filename, 0, alignment, 0);
}

// 0x83911680
void *XAllocator::Internal::_RwReallocAligned(void *mem, unsigned int newSize, unsigned int alignment, const char *filename, int line)
{
#line 2285
    XCORE_ASSERT(0);
    return NULL;
}

// 0x839116B8
void XAllocator::Internal::_RwFree(void *mem)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(mem, 0);
}

// 0x83911700
void XAllocator::Internal::_RwFreeAligned(void *mem)
{
    EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Free(mem, 0);
}

/// The heaps' malloc failure function (pContext is the Internal).
// 0x83916B38
bool XAllocator::Internal::_MallocFailed(IHeap *pIHeap, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable, void *pContext)
{
    return static_cast<XAllocator::Internal *>(pContext)->MallocFailed(pIHeap, nMallocRequestedSize, nAllocatorRequestedSize, nMaxAvailable);
}

/**
  \brief A heap ran out of memory: calls the alloc failure function (if any), flushes the
         memory log, prints the failure and breaks into the debugger.
  \return  false: the allocation is not retried.
*/
// 0x83911748
bool XAllocator::Internal::MallocFailed(IHeap *pIHeap, unsigned int nMallocRequestedSize, unsigned int nAllocatorRequestedSize, unsigned int nMaxAvailable)
{
    if (mpAllocFailureFunction != NULL)
        mpAllocFailureFunction(pIHeap->GetName(), nMallocRequestedSize, nAllocatorRequestedSize, nMaxAvailable, mpAllocFailureUserPtr);

    if (mMemLog != NULL)
        mMemLog->Flush();

    ConsolePrintFunction("\n--- OUT OF MEMORY (%s)---\n", pIHeap->GetName());
    ConsolePrintFunction("--- nMallocRequestedSize = %d\n", nMallocRequestedSize);
    ConsolePrintFunction("--- nAllocatorRequestedSize = %d\n", nAllocatorRequestedSize);
    ConsolePrintFunction("--- nMaxAvailable = %d\n", nMaxAvailable);
    DebugBreak();
    return false;
}

// 0x8391D0E8
void *XAllocator::Internal::CategoryAllocator::Alloc(unsigned int size, const char *debug_name, unsigned int flags)
{
    return mXAllocatorInternal->Alloc(mMemCatID, size, debug_name, (flags & mMemFlagsMask) | mMemFlagsOR);
}

// 0x8391C620
void *XAllocator::Internal::CategoryAllocator::Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    return mXAllocatorInternal->Alloc(mMemCatID, size, debug_name, (flags & mMemFlagsMask) | mMemFlagsOR, align, alignOffset);
}

// 0x8391C6B8
void XAllocator::Internal::CategoryAllocator::Free(void *block, unsigned int size)
{
    mXAllocatorInternal->Free(block, size);
}

// 0x83919AD8
unsigned int XAllocator::Internal::CategoryAllocator::GetBlockSize(void *ptr)
{
    return mXAllocatorInternal->GetBlockSize(ptr);
}

/// Allocates a resource in this category; resources are permanent memory (MEM_PERM).
// 0x8391C6E0
rw::Resource XAllocator::Internal::CategoryAllocator::DoAllocate(const rw::ResourceDescriptor &rd, const char *debug_name)
{
    return mXAllocatorInternal->DoAllocate(mMemCatID, rd, debug_name, (EA::Allocator::MEM_PERM & mMemFlagsMask) | mMemFlagsOR);
}

// 0x8391C730
void XAllocator::Internal::CategoryAllocator::DoFree(const rw::Resource &resource)
{
    mXAllocatorInternal->DoFree(resource);
}

// 0x83916B58
XAllocator::Internal::ContainerAllocator::ContainerAllocator()
    : mContainerId(kInvalidContainerId)
    , mActiveAllocs(0)
    , mInUse(false)
    , mSize(kDefaultContainerSize)
{
}

// 0x83911828
XAllocator::Internal::ContainerAllocator::~ContainerAllocator()
{
}

/**
  \brief Allocates the container's memory (mSize bytes) and builds a GeneralAllocator over it in
         mAllocatorBuf.
*/
// 0x83911838
void XAllocator::Internal::ContainerAllocator::AllocateContainer()
{
    mContainerId = XALLOCATOR_VIRTUAL_ALLOC(mSize);
    mAllocator = new (mAllocatorBuf) EA::Allocator::GeneralAllocator(mContainerId, mSize, false, false, NULL, NULL);
#line 2446
    XCORE_ASSERT(mContainerId != kInvalidContainerId);
}

/// Destroys the GeneralAllocator and frees the container's memory.
// 0x839118D8
void XAllocator::Internal::ContainerAllocator::FreeContainer()
{
    mAllocator->~GeneralAllocator();
    VirtualFree(mContainerId, 0, MEM_RELEASE);
    mContainerId = kInvalidContainerId;
}

/**
  \brief Allocates from the container (never physical memory: kMemFlagPhysical gets NULL). The
         allocation must succeed unless the flags have xcore::kMB_ALLOW_FAIL.
*/
// 0x83911938
void *XAllocator::Internal::ContainerAllocator::Alloc(unsigned int size, const char *debug_name, unsigned int flags)
{
    void *ptr = NULL;
    if (!(flags & kMemFlagPhysical))
        ptr = mAllocator->MallocAligned(size, xcore::kDEFAULT_ALIGN, 0, flags);
#line 2481
    XCORE_ASSERT((flags & xcore::kMB_ALLOW_FAIL) || ptr != NULL);

    if (ptr != NULL)
        ++mActiveAllocs;
    return ptr;
}

/// Allocates from the container; only the default alignment is supported.
// 0x839119D8
void *XAllocator::Internal::ContainerAllocator::Alloc(unsigned int size, const char *debug_name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
#line 2493
    XCORE_ASSERT(alignOffset == 0);
    XCORE_ASSERT(align <= xcore::kDEFAULT_ALIGN);
    return Alloc(size, debug_name, flags);
}

// 0x83911A60
void XAllocator::Internal::ContainerAllocator::Free(void *block, unsigned int size)
{
#line 2502
    XCORE_ASSERT(mActiveAllocs != 0);
    XCORE_ASSERT(block != NULL);
    mAllocator->Free(block);
    --mActiveAllocs;
}

/// Not supported.
// 0x83911AE8
unsigned int XAllocator::Internal::ContainerAllocator::GetBlockSize(void *ptr)
{
#line 2517
    XCORE_ASSERT(xFAIL);
    return 0;
}

// 0x83916BF0
XAllocator::Internal::LargeContainerAllocator::LargeContainerAllocator()
{
    mSize = kLargeContainerSize;
}

// 0x83916C78
XAllocator::Internal::SmallContainerAllocator::SmallContainerAllocator()
{
    mSize = kSmallContainerSize;
}

} // namespace xcore
