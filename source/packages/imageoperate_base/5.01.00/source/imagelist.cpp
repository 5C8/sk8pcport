// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ImageList: fixed-capacity list of images, and its iterators.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/imagelist.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Builds an empty list with room for the DefaultMaxSize images held in the object itself.
*/
// 0x8346FB10
ImageList::ImageList()
: mNumImages(0)
, mMaxNumImages(DefaultMaxSize)




{
}

/**
  \brief Destroys the list (it owns none of the images' buffers).
*/
// 0x83448850
ImageList::~ImageList()
{
}

/**
  \brief Describes the memory a list of maxSize images needs (see Initialize).
  \param maxSize  Capacity of the list.
  \return         Resource descriptor: the count and capacity words followed by maxSize images, byte aligned.
*/
// 0x8346FB90
rw::ResourceDescriptor ImageList::GetResourceDescriptor(unsigned int maxSize)



{
    return rw::ResourceDescriptor(2 * sizeof(unsigned int) + maxSize * sizeof(Image), 1);
}

/**
  \brief Makes an empty list of capacity maxSize in memory described by GetResourceDescriptor. The image
         slots are not constructed: Add copies each image into its slot.
  \param res      The memory (GetResourceDescriptor(maxSize)).
  \param maxSize  Capacity of the list.
  \return         The list, at the start of res's memory.
*/
// 0x8345D2A0
ImageList *ImageList::Initialize(const rw::Resource &res, unsigned int maxSize)



















{
    ImageList *list;


    rwASSERT(res.GetMemoryResource() != NULL);
    list = static_cast<ImageList *>(res.GetMemoryResource());
    list->mNumImages = 0;
    list->mMaxNumImages = maxSize;
    return list;
}

/**
  \brief Releases a list made by Initialize (nothing to do; the caller frees the memory).
*/
// 0x83448858
void ImageList::Release()



{
}

/**
  \brief The image at index i (not range checked).
*/
// 0x83448860
const Image &ImageList::operator[](unsigned int i) const










{
    return mImages[i];
}

/**
  \brief The image at index i (not range checked).
*/
// 0x83448878
Image &ImageList::operator[](unsigned int i)






{
    return mImages[i];
}

/**
  \brief The image at index i (not range checked).
*/
// 0x83448890
const Image &ImageList::At(unsigned int i) const




{
    return mImages[i];
}

/**
  \brief The image at index i (not range checked).
*/
// 0x834488A8
Image &ImageList::At(unsigned int i)




{
    return mImages[i];
}

/**
  \brief Number of images in the list.
*/
// 0x834488C0
unsigned int ImageList::GetSize() const



{
    return mNumImages;
}

/**
  \brief Capacity of the list.
*/
// 0x834488C8
unsigned int ImageList::GetMaxSize() const










{
    return mMaxNumImages;
}

/**
  \brief Copies an image into the next free slot (Image::operator=: the copy does not own the buffers).
  \param image  The image to add.
  \return       0, or -1 when the list is full.
*/
// 0x8345D330
int ImageList::Add(const Image &image)









{
    if (mNumImages >= mMaxNumImages)
    {
        return -1;
    }

    mImages[mNumImages++] = image;
    return 0;
}

/**
  \brief Iterator at the first image.
*/
// 0x8345D3B8
ImageList::Iterator ImageList::Begin()



{
    return Iterator(&mImages[0]);
}

/**
  \brief Read-only iterator at the first image.
*/
// 0x8345D3C8
ImageList::ConstIterator ImageList::Begin() const





{
    return ConstIterator(&mImages[0]);
}

/**
  \brief Iterator just past the last image.
*/
// 0x8345D3D8
ImageList::Iterator ImageList::End()





{
    return Iterator(&mImages[mNumImages]);
}

/**
  \brief Read-only iterator just past the last image.
*/
// 0x8345D3F8
ImageList::ConstIterator ImageList::End() const





