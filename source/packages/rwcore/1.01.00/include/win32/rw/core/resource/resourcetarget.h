// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Xbox2 specific classes for the resource descriptors and resources.
///
/// The functions below sit on the lines they had in the original file (the PDB records them),
/// so the assert passes the line number the binary has (429).

#ifndef RW_CORE_RESOURCE_RESOURCETARGET_H
#define RW_CORE_RESOURCE_RESOURCETARGET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/baseresource.h"
#include "rw/core/resource/resource.h"

namespace rw
{

// ***********************************************************************************************************
// The kinds of memory of the PC (RW4w32, authentic PC RenderWare 4: 4 base resources, as
// Spore's PC .rw4 files): main memory, disposable memory (thrown away once the data that needs it
// has been fixed up; on PC it also holds all GPU data, type id 0x10030), and memory that need not
// be initialized, disposable or not. Names and values match EA's PC RenderWare 4 as recorded in the
// SimCity 2013 PC PDB (enum BASERESOURCE_*, BaseResourceDescriptors<4>; docs/survey_simcity_pdb.md).
//
// The Xbox 360 has a fifth class, physical memory (class 2, type id 0x10031). Xbox physical
// memory has no PC meaning: GPU data lives in class 1 (type id 0x10030), as in Spore's PC RW4.
// BASERESOURCE_PHYSICAL is kept as an alias of BASERESOURCE_DISPOSABLE so the code that asks for
// "the physical block" (the Xbox2*Physical* accessors below, renderengine, assman, xcore, the
// game) compiles unchanged and gets the class-1 block. The arena converter remaps Xbox class 2
// to PC class 1.

/**
 \enum BASERESOURCE_MAINMEMORY
 \enum BASERESOURCE_DISPOSABLE
 \enum BASERESOURCE_UNINITIALIZED
 \enum BASERESOURCE_DISPOSABLE_UNINITIALIZED
 \enum BASERESOURCE_NUMBEROFBASERESOURCETYPES
 \enum BASERESOURCE_PHYSICAL  alias of BASERESOURCE_DISPOSABLE (see above)
 */
enum {BASERESOURCE_MAINMEMORY = 0,
      BASERESOURCE_DISPOSABLE = 1,
      BASERESOURCE_UNINITIALIZED = 2,
      BASERESOURCE_DISPOSABLE_UNINITIALIZED = 3,
      BASERESOURCE_NUMBEROFBASERESOURCETYPES = 4,
      BASERESOURCE_PHYSICAL = BASERESOURCE_DISPOSABLE};
const char *const BASERESOURCE_BASERESOURCETYPENAMES[] = {"main memory",
                                                          "disposable",
                                                          "uninitialized",
                                                          "disposable uninitialized"};

/// PC port: whether BASERESOURCE_PHYSICAL names a block of its own (BASERESOURCE_PHYSICAL is an alias of BASERESOURCE_DISPOSABLE).
/// Code that adds up or walks the disposable and the physical block separately tests it so the
/// same block is not counted twice where the two are one.
static const bool BASERESOURCE_PHYSICAL_IS_SEPARATE = false;

typedef BaseResourceDescriptorType<BASERESOURCE_MAINMEMORY>  MemoryResourceDescriptor;
typedef BaseResourceDescriptorType<BASERESOURCE_DISPOSABLE>  DisposableResourceDescriptor;
typedef BaseResourceDescriptorType<BASERESOURCE_PHYSICAL>    Xbox2PhysicalResourceDescriptor;
typedef BaseResourceDescriptorType<BASERESOURCE_UNINITIALIZED> UninitializedResourceDescriptor;
typedef BaseResourceDescriptorType<BASERESOURCE_DISPOSABLE_UNINITIALIZED>
                                                             DisposableUninitializedResourceDescriptor;

typedef BaseResource MemoryResource;
typedef BaseResource DisposableResource;
typedef BaseResource Xbox2PhysicalResource;
typedef BaseResource UninitializedResource;
typedef BaseResource DisposableUninitializedResource;

// The getters below name the descriptor and the resource of each kind: GetMemoryResourceDescriptor()
// is GetBaseResourceDescriptor(BASERESOURCE_MAINMEMORY), and so on.
//
// A ResourceDescriptor is 32 bytes on PC (4 x size, alignment; 40 on the Xbox 360), a Resource
// 4 pointers (5 on the Xbox 360). Neither
// declares a copy constructor, assignment or destructor: those the compiler generates are fine
// (the destructor, which the binary has at 0x827FEF68, does nothing).
//
// BASERESOURCE_BASERESOURCETYPENAMES is a const array, so every file that includes this header
// has a copy of its own (the Xbox binary has 115 of them); the names are the ones
// GetBaseResourceTypeName gives.

/**
 class ResourceDescriptor
 */
class ResourceDescriptor : public BaseResourceDescriptors<BASERESOURCE_NUMBEROFBASERESOURCETYPES>
{
public:
    /**
     Constructor taking a single main memory resource descriptor (the other kinds stay empty).
     */
    // 0x82891630
    ResourceDescriptor(const MemoryResourceDescriptor &mainMemory = MemoryResourceDescriptor())
    {
        GetBaseResourceDescriptor(BASERESOURCE_MAINMEMORY) = mainMemory;
    }

