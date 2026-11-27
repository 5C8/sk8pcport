// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The image writer front end: ImageWriter<N> (the binary has only ImageWriter<ANY>), which copies
/// the function table of the writer module chosen by ID into its handle and writes through it.
///
/// The asserts and messages pass __LINE__: the functions sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/iabout.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/imagewriter.h"
#include "rw/graphics/imageoperate/iwriterfactory.h"
#include "rw/graphics/imageoperate/manager.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Sets up a writer handle for a module: stream, module id and frame count, no state yet.
*/
// 0x83456EC0
void WriterBasicHandleInitialization(WriterHandle *handle, rw::core::filesys::IFileStream *file, int framecount, unsigned int id)


{
    handle->SetStream(file);
    handle->SetModuleID(id);
    handle->SetFrameCount(framecount);
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
}







/// \brief Constructs a writer with a cleared handle (no module, no stream).
// 0x83456EE0: ImageWriter<ANY>
template <int N>
ImageWriter<N>::ImageWriter()
{
    memset(&mHandle, 0, sizeof(mHandle));
}












/**
  \brief Opens a file for writing with the writer module id (never ANY): copies the module's
         function table into the handle and calls its Open.
  \param file        The stream to write.
  \param framecount  The number of frames that will be written (-1: unknown).
  \param id          The writer module.
  \return            The module's Open result, or -1 for a module the factory does not have.
*/
// 0x83467A98: ImageWriter<ANY>
template <int N>
int ImageWriter<N>::Open(rw::core::filesys::IFileStream *file, int framecount, unsigned int id)
{

    rwASSERTM(id != ANY, ("Cannot write to the ANY module, you must define a destination format"));
    mHandle.SetStream(file);
    mHandle.SetModuleID(id);
    mHandle.SetModuleState(NULL);
    mHandle.SetCurrentFrame(0);
    mHandle.SetFrameCount(framecount);
    ImageWriterVTable *vtable = Manager::GetWriterFactory()->GetWriterVTable(id);
    if (vtable && vtable->Open)
    {
        *mHandle.GetVTable() = *vtable;
        return mHandle.GetVTable()->Open(file, framecount, &mHandle);
    }
    rwMESSAGE(("Attempt to Open a file of an unsupported file format for writing"));
    return -1;
}












/**
  \brief Writes a frame through the module.
  \param image  The image (must have pixels).
  \param meta   Meta elements for the module, or NULL.
  \return       The module's Write result.
*/
// 0x83467BC8: ImageWriter<ANY>
template <int N>
int ImageWriter<N>::Write(Image &image, Meta *meta)
{

    rwASSERTM(image.IsValid(), ("Call to ImageWriter::Write function with invalid pixel buffer"));
    rwASSERTM(mHandle.GetStream() != 0, ("Attempt to write from an uninitialized module"));
    return mHandle.GetVTable()->Write(mHandle, image, meta);
}




/// \brief Closes the file through the module.
// 0x83456F00: ImageWriter<ANY>
template <int N>
int ImageWriter<N>::Close()
{
    return mHandle.GetVTable()->Close(mHandle);
}







/// \brief Gets the About of the open module.
// 0x83456F10: ImageWriter<ANY>
template <int N>
const IAbout *ImageWriter<N>::About()
{
    return mHandle.GetVTable()->About();
}






/**
  \brief Gets the About of a writer module.
  \param id  The writer module.
  \return    Its About, from the writer factory's About function for id.
*/
// 0x83467CC0: ImageWriter<ANY>
template <int N>
const IAbout *ImageWriter<N>::About(unsigned int id)
{
    return Manager::GetWriterFactory()->GetModuleAboutFunction(id)();
}

// The one instance the library provides.
template class ImageWriter<ANY>;

} // namespace imageoperate
} // namespace graphics
} // namespace rw
