// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The image reader front end: ImageReader<N> (the binary has only ImageReader<ANY>), which picks the
/// reader module whose Match is most confident, copies its function table into its handle and reads
/// through it; and ModuleIDIterator, which walks the reader factory's module IDs.
///
/// The asserts and messages pass __LINE__: the functions sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/iabout.h"
#include "rw/graphics/imageoperate/image.h"
#include "rw/graphics/imageoperate/imagereader.h"
#include "rw/graphics/imageoperate/ireaderfactory.h"
#include "rw/graphics/imageoperate/manager.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {







/// \brief Sets up a reader handle for a module: its stream and module id.
// 0x83456B00
void ReaderBasicHandleInitialization(ReaderHandle *handle, rw::core::filesys::IFileStream *file, unsigned int id)
{
    handle->SetStream(file);
    handle->SetModuleID(id);
}









/// \brief Constructs a reader with a cleared handle (no module, no stream).
// 0x83456B10: ImageReader<ANY>
template <int N>
ImageReader<N>::ImageReader()
{
    memset(&mHandle, 0, sizeof(mHandle));
}










/**
  \brief Finds the reader module that is most confident it can read a stream: asks the Match function of
         every module of the reader factory.
  \param file        The stream.
  \param confidence  Receives the best confidence (0 to 100), or NULL.
  \return            The module's ID, or 0 when no module matches.
*/
// 0x83467710: ImageReader<ANY>
template <int N>
unsigned int ImageReader<N>::Match(rw::core::filesys::IFileStream *file, int *confidence)
{
    int bestConfidence = 0;
    unsigned int bestID = 0;

    IReaderFactory *factory = Manager::GetReaderFactory();
    // One past the last index too: the factory gives ID 0 there.
    for (int i = 0; i <= factory->GetNumModules(); ++i)
    {
        const unsigned int id = factory->GetModuleIDAt(i);
        if (id != 0)
        {
            int moduleConfidence;
            if (factory->GetModuleMatchFunction(id) != NULL)
            {
                moduleConfidence = factory->GetModuleMatchFunction(id)(file);
            }
            else
            {
                moduleConfidence = 0;
            }

            if (moduleConfidence > bestConfidence)
            {
                bestID = id;
                bestConfidence = moduleConfidence;
            }
        }
    }

    if (confidence != NULL)
    {
        *confidence = bestConfidence;
    }

    return bestID;
}












/// \brief Gets the About of a reader module by ID.
// 0x83467810: ImageReader<ANY>
template <int N>
const IAbout *ImageReader<N>::About(unsigned int id)
{
    return Manager::GetReaderFactory()->GetModuleAboutFunction(id)();
}










/**
  \brief Opens a stream with the module Match picks: copies its function table into the handle and calls
         its Open.
  \return  The module's Open result, or -1 when no module can read the stream.
*/
// 0x83467858: ImageReader<ANY>
template <int N>
int ImageReader<N>::Open(rw::core::filesys::IFileStream *file)
{
    int bestMatch;
    const unsigned int id = Match(file, &bestMatch);
    if (id != 0)
    {
        mHandle.SetStream(file);
        mHandle.SetModuleID(id);
        ImageReaderVTable *vtable = Manager::GetReaderFactory()->GetReaderVTable(id);
        if (vtable && vtable->Open)
        {
            // Member by member (the binary's copy is unrolled).
            ImageReaderVTable *handleVTable = mHandle.GetVTable();
            handleVTable->Open = vtable->Open;
            handleVTable->FrameCount = vtable->FrameCount;
            handleVTable->Meta = vtable->Meta;
            handleVTable->Read = vtable->Read;
            handleVTable->Close = vtable->Close;
            handleVTable->About = vtable->About;
            handleVTable->Match = vtable->Match;
            return mHandle.GetVTable()->Open(file, &mHandle);
        }

        rwMESSAGE(("Attempt to Open a file of an unsupported file format for reading"));
    }

    return -1;
}


















/// \brief Gets the number of frames of the open stream (framecount receives it).
// 0x83456B48: ImageReader<ANY>
template <int N>
int ImageReader<N>::FrameCount(int *framecount)
{

    rwASSERTM(framecount != 0, ("Call to FrameCount ImageReader function with invalid framecount ptr"));
    rwASSERTM(mHandle.GetStream() != 0, ("Attempt to retrieve the framecount of an uninitialized module"));
    return mHandle.GetVTable()->FrameCount(mHandle, framecount);
}












/// \brief Describes a frame (size, formats) and fills meta with its meta elements.
// 0x83456C28: ImageReader<ANY>
template <int N>
int ImageReader<N>::ReadMeta(int framenum, Image::Descriptor *imageDescriptor, Meta *meta)
{

    rwASSERTM(meta != 0, ("Call to FillMeta ImageReader function with invalid meta ptr"));
    rwASSERTM(mHandle.GetStream() != 0, ("Attempt to fill meta from an uninitialized module"));
    return mHandle.GetVTable()->Meta(mHandle, framenum, imageDescriptor, meta);
}










/// \brief Reads a frame into an image (which must have pixels).
// 0x83467948: ImageReader<ANY>
template <int N>
int ImageReader<N>::Read(int framenum, Image &image)
{

    rwASSERTM(image.IsValid(), ("Call to Read ImageReader function with invalid pixel buffer"));
    rwASSERTM(mHandle.GetStream() != 0, ("Attempt to read from an uninitialized module"));
    return mHandle.GetVTable()->Read(mHandle, framenum, image);
}







/// \brief Closes the stream through the module.
// 0x83456D18: ImageReader<ANY>
template <int N>
int ImageReader<N>::Close()
{

    rwASSERTM(mHandle.GetStream() != 0, ("Attempt to close an uninitialized module"));
    return mHandle.GetVTable()->Close(mHandle);
}







/// \brief Gets the About of the open module.
// 0x83456DB0: ImageReader<ANY>
template <int N>
const IAbout *ImageReader<N>::About()
{

    rwASSERTM(mHandle.GetVTable()->About != 0, ("Attempt to call about on an uninitialized module"));
    return mHandle.GetVTable()->About();
}





// 0x83467A40: the first module ID (the iterator counts down from the number of modules).
ModuleIDIterator ModuleIDIterator::begin()
{
    return ModuleIDIterator(Manager::GetReaderFactory()->GetNumModules());
}

// 0x83467A88: past the last module ID.
ModuleIDIterator ModuleIDIterator::end()

{
    return ModuleIDIterator(0);
}



// 0x83456E40
ModuleIDIterator::ModuleIDIterator(unsigned int id)
{
    mCurID = id;
}



// 0x83456E48: steps to the next ID (down).
ModuleIDIterator ModuleIDIterator::operator++()
{
    --mCurID;
    return *this;
}

// 0x83456E60: steps to the next ID (down), returning the iterator as it was.
ModuleIDIterator ModuleIDIterator::operator++(int)

{
    ModuleIDIterator previous = *this;
    --mCurID;
    return previous;
}

// 0x83456E78
unsigned int ModuleIDIterator::operator*()

{
    return mCurID;
}

// 0x83456E80
unsigned int ModuleIDIterator::operator->()

{
    return mCurID;
}

// 0x83456E88
bool ModuleIDIterator::operator==(const ModuleIDIterator &other)

{
    return other.mCurID == mCurID;
}

// 0x83456EA0
bool ModuleIDIterator::operator!=(const ModuleIDIterator &other)

{
    return other.mCurID != mCurID;
}

// The one instance the library provides.
template class ImageReader<ANY>;

} // namespace imageoperate
} // namespace graphics
} // namespace rw
