// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inventory of shared, reference-counted resources (collision volumes and aggregates, assembly
/// definitions, bit tables), filed by resource type and key.

#ifndef UTIL_INVENTORY_H
#define UTIL_INVENTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RefCounter.h"
#include "EASTL/fixed_map.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/list.h"
#include "scaffold/util/FastString.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

/// Loader of one resource type: loads, unloads and reloads the resource a key names.
class IResourceTypeInfo
{
public:
    // 0x82D04EA0
    virtual ~IResourceTypeInfo()
    {
    }

    virtual void *LoadResource(const Util::FastString<60> &key) = 0;

    virtual void UnloadResource(void *resource, const Util::FastString<60> &key) = 0;

    virtual void *ReloadResource(void *current, const Util::FastString<60> &key) = 0;
};

/// The type information of the resources of type T. Only the specializations exist, one per
/// resource type (physics/physicsinventory.h); the argument only selects the type.
template <typename T>
IResourceTypeInfo *GetResourceTypeInfo(const T *resource);

/// Key of the resources added without one (AddHiddenResource).
extern const Util::FastString<60> kInvalidKey;

/// Shared store of loaded resources. Each resource is filed under its type information and key
/// and reference counted: the inventory holds one reference, every Ref handed out another, and
/// the resource is unloaded through its type information when the last one goes. Hidden resources
/// have no key and cannot be found or flushed.
class Inventory
{
public:
    /// One resource of the inventory: the loaded object, its type information and its key. Made
    /// only by the inventory, from a pool (util/inventory.cpp).
    class Resource : public RefCounter
    {
        friend class Inventory;

        void *mResource;
        IResourceTypeInfo *mTypeInfo;
        Util::FastString<60> mKey;

        // 0x82A0A740
        Resource(void *resource, IResourceTypeInfo *typeInfo, const Util::FastString<60> &key)
            : mResource(resource), mTypeInfo(typeInfo), mKey(key)
        {
        }

        // The assert reports line 49 of the original header (#line).
        // 0x82A0A918
#line 47
        virtual ~Resource()
        {
            XCORE_ASSERT(mResource && mTypeInfo);
            mTypeInfo->UnloadResource(mResource, mKey);
        }

        static void *operator new(unsigned int size);

        static void operator delete(void *ptr);

    public:
        // 0x82A5F0D8
        void *GetResource() const
        {
            return mResource;
        }

        // 0x830A2DA8
        const Util::FastString<60> &GetKey() const
        {
            return mKey;
        }
    };

    typedef eastl::intrusive_ptr<Inventory::Resource> ResourcePtr;
    typedef eastl::list<eastl::intrusive_ptr<Inventory::Resource>,eastl::allocator> Bucket;
    typedef eastl::fixed_map<IResourceTypeInfo *,eastl::list<eastl::intrusive_ptr<Inventory::Resource>,eastl::allocator>,16,1,eastl::less<IResourceTypeInfo *>,eastl::allocator> BucketMap;

    /// Typed handle to a resource of the inventory. It holds a reference, so the resource stays
    /// loaded while a Ref to it exists; an empty Ref is not valid.
    template <typename T>
    class Ref
    {
        friend class Inventory;

        ResourcePtr mResource;

        // Only the inventory makes references to its resources.
        // 0x829EDCE0: <rw::collision::Volume> (0x829EDD20 <rw::collision::Aggregate>,
        //     0x82A60EF8 <rw::physics::AssemblyDefinition>, 0x82A60F80 <rw::BitTable>)
        Ref(Resource *resource) : mResource(resource) {}

    public:
        // 0x829F3CE0: <rw::collision::Volume> (0x82A62558 <rw::physics::AssemblyDefinition>,
        //     0x82B55DD8 <rw::BitTable>)
        Ref() {}

        // 0x829F3CF0: <rw::collision::Volume>
        Ref(const Ref &other) : mResource(other.mResource) {}

        // 0x829F3D38: <rw::collision::Volume> (0x829F3DA8 <rw::collision::Aggregate>,
        //     0x82A62568 <rw::physics::AssemblyDefinition>, 0x82A625D8 <rw::BitTable>)
        ~Ref() {}

        // 0x82D275D0: <rw::BitTable>
        void Reset() { mResource.reset(); }

        // 0x829ED5A8: <rw::collision::Volume> (0x82A60F38 <rw::physics::AssemblyDefinition>,
        //     0x82B54850 <rw::BitTable>)
        bool IsValid() const { return mResource; }

