// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The ImageOperate Manager: the process-wide instance (in an rw::SharedGlobal) holding the allocator
/// and the reader, writer and converter factories; Initialize with no options makes the default
/// factories and frees them again in Release.
///
/// The asserts pass __LINE__: the functions sit on their lines of the original source (the PDB's), so
/// the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/resource/resourceallocatorregistry.h"
#include "rw/graphics/imageoperate/defaultconverterfactory.h"
#include "rw/graphics/imageoperate/defaultreaderfactory.h"
#include "rw/graphics/imageoperate/defaultwriterfactory.h"
#include "rw/graphics/imageoperate/iconverterfactory.h"
#include "rw/graphics/imageoperate/ireaderfactory.h"
#include "rw/graphics/imageoperate/iwriterfactory.h"
#include "rw/graphics/imageoperate/manager.h"

#include <new>

namespace rw {
namespace graphics {
namespace imageoperate {

/// Whether the instance is another module's, taken over with SetSharedInstance.
bool Manager::sIsSharedInstance;

/// The default factories Initialize() makes (freed by Release).
IReaderFactory *gDefaultReaderFactory;
IWriterFactory *gDefaultWriterFactory;
IConverterFactory *gDefaultConverterFactory;






















/**
  \brief Creates the manager with the registry's default allocator and new default reader, writer and
         converter factories.
  \return  True when the manager was created.
*/
// 0x8346FBD8
bool Manager::Initialize()
{
    Manager::Options options;
    rw::ResourceDescriptor desc;
    // Only one manager, and an allocator to make it with: the registry must have a default allocator.
    rw::IResourceAllocator *allocator = options.allocator;


    rwASSERTM(TheManagerPtr() == 0, ("Instance already exists"));
    rwASSERTM(options.allocator != 0, ("Must pass in a valid allocator for the imageoperate modules"));

    desc = rw::ResourceDescriptor(sizeof(DefaultReaderFactory), 4);
    rw::Resource readerResource = allocator->Allocate(desc);
    gDefaultReaderFactory = new (readerResource.GetMemoryResource()) DefaultReaderFactory;
    options.SetReaderFactory(gDefaultReaderFactory);
    desc = rw::ResourceDescriptor(sizeof(DefaultWriterFactory), 4);
    rw::Resource writerResource = allocator->Allocate(desc);
    gDefaultWriterFactory = new (writerResource.GetMemoryResource()) DefaultWriterFactory;
    options.SetWriterFactory(gDefaultWriterFactory);
    desc = rw::ResourceDescriptor(sizeof(DefaultConverterFactory), 4);
    rw::Resource converterResource = allocator->Allocate(desc);
    gDefaultConverterFactory = new (converterResource.GetMemoryResource()) DefaultConverterFactory;
    options.SetConverterFactory(gDefaultConverterFactory);

    desc = rw::ResourceDescriptor(sizeof(Manager), 4);
    rw::Resource managerResource = allocator->Allocate(desc);
    TheManagerPtr() = new (managerResource.GetMemoryResource()) Manager(options);
    return TheManagerPtr() != NULL;
}








































/**
  \brief Creates the manager with the given allocator and factories (all must be set).
  \return  True when the manager was created.
*/
// 0x8346FFF0
bool Manager::Initialize(const Manager::Options &options)
{
    // Only one manager, and a complete set of options.
    rwASSERTM(TheManagerPtr() == 0, ("Instance already exists"));
    rwASSERTM(options.allocator != 0, ("Must pass in a valid allocator for the imageoperate modules"));
    rwASSERTM(options.readerFactory != 0, ("Must pass in a valid reader factory for the imageoperate modules"));
    rwASSERTM(options.writerFactory != 0, ("Must pass in a valid writer factory for the imageoperate modules"));
    rwASSERTM(options.converterFactory != 0, ("Must pass in a valid converter factory for the imageoperate modules"));

    rw::ResourceDescriptor desc;
    desc = rw::ResourceDescriptor(sizeof(Manager), 4);
    rw::Resource resource = options.allocator->Allocate(desc);
    TheManagerPtr() = new (resource.GetMemoryResource()) Manager(options);
    return TheManagerPtr() != NULL;
}















/// \brief Destroys the manager, and the default factories Initialize() made.
// 0x8345D418
void Manager::Release()
{
    // There must be a manager, with its allocator.


    rwASSERTM(TheManagerPtr() != 0, ("Instance does not exist, call Manager::Initialize"));
    rwASSERTM(TheManagerPtr()->mAllocator != 0, ("Manager instance does not have valid allocator"));

    rw::IResourceAllocator *allocator = TheManagerPtr()->mAllocator;
    if (gDefaultReaderFactory != NULL)
    {
        allocator->Free(rw::Resource(gDefaultReaderFactory));
        gDefaultReaderFactory = NULL;
    }

    if (gDefaultWriterFactory != NULL)
    {
        allocator->Free(rw::Resource(gDefaultWriterFactory));
        gDefaultWriterFactory = NULL;
    }

    if (gDefaultConverterFactory != NULL)
    {
        allocator->Free(rw::Resource(gDefaultConverterFactory));
        gDefaultConverterFactory = NULL;
    }

    if (TheManagerPtr() != NULL)
    {
        allocator->Free(rw::Resource(TheManagerPtr()));
        TheManagerPtr() = NULL;
    }
}









// 0x8345D6C8: gets the manager (NULL before Initialize).
Manager *Manager::GetInstance()
{
    return TheManagerPtr();
}










/**
  \brief Uses another module's manager (or stops using it: NULL), when this module has none of its own.
  \return  True.
*/
// 0x8345D700
bool Manager::SetSharedInstance(Manager *managerInstance)
{
    // Not over an initialized manager of this module.

    rwASSERTM(((TheManagerPtr() == 0) || (managerInstance == 0)), ("Unable to use a shared instance when ImageOperate manager already initilized"));
    TheManagerPtr() = managerInstance;
    sIsSharedInstance = (managerInstance != NULL);
    return true;
}






// 0x83448A50: tells whether the manager is another module's (SetSharedInstance).
bool Manager::IsSharedInstance()
{
    return sIsSharedInstance;
}







/// \brief Gets the allocator the library allocates from.
// 0x8345D7E0
rw::IResourceAllocator *Manager::GetAllocator()
{
    // The manager must exist.
    rwASSERTM(TheManagerPtr() != 0, ("Manager is not initilized, call Manager::Initialize with a valid option set"));
    return TheManagerPtr()->mAllocator;
}






/// \brief Gets the reader factory.
// 0x8345D8D0
IReaderFactory *Manager::GetReaderFactory()
{
    // The manager must exist.
    rwASSERTM(TheManagerPtr() != 0, ("Manager is not initilized, call Manager::Initialize with a valid option set"));
    return TheManagerPtr()->mReaderFactory;
}






/// \brief Gets the writer factory.
// 0x8345D9C0
IWriterFactory *Manager::GetWriterFactory()
{
    // The manager must exist.
    rwASSERTM(TheManagerPtr() != 0, ("Manager is not initilized, call Manager::Initialize with a valid option set"));
    return TheManagerPtr()->mWriterFactory;
}






/// \brief Gets the converter factory.
// 0x8345DAB0
IConverterFactory *Manager::GetConverterFactory()
{
    // The manager must exist.
    rwASSERTM(TheManagerPtr() != 0, ("Manager is not initilized, call Manager::Initialize with a valid option set"));
    return TheManagerPtr()->mConverterFactory;
}













/// \brief Constructs options with the registry's default allocator and no factories.
// 0x83448A60
Manager::Options::Options()
: allocator(NULL), readerFactory(NULL), writerFactory(NULL), converterFactory(NULL)
{
    allocator = &rw::ResourceAllocatorRegistry::GetDefaultAllocator();
}









/// \brief Constructs options (alloc NULL: the registry's default allocator; the factories must be set).
// 0x83448AB0
Manager::Options::Options(rw::IResourceAllocator *alloc, IReaderFactory *readers, IWriterFactory *writers, IConverterFactory *converters)
: allocator(alloc), readerFactory(readers), writerFactory(writers), converterFactory(converters)
{
    // No allocator: the registry's default one.
    if (alloc == NULL)
    {
        allocator = &rw::ResourceAllocatorRegistry::GetDefaultAllocator();
    }
    rwASSERTM(readers != 0, ("Cannot set Manager's reader factory to NULL"));
    rwASSERTM(writers != 0, ("Cannot set Manager's writer factory to NULL"));
    rwASSERTM(converters != 0, ("Cannot set Manager's converter factory to NULL"));
}












// 0x83448BF8: copies options.
Manager::Options::Options(const Manager::Options &rhs)
: allocator(rhs.allocator), readerFactory(rhs.readerFactory), writerFactory(rhs.writerFactory),
  converterFactory(rhs.converterFactory)
{
}







// 0x83448C20: sets the allocator (never NULL).
void Manager::Options::SetAllocator(rw::IResourceAllocator *alloc)
{
    rwASSERTM(alloc != 0, ("Cannot set Manager's allocator to NULL"));
    allocator = alloc;
}







// 0x83448CB0: sets the reader factory (never NULL).
void Manager::Options::SetReaderFactory(IReaderFactory *readers)
{
    rwASSERTM(readers != 0, ("Cannot set Manager's reader factory to NULL"));
    readerFactory = readers;
}







// 0x83448D40: sets the writer factory (never NULL).
void Manager::Options::SetWriterFactory(IWriterFactory *writers)
{
    rwASSERTM(writers != 0, ("Cannot set Manager's writer factory to NULL"));
    writerFactory = writers;
}







// 0x83448DD0: sets the converter factory (never NULL).
void Manager::Options::SetConverterFactory(IConverterFactory *converters)
{
    rwASSERTM(converters != 0, ("Cannot set Manager's converter factory to NULL"));
    converterFactory = converters;
}














// 0x83448E60: constructs the manager from its options.
Manager::Manager(const Manager::Options &options)
: mAllocator(options.allocator), mReaderFactory(options.readerFactory), mWriterFactory(options.writerFactory),
  mConverterFactory(options.converterFactory)
{
}















// 0x83448E88: destroys the manager (nothing to release; Release frees it).
Manager::~Manager()
{
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
