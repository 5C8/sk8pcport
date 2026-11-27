// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Remap, the image filter that maps the texels of an A8R8G8B8 image to the closest colours of a
/// palette, optionally diffusing the error to the neighbouring texels, and its About (RemapAbout).
///
/// The asserts and messages pass __LINE__: the functions sit on their lines of the original source
/// (the PDB's), so the line numbers are the ones the game passes.

#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/remap.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/graphics/imageoperate/result.h"













namespace {

/// The About of the Remap filter (gRemapAbout): an official runtime filter that remaps A8R8G8B8
/// images in place, with no memory pool and no output image.
class RemapAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    /// The filter needs no memory pool.
    virtual bool RequiresMemoryPool() const
    {
        return false;
    }

    /// The filter works in place: no output image.
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    /// The filter is an official runtime release.
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    /// Only A8R8G8B8 images can be remapped.
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        return type == rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }





    /// Two image types are reported, although GetImageType only knows the first one.
    virtual int GetNumImageTypes() const
    {
        return 2;
    }

    /// The supported image types: FORMAT_A8R8G8B8 (index 0).
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        // GetNumImageTypes says 2, but only index 0 is handled.
        rwASSERT(index == 0);
        return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }

    /// Destroys the About (nothing to release).
    virtual ~RemapAbout()
    {
    }
};

/// The About that every Remap returns.
RemapAbout gRemapAbout;

/// An error diffusion kernel: width x height weights, row by row, the first row being the row of
/// the texel just remapped. pixelOffset is the column of the first weight relative to that texel
/// (0 or negative); the weights of the texels already remapped (that texel and those before it on
/// its row) are 0.
struct CrapiDither
{
    int width;
    int height;
    int pixelOffset;
    float kernel[28];
};

} // namespace

/// TECHNIQUE_CLOSEST: no diffusion, the texel only.
static const CrapiDither CDClosest =
{
    1, 1, 0,
    {
        0.0f
    }
};

/// TECHNIQUE_FLOYD: Floyd-Steinberg (sixteenths).
static const CrapiDither CDFloyd =
{
    3, 2, -1,
    {
        0.0f,         0.0f,         7.0f / 16.0f,
        3.0f / 16.0f, 5.0f / 16.0f, 1.0f / 16.0f
    }
};

/// TECHNIQUE_BURKES: Burkes (thirty-seconds).
static const CrapiDither CDBurkes =
{
    5, 2, -2,
    {
        0.0f,         0.0f,         0.0f,         8.0f / 32.0f, 4.0f / 32.0f,
        2.0f / 32.0f, 4.0f / 32.0f, 8.0f / 32.0f, 4.0f / 32.0f, 2.0f / 32.0f
    }
};

/// TECHNIQUE_STUCKI: Stucki (forty-seconds).
static const CrapiDither CDStucki =
{
    5, 3, -2,
    {
        0.0f,         0.0f,         0.0f,         8.0f / 42.0f, 4.0f / 42.0f,
        2.0f / 42.0f, 4.0f / 42.0f, 8.0f / 42.0f, 4.0f / 42.0f, 2.0f / 42.0f,
        1.0f / 42.0f, 2.0f / 42.0f, 4.0f / 42.0f, 2.0f / 42.0f, 1.0f / 42.0f
    }
};