{
    return ConstIterator(&mImages[mNumImages]);
}

/**
  \brief Iterator pointing at no image.
*/
// 0x834488D0
ImageList::IteratorBase::IteratorBase()
: mImage(NULL)




{
}

/**
  \brief Copies an iterator.
*/
// 0x834488E0
ImageList::IteratorBase::IteratorBase(const ImageList::IteratorBase &other)
: mImage(other.mImage)
{
}

/**
  \brief Points this iterator at other's image.
*/
// 0x834488F0
const ImageList::IteratorBase &ImageList::IteratorBase::operator=(const ImageList::IteratorBase &other)

{
    if (this != &other)
    {
        mImage = other.mImage;
    }
    return *this;
}

/**
  \brief Tells whether both iterators point at the same image.
*/
// 0x83448908
bool ImageList::IteratorBase::operator==(const ImageList::IteratorBase &other) const
{
    return mImage == other.mImage;
}

/**
  \brief Tells whether the iterators point at different images.
*/
// 0x83448920
bool ImageList::IteratorBase::operator!=(const ImageList::IteratorBase &other) const
{
    return mImage != other.mImage;
}

/// \brief Clears the iterator.
// 0x83448940
ImageList::IteratorBase::~IteratorBase()

{
    mImage = NULL;
}

/**
  \brief Steps to the next image.
*/
// 0x83448950
void ImageList::IteratorBase::MoveToNextImage()

{
    ++mImage;
}

/**
  \brief Iterator pointing at no image.
*/
// 0x83448960
ImageList::Iterator::Iterator()








{
}

/**
  \brief Iterator at image.
*/
// 0x83448970
ImageList::Iterator::Iterator(Image *image)




{
    mImage = image;
}

/**
  \brief Destroys the iterator (~IteratorBase clears it).
*/
// 0x83448978
ImageList::Iterator::~Iterator()



{
}

/**
  \brief Points this iterator at other's image.
*/
// 0x83448988
const ImageList::Iterator &ImageList::Iterator::operator=(const ImageList::Iterator &other)




{
    if (this != &other)
    {
        mImage = other.mImage;
    }
    return *this;
}

/**
  \brief Steps to the next image.
*/
// 0x834489A0
ImageList::Iterator &ImageList::Iterator::operator++()
{
    MoveToNextImage();
    return *this;
}

/**
  \brief The current image.
*/
// 0x834489B0
Image &ImageList::Iterator::operator*()



{
    return *mImage;
}

/**
  \brief The current image.
*/
// 0x834489B8
Image *ImageList::Iterator::operator->()



{
    return mImage;
}

/**
  \brief Read-only iterator pointing at no image.
*/
// 0x834489C0
ImageList::ConstIterator::ConstIterator()








{
}

/**
  \brief Read-only iterator at image.
*/
// 0x834489D0
ImageList::ConstIterator::ConstIterator(const Image *image)




{
    mImage = const_cast<Image *>(image);
}

/**
  \brief Destroys the iterator (~IteratorBase clears it).
*/
// 0x834489D8
ImageList::ConstIterator::~ConstIterator()



{
}

/**
  \brief Points this iterator at other's image.
*/
// 0x834489E8
const ImageList::ConstIterator &ImageList::ConstIterator::operator=(const ImageList::ConstIterator &other)




{
    if (this != &other)
    {
        mImage = other.mImage;
    }
    return *this;
}

/**
  \brief Steps to the next image.
*/
// 0x83448A00
ImageList::ConstIterator &ImageList::ConstIterator::operator++()
{
    MoveToNextImage();
    return *this;
}

/**
  \brief The current image.
*/
// 0x83448A10
const Image &ImageList::ConstIterator::operator*() const



{
    return *mImage;
}

/**
  \brief The current image.
*/
// 0x83448A18
const Image *ImageList::ConstIterator::operator->() const



{
    return mImage;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
