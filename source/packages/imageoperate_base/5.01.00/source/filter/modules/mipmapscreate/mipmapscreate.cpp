// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MipmapsCreate, the image filter that makes the mipmap levels of an image from a level above them:
/// by averaging 2 x 2 texel blocks (HalfsizeMipmaps) or by resampling with a Resize.

#include <string.h>

#include "rw/core/debug/debug.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/texelblock_inl.h"
#include "rw/graphics/imageoperate/mipmapscreate.h"
#include "rw/graphics/imageoperate/resize.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Copies the mipmap levels firstLevel to lastLevel of an image into another image with the
         same descriptor, level by level.
*/
// 0x83488508
static void CopyMipmapLevels(const Image &srcImage, Image &dstImage, unsigned int firstLevel, unsigned int lastLevel)


{
    // Both iterators step a whole mipmap level at a time. The destination is only locked for
    // reading, as in the binary: its pixels are written through the pointer the lock gives.
    TexelBlock::GeneralIterator srcIt(const_cast<Image *>(&srcImage), Image::LOCK_READ,
                                      TexelBlock::TRAVERSE_MIPMAPLEVEL);
    TexelBlock::GeneralIterator dstIt(&dstImage, Image::LOCK_READ, TexelBlock::TRAVERSE_MIPMAPLEVEL);







    rwASSERT(firstLevel < srcImage.GetNumMipmapLevels());
    rwASSERT(lastLevel < srcImage.GetNumMipmapLevels());
    rwASSERT(firstLevel < dstImage.GetNumMipmapLevels());
    rwASSERT(lastLevel < dstImage.GetNumMipmapLevels());
    rwASSERT(firstLevel <= lastLevel);

    // Step both iterators to the first level to copy.
    while (srcIt.MipmapLevel() != static_cast<int>(firstLevel))
    {
        ++srcIt;
    }
    while (dstIt.MipmapLevel() != static_cast<int>(firstLevel))
    {
        ++dstIt;
    }


    for (unsigned int mipmapLevel = firstLevel; mipmapLevel <= lastLevel; ++mipmapLevel)
    {
        rwASSERT(srcIt.MipmapLevel() == static_cast<int>(mipmapLevel));
        rwASSERT(dstIt.MipmapLevel() == static_cast<int>(mipmapLevel));

        // A level is one block of memory (all its cube faces and volume slices).
        const unsigned int size = srcImage.GetMipmapLevelSize(mipmapLevel);
        void *srcPixels = srcIt.CurrentPointer();
        void *dstPixels = dstIt.CurrentPointer();
        rwASSERT(size == dstImage.GetMipmapLevelSize(mipmapLevel));

        RwMemcpy(dstPixels, srcPixels, size);

        ++srcIt;
        ++dstIt;
    }
}