namespace {

/// The 8888 colour of the palette and of the A8R8G8B8 texels (A, R, G, B in memory).
typedef rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> Argb;




























/**
  \brief Diffuses the error of the texel just remapped to the texels around it that are still to
         come: each one under the kernel gets the error times its weight added to every channel,
         clamped to 0..255.
  \param pixelRow     The row of the texel (A8R8G8B8 texels).
  \param error        The error of the texel (A, R, G, B: the texel minus the chosen colour).
  \param xpos         The column of the texel.
  \param ypos         The row of the texel.
  \param pitch        The bytes from one row to the next.
  \param width        The width of the image in texels.
  \param height       The height of the image in texels.
  \param leftToRight  The direction the row is scanned in (right-to-left rows mirror the kernel).
  \param dither       The kernel.
*/
// 0x83476F00
void DiffuseError(unsigned char *pixelRow, rw::math::vpu::Vector4 &error, int xpos, int ypos, int pitch, int width,
                  int height, bool leftToRight, const CrapiDither &dither)
{
    // The column of the kernel's first weight: right-to-left rows mirror the kernel.
    int startX = xpos + dither.pixelOffset;
    if (!leftToRight)
    {
        startX = xpos - dither.pixelOffset;
    }

    const float *kernelEntry = dither.kernel;
    for (int y = 0; y < dither.height; ++y)
    {
        for (int x = 0; x < dither.width; ++x)
        {
            // The weights of the texels already remapped must be 0.
            if (y != 0 || x > -dither.pixelOffset)
            {
                const int column = leftToRight ? (startX + x) : (startX - x);
                const int row = ypos + y;
                if (column >= 0 && column < width && row >= 0 && row < height)
                {
                    // A, R, G, B in memory, as in the error.
                    unsigned char *texel = &pixelRow[y * pitch + column * 4];
                    int value = (int)(*kernelEntry * (float)error.GetX()) + texel[0];
                    value = (value < 0) ? 0 : ((value > 255) ? 255 : value);
                    texel[0] = (unsigned char)value;
                    value = (int)(*kernelEntry * (float)error.GetY()) + texel[1];
                    value = (value < 0) ? 0 : ((value > 255) ? 255 : value);
                    texel[1] = (unsigned char)value;
                    value = (int)(*kernelEntry * (float)error.GetZ()) + texel[2];
                    value = (value < 0) ? 0 : ((value > 255) ? 255 : value);
                    texel[2] = (unsigned char)value;
                    value = (int)(*kernelEntry * (float)error.GetW()) + texel[3];
                    value = (value < 0) ? 0 : ((value > 255) ? 255 : value);
                    texel[3] = (unsigned char)value;
                }
            }
            else
            {
                rwASSERT(*kernelEntry == 0.0f);
            }

            ++kernelEntry;
        }
    }
}




















































/**
  \brief Finds the palette colour closest to a texel, comparing all four channels (squared
         distance).
  \param out          Receives the index of the colour (isIndex) or the colour itself.
  \param error        Receives the texel minus the chosen colour (A, R, G, B).
  \param palette      The palette colours.
  \param paletteSize  The number of palette colours.
  \param in           The texel.
  \param isIndex      true to receive the index of the colour rather than the colour.
  \return             0.
*/
// 0x83464FB0
int QuantizeColor_ARGB(unsigned int *out, rw::math::vpu::Vector4 *error, const Argb *palette, const unsigned int paletteSize,
                       const Argb &in, bool isIndex)
{
    // out and error are left alone when no colour is closer than the start distance (an empty
    // palette).
    rwASSERT(out != NULL);
    rwASSERT(error != NULL);

    const rw::math::vpu::Vector4 inColour(in.GetA(), in.GetR(), in.GetG(), in.GetB());

    // More than the largest distance (4 * 255 * 255).
    float bestDistance = 300000.0f;

    for (unsigned int i = 0; i < paletteSize; ++i, ++palette)
    {
        const rw::math::vpu::Vector4 paletteColour(palette->GetA(), palette->GetR(), palette->GetG(), palette->GetB());
        const rw::math::vpu::Vector4 difference = inColour - paletteColour;
        const float distance = rw::math::vpu::Dot(difference, difference);

        if (distance < bestDistance)
        {
            if (!isIndex)
                *out = palette->AsUInt();
            else
                *out = i;
            bestDistance = distance;
            *error = difference;
        }
    }

    return 0;
}








/**
  \brief Finds the palette colour closest to a texel, comparing all four channels (squared
         distance); an opaque texel (alpha 253 or more) only takes opaque colours.
  \param out          Receives the index of the colour (isIndex) or the colour itself (0 when none
                      is found).
  \param error        Receives the texel minus the chosen colour (A, R, G, B).
  \param palette      The palette colours.
  \param paletteSize  The number of palette colours.
  \param in           The texel.
  \param isIndex      true to receive the index of the colour rather than the colour.
  \return             0.
*/
// 0x834651A0
int QuantizeColor_ARGB_PRESERVE_OPAQUE(unsigned int *out, rw::math::vpu::Vector4 *error, const Argb *palette,
                                       const unsigned int paletteSize, const Argb &in, bool isIndex)
{
    // Opaque means an alpha of 253 or more, for the texel and for the palette colours.

    rwASSERT(out != NULL);
    rwASSERT(error != NULL);

    const rw::math::vpu::Vector4 inColour(in.GetA(), in.GetR(), in.GetG(), in.GetB());
    bool isOpaque = (in.GetA() >= 253);

    // More than the largest distance (4 * 255 * 255).
    float bestDistance = 300000.0f;

    *out = 0;

    for (unsigned int i = 0; i < paletteSize; ++i)
    {
        if (!isOpaque || palette->GetA() >= 253)
        {
            const rw::math::vpu::Vector4 paletteColour(palette->GetA(), palette->GetR(), palette->GetG(), palette->GetB());
            const rw::math::vpu::Vector4 difference = inColour - paletteColour;
            const float distance = rw::math::vpu::Dot(difference, difference);

            if (distance < bestDistance)
            {
                if (!isIndex)
                    *out = palette->AsUInt();
                else
                    *out = i;
                bestDistance = distance;
                *error = difference;
            }

            // Only here: for an opaque texel, a transparent colour stops the search on that entry
            // (the remaining iterations test it again), and the index i runs ahead of the entry.
            ++palette;
        }
    }

    return 0;
}










/**
  \brief Finds the palette colour closest to a texel, comparing all four channels (sum of the
         absolute differences).
  \param out          Receives the index of the colour (isIndex) or the colour itself.
  \param error        Receives the texel minus the chosen colour (A, R, G, B).
  \param palette      The palette colours.
  \param paletteSize  The number of palette colours.
  \param in           The texel.
  \param isIndex      true to receive the index of the colour rather than the colour.
  \return             0.
*/
// 0x834653C0
int QuantizeColor_ARGB_L1(unsigned int *out, rw::math::vpu::Vector4 *error, const Argb *palette, const unsigned int paletteSize,
                          const Argb &in, bool isIndex)
{
    // out and error are left alone when no colour is closer than the start distance (an empty
    // palette).
    rwASSERT(out != NULL);
    rwASSERT(error != NULL);

    // Copies of the channels: out may point at the texel.
    const unsigned char inA = in.GetA();
    const unsigned char inR = in.GetR();
    const unsigned char inG = in.GetG();
    const unsigned char inB = in.GetB();

    // More than the largest distance (4 * 255).
    unsigned int bestDistance = 1024;

    for (unsigned int i = 0; i < paletteSize; ++i, ++palette)
    {
        int difference;
        unsigned int distance;

        difference = inA - palette->GetA();
        distance = (difference >= 0) ? difference : -difference;
        difference = inR - palette->GetR();
        distance += (difference >= 0) ? difference : -difference;
        difference = inG - palette->GetG();
        distance += (difference >= 0) ? difference : -difference;
        difference = inB - palette->GetB();
        distance += (difference >= 0) ? difference : -difference;

        if (distance < bestDistance)
        {
            if (!isIndex)
                *out = palette->AsUInt();
            else
                *out = i;
            bestDistance = distance;
            *error = rw::math::vpu::Vector4((float)(inA - palette->GetA()), (float)(inR - palette->GetR()),
                                            (float)(inG - palette->GetG()), (float)(inB - palette->GetB()));
        }
    }

    return 0;
}




/**
  \brief Finds the palette colour closest to a texel, comparing red, green and blue (squared
         distance); alpha is ignored and gets no error.
  \param out          Receives the index of the colour (isIndex) or the colour itself.
  \param error        Receives the texel minus the chosen colour (0, R, G, B).
  \param palette      The palette colours.
  \param paletteSize  The number of palette colours.
  \param in           The texel.
  \param isIndex      true to receive the index of the colour rather than the colour.
  \return             0.
*/
// 0x834771B0
int QuantizeColor_RGB(unsigned int *out, rw::math::vpu::Vector4 *error, const Argb *palette, const unsigned int paletteSize,
                      const Argb &in, bool isIndex)
{
    // out and error are left alone when no colour is closer than the start distance (an empty
    // palette).
    rwASSERT(out != NULL);
    rwASSERT(error != NULL);

    const rw::math::vpu::Vector3 inColour(in.GetR(), in.GetG(), in.GetB());

    // More than the largest distance (3 * 255 * 255).
    float bestDistance = 300000.0f;

    for (unsigned int i = 0; i < paletteSize; ++i, ++palette)
    {
        const rw::math::vpu::Vector3 paletteColour(palette->GetR(), palette->GetG(), palette->GetB());
        const rw::math::vpu::Vector3 difference = inColour - paletteColour;
        const float distance = rw::math::vpu::Dot(difference, difference);

        if (distance < bestDistance)
        {
            if (!isIndex)
                *out = palette->AsUInt();
            else
                *out = i;
            bestDistance = distance;
            *error = rw::math::vpu::Vector4(0.0f, (float)inColour.GetX() - (float)paletteColour.GetX(),
                                            (float)inColour.GetY() - (float)paletteColour.GetY(),
                                            (float)inColour.GetZ() - (float)paletteColour.GetZ());
        }
    }

    return 0;
}

/// The QuantizeColor_* functions, chosen by the colour compare mode.
typedef int (*QuantizeColorFunction)(unsigned int *out, rw::math::vpu::Vector4 *error, const Argb *palette,
                                     const unsigned int paletteSize, const Argb &in, bool isIndex);

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

// The results of Apply besides 0 (success) are the shared kResult* codes of
// rw/graphics/imageoperate/result.h.











/**
  \brief Constructs the filter with its defaults: no palette, COLORCOMPAREMODE_RGB and
         TECHNIQUE_CLOSEST.
*/
// 0x834773F8
Remap::Remap()
: mColorCompareMode(COLORCOMPAREMODE_RGB),
  mTechnique(TECHNIQUE_CLOSEST)
{
}






/**
  \brief Constructs a copy of a filter (the Image copy refers to the same palette pixels).
  \param other  The filter to copy.
*/
// 0x834655D0
Remap::Remap(const Remap &other)
: mPalette(other.mPalette),
  mColorCompareMode(other.mColorCompareMode),
  mTechnique(other.mTechnique)
{
}




/**
  \brief Destroys the filter (the palette pixels are not owned).
*/
// 0x8344F470
Remap::~Remap()
{
}




/**
  \brief Copies the settings of another filter: the colour compare mode and the technique, not the
         palette.
  \param other  The filter to copy.
  \return       This filter.
*/
// 0x8344F478
Remap &Remap::operator=(const Remap &other)
{
    if (this != &other)
    {
        mColorCompareMode = other.mColorCompareMode;
        mTechnique = other.mTechnique;
    }

    return *this;
}



/**
  \brief Gets the description of the filter.
  \return  gRemapAbout.
*/
// 0x8344F498
const IFilterAbout &Remap::About() const
{
    return gRemapAbout;
}


/**
  \brief Remaps the image in place to the closest palette colours, mipmap level by level and slice
         by slice, diffusing the error with the technique's kernel. Rows are scanned in a serpentine:
         even rows left to right, odd rows right to left. An image that has a palette buffer gets
         palette indices (FORMAT_INDEX32) instead of colours and the filter's palette.
  \param image  The A8R8G8B8 image.
  \return       0; kResultNoSourceImage when the image has no pixels, kResultUnsupportedFormat when
                the image or the palette is not A8R8G8B8, kResultBadParameter when there is no
                palette, the palette is more than one row high or the technique is not valid.
*/
// 0x834888C0
int Remap::Apply(Image &image)
{
    // Each texel, in scan order, is replaced by the palette colour (or index) closest to it, and the
    // difference between the two (the error) is spread over the texels still to come with the
    // weights of the technique's kernel. Rows run in a serpentine, even rows left to right and odd
    // rows right to left, so that the error does not drift to one side.
    //
    // QuantizeColor_* writes the colour or index over the texel it reads; DiffuseError then adds the
    // error to the neighbours (TECHNIQUE_CLOSEST has no neighbours: plain closest colour).

    // The error diffusion kernel of the technique.
    const CrapiDither *dither;

    // The image must have A8R8G8B8 pixels, and the palette must be one row of A8R8G8B8 colours
    // (SetPalette does not check it).







    if (image.GetPixelBuffer() == NULL)
    {
        rwMESSAGE(("Attempt to remap NULL pixel data"));
        return kResultNoSourceImage;
    }
    if (image.GetFormat() != Image::FORMAT_A8R8G8B8)
    {
        rwMESSAGE(("Attempt to remap from an unsupported image format"));
        return kResultUnsupportedFormat;
    }

    // The palette.
    if (mPalette.GetPixelBuffer() == NULL)
    {
        rwMESSAGE(("Attempt to remap to a NULL palette"));
        return kResultBadParameter;
    }
    if (mPalette.GetHeight() != 1)
    {
        rwMESSAGE(("Palette image has a height that is not one pixel"));
        return kResultBadParameter;
    }
    if (mPalette.GetFormat() != Image::FORMAT_A8R8G8B8)
    {
        rwMESSAGE(("Attempt to remap from an unsupported palette format"));
        return kResultUnsupportedFormat;
    }

    switch (mTechnique)
    {
    case TECHNIQUE_CLOSEST:
        dither = &CDClosest;
        break;
    case TECHNIQUE_FLOYD:
        dither = &CDFloyd;
        break;
    case TECHNIQUE_BURKES:
        dither = &CDBurkes;
        break;
    case TECHNIQUE_STUCKI:
        dither = &CDStucki;
        break;
    default:
        // SetTechnique does not check the value.



        rwASSERTM(0, ("Invalid dithering technique"));
        return kResultBadParameter;
    }

    // The closest colour search of the colour compare mode.
    QuantizeColorFunction quantizeColorFunction = NULL;
    switch (mColorCompareMode)
    {
    case COLORCOMPAREMODE_ARGB:
        quantizeColorFunction = QuantizeColor_ARGB;
        break;
    case COLORCOMPAREMODE_ARGB_PRESERVE_OPAQUE:
        quantizeColorFunction = QuantizeColor_ARGB_PRESERVE_OPAQUE;
        break;
    case COLORCOMPAREMODE_ARGB_L1:
        quantizeColorFunction = QuantizeColor_ARGB_L1;
        break;
    case COLORCOMPAREMODE_RGB:
        quantizeColorFunction = QuantizeColor_RGB;
        break;
    default:
        // SetColorCompareMode does not check the value either. The message says technique, but it
        // is the colour compare mode that is unknown.

        rwASSERTM(0, ("TODO: Technique not implemented"));
        break;
    }
    rwASSERT(quantizeColorFunction != NULL);

    // The palette's colours (GetWidth gives at least 1).
    const unsigned int numPaletteEntries = mPalette.GetWidth();

    // An image with a palette buffer gets palette indices instead of colours.
    const bool isIndexed = (image.GetPalette() != NULL);

    for (unsigned int level = 0; level < image.GetNumMipmapLevels(); ++level)
    {
        Image::Locked lockedImage;
        Image::Locked lockedPalette;

        // The error of the texel just remapped (A, R, G, B).
        rw::math::vpu::Vector4 pixelError;

        image.Lock(Image::LOCK_READWRITE, lockedImage, level, Image::CUBEFACES_FIRST);
        mPalette.Lock(Image::LOCK_READ, lockedPalette, 0);

        // The size of the level (GetWidth and GetHeight give the top level's).
        int width = image.GetWidth() >> level;
        int height = image.GetHeight() >> level;

        if (width == 0)
        {
            width = 1;
        }

        if (height == 0)
        {
            height = 1;
        }

        unsigned char *slicePixels = static_cast<unsigned char *>(lockedImage.pixels);
        const unsigned int numSlices = lockedImage.volumeDepth;
        const unsigned int sliceOffset = lockedImage.sliceOffset;
        const int pitch = lockedImage.pitch;
        const Argb *palette = static_cast<const Argb *>(lockedPalette.pixels);

        for (unsigned int slice = 0; slice < numSlices; ++slice)
        {
            unsigned char *rowPixels = slicePixels;

            for (int y = 0; y < height; ++y)
            {
                if ((y & 1) == 0)
                {
                    // Even rows: left to right.
                    unsigned int *texel = reinterpret_cast<unsigned int *>(rowPixels);

                    for (int x = 0; x < width; ++x, ++texel)
                    {
                        quantizeColorFunction(texel, &pixelError, palette, numPaletteEntries, *reinterpret_cast<const Argb *>(texel), isIndexed);
                        DiffuseError(rowPixels, pixelError, x, y, pitch, width, height, true, *dither);
                    }
                }
                else
                {
                    // Odd rows: right to left.
                    unsigned int *texel = reinterpret_cast<unsigned int *>(rowPixels) + (width - 1);

                    for (int x = width - 1; x >= 0; --x, --texel)
                    {
                        quantizeColorFunction(texel, &pixelError, palette, numPaletteEntries, *reinterpret_cast<const Argb *>(texel), isIndexed);
                        DiffuseError(rowPixels, pixelError, x, y, pitch, width, height, false, *dither);
                    }
                }

                rowPixels += pitch;
            }

            slicePixels += sliceOffset;
        }

        image.Unlock(lockedImage);
        mPalette.Unlock(lockedPalette);
    }

    if (isIndexed)
    {
        image.GetImageDescriptor().SetNumPaletteEntries(numPaletteEntries);
        image.GetImageDescriptor().SetPaletteFormat(mPalette.GetFormat());
        image.GetImageDescriptor().SetFormat(Image::FORMAT_INDEX32);
        image.SetPalette(mPalette.GetPixelBuffer());
    }

    return 0;
}



















/**
  \brief Gets the palette.
  \return  The palette image.
*/
// 0x8344F4A8
const Image &Remap::GetPalette() const
{
    return mPalette;
}






/**
  \brief Gets the colour compare mode.
  \return  The colour compare mode.
*/
// 0x8344F4B0
const Remap::ColorCompareMode &Remap::GetColorCompareMode() const
{
    return mColorCompareMode;
}






/**
  \brief Gets the technique.
  \return  The technique.
*/
// 0x8344F4B8
const Remap::Technique &Remap::GetTechnique() const
{
    return mTechnique;
}











/**
  \brief Sets the palette: the filter refers to the palette's pixels (the Image assignment does not
         copy them or take them over).
  \param palette  The palette image (one row of A8R8G8B8 colours, checked by Apply).
  \return         0.
*/
// 0x83465680
int Remap::SetPalette(const Image &palette)
{
    mPalette = palette;

    return 0;
}














/**
  \brief Sets the colour compare mode (not checked here: Apply asserts on an unknown one).
  \param colorCompareMode  The colour compare mode.
  \return                  0.
*/
// 0x8344F4C0
int Remap::SetColorCompareMode(const Remap::ColorCompareMode &colorCompareMode)
{
    mColorCompareMode = colorCompareMode;

    return 0;
}

















/**
  \brief Sets the technique (not checked here: Apply refuses an unknown one).
  \param technique  The technique.
  \return           0.
*/
// 0x8344F4D8
int Remap::SetTechnique(const Remap::Technique &technique)
{
    mTechnique = technique;

    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