    /**
     Create a Resource Descriptor from a main memory size and alignment
     (the other kinds stay empty).
     */
    // 0x829F0610
    ResourceDescriptor(unsigned int size, unsigned int alignment)
    {
        GetBaseResourceDescriptor(BASERESOURCE_MAINMEMORY) = MemoryResourceDescriptor(size, alignment);
    }

    // default copy constructor, assignment operator and destructors are okay
    // ResourceDescriptor(const ResourceDescriptor& other);
    // ResourceDescriptor operator=(const ResourceDescriptor& other);
    // ~ResourceDescriptor(const ResourceDescriptor& other);


    /**
     \return a const reference to the main memory resource descriptor.
     (The descriptors are BaseResourceDescriptors, of the BaseResourceDescriptorType of their kind.)
     */
    // 0x82EF4D20
    const MemoryResourceDescriptor &GetMemoryResourceDescriptor() const
    {
        return static_cast<const MemoryResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_MAINMEMORY));
    }

    /**
     \return a reference to the main memory resource descriptor.
     */
    // 0x82EF4D28
    MemoryResourceDescriptor &GetMemoryResourceDescriptor()
    {
        return static_cast<MemoryResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_MAINMEMORY));
    }


    /**
     \return a const reference the uninitialized memory resource descriptor.
     (No out-of-line copy in the binary, as for the other kinds below.)
     */
    const UninitializedResourceDescriptor &GetUninitializedResourceDescriptor() const
    {
        return static_cast<const UninitializedResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_UNINITIALIZED));
    }

    /**
     \return a reference to the uninitialized memory resource descriptor.
     Uninitialized memory is not cleared or fixed up when an arena is loaded.
     */
    UninitializedResourceDescriptor &GetUninitializedResourceDescriptor()
    {
        return static_cast<UninitializedResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_UNINITIALIZED));
    }


    /**
     \return a const reference the disposable memory resource descriptor.
     Disposable memory is freed once an arena has been fixed up.
     */
    const DisposableResourceDescriptor &GetDisposableResourceDescriptor() const
    {
        return static_cast<const DisposableResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_DISPOSABLE));
    }

    /**
     \return a reference to the disposable memory resource descriptor.
     (See the const version.)
     */
    DisposableResourceDescriptor &GetDisposableResourceDescriptor()
    {
        return static_cast<DisposableResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_DISPOSABLE));
    }


    /**
     \return a const reference the disposable uninitialized memory resource descriptor.
     Memory that is both disposable and uninitialized.
     */
    const DisposableUninitializedResourceDescriptor &GetDisposableUninitializedResourceDescriptor() const
    {
        return static_cast<const DisposableUninitializedResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_DISPOSABLE_UNINITIALIZED));
    }

    /**
     \return a reference to the disposable uninitialized memory resource descriptor.
     (See the const version.)
     */
    DisposableUninitializedResourceDescriptor &GetDisposableUninitializedResourceDescriptor()
    {
        return static_cast<DisposableUninitializedResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_DISPOSABLE_UNINITIALIZED));
    }


    /**
     \return a const reference the physically contiguous memory resource descriptor.
     Physical memory is what the GPU reads (textures, vertex and index buffers).
     */
    const Xbox2PhysicalResourceDescriptor &Xbox2GetPhysicalResourceDescriptor() const
    {
        return static_cast<const Xbox2PhysicalResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_PHYSICAL));
    }

    /**
     \return a reference to the physically contiguous memory resource descriptor.
     */
    // 0x82EBAA18
    Xbox2PhysicalResourceDescriptor &Xbox2GetPhysicalResourceDescriptor()
    {
        return static_cast<Xbox2PhysicalResourceDescriptor &>
               (GetBaseResourceDescriptor(BASERESOURCE_PHYSICAL));
    }

    /**
     \deprecated This is deprecated functionality

     \return a copy of the physically contiguous memory resource descriptor.
     Use Xbox2GetPhysicalResourceDescriptor().
     */
    Xbox2PhysicalResourceDescriptor GetPhysicalResourceDescriptor() const
    {
        // Reports the call on the system channel.
        rwDEPRECATEDM("Use Resource::Xbox2GetPhysicalResourceDescriptor()");
        return Xbox2GetPhysicalResourceDescriptor();
    }

    /**
     \deprecated This is deprecated functionality

     \return a reference to the physically contiguous memory resource descriptor.
     */
    Xbox2PhysicalResourceDescriptor &GetPhysicalResourceDescriptor()
    {
        // Reports the call on the system channel.
        rwDEPRECATEDM("Use Resource::Xbox2GetPhysicalResourceDescriptor()");
        return Xbox2GetPhysicalResourceDescriptor();
    }

    /**
     \deprecated This is deprecated functionality
     Use GetMemoryResourceDescriptor().GetSize()
     \return the memory size requirement from the main memory resource descriptor
     */
    // 0x82EF4D30
    unsigned int GetSize() const
    {
        return GetMemoryResourceDescriptor().GetSize();
    }

    /**
     \deprecated This is deprecated functionality

     \return the memory alignment requirement from the main memory resource descriptor
     */
    // 0x833C0730
    unsigned int GetAlignment() const
    {
        return GetMemoryResourceDescriptor().GetAlignment();
    }
};

