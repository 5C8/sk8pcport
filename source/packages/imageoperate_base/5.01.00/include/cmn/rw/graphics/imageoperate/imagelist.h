// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::ImageList: fixed-capacity list of images handed to the image filters.

#ifndef RW_GRAPHICS_IMAGEOPERATE_IMAGELIST_H
#define RW_GRAPHICS_IMAGEOPERATE_IMAGELIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Fixed-capacity list of Images: a count and a capacity followed by the image slots (a local list holds
/// DefaultMaxSize = 8; Initialize builds a larger one in a resource sized by GetResourceDescriptor).
/// Filters that work on several images at once take it as input (ColorReduce builds one palette from
/// the whole list); Add copies an image into the next free slot and returns -1 when the list is full.
class ImageList
{
public:
    /// Base of the list iterators: points at the current Image.
    class IteratorBase
    {
    protected:
        Image *mImage;

    public:
        IteratorBase(const ImageList::IteratorBase &other);

        IteratorBase();

        const ImageList::IteratorBase &operator=(const ImageList::IteratorBase &other);

        bool operator==(const ImageList::IteratorBase &other) const;

        bool operator!=(const ImageList::IteratorBase &other) const;

    protected:
        ~IteratorBase();

        void MoveToNextImage();
    };

    /// Read-only iterator over the images of an ImageList.
    class ConstIterator : public ImageList::IteratorBase
    {
    public:
        ConstIterator(const Image *image);

        ConstIterator();

        ~ConstIterator();

        const ImageList::ConstIterator &operator=(const ImageList::ConstIterator &other);

        ImageList::ConstIterator &operator++();

        const Image &operator*() const;

        const Image *operator->() const;
    };

    /// Iterator over the images of an ImageList.
    class Iterator : public ImageList::IteratorBase
    {
    public:
        Iterator(Image *image);

        Iterator();

        ~Iterator();

        const ImageList::Iterator &operator=(const ImageList::Iterator &other);

        ImageList::Iterator &operator++();

        Image &operator*();

        Image *operator->();
    };

private:
    static const unsigned int DefaultMaxSize = 8;
    unsigned int mNumImages;
    unsigned int mMaxNumImages;
    Image mImages[8];

public:
    ImageList();

    ~ImageList();

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int maxSize);

    static ImageList *Initialize(const rw::Resource &res, unsigned int maxSize);

    void Release();

    Image &operator[](unsigned int i);

    const Image &operator[](unsigned int i) const;

    Image &At(unsigned int i);

    const Image &At(unsigned int i) const;

    unsigned int GetSize() const;

    unsigned int GetMaxSize() const;

    int Add(const Image &image);

    ImageList::Iterator Begin();

    ImageList::ConstIterator Begin() const;

    ImageList::Iterator End();

    ImageList::ConstIterator End() const;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_IMAGELIST_H