/**
  \brief Shrinks an image to half its width and height into another image: each output texel is
         the average of a 2 x 2 block of input texels (truncated for 8 bit channels), or the mean
         of that average and the output texel already there when blending.
  \param out            The output image, half the input's size.
  \param in             The input image: 8 bit one-channel, A8R8G8B8 or A32R32G32B32F (by depth).
  \param blendWithDest  Nonzero to average the result with the output's texels (the second
                        volume slice of a pair, see GenerateMipmaps).
  \return               0; -1 for a format of another depth.
*/
// 0x8349E720
int HalfsizeMipmaps(Image &out, const Image &in, int blendWithDest)
{
    int result = 0;

    // The low byte of the format is its depth in bits per texel. The 2 x 2 blocks are read with a
    // tiled iterator (Extract copies the block into srcBlock, texels in rows: 0 1 / 2 3); the
    // block buffers start filled with 0xFF.
    const unsigned int depth = in.GetFormat() & 0xFF;

    if (depth == 8)
    {
        unsigned char srcBlock[2 * 2];
        memset(srcBlock, 0xFF, sizeof(srcBlock));

        TexelBlock::Iterator<unsigned char, TexelBlock::TiledIterator<2, 2> > sIt(
            const_cast<Image *>(&in), Image::LOCK_READ, TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<unsigned char, TexelBlock::TiledIterator<2, 2> > sEnd;
        TexelBlock::Iterator<unsigned char, TexelBlock::IteratorBase> dIt(&out, Image::LOCK_WRITE,
                                                                         TexelBlock::TRAVERSE_DEFAULT);

        while (sIt != sEnd)
        {
            sIt.Extract(srcBlock);

            unsigned char texel = static_cast<unsigned char>((srcBlock[0] + srcBlock[1] + srcBlock[2] + srcBlock[3]) / 4);
            if (blendWithDest)
            {
                texel = static_cast<unsigned char>((*dIt + texel) / 2);
            }
            *dIt = texel;

            ++sIt;
            ++dIt;
        }
    }
    else if (depth == 32)
    {
        TexelBlock::A8R8G8B8 dstBlock;
        TexelBlock::A8R8G8B8 srcBlock[2 * 2];
        memset(srcBlock, 0xFF, sizeof(srcBlock));

        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::TiledIterator<2, 2> > sIt(
            const_cast<Image *>(&in), Image::LOCK_READ, TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::TiledIterator<2, 2> > sEnd;
        TexelBlock::Iterator<TexelBlock::A8R8G8B8, TexelBlock::IteratorBase> dIt(&out, Image::LOCK_WRITE,
                                                                                  TexelBlock::TRAVERSE_DEFAULT);

        while (sIt != sEnd)
        {
            sIt.Extract(srcBlock);

            dstBlock.alpha = static_cast<unsigned char>(
                (srcBlock[0].alpha + srcBlock[1].alpha + srcBlock[2].alpha + srcBlock[3].alpha) / 4);
            dstBlock.red = static_cast<unsigned char>(
                (srcBlock[0].red + srcBlock[1].red + srcBlock[2].red + srcBlock[3].red) / 4);
            dstBlock.green = static_cast<unsigned char>(
                (srcBlock[0].green + srcBlock[1].green + srcBlock[2].green + srcBlock[3].green) / 4);
            dstBlock.blue = static_cast<unsigned char>(
                (srcBlock[0].blue + srcBlock[1].blue + srcBlock[2].blue + srcBlock[3].blue) / 4);

            if (blendWithDest)
            {
                dIt->alpha = static_cast<unsigned char>((dIt->alpha + dstBlock.alpha) / 2);
                dIt->red = static_cast<unsigned char>((dIt->red + dstBlock.red) / 2);
                dIt->green = static_cast<unsigned char>((dIt->green + dstBlock.green) / 2);
                dIt->blue = static_cast<unsigned char>((dIt->blue + dstBlock.blue) / 2);
            }
            else
            {
                *dIt = dstBlock;
            }

            ++sIt;
            ++dIt;
        }
    }
    else if (depth == 128)
    {
        TexelBlock::A32R32G32B32F dstBlock;
        TexelBlock::A32R32G32B32F srcBlock[2 * 2];
        memset(srcBlock, 0xFF, sizeof(srcBlock));

        TexelBlock::Iterator<TexelBlock::A32R32G32B32F, TexelBlock::TiledIterator<2, 2> > sIt(
            const_cast<Image *>(&in), Image::LOCK_READ, TexelBlock::TRAVERSE_DEFAULT);
        TexelBlock::Iterator<TexelBlock::A32R32G32B32F, TexelBlock::TiledIterator<2, 2> > sEnd;
        TexelBlock::Iterator<TexelBlock::A32R32G32B32F, TexelBlock::IteratorBase> dIt(
            &out, Image::LOCK_WRITE, TexelBlock::TRAVERSE_DEFAULT);

        while (sIt != sEnd)
        {
            sIt.Extract(srcBlock);

            dstBlock.alpha = (srcBlock[0].alpha + srcBlock[1].alpha + srcBlock[2].alpha + srcBlock[3].alpha) * 0.25f;
            dstBlock.red = (srcBlock[0].red + srcBlock[1].red + srcBlock[2].red + srcBlock[3].red) * 0.25f;
            dstBlock.green = (srcBlock[0].green + srcBlock[1].green + srcBlock[2].green + srcBlock[3].green) * 0.25f;
            dstBlock.blue = (srcBlock[0].blue + srcBlock[1].blue + srcBlock[2].blue + srcBlock[3].blue) * 0.25f;

            if (blendWithDest)
            {
                dIt->alpha = (dIt->alpha + dstBlock.alpha) * 0.5f;
                dIt->red = (dIt->red + dstBlock.red) * 0.5f;
                dIt->green = (dIt->green + dstBlock.green) * 0.5f;
                dIt->blue = (dIt->blue + dstBlock.blue) * 0.5f;
            }
            else
            {
                *dIt = dstBlock;
            }

            ++sIt;
            ++dIt;
        }
    }
    else
    {




















        rwASSERTM(0, ("Invalid image format"));
        result = -1;
    }
    return result;
}

/** \brief Tells whether a size is a power of two greater than 1 (0 passes too: no two bits set). */
// 0x8344EFE8
unsigned int ispow2(unsigned int input)
{
    if (input == 1)
    {
        return 0;
    }
    return ((input - 1) & input) == 0;
}

/**
  \brief Fills the mipmap levels firstLevel to lastLevel of every cube face and volume slice of an
         image from the level sourceMipmapLevel. SAMPLEMODE_HALFSIZE averages 2 x 2 blocks, each
         level made from the one above it; it needs power of two sizes and an unpalettized image,
         otherwise it falls back to Resize (point sampling for palettized images, cubic for
         128 bit images, Mitchell for the others). The other modes resample every level from
         sourceMipmapLevel with a Resize. A volume's levels are always made from the level above,
         and two source slices go into each destination slice (the second blended in).
  \return  The result of the last level made (0 on success).
*/
// 0x834A1FB0
int GenerateMipmaps(Image &image, MipmapsCreate::SampleMode sampleMode, MipmapsCreate::SampleWrapMode sampleWrapMode,
                    unsigned int sourceMipmapLevel, unsigned int firstLevel, unsigned int lastLevel)


{
    int result = 0;
    Resize resize;
    Image srcTmpImage;
    Image dstTmpImage;





    rwASSERT(sourceMipmapLevel < image.GetNumMipmapLevels());
    rwASSERT(firstLevel >= 1);
    rwASSERT(firstLevel < image.GetNumMipmapLevels());
    rwASSERT(lastLevel < image.GetNumMipmapLevels());
    rwASSERT(firstLevel <= lastLevel);

    bool useHalfsize = true;
    const unsigned int width = image.GetWidth();
    const unsigned int height = image.GetHeight();
    const Image::Format format = image.GetFormat();
    // The low byte of the format is its depth in bits per texel: 128 for the float formats.
    const unsigned int depth = format & 0xFF;

    resize.SetSampleWrapMode(static_cast<Resize::SampleWrapMode>(sampleWrapMode));

    if (sampleMode != MipmapsCreate::SAMPLEMODE_HALFSIZE)
    {
        // Every level is resampled with the Resize mode of the same number. Filtering would mix
        // unrelated palette entries, so palettized images must be point sampled.
        resize.SetSampleMode(static_cast<Resize::SampleMode>(sampleMode));
        useHalfsize = false;

        if (((format == Image::FORMAT_INDEX32) || (format == Image::FORMAT_P8)) &&
            (sampleMode != MipmapsCreate::SAMPLEMODE_POINT))
        {



            rwASSERTM(0, ("Cannot use current resize sampling method on palettized image, please use point"));
        }
    }
    else
    {
        // Halving averages texels, which only works for unpalettized images whose sizes are
        // powers of two: palette indices are point sampled instead, other sizes are filtered.
        if ((format == Image::FORMAT_INDEX32) || (format == Image::FORMAT_P8))
        {
            sampleMode = MipmapsCreate::SAMPLEMODE_POINT;
            resize.SetSampleMode(Resize::SAMPLEMODE_POINT);
            useHalfsize = false;
        }
        else if (!ispow2(width) || !ispow2(height))
        {
            sampleMode = (depth == 128) ? MipmapsCreate::SAMPLEMODE_CUBIC : MipmapsCreate::SAMPLEMODE_MITCHELL;
            resize.SetSampleMode(static_cast<Resize::SampleMode>(sampleMode));
            useHalfsize = false;
        }
    }













    if ((!ispow2(width) || !ispow2(height)) && (sampleMode == MipmapsCreate::SAMPLEMODE_HALFSIZE))
    {
        rwASSERTM(0, ("Cannot run halfsize on non power of 2 image"));
    }

    // Halving and volumes make each level from the one above it (sourceMipmapLevel follows the
    // levels); Resize alone makes every level from sourceMipmapLevel.
    const unsigned int firstSourceLevel = sourceMipmapLevel;
    for (unsigned int cubeFace = 0; cubeFace < image.GetNumCubeFaces(0); ++cubeFace)
    {
        sourceMipmapLevel = firstSourceLevel;
        for (unsigned int mipmapLevel = firstLevel; mipmapLevel <= lastLevel; ++mipmapLevel)
        {
            for (unsigned int volumeSlice = 0; volumeSlice < image.GetNumVolumeSlices(sourceMipmapLevel); ++volumeSlice)
            {
                image.GetSubrectangle(&srcTmpImage, 0, 0, image.GetWidth(sourceMipmapLevel),
                                      image.GetHeight(sourceMipmapLevel), sourceMipmapLevel, volumeSlice, cubeFace);

                // A volume has half as many slices one level down: source slices 2n and 2n + 1 both
                // go into slice n, the second one blended with the first.
                unsigned int dstVolumeSlice = volumeSlice;
                int blendWithDest = 0;
                if (image.GetType() == Image::VOLUME)
                {



















                    rwASSERT(sourceMipmapLevel == (mipmapLevel-1));
                    dstVolumeSlice = volumeSlice >> 1;
                    blendWithDest = volumeSlice & 1;
                }

                image.GetSubrectangle(&dstTmpImage, 0, 0, image.GetWidth(mipmapLevel), image.GetHeight(mipmapLevel),
                                      mipmapLevel, dstVolumeSlice, cubeFace);

                if (useHalfsize)
                {
                    result = HalfsizeMipmaps(dstTmpImage, srcTmpImage, blendWithDest);
                }
                else
                {
                    resize.SetBlendMode((blendWithDest != 0) ? Resize::BLENDMODE_LINEAR : Resize::BLENDMODE_OFF);
                    result = resize.Apply(dstTmpImage, srcTmpImage);
                }
            }

            if (useHalfsize || (image.GetType() == Image::VOLUME))
            {
                ++sourceMipmapLevel;
            }
        }
    }

    return result;
}

/**
  \brief Constructs the filter: start level 1, one level, SAMPLEMODE_HALFSIZE, clamped edges.
*/
// 0x8344F010
MipmapsCreate::MipmapsCreate()
: mSampleMode(SAMPLEMODE_HALFSIZE),
  mSampleWrapMode(SAMPLEWRAPMODE_CLAMP),
  mStartMipmapLevel(1),
  mNumMipmapLevels(1)





















{
}

/**
  \brief Copy constructor.
  \param other  The filter to copy.
*/
// 0x8344F030
MipmapsCreate::MipmapsCreate(const MipmapsCreate &other)
: mSampleMode(other.mSampleMode),
  mSampleWrapMode(other.mSampleWrapMode),
  mStartMipmapLevel(other.mStartMipmapLevel),
  mNumMipmapLevels(other.mNumMipmapLevels)





{
}

/**
  \brief Destructor (nothing to release).
*/
// 0x8344F058
MipmapsCreate::~MipmapsCreate()


{
}

/**
  \brief Copies the settings of another filter.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344F060
MipmapsCreate &MipmapsCreate::operator=(const MipmapsCreate &other)



{
    if (this != &other)
    {
        mSampleMode = other.mSampleMode;
        mSampleWrapMode = other.mSampleWrapMode;
        mStartMipmapLevel = other.mStartMipmapLevel;
        mNumMipmapLevels = other.mNumMipmapLevels;
    }
    return *this;
}

/**
  \brief Gets the descriptor of the output image of making mipmaps of an image: the image's
         descriptor with the filter's number of levels and the default pitch.
  \param desc   Receives the descriptor.
  \param image  The input image.
  \return       0; -1 for no desc, -3040 when the start level or the number of levels is 0, -3020
                for a format Resize does not support.
*/
// 0x83476A28
int MipmapsCreate::GetOutputImageDescriptor(Image::Descriptor *desc, const Image &image)











{
    enum
    {
        kResultUnsupportedFormat = -3020,  ///< The image's format cannot be resampled.
        kResultBadParameter = -3040        ///< No start level or no levels set.
    };

    if (desc == NULL)
    {
        return -1;
    }

    if ((mStartMipmapLevel < 1) || (mNumMipmapLevels < 1))
    {
        return kResultBadParameter;
    }

    if (!About().IsSupported(image.GetFormat()))
    {
        return kResultUnsupportedFormat;
    }

    *desc = image.GetImageDescriptor();
    desc->SetPitch(0);
    desc->SetNumMipmapLevels(mNumMipmapLevels);
    return 0;
}

/**
  \brief Gets the description of the filter: that of Resize, which makes the levels.
  \return  The Resize filter's About (gResizeAbout, in resize.cpp, which this unit compiles later).
*/
// 0x834648B0
const IFilterAbout &MipmapsCreate::About() const

{
    return Resize().About();
}

/**
  \brief Makes the mipmap levels of an image into the output image: the levels above the start
         level are copied from the input (with its palette), the others made by GenerateMipmaps.
  \param out  The output image (see GetOutputImageDescriptor).
  \param in   The input image.
  \return     GenerateMipmaps' result; -3000 when the input has no pixels, -3010 when the output
              has none, -3020 for an unsupported format, -3030 when the output does not match
              GetOutputImageDescriptor.
*/
// 0x834A2568
int MipmapsCreate::Apply(Image &out, const Image &in)





{
    // Apply's results besides GenerateMipmaps' (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultNoDestinationImage = -3010, kResultUnsupportedFormat = -3020,
           kResultBadOutputImage = -3030 };

    Image::Descriptor validOutputDescriptor;



    if (!in.IsValid())
    {
        rwMESSAGE(("Attempt to create mipmaps from a non existent image"));
        return kResultNoSourceImage;
    }
    if (!out.IsValid())
    {
        rwMESSAGE(("Attempt to create mipmaps into a non existent image"));
        return kResultNoDestinationImage;
    }
    if (!About().IsSupported(in.GetFormat()))
    {
        rwMESSAGE(("Attempt to create mipmaps from an unsupported image format"));
        return kResultUnsupportedFormat;
    }

    if ((GetOutputImageDescriptor(&validOutputDescriptor, in) < 0) ||
        (validOutputDescriptor != out.GetImageDescriptor()))
    {

        rwMESSAGE(("Attempt to create mipmaps into an unsupported image"));
        return kResultBadOutputImage;
    }

    // The levels above the start level are the input's own.
    CopyMipmapLevels(in, out, 0, mStartMipmapLevel - 1);

    if (in.GetPalette() != NULL)
    {

        rwASSERT(out.GetPalette() != NULL);
        RwMemcpy(out.GetPalette(), in.GetPalette(), out.GetPaletteSize());
    }

    return GenerateMipmaps(out, mSampleMode, mSampleWrapMode, mStartMipmapLevel - 1, mStartMipmapLevel,
                           mNumMipmapLevels - 1);
}

/**
  \brief Makes the mipmap levels of an image in place, from the level above the start level.
  \param image  The image, which already has the output descriptor's levels.
  \return       GenerateMipmaps' result; -3000 when the image has no pixels, -3020 for an
                unsupported format, -3030 when the image does not match GetOutputImageDescriptor.
*/
// 0x834A2850
int MipmapsCreate::Apply(Image &image)




{
    // Apply's results besides GenerateMipmaps' (the names are this file's).
    enum { kResultNoSourceImage = -3000, kResultUnsupportedFormat = -3020, kResultBadOutputImage = -3030 };

    Image::Descriptor validOutputDescriptor;




    if (!image.IsValid())
    {
        rwMESSAGE(("Attempt to create mipmaps from a non existent image"));
        return kResultNoSourceImage;
    }
    if (!About().IsSupported(image.GetFormat()))
    {
        rwMESSAGE(("Attempt to create mipmaps from an unsupported image format"));
        return kResultUnsupportedFormat;
    }

    if ((GetOutputImageDescriptor(&validOutputDescriptor, image) < 0) ||
        (validOutputDescriptor != image.GetImageDescriptor()))
    {

        rwMESSAGE(("Attempt to create mipmaps into an unsupported image"));
        return kResultBadOutputImage;
    }

    return GenerateMipmaps(image, mSampleMode, mSampleWrapMode, mStartMipmapLevel - 1, mStartMipmapLevel,
                           mNumMipmapLevels - 1);
}

/**
  \brief Gets the sample mode.
  \return  The sample mode.
*/
// 0x8344F090
MipmapsCreate::SampleMode MipmapsCreate::GetSampleMode() const



{
    return mSampleMode;
}

/**
  \brief Gets what is sampled beyond the edges.
  \return  The sample wrap mode.
*/
// 0x8344F098
MipmapsCreate::SampleWrapMode MipmapsCreate::GetSampleWrapMode() const

{
    return mSampleWrapMode;
}

/**
  \brief Gets the first level made.
  \return  The start level.
*/
// 0x8344F0A0
unsigned int MipmapsCreate::GetStartLevel() const





{
    return mStartMipmapLevel;
}

/**
  \brief Gets the number of levels the output has.
  \return  The number of levels.
*/
// 0x8344F0A8
unsigned int MipmapsCreate::GetNumMipLevels() const





{
    return mNumMipmapLevels;
}

/**
  \brief Sets the sample mode.
  \param sampleMode  The sample mode.
*/
// 0x8344F0B0
void MipmapsCreate::SetSampleMode(MipmapsCreate::SampleMode sampleMode)


{
    mSampleMode = sampleMode;
}

/**
  \brief Sets what is sampled beyond the edges.
  \param sampleWrapMode  The sample wrap mode.
*/
// 0x8344F0B8
void MipmapsCreate::SetSampleWrapMode(MipmapsCreate::SampleWrapMode sampleWrapMode)



{
    mSampleWrapMode = sampleWrapMode;
}

/**
  \brief Sets the first level made (the levels above it are kept or copied).
  \param startMipmapLevel  The start level, at least 1.
*/
// 0x8344F0C0
void MipmapsCreate::SetStartLevel(unsigned int startMipmapLevel)



{

    rwASSERTM(startMipmapLevel >= 1, ("Starting level must be at least 1"));
    mStartMipmapLevel = startMipmapLevel;
}

/**
  \brief Sets the number of levels the output has.
  \param numMipmapLevels  The number of levels, at least 1.
*/
// 0x8344F150
void MipmapsCreate::SetNumMipLevels(unsigned int numMipmapLevels)


{

    rwASSERTM(numMipmapLevels >= 1, ("Number of mipmap levels must be at least 1"));
    mNumMipmapLevels = numMipmapLevels;
}

/**
  \brief Sets the number of levels for an image: levels are added while halving the size keeps the
         width at least minWidth, the height at least minHeight and the larger side at least 1, up
         to maxLevels levels (0 for no limit).
  \param srcImage          The image.
  \param maxLevels         The most levels, 0 for no limit.
  \param minWidth          The smallest width of a level.
  \param minHeight         The smallest height of a level.
  \param preserveExisting  True to start after the image's existing levels, false to make every
                           level below the top one.
*/
// 0x834648C0
void MipmapsCreate::ChooseNumLevels(const Image &srcImage, unsigned int maxLevels, unsigned int minWidth,
                                    unsigned int minHeight, bool preserveExisting)




















{
    mNumMipmapLevels = 1;

    unsigned int width = srcImage.GetWidth();
    unsigned int height = srcImage.GetHeight();
    unsigned int size = (width > height) ? width : height;

    while ((maxLevels == 0) || (mNumMipmapLevels < maxLevels))
    {
        width >>= 1;
        if (width < minWidth)
        {
            break;
        }
        height >>= 1;
        if (height < minHeight)
        {
            break;
        }
        size >>= 1;
        if (size < 1)
        {
            break;
        }
        ++mNumMipmapLevels;
    }

    if (preserveExisting)
    {
        mStartMipmapLevel = srcImage.GetNumMipmapLevels();
    }
    else
    {
        mStartMipmapLevel = 1;
    }
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