/**
 \return the sum of two ResourceDescriptors: each kind added (aligned, then appended).
 */
// 0x833C9CD8
inline ResourceDescriptor operator+(const ResourceDescriptor &lhs, const ResourceDescriptor &rhs)
{
    ResourceDescriptor sum = lhs;
    sum += rhs;
    return sum;
}

/**
 \return the difference of two ResourceDescriptors: each kind's size subtracted (asserted not to wrap).
 */
// 0x833C9D38
inline ResourceDescriptor operator-(const ResourceDescriptor &lhs, const ResourceDescriptor &rhs)
{
    ResourceDescriptor diff = lhs;
    diff -= rhs;
    return diff;
}



/**
 class Resource
 */
class Resource : public BaseResources<BASERESOURCE_NUMBEROFBASERESOURCETYPES>
{
public:
    /**
     Constructor taking a single main memory resource (the other kinds stay NULL).
     */
    // 0x827FEF70
    Resource(const MemoryResource &mainMemory = MemoryResource())
    {
        GetBaseResource(BASERESOURCE_MAINMEMORY) = mainMemory;
    }

    // default copy constructor, assignment operator and destructors are okay
    // Resource(const Resource& other);
    // Resource operator=(const Resource& other);
    // ~Resource();

    /**
     \return the main memory resource
     (A copy of the pointer.)
     */
    // 0x8288A3F8
    MemoryResource GetMemoryResource() const
    {
        return GetBaseResource(BASERESOURCE_MAINMEMORY);
    }

    /**
     \return a reference the main memory resource
     */
    // 0x827FEFA0
    MemoryResource &GetMemoryResource()
    {
        return GetBaseResource(BASERESOURCE_MAINMEMORY);
    }


    /**
     \return the uninitialized memory resource
     (No out-of-line copy in the binary, as for the other kinds below.)
     */
    UninitializedResource GetUninitializedResource() const
    {
        return GetBaseResource(BASERESOURCE_UNINITIALIZED);
    }

    /**
     \return a reference to the uninitialized memory resource
     Uninitialized memory is not cleared or fixed up when an arena is loaded.
     */
    UninitializedResource &GetUninitializedResource()
    {
        return GetBaseResource(BASERESOURCE_UNINITIALIZED);
    }


    /**
     \return the disposable memory resource
     Disposable memory is freed once an arena has been fixed up.
     */
    DisposableResource GetDisposableResource() const
    {
        return GetBaseResource(BASERESOURCE_DISPOSABLE);
    }

    /**
     \return a reference to the disposable memory resource
     (See the const version.)
     */
    DisposableResource &GetDisposableResource()
    {
        return GetBaseResource(BASERESOURCE_DISPOSABLE);
    }


    /**
     \return the disposable uninitialized memory resource
     Memory that is both disposable and uninitialized.
     */
    DisposableUninitializedResource GetDisposableUninitializedResource() const
    {
        return GetBaseResource(BASERESOURCE_DISPOSABLE_UNINITIALIZED);
    }

