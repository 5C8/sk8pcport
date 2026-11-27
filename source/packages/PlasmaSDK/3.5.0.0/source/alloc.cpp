// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Allocator: the PlasmaSDK allocator singleton (AllocatorImpl, created as AllocatorImplDebug), the
/// DirtySock memory hooks and plasma_eastl::allocator, which all allocate through it (or the C heap when the
/// application installed none).

#include "fesl/alloc.h"
#include "fesl/debug.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/util.h"
#include "eastl/allocator.h"
#include "eastl/fixed_string.h"
#include "eastl/fixed_vector.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Fesl {

enum { kMaxMemNameLength = 64 };    // Characters a MemNameString holds; longer names are cut short.

/// The allocator Allocator::Init creates in this build: an AllocatorImpl that keeps a stack of up
/// to 32 allocation names (pushed and popped by AllocNamePusher; names over 64 characters are cut
/// short) and passes the top one, or "PLASMA-UNNAMED-ALLOC", to the application's allocate
/// function.
class AllocatorImplDebug : public AllocatorImpl
{
    typedef plasma_eastl::fixed_string<char,65,0> MemNameString;
    typedef plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,65,0>,32,0> MemNameVector;
protected:
    plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,65,0>,32,0> mNameVector;

public:














    // 0x83257320
    AllocatorImplDebug(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int)) : AllocatorImpl(fa, fd) {}
protected:
    /// Pushes an allocation name (cut short to kMaxMemNameLength characters).
    // 0x83257380
    virtual void PushMemName(const char *name)
    {

        if (strlen(name) > kMaxMemNameLength)
        {
            char shortName[kMaxMemNameLength + 1] = { 0 };
            Utilities::StringCopy(shortName, kMaxMemNameLength, name);
            mNameVector.push_back(shortName);
        }
        else
            mNameVector.push_back(name);
    }
    /// Pops the current allocation name.
    // 0x83257458
    virtual void PopMemName()
    {
        mNameVector.pop_back();
    }
    /// The current allocation name, or "PLASMA-UNNAMED-ALLOC" when none is pushed.
    // 0x83257488
    virtual const char *GetCurrentMemName()
    {
        if (mNameVector.size() == 0)
            return "PLASMA-UNNAMED-ALLOC";

        const char *str = mNameVector.back().c_str();
        return str;
    }
};

static void *MallocAllocator(unsigned int size, const char *reason, unsigned int at);
static void FreeDeallocator(void *ptr, unsigned int at);

/// gInstance
///
/// The allocator singleton (NULL until Allocator::Init and after Allocator::Destroy).
///
AllocatorImpl *AllocatorImpl::gInstance;





























/// Creates the allocator singleton (see AllocatorImpl::Init).
// 0x8321E308
void Allocator::Init(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int))
{
    AllocatorImpl::Init(fa, fd);
}
/// Destroys the allocator singleton (see AllocatorImpl::Destroy).
// 0x8321E338
void Allocator::Destroy()
{
    AllocatorImpl::Destroy();
}

/// Creates the allocator singleton once: an AllocatorImplDebug over fa/fd, or over malloc/free (both NULL).
// 0x8321E358
void AllocatorImpl::Init(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int))
{
    FESL_ASSERT((fa != NULL && fd != NULL) || (fa == NULL && fd == NULL));

    if (gInstance != NULL)
        return;

    if (fa != NULL)
    {





        void *buf = fa(sizeof(AllocatorImplDebug), "AllocatorImplDebug::Init", ALLOCATION_TYPE_DEFAULT);
        gInstance = new (buf) AllocatorImplDebug(fa, fd);
    }

    else
    {





        void *buf = MallocAllocator(sizeof(AllocatorImplDebug), "AllocatorImplDebug::Init", ALLOCATION_TYPE_DEFAULT);
        gInstance = new (buf) AllocatorImplDebug(MallocAllocator, FreeDeallocator);
    }

}
/// Destroys the title parameters and frees the allocator singleton (its destructor is not run).
// 0x8321E510
void AllocatorImpl::Destroy()
{
    if (gInstance == NULL)
        return;



    if (TitleParametersImpl::Instance() != NULL)
    {
        TitleParametersImpl::DestroyInstance();
    }





    void (*fd)(void *, unsigned int) = gInstance->mDeallocator;
    fd(gInstance, ALLOCATION_TYPE_DEFAULT);
    gInstance = NULL;
}
/// Makes an allocator that calls fa and fd.
// 0x8321E5A0
AllocatorImpl::AllocatorImpl(void *(*fa)(unsigned int, const char *, unsigned int), void (*fd)(void *, unsigned int))
{
    mAllocator   = fa;
    mDeallocator = fd;














}




/// Replaces the application's allocate function.
// 0x8321E608
void AllocatorImpl::SetAllocator(void *(*fa)(unsigned int, const char *, unsigned int))
{
    mAllocator = fa;
}




/// Replaces the application's free function.
// 0x8321E638
void AllocatorImpl::SetDeallocator(void (*fd)(void *, unsigned int))
{
    mDeallocator = fd;
}




/// PS3 container memory: nothing to do in this build.
// 0x8321E668
void AllocatorImpl::SetPS3ContainerAllocator(unsigned int (*fa)(unsigned int))
{



}



/// PS3 container memory: nothing to do in this build.
// 0x8321E690
void AllocatorImpl::SetPS3ContainerDeallocator(void (*fd)(unsigned int))
{



}



