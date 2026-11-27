// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The resource inventory: the pool its resources come from, and flushing resources by key or
/// when nothing else references them.

#include "Inventory.h"

#include "scaffold/core/memory/memcategories.h"
#include "scaffold/core/memory/SmallObjectAllocator.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {

// The key of the hidden resources.
// (Construction: the dynamic initializer at 0x841F2CF0.)
const Util::FastString<60> kInvalidKey("invalid");

} // namespace Sk8

namespace {

/// Number of resources each core block of the pool holds.
enum { kInvResourcesPerBlock = 1024 };

/// Pool of the inventory's Resource objects (operator new and delete of Inventory::Resource),
/// created on first use, growing by blocks of system memory.
class InvResourceAllocator : public SmallObjectAllocator<Sk8::Inventory::Resource>
{
public:
    // 0x830BB980
    InvResourceAllocator()
    {
        Init(kInvResourcesPerBlock,
             SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get().GetCoreAllocator(kMemCategory_System),
             kSmallObjectAllocatorGrowOnFull);
    }

    /// The pool, constructed by the first call.
    // 0x830BF000
    static InvResourceAllocator &Get()
    {
        static InvResourceAllocator s_Alloc;
        return s_Alloc;
    }
};

} // namespace

namespace Sk8 {

/**
  \brief Allocates a Resource from the pool.
  \param size  Size of the object (always sizeof(Resource): the pool's objects have that size).
  \return      The memory, or NULL when the pool cannot grow.
*/
// 0x830BF098
void *Inventory::Resource::operator new(unsigned int size)
{
    return InvResourceAllocator::Get().Malloc();
}

/**
  \brief Returns a Resource's memory to the pool.
  \param ptr  The memory (NULL is ignored).
*/
// 0x830BF0C8
void Inventory::Resource::operator delete(void *ptr)
{
    if (ptr != NULL)
    {
        InvResourceAllocator::Get().Free(ptr);
    }
}

// 0x830C78A8
Inventory::Inventory()
{
}

/// Releases the inventory's references; resources nothing else references are unloaded.
// 0x830C77D8
Inventory::~Inventory()
{
}

/**
  \brief Drops the inventory's references to the resources filed under a key (of every type);
         those nothing else references are unloaded.
  \param key  Key of the resources.
*/
// 0x830C6F88
void Inventory::Flush(const Util::FastString<60> &key)
{
    for (BucketMap::iterator bucketIt = mResources.begin(), bucketEnd = mResources.end();
         bucketIt != bucketEnd; ++bucketIt)
    {
        Bucket &bucket = bucketIt->second;
        Bucket::iterator it = bucket.begin();
        while (it != bucket.end())
        {
            if ((*it)->GetKey() == key)
            {
                it = bucket.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
}

/// Unloads the resources only the inventory references (their reference count is 1).
// 0x830C3178
void Inventory::FlushUnreferenced()
{
    for (BucketMap::iterator bucketIt = mResources.begin(), bucketEnd = mResources.end();
         bucketIt != bucketEnd; ++bucketIt)
    {
        Bucket &bucket = bucketIt->second;
        Bucket::iterator it = bucket.begin();
        while (it != bucket.end())
        {
            if ((*it)->UseCount() == 1)
            {
                it = bucket.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
}

} // namespace Sk8