    /**
     \return a reference to the disposable uninitialized memory resource
     (See the const version.)
     */
    DisposableUninitializedResource &GetDisposableUninitializedResource()
    {
        return GetBaseResource(BASERESOURCE_DISPOSABLE_UNINITIALIZED);
    }


    /**
     \return the physically contiguous memory resource
     */
    // 0x833FFFE8
    Xbox2PhysicalResource Xbox2GetPhysicalResource() const
    {
        return GetBaseResource(BASERESOURCE_PHYSICAL);
    }

    /**
     \return a reference to the physically contiguous memory resource
     */
    // 0x833FFFF0
    Xbox2PhysicalResource &Xbox2GetPhysicalResource()
    {
        return GetBaseResource(BASERESOURCE_PHYSICAL);
    }

    /**
     \deprecated This is deprecated functionality

     \return the physically contiguous memory resource
     Use Xbox2GetPhysicalResource().
     */
    Xbox2PhysicalResource GetPhysicalMemoryResource() const
    {
        // Reports the call on the system channel.
        rwDEPRECATEDM("Use Resource::Xbox2GetPhysicalResource()");
        return Xbox2GetPhysicalResource();
    }

    /**
     \deprecated This is deprecated functionality

     \return a reference to the physically contiguous memory resource
     */
    Xbox2PhysicalResource &GetPhysicalMemoryResource()
    {
        // Reports the call on the system channel.
        rwDEPRECATEDM("Use Resource::Xbox2GetPhysicalResource()");
        return GetBaseResource(BASERESOURCE_PHYSICAL);
    }


    /**
     \return the name of a specified base resource
     */
    // 0x82880C20
    static const char *GetBaseResourceTypeName(unsigned int index)
    {
        // index is a BASERESOURCE_ value
        rwASSERT(index < BASERESOURCE_NUMBEROFBASERESOURCETYPES);
        return BASERESOURCE_BASERESOURCETYPENAMES[index];
    }

    /**
     \return true if the BaseResource at a given index does not need to be initialized in an arena
     */
    // 0x82880CC8
    static bool IsBaseResourceTypeUninitialized(unsigned int index)
    {
        return (index == BASERESOURCE_UNINITIALIZED) || (index == BASERESOURCE_DISPOSABLE_UNINITIALIZED);
    }


    /**
     \return true if the BaseResource at a given index can be disposed after arena fixup
     */
    // 0x833C2980
    static bool IsBaseResourceTypeDisposable(unsigned int index)
    {
        return (index == BASERESOURCE_DISPOSABLE) || (index == BASERESOURCE_DISPOSABLE_UNINITIALIZED);
    }


    /**
     \return true if the BaseResource refers to physically contiguous memory
     */
    // 0x833BAF70
    static bool IsBaseResourceTypePhysical(unsigned int index)
    {
        return index == BASERESOURCE_PHYSICAL;
    }
};

/**
 \return the result off adding a ResourceDescriptor to a Resource: each block advanced by its kind.
 */
// 0x833C9DA0
inline Resource operator+(const Resource &resource, const ResourceDescriptor &descriptor)
{
    Resource sum = resource;
    sum += descriptor;
    return sum;
}

/**
 Subtract one Resource from another.
 \return lhs - rhs.
 The size will be the offset in bytes between respective Resources.
 The alignment values will be 1.
 */
// 0x833C9E00
inline ResourceDescriptor operator-(const Resource &lhs, const Resource &rhs)
{
    ResourceDescriptor diff;
    for (unsigned int i = 0; i < BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        unsigned int sizeDiff = MemCalculateOffset(lhs.GetBaseResource(i), rhs.GetBaseResource(i));
        diff.GetBaseResourceDescriptor(i) = BaseResourceDescriptor(sizeDiff, 1);
    }
    return diff;
}


// (The rwmovie container types the generator had put here, Relation, ICloner, IComparator, IDestructor,
// IListNode and SNode, are in rwmovie/private/struct.h, ilist.h and slist.h, the headers Skate 2 and
// Skate It name for them. SplitBits, MutablePointer, Status, int128_t and uint128_t are in
// rw/core/base/ostypes.h; RwHashedString is in rw/core/hashedstring.h; LLLink and LinkListTag are in
// rw/core/memory/linkedlist.h.)

} // namespace rw

#endif // RW_CORE_RESOURCE_RESOURCETARGET_H