/// Allocates size bytes through the application's allocate function under the current allocation name
/// (at: what the memory is for); NULL when there is no allocate function.
// 0x8321E6B8
void *AllocatorImpl::Alloc(unsigned int size, AllocationType at)
{
    if (mAllocator == NULL)
        return NULL;


    void *ptr = mAllocator(size, GetCurrentMemName(), at);



























    return ptr;
}
/**
  \brief Frees through the application's free function (nothing for NULL or without one).
  \param ptr  The memory.
  \param at   What the memory was for.
*/
// 0x8321E758
void AllocatorImpl::Free(void *ptr, AllocationType at)
{
    if (mDeallocator == NULL || ptr == NULL)
        return;














    mDeallocator(ptr, at);

}



/// Allocation totals are not tracked in this build: 0.
// 0x8321E7B8
unsigned int AllocatorImpl::GetTotalAlloc()
{



    return 0;

}



/// Allocation totals are not tracked in this build: 0.
// 0x8321E7E8
unsigned int AllocatorImpl::GetTotalFreed()
{



    return 0;

}




































/// The allocator singleton, or NULL (with a message) before Allocator::Init.
// 0x8321E818
Allocator *Allocator::Instance()
{
    return AllocatorImpl::InternalInstance();
}
/// The allocator singleton, or NULL (with a message) before Allocator::Init.
// 0x8321E840
AllocatorImpl *AllocatorImpl::InternalInstance()
{
    if (gInstance == NULL)
    {


        printf("no FESL allocator defined\n");
    }
    return gInstance;
}





/// The allocate function used when the application gives none: malloc.
// 0x8321E890
static void *MallocAllocator(unsigned int size, const char *reason, unsigned int at)
{
    return malloc(size);
}




/// The free function used when the application gives none: free.
// 0x8321E8C8
static void FreeDeallocator(void *ptr, unsigned int at)
{
    free(ptr);
}

} // namespace Fesl




/**
  \brief DirtySock's memory hook: allocates through the FESL allocator, named for the DirtySock module
         (its four-character code), or from malloc when there is none.
  \param iSize       Bytes to allocate.
  \param iMemModule  The DirtySock module's four-character code.
  \param iMemGroup   The DirtySock memory group (not used).
  \return            The memory.
*/
// 0x8321E8F8
void *DirtyMemAlloc(int iSize, int iMemModule, int iMemGroup)
{
    if (Fesl::AllocatorImpl::InternalInstance() != NULL)
    {

        // The allocation name is the module code as text, most significant character first.
        char str[5] = { 0 };

        str[0] = (char)((iMemModule >> 24) & 0xFF);
        str[1] = (char)((iMemModule >> 16) & 0xFF);
        str[2] = (char)((iMemModule >> 8) & 0xFF);
        str[3] = (char)(iMemModule & 0xFF);
        Fesl::AllocNamePusher tempMemPusher(str);


        return Fesl::AllocatorImpl::InternalInstance()->Alloc(iSize, Fesl::ALLOCATION_TYPE_DEFAULT);
    }

    return malloc(iSize);
}





/// DirtySock's memory hook: frees through the FESL allocator, or with free when there is none.
// 0x8321EA48
void DirtyMemFree(void *pMem, int iMemModule, int iMemGroup)
{
    if (Fesl::AllocatorImpl::InternalInstance() != NULL)
        Fesl::AllocatorImpl::InternalInstance()->Free(pMem, Fesl::ALLOCATION_TYPE_DEFAULT);
    else
        free(pMem);
}

namespace plasma_eastl {
/// Makes an allocator with a debug name (PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME for NULL).
// 0x8321EAC0
allocator::allocator(const char *pName)
{

    mpName = pName ? pName : PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME;

}
/// Copies an allocator (its name).
// 0x8321EB30
allocator::allocator(const allocator &alloc)
{

    mpName = alloc.mpName;

}
/// Makes an allocator like another, with its own debug name (PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME for NULL).
// 0x8321EB70
allocator::allocator(const allocator &, const char *pName)
{

    mpName = pName ? pName : PLASMA_EASTL_ALLOCATOR_DEFAULT_NAME;

}
/// Assignment keeps this allocator's own name.
// 0x8321EBE0
allocator &allocator::operator=(const allocator &)
{

    return *this;
}
/// The debug name.
// 0x8321EC10
const char *allocator::get_name() const
{

    return mpName;



}
/// Sets the debug name.
// 0x8321EC40
void allocator::set_name(const char *pName)
{

    mpName = pName;

}
/// Allocates through the FESL allocator, or from malloc when there is none.
// 0x8321EC70
void *allocator::allocate(size_t n, int flags)
{
    if (Fesl::AllocatorImpl::InternalInstance() != NULL)
        return Fesl::AllocatorImpl::InternalInstance()->Alloc(n, Fesl::ALLOCATION_TYPE_DEFAULT);
    return malloc(n);







}
/// Allocates through the FESL allocator, or from malloc when there is none (alignment is not honored).
// 0x8321ECF0
void *allocator::allocate(size_t n, size_t alignment, size_t offset, int flags)
{
    if (Fesl::AllocatorImpl::InternalInstance() != NULL)
        return Fesl::AllocatorImpl::InternalInstance()->Alloc(n, Fesl::ALLOCATION_TYPE_DEFAULT);
    return malloc(n);







}
/// Frees through the FESL allocator, or with free when there is none.
// 0x8321ED78
void allocator::deallocate(void *p, size_t)
{
    if (Fesl::AllocatorImpl::InternalInstance() != NULL)
        return Fesl::AllocatorImpl::InternalInstance()->Free(p, Fesl::ALLOCATION_TYPE_DEFAULT);
    else
        free(p);



}
/// All allocators are equal (they share the FESL allocator).
// 0x8321EDF0
bool operator==(const allocator &, const allocator &)
{
    return true;
}
/// All allocators are equal (they share the FESL allocator).
// 0x8321EE20
bool operator!=(const allocator &, const allocator &)
{
    return false;
}

} // namespace plasma_eastl
