// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Manager: the ImageOperate singleton holding the allocator and the
/// reader, writer and converter factories.

#ifndef RW_GRAPHICS_IMAGEOPERATE_MANAGER_H
#define RW_GRAPHICS_IMAGEOPERATE_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/sharedglobal/sharedglobal.h"

#include <stddef.h>

namespace rw {

class IResourceAllocator;

namespace graphics {
namespace imageoperate {

class IConverterFactory;
class IReaderFactory;
class IWriterFactory;

/// The ImageOperate manager: one instance per process (kept in an rw::SharedGlobal, or another
/// module's instance taken over with SetSharedInstance) holding the allocator the library allocates
/// from and the factories that create image readers, writers and format converters.
class Manager
{
public:
    /// What Initialize sets the manager up with: the allocator (the registry's default allocator
    /// unless set; never NULL) and the reader, writer and converter factories.
    struct Options
    {
        rw::IResourceAllocator *allocator;
        IReaderFactory *readerFactory;
        IWriterFactory *writerFactory;
        IConverterFactory *converterFactory;

        Options(const Manager::Options &rhs);

        Options(rw::IResourceAllocator *alloc, IReaderFactory *readers, IWriterFactory *writers, IConverterFactory *converters);

        Options();

        void SetAllocator(rw::IResourceAllocator *alloc);

        void SetReaderFactory(IReaderFactory *readers);

        void SetWriterFactory(IWriterFactory *writers);

        void SetConverterFactory(IConverterFactory *converters);
    };

    /// The manager pointer as the shared global stores it (NULL until Initialize or
    /// SetSharedInstance).
    class ManagerPtrWrapper
    {
    public:
        Manager *ptr;

        /**
          \brief Starts out with no manager.
        */
        // 0x83444B88
        ManagerPtrWrapper()
        : ptr(NULL)
        {
        }
    };

private:
    static bool sIsSharedInstance;
    rw::IResourceAllocator *mAllocator;
    IReaderFactory *mReaderFactory;
    IWriterFactory *mWriterFactory;
    IConverterFactory *mConverterFactory;

public:
    static bool Initialize(const Manager::Options &options);

    static bool Initialize();

    static void Release();

    static Manager *GetInstance();

    static bool IsSharedInstance();

    static bool SetSharedInstance(Manager *managerInstance);

    static rw::IResourceAllocator *GetAllocator();

    static IReaderFactory *GetReaderFactory();

    static IWriterFactory *GetWriterFactory();

    static IConverterFactory *GetConverterFactory();

private:
    Manager(const Manager::Options &options);

    Manager(const Manager &);                   // not copyable (declared, never defined)

    ~Manager();

    const Manager &operator=(const Manager &);  // not assignable (declared, never defined)

    /**
      \brief Gets the process-wide manager pointer (the shared global's first use sets it to NULL).
      \return  A reference to the pointer, for reading and for setting.
    */
    // 0x8345BA88
    static Manager *&TheManagerPtr()
    {
        static rw::SharedGlobal<ManagerPtrWrapper, 1383774869> sManagerPtr;

        return sManagerPtr.Data().ptr;
    }
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_MANAGER_H