        // 0x82A5F480: <rw::physics::AssemblyDefinition> (0x82B564C0 <rw::BitTable>,
        //     0x82D0DAA8 <rw::collision::Volume>)
        T *Get() { return static_cast<T *>(mResource->GetResource()); }

        // 0x82D0DAB8: <rw::collision::Volume>
        const T *Get() const { return static_cast<const T *>(mResource->GetResource()); }

        // The asserts report lines 88 and 91 of the original header (#line). The const overloads
        // are not in the binary.
        // 0x82D9E8E0: <rw::BitTable>
#line 88
        T *operator->() { XCORE_ASSERT(IsValid()); return Get(); }
        const T *operator->() const { XCORE_ASSERT(IsValid()); return Get(); }
        // 0x82D165C8: <rw::collision::Volume>
        T &operator*() { XCORE_ASSERT(IsValid()); return *Get(); }
        const T &operator*() const { XCORE_ASSERT(IsValid()); return *Get(); }

        // 0x829F9250: <rw::collision::Volume> (0x82A642A8 <rw::physics::AssemblyDefinition>,
        //     0x82B56638 <rw::BitTable>)
        Ref &operator=(const Ref &src) { mResource = src.mResource; return *this; }
    };

private:
    eastl::fixed_map<IResourceTypeInfo *,eastl::list<eastl::intrusive_ptr<Inventory::Resource>,eastl::allocator>,16,1,eastl::less<IResourceTypeInfo *>,eastl::allocator> mResources;
    eastl::list<eastl::intrusive_ptr<Inventory::Resource>,eastl::allocator> mHidden;

public:
    Inventory();

    ~Inventory();

    void Flush(const Util::FastString<60> &key);

    void Flush();

    void FlushUnreferenced();

    /**
      \brief Looks up the resource of type T filed under a key.
      \param key  Key of the resource.
      \param ref  Receives a reference to the resource, or is emptied when there is none.
      \return     Whether the resource was found.
    */
    // 0x82A67D58: <rw::physics::AssemblyDefinition> (0x82B57B90 <rw::BitTable>)
    template <typename T>
    bool FindResource(const Util::FastString<60> &key, Ref<T> &ref) const
    {
        ref.mResource = FindResourceInternal(GetResourceTypeInfo<T>(NULL), key);
        return ref.IsValid();
    }

    /**
      \brief Adds a loaded resource under a key.
      \param resource  The resource; from now on the inventory unloads it.
      \param key       Key to file it under.
      \return          Reference to the new inventory resource.
    */
    // 0x82A13938: <rw::collision::Volume> (0x82A680E0 <rw::physics::AssemblyDefinition>,
    //     0x82B57FF0 <rw::BitTable>)
    template <typename T>
    Ref<T> AddResource(T *resource, const Util::FastString<60> &key)
    {
        ResourcePtr entry(new Resource(resource, GetResourceTypeInfo(resource), key));
        mResources[entry->mTypeInfo].push_back(entry);
        return Ref<T>(entry.get());
    }

    /**
      \brief Adds a loaded resource without a key: it cannot be found or flushed, and stays until
             the inventory is destroyed.
      \param resource  The resource; from now on the inventory unloads it.
      \return          Reference to the new inventory resource.
    */
    // 0x82A0E268: <rw::collision::Aggregate> (0x82A67DF0 <rw::BitTable>,
    //     0x82A67F68 <rw::collision::Volume>)
    template <typename T>
    Ref<T> AddHiddenResource(T *resource)
    {
        ResourcePtr entry(new Resource(resource, GetResourceTypeInfo(resource), kInvalidKey));
        mHidden.push_back(entry);
        return Ref<T>(entry.get());
    }

private:
    /**
      \brief Looks up a resource by type information and key.
      \param typeInfo  Type information the resource is filed under.
      \param key       Key of the resource.
      \return          The resource, or NULL.
    */
    // 0x82A675E8
    Inventory::Resource *FindResourceInternal(IResourceTypeInfo *typeInfo, const Util::FastString<60> &key) const
    {
        BucketMap::const_iterator bucket = mResources.find(typeInfo);
        if (bucket != mResources.end())
        {
            for (Bucket::const_iterator it = bucket->second.begin(), itEnd = bucket->second.end();
                 it != itEnd; ++it)
            {
                if ((*it)->GetKey() == key)
                    return it->get();
            }
        }

        return NULL;
    }
};

} // namespace Sk8

#endif // UTIL_INVENTORY_H
