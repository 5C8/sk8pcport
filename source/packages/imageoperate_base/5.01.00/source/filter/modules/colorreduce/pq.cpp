// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ColorReduce's PQ technique: the texels as 4D byte vectors, clustered by Gst::Cluster4DVectors.

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/colorreduce.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/imagelist.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/result.h"
#include "rw/math/fpu/scalar.h"

#include "private_quantize.h"
#include <string.h>
static Gst::InputVector gFoo; ///< The vectors being clustered (set up by AllocateVectors).
namespace {



/// Copies a texel into a 4 byte vector as red, green, blue, alpha; returns the bytes written (4).
// 0x83460128
unsigned int CopyPixel(const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *col, unsigned char *v)
{
    v[0] = col->GetR();
    v[1] = col->GetG();
    v[2] = col->GetB();
    v[3] = col->GetA();
    return 4;
}

/**
  \brief Copies every texel of an A8R8G8B8 image (all mipmap levels and volume slices, first cube
         face) into consecutive vectors.
  \param image  The image.
  \param v      The first vector to write.
  \return       The bytes written.
*/
// 0x83472650
unsigned int CopyImage(const rw::graphics::imageoperate::Image &image, unsigned char *v)
{
    using namespace rw::graphics::imageoperate;
    typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    unsigned char *vector = v;

    for (unsigned int mipLevel = 0; mipLevel < image.GetNumMipmapLevels(); ++mipLevel)
    {
        Image::Locked lock;
        int result;

        // A read lock of the const image (first cube face): the level's pixels, rows lock.pitch
        // bytes apart and volume slices lock.sliceOffset bytes apart, copied in memory order.
        // The level's size is that of the top level halved, at least one texel each way.
        //

        result = image.Lock(Image::LOCK_READ, lock, mipLevel, Image::CUBEFACES_FIRST);
        rwASSERT((RW_SUCCEEDED(result)));
        const unsigned int width = rw::math::fpu::Max(image.GetWidth() >> mipLevel, 1u);
        const unsigned int height = rw::math::fpu::Max(image.GetHeight() >> mipLevel, 1u);

        for (unsigned int z = 0; z < lock.volumeDepth; ++z)
        {
            const unsigned char *slice = static_cast<const unsigned char *>(lock.pixels) + z * lock.sliceOffset;
            for (unsigned int y = 0; y < height; ++y)
            {
                const Argb *texel = reinterpret_cast<const Argb *>(slice + y * lock.pitch);
                for (unsigned int x = 0; x < width; ++x)
                    vector += CopyPixel(texel++, vector);
            }
        }
        image.Unlock(lock);
    }

    return vector - v;
}





/**
  \brief Copies every texel of every image in a list into consecutive vectors.
  \param imageList  The images.
  \param v          The first vector to write.
  \return           The bytes written.
*/
// 0x834727E0
unsigned int CopyImageList(const rw::graphics::imageoperate::ImageList &imageList, unsigned char *v)
{
    unsigned char *vector = v;

    for (rw::graphics::imageoperate::ImageList::ConstIterator it = imageList.Begin(); it != imageList.End(); ++it)
    {
        vector += CopyImage(*it, vector);
    }

    return vector - v;
}





/**
  \brief Allocates the clustering buffer for the texels of an image list and points gFoo at it:
         one 4 byte vector per texel (at least 8192 vectors), then 240 bytes and one bucket byte
         per vector, cleared.
  \param imageList  The images.
  \return           The buffer (the vectors).
*/
// 0x83472860
unsigned char *AllocateVectors(const rw::graphics::imageoperate::ImageList &imageList, unsigned int)
{
    using namespace rw::graphics::imageoperate;

    rw::ResourceDescriptor desc;

    unsigned int pixelBufferSize = 0;
    for (ImageList::ConstIterator it = imageList.Begin(); it != imageList.End(); ++it)
    {
        pixelBufferSize += (*it).GetPixelBufferSize();
    }

    // One vector per A8R8G8B8 texel (4 bytes each), at least 8192. Each vector takes 4 value
    // bytes and 1 bucket byte, and the buffer has room for 48 more (the 240 bytes between the
    // values and the buckets).
    const int numVectors = rw::math::fpu::Max(static_cast<int>(pixelBufferSize / 4), 8192);
    const unsigned int size = (numVectors + 48) * 5;

    desc = rw::ResourceDescriptor(size, 1);

    rw::Resource resource;
    resource = Manager::GetAllocator()->Allocate(desc, "imageoperate");

    unsigned char *vectors = static_cast<unsigned char *>(resource.GetMemoryResource());

    // The buckets follow the values after the 240 spare bytes; everything after the values
    // starts out zero.
    unsigned char *const valuesEnd = vectors + numVectors * 4;

    gFoo.val = vectors;
    gFoo.id = NULL;
    gFoo.valstride = 4;
    gFoo.sizeofid = 0;
    gFoo.bucket = valuesEnd + 240;

    memset(valuesEnd, 0, size - numVectors * 4);

    return vectors;
}








/**
  \brief Frees a buffer allocated by AllocateVectors.
  \param vectors  The buffer.
*/
// 0x83460158
void FreeVectors(unsigned char *vectors)
{
    rw::graphics::imageoperate::Manager::GetAllocator()->Free(rw::Resource(vectors));
}









}

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Fills a palette with the colours that best represent an image list (PQ technique): the
         texels are clustered into at most paletteSize clusters, whose centres are the palette
         entries.
  \param palette      The palette to fill.
  \param paletteSize  The palette's entries (at most 256).
  \param imageList    The A8R8G8B8 images.
  \return             0.
*/
// 0x83472A10
int ColorReduce::QuantizePQ(ArgbTemplate<unsigned char, unsigned int, 255> *palette, unsigned int paletteSize, const ImageList &imageList)
{
    unsigned char *vectors = AllocateVectors(imageList, paletteSize);
    const unsigned int numVectors = CopyImageList(imageList, vectors) / 4;

    Gst::Cluster4 clusters[256];
    memset(clusters, 0, sizeof(clusters));

    unsigned int numClusters = Gst::Cluster4DVectors(gFoo, numVectors, clusters, paletteSize, 100000000);
    if (numClusters >= paletteSize)
    {
        numClusters = paletteSize;
    }

    // Each cluster centre is red, green, blue, alpha.
    for (unsigned int i = 0; i < numClusters; ++i)
    {
        palette[i].Set(clusters[i].val[3], clusters[i].val[0], clusters[i].val[1], clusters[i].val[2]);
    }

    FreeVectors(vectors);

    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
