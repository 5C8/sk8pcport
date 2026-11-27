// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Convert: converts an image to another format (and palette format)
/// through a chain of pixel movers (per row) and image movers (whole image), with the temporary
/// memory planned in advance by walking the chain once with a predicting cache.
///
/// The asserts and messages pass __LINE__: the functions sit on their lines of the original source
/// (the PDB's), and inside the longest functions #line directives put each assert on its line.

#include "rw/graphics/imageoperate/psdmeta.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Interface of the temporary memory a conversion chain uses: banks of memory per CacheType, which
/// a converter allocates, grows and frees (CacheAllocator serves them, CachePredictor only measures
/// them; convert.h).
class IConvertCache
{
public:
    virtual ~IConvertCache();

    virtual void *AllocateBank(CacheType bankId) = 0;

    virtual void *Allocate(unsigned int size, CacheType *outBankId) = 0;

    virtual void FreeBank(CacheType bankId) = 0;

    virtual void GrowBank(CacheType bankId, unsigned int size) = 0;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#include "rw/core/base/endianswap.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/iconverterfactory.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/isupportedformats.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/pixelmover.h"
#include "rw/graphics/imageoperate/result.h"

#include "eabase/eabase.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

struct MoverContainer;

/// Convert cache that serves the temporary memory of a conversion from banks of preset size
/// (SetCache); a request that does not fit asserts.
class CacheAllocator : public IConvertCache
{
    int mRefCount[4];
    unsigned int mSize[4];
    void *mCacheStart[4];

public:
    CacheAllocator();

    virtual ~CacheAllocator();

    virtual void *AllocateBank(CacheType bankId);

    virtual void *Allocate(unsigned int size, CacheType *outBankId);

    virtual void FreeBank(CacheType bankId);

    virtual void GrowBank(CacheType bankId, unsigned int size);

    void SetCache(CacheType bankId, unsigned int size, void *mem);
};

/// Convert cache that serves nothing and only records how large each cache bank must be (banks can
/// grow); GetCacheSize returns the size found.
class CachePredictor : public IConvertCache
{
    int mRefCount[4];
    unsigned int mSize[4];
    void *mCacheStart[4];
    bool mCanGrow[4];

public:
    CachePredictor();

    virtual ~CachePredictor();

    virtual void *AllocateBank(CacheType bankId);

    virtual void *Allocate(unsigned int size, CacheType *outBankId);

    virtual void FreeBank(CacheType bankId);

    virtual void GrowBank(CacheType bankId, unsigned int size);

    void SetCache(CacheType bankId, unsigned int size, void *mem);

    unsigned int GetCacheSize(CacheType bankId);
};

/// One step of a conversion chain: the pixel mover, source and destination formats and caches, and flags.
struct ConverterChainElement
{
    /// Flags of a chain step: may or must run in place, snapshot, needs temporary memory.
    enum
    {
        FLAGS_NONE = 0,
        ALLOW_INPLACE = 1,
        FORCE_INPLACE = 2,
        IS_SNAPSHOT = 4,
        REQ_TEMP_MEM = 8,
        FLAGS_FORCEENUMSIZEINT = 2147483647,
    };

    const MoverContainer *moverContainer;
    Image::Format srcFormat;
    Image::Format dstFormat;
    CacheType srcCache;
    CacheType dstCache;
    int flags;

    ConverterChainElement();
};

/// A resolved chain step: the mover function with its source and destination buffers.
struct PixelMoverChainElement
{
    int (*mover)(void *, const void *, unsigned int);
    const void *srcBuffer;
    void *dstBuffer;

    PixelMoverChainElement();
};

#line 35
const Image::Format Convert::IntermediateFormatINT = Image::FORMAT_A8R8G8B8;
const Image::Format Convert::IntermediateFormatREAL = Image::FORMAT_A32R32G32B32F;
const Image::Format Convert::IntermediateFormatCOMPRESSED = Image::FORMAT_A8R8G8B8;
const Image::Format Convert::IntermediateFormatINDEXED = Image::FORMAT_INDEX32;
const Image::Format Convert::IntermediatePaletteFormat = Image::FORMAT_A8R8G8B8;
const Image::Format Convert::DefaultImageFormat = Image::FORMAT_A8R8G8B8;
const Image::Format Convert::DefaultPaletteFormat = Image::FORMAT_A8R8G8B8;
const Image::Endianness Convert::ENDIAN_HOST = Image::ENDIAN_HOST;
const Image::Endianness Convert::ENDIAN_HOST_GPU = Image::ENDIAN_HOST_GPU;
const Image::Endianness Convert::ENDIAN_TARGET = Image::ENDIAN_TARGET;
const Image::Endianness Convert::ENDIAN_TARGET_GPU = Image::ENDIAN_TARGET_GPU;
const Image::Endianness Convert::ENDIAN_LITTLE = Image::ENDIAN_LITTLE;
const Image::Endianness Convert::ENDIAN_BIG = Image::ENDIAN_BIG;
const Image::Endianness Convert::ENDIAN_FORCE = Image::ENDIAN_FORCE;

/// Limits and result codes of the conversion chain.
enum
{
    kMaxMoversInChain = 4,              ///< Movers FindMoverChain can chain (via intermediate formats).
    kMaxChainElements = 25,             ///< Steps a chain on the stack holds.
    kResultMoverNotFound = -2005        ///< No converter between two formats of the chain.
};

static int CopyPixelData(const rw::Resource &, Image &out, const Image &in);
static int CopyPaletteData(Image &out, const Image &in);

/// The image mover of a chain step that only copies (source and destination of the same format).
static MoverContainer CopyPixelDataMover(NULL, CopyPixelData, false);

/**
  \brief Adds a byte offset to a pointer.
  \param ptr     The pointer.
  \param offset  The offset in bytes.
  \return        ptr moved by offset bytes.
*/
// 0x83457F98: MemAddByteOffset<void>
// 0x83457FA0: MemAddByteOffset<unsigned char>
template <typename T>
T *MemAddByteOffset(T *ptr, unsigned int offset)
{
    return reinterpret_cast<T *>(reinterpret_cast<uint8_t *>(ptr) + offset);
}

/**
  \brief Gives the size of an image's pixel buffer.
  \param image  The image.
  \return       Its pixel buffer size in bytes.
*/
// 0x83486AB8
static unsigned int FastGetPixelBufferSize(const Image &image)
{
    return image.GetPixelBufferSize();
}

/**
  \brief Destroys the cache interface.
*/
// 0x83445400
IConvertCache::~IConvertCache()
{
}

/**
  \brief Makes a predictor with four empty banks that can all grow. Each bank's "memory" is a
         distinct dummy address (its reference count), so the walk sees different banks as
         different buffers and in-place steps as in place.
*/
// 0x8345C2C8
CachePredictor::CachePredictor()
{
    for (unsigned int bankId = 0; bankId < CACHETYPE_NUMBANKS; ++bankId)
    {
        mCacheStart[bankId] = &mRefCount[bankId];
        mRefCount[bankId] = 0;
        mSize[bankId] = 0;
        mCanGrow[bankId] = true;
    }
}

/**
  \brief Destroys the predictor.
*/
// 0x83445468
CachePredictor::~CachePredictor()
{
}

/**
  \brief Takes a reference to a bank.
  \param bankId  The bank.
  \return        The bank's memory.
*/
// 0x83445478
void *CachePredictor::AllocateBank(CacheType bankId)
{
    ++mRefCount[bankId];
    return mCacheStart[bankId];
}

#line 293
/**
  \brief Takes a free bank for size bytes: the smallest free bank that is big enough, otherwise the
         biggest free bank that can grow, grown to size.
  \param size       Bytes needed.
  \param outBankId  Receives the bank (CACHETYPE_INVALID when none is free).
  \return           The bank's memory, or NULL.
*/
// 0x834454A0
void *CachePredictor::Allocate(unsigned int size, CacheType *outBankId)
{
    int smallestFreeCache = -1;
    unsigned int smallestFreeCacheSize = 0x7FFFFFFF;
    int biggestGrowableFreeCache = -1;
    unsigned int biggestGrowableFreeCacheSize = 0;

    rwASSERT(outBankId != NULL);

    for (int bankId = 0; bankId < CACHETYPE_NUMBANKS; ++bankId)
    {
        if (mRefCount[bankId] == 0)
        {
            if ((mSize[bankId] >= size) && ((smallestFreeCache == -1) || (mSize[bankId] < smallestFreeCacheSize)))
            {
                smallestFreeCache = bankId;
                smallestFreeCacheSize = mSize[bankId];
            }

            if (mCanGrow[bankId] && ((biggestGrowableFreeCache == -1) || (mSize[bankId] > biggestGrowableFreeCacheSize)))
            {
                biggestGrowableFreeCache = bankId;
                biggestGrowableFreeCacheSize = mSize[bankId];
            }
        }
    }

    if (smallestFreeCache >= 0)
    {
        ++mRefCount[smallestFreeCache];
        *outBankId = static_cast<CacheType>(smallestFreeCache);
        return mCacheStart[smallestFreeCache];
    }

    if (biggestGrowableFreeCache >= 0)
    {
#line 343
        rwASSERT(size > mSize[biggestGrowableFreeCache]);
        mSize[biggestGrowableFreeCache] = size;
        *outBankId = static_cast<CacheType>(biggestGrowableFreeCache);
        ++mRefCount[biggestGrowableFreeCache];
        return mCacheStart[biggestGrowableFreeCache];
    }

    rwASSERTM(0, ("There should be no situation that cannot allocate memory."));
    *outBankId = CACHETYPE_INVALID;
    return NULL;
}

#line 352
/**
  \brief Drops a reference to a bank.
  \param bankId  The bank.
*/
// 0x83445750
void CachePredictor::FreeBank(CacheType bankId)
{
    rwASSERT(mRefCount[bankId] > 0);
    --mRefCount[bankId];
}

#line 360
/**
  \brief Records that a bank must hold size bytes.
  \param bankId  The bank.
  \param size    Bytes needed.
*/
// 0x834457E0
void CachePredictor::GrowBank(CacheType bankId, unsigned int size)
{
    if (mSize[bankId] < size)
    {
        rwASSERT(mCanGrow[bankId]);
        mSize[bankId] = size;
    }
}

/**
  \brief Sets a bank to fixed memory (the source and destination buffers), which cannot grow.
  \param bankId  The bank.
  \param size    Its size in bytes.
  \param mem     Its memory.
*/
// 0x83445860
void CachePredictor::SetCache(CacheType bankId, unsigned int size, void *mem)
{
    mSize[bankId] = size;
    mCacheStart[bankId] = mem;
    mCanGrow[bankId] = false;
}

/**
  \brief Gives the size a bank needs.
  \param bankId  The bank.
  \return        The size in bytes.
*/
// 0x83445888
unsigned int CachePredictor::GetCacheSize(CacheType bankId)
{
    return mSize[bankId];
}

/**
  \brief Makes an allocator with four empty banks.
*/
// 0x83445898
CacheAllocator::CacheAllocator()
{
    for (int bankId = 0; bankId < CACHETYPE_NUMBANKS; ++bankId)
    {
        mRefCount[bankId] = 0;
        mSize[bankId] = 0;
    }
}

/**
  \brief Destroys the allocator.
*/
// 0x834458D0
CacheAllocator::~CacheAllocator()
{
}

/**
  \brief Takes a reference to a bank.
  \param bankId  The bank.
  \return        The bank's memory.
*/
// 0x834458E0
void *CacheAllocator::AllocateBank(CacheType bankId)
{
    ++mRefCount[bankId];
    return mCacheStart[bankId];
}















/**
  \brief Takes the smallest free bank that holds size bytes.
  \param size       Bytes needed.
  \param outBankId  Receives the bank (CACHETYPE_INVALID when none fits).
  \return           The bank's memory, or NULL.
*/
// 0x83445908
void *CacheAllocator::Allocate(unsigned int size, CacheType *outBankId)
{
    unsigned int smallestFreeCacheSize = 0x7FFFFFFF;
    int smallestFreeCache = -1;

    rwASSERT(outBankId != NULL);

    for (int bankId = 0; bankId < CACHETYPE_NUMBANKS; ++bankId)
    {
        if (mRefCount[bankId] == 0)
        {
            if ((mSize[bankId] >= size) && (mSize[bankId] < smallestFreeCacheSize))
            {
                smallestFreeCache = bankId;
                smallestFreeCacheSize = mSize[bankId];
            }
        }
    }

    if (smallestFreeCache >= 0)
    {
        ++mRefCount[smallestFreeCache];
        *outBankId = static_cast<CacheType>(smallestFreeCache);
        return mCacheStart[smallestFreeCache];
    }

#line 483
    rwASSERTM(0, ("There should be no situation that cannot allocate memory."));
    *outBankId = CACHETYPE_INVALID;
    return NULL;
}

#line 485
/**
  \brief Drops a reference to a bank.
  \param bankId  The bank.
*/
// 0x83445AA0
void CacheAllocator::FreeBank(CacheType bankId)
{
    rwASSERT(mRefCount[bankId] > 0);
    --mRefCount[bankId];
}

#line 493
/**
  \brief Checks that a bank holds size bytes (the banks were sized by the predictor).
  \param bankId  The bank.
  \param size    Bytes needed.
*/
// 0x83445B30
void CacheAllocator::GrowBank(CacheType bankId, unsigned int size)
{
    rwASSERT(mSize[bankId] >= size);
}

/**
  \brief Sets a bank's memory.
  \param bankId  The bank.
  \param size    Its size in bytes.
  \param mem     Its memory.
*/
// 0x83445BA0
void CacheAllocator::SetCache(CacheType bankId, unsigned int size, void *mem)
{
    mSize[bankId] = size;
    mCacheStart[bankId] = mem;
}

/**
  \brief Makes an empty chain step.
*/
// 0x83445BC0
ConverterChainElement::ConverterChainElement()
: moverContainer(NULL),
  srcFormat(Image::FORMAT_NA),
  dstFormat(Image::FORMAT_NA),
  srcCache(CACHETYPE_INVALID),
  dstCache(CACHETYPE_INVALID),
  flags(FLAGS_NONE)
{
}

/**
  \brief Makes an empty pixel mover step.
*/
// 0x83445BE8
PixelMoverChainElement::PixelMoverChainElement()
: mover(NULL),
  srcBuffer(NULL),
  dstBuffer(NULL)
{
}

#line 602
/**
  \brief Gives the intermediate format of a format's data type, through which converters connect.
  \param format  The format.
  \return        A8R8G8B8 (integer, compressed), A32R32G32B32F (real, mixed) or INDEX32 (indexed).
*/
// 0x8345C3A0
static Image::Format FindRelatedIntermediateFormat(Image::Format format)
{
    switch (ImageFormatInfo::GetDataType(format))
    {
    case Image::DATATYPE_INTEGER:
        return Convert::IntermediateFormatINT;

    case Image::DATATYPE_REAL:
    case Image::DATATYPE_MIXED:
        return Convert::IntermediateFormatREAL;

    case Image::DATATYPE_COMPRESSED:
        return Convert::IntermediateFormatCOMPRESSED;

    case Image::DATATYPE_INDEXED:
        return Convert::IntermediateFormatINDEXED;

    default:
        rwASSERTM(0, ("Unknown image format specified: %d.", format));
        return Convert::IntermediateFormatINT;
    }
}

/**
  \brief Asks the manager's converter factory for the mover between two formats.
  \param srcFormat  Source format.
  \param dstFormat  Destination format.
  \return           The mover, or NULL when there is none.
*/
// 0x8346E1A0
static const MoverContainer *FindMover(Image::Format srcFormat, Image::Format dstFormat)
{
    IConverterFactory *converterFactory = Manager::GetConverterFactory();

    return converterFactory->GetMoverFunction(srcFormat, dstFormat);
}

#line 692
/**
  \brief Finds the movers that convert src to dst: one direct mover, or a chain through the
         intermediate formats of both data types. Reducing a palette goes through INDEX32 and the
         intermediate palette format (expand, then quantize again).
  \param outNumMoversInChain  Receives the number of movers (0 when src is dst).
  \param moverChain           Receives the movers (kMaxMoversInChain at most).
  \param dstFormatChain       Receives the format each mover produces.
  \param src                  Source format.
  \param dst                  Destination format.
  \param reducingPalette      The destination palette has fewer entries than the source's.
  \return                     0, or kResultMoverNotFound when a step has no mover.
*/
// 0x8346E1F0
static int FindMoverChain(unsigned int *outNumMoversInChain, const MoverContainer **moverChain, Image::Format *dstFormatChain, Image::Format src, Image::Format dst, bool reducingPalette)
{
    unsigned int numMoversInChain = 0;

    rwASSERTM(moverChain != 0, ("Must provide output mover chain"));
#line 713
    rwASSERT(outNumMoversInChain != NULL);

    if (ImageFormatInfo::IsIndexed(src) && ImageFormatInfo::IsIndexed(dst) && reducingPalette)
    {
        if (src != Convert::IntermediateFormatINDEXED)
        {
            moverChain[0] = FindMover(src, Convert::IntermediateFormatINDEXED);
            dstFormatChain[0] = Convert::IntermediateFormatINDEXED;
            if (moverChain[0] == NULL)
            {
                return kResultMoverNotFound;
            }

            numMoversInChain = 1;
        }

        moverChain[numMoversInChain] = FindMover(Convert::IntermediateFormatINDEXED, Convert::IntermediatePaletteFormat);
        dstFormatChain[numMoversInChain] = Convert::IntermediatePaletteFormat;
        if (moverChain[numMoversInChain] == NULL)
        {
            return kResultMoverNotFound;
        }

        ++numMoversInChain;
        moverChain[numMoversInChain] = FindMover(Convert::IntermediatePaletteFormat, Convert::IntermediateFormatINDEXED);
        dstFormatChain[numMoversInChain] = Convert::IntermediateFormatINDEXED;
        if (moverChain[numMoversInChain] == NULL)
        {
            return kResultMoverNotFound;
        }

        ++numMoversInChain;
        if (dst != Convert::IntermediateFormatINDEXED)
        {
            moverChain[numMoversInChain] = FindMover(Convert::IntermediateFormatINDEXED, dst);
            dstFormatChain[numMoversInChain] = dst;
            if (moverChain[numMoversInChain] == NULL)
            {
                return kResultMoverNotFound;
            }

            ++numMoversInChain;
        }

        *outNumMoversInChain = numMoversInChain;
    }
    else if (src != dst)
    {
        // A direct converter first.
        moverChain[0] = Manager::GetConverterFactory()->GetMoverFunction(src, dst);
        dstFormatChain[0] = dst;
        if (moverChain[0] != NULL)
        {
            *outNumMoversInChain = 1;
            return 0;
        }

        // Otherwise through the intermediate formats: src, src's intermediate, dst's intermediate,
        // dst (skipping the steps that do not change the format).
        const Image::Format srcIntermediateFormat = FindRelatedIntermediateFormat(src);
        const Image::Format dstIntermediateFormat = FindRelatedIntermediateFormat(dst);

        if (src != srcIntermediateFormat)
        {
            moverChain[0] = FindMover(src, srcIntermediateFormat);
            dstFormatChain[0] = srcIntermediateFormat;
            if (moverChain[0] == NULL)
            {
                return kResultMoverNotFound;
            }

            numMoversInChain = 1;
        }

        moverChain[numMoversInChain] = FindMover(srcIntermediateFormat, dst);
        dstFormatChain[numMoversInChain] = dst;
        if (moverChain[numMoversInChain] != NULL)
        {
            *outNumMoversInChain = numMoversInChain + 1;
            return 0;
        }

        if (srcIntermediateFormat != dstIntermediateFormat)
        {
            moverChain[numMoversInChain] = FindMover(srcIntermediateFormat, dstIntermediateFormat);
            dstFormatChain[numMoversInChain] = dstIntermediateFormat;
            if (moverChain[numMoversInChain] == NULL)
            {
                return kResultMoverNotFound;
            }

            ++numMoversInChain;
        }

        if (dstIntermediateFormat != dst)
        {
            moverChain[numMoversInChain] = FindMover(dstIntermediateFormat, dst);
            dstFormatChain[numMoversInChain] = dst;
            if (moverChain[numMoversInChain] == NULL)
            {
                return kResultMoverNotFound;
            }

            ++numMoversInChain;
        }

        *outNumMoversInChain = numMoversInChain;
    }
    else
    {
        *outNumMoversInChain = numMoversInChain;
    }

    return 0;
}

















/**
  \brief Tells whether one image can be converted into the other: the same size, depth, type and
         number of mipmap levels. (The byte order test checks image a only, twice, as the binary
         does: both tests read a's flags.)
  \param a  One image.
  \param b  The other image.
  \return   true when they are compatible.
*/
// 0x8346E4E8
static bool ImagesAreCompatible(const Image &a, const Image &b)
{
    rwASSERT(a.IsValid());
    rwASSERT(b.IsValid());

    bool compatible = (a.GetWidth() == b.GetWidth()) && (a.GetHeight() == b.GetHeight());
    compatible = compatible && (a.GetNumVolumeSlices() == b.GetNumVolumeSlices());
    compatible = compatible && (a.GetType() == b.GetType());
    compatible = compatible && (a.GetNumMipmapLevels() == b.GetNumMipmapLevels());
    compatible = compatible && a.QueryEndiannessIs(Convert::ENDIAN_HOST);
    compatible = compatible && a.QueryEndiannessIs(Convert::ENDIAN_TARGET);

    return compatible;
}







/**
  \brief Runs a pixel mover chain over the rows of an image from the top down. A step whose
         source (destination) buffer is NULL reads (writes) the image row itself, the others go
         through the temporary row buffers; a result left in a temporary buffer is copied to the
         destination row.
  \param pixelMoverChain        The steps.
  \param numPixelMoversInChain  Number of steps.
  \param srcBuffer              First source row.
  \param srcPitch               Source row pitch.
  \param dstBuffer              First destination row.
  \param dstPitch               Destination row pitch.
  \param width                  Pixels per row.
  \param height                 Number of rows.
*/
// 0x83445C00
static void ConvertForwardWithCache(PixelMoverChainElement *pixelMoverChain, unsigned int numPixelMoversInChain, const void *srcBuffer, unsigned int srcPitch, void *dstBuffer, unsigned int dstPitch, unsigned int width, unsigned int height)
{
    const void *srcRow = srcBuffer;
    void *dstRow = dstBuffer;
    void *currentDst = NULL;

    for (unsigned int row = 0; row < height; ++row)
    {
        rwASSERT(pixelMoverChain[0].srcBuffer == NULL);
        for (unsigned int ix = 0; ix < numPixelMoversInChain; ++ix)
        {
            const void *currentSrc = pixelMoverChain[ix].srcBuffer;
            currentDst = pixelMoverChain[ix].dstBuffer;
            if (currentSrc == NULL)
            {
                currentSrc = srcRow;
            }
            if (currentDst == NULL)
            {
                currentDst = dstRow;
            }

            pixelMoverChain[ix].mover(currentDst, currentSrc, width);
        }

        if (currentDst != dstRow)
        {
            RwMemcpy(dstRow, currentDst, dstPitch);
        }

        dstRow = MemAddByteOffset(dstRow, dstPitch);
        srcRow = static_cast<const uint8_t *>(srcRow) + srcPitch;
    }
}














/**
  \brief Runs a pixel mover chain over the rows of an image from the bottom up (for a destination
         with longer rows than the source, converting in place). The first step's source row is
         copied into its buffer first.
  \param pixelMoverChain        The steps.
  \param numPixelMoversInChain  Number of steps.
  \param srcBuffer              First source row.
  \param srcPitch               Source row pitch.
  \param dstBuffer              First destination row.
  \param dstPitch               Destination row pitch.
  \param width                  Pixels per row.
  \param height                 Number of rows.
*/
// 0x83445D60
static void ConvertBackwardWithCache(PixelMoverChainElement *pixelMoverChain, unsigned int numPixelMoversInChain, const void *srcBuffer, unsigned int srcPitch, void *dstBuffer, unsigned int dstPitch, unsigned int width, unsigned int height)
{
    void *currentDst = NULL;
    uint8_t *dstRow = static_cast<uint8_t *>(dstBuffer) + (height - 1) * dstPitch;
    const uint8_t *srcRow = static_cast<const uint8_t *>(srcBuffer) + (height - 1) * srcPitch;

    for (unsigned int row = 0; row < height; ++row)
    {
        for (unsigned int ix = 0; ix < numPixelMoversInChain; ++ix)
        {
            const void *currentSrc = pixelMoverChain[ix].srcBuffer;
            currentDst = pixelMoverChain[ix].dstBuffer;
            if (currentSrc == NULL)
            {
                currentSrc = srcRow;
            }
            if (currentDst == NULL)
            {
                currentDst = dstRow;
            }

            // The first step reads its own buffer: copy the source row into it.
            if ((ix == 0) && (currentSrc != srcRow))
            {
                RwMemcpy(const_cast<void *>(currentSrc), srcRow, srcPitch);
            }

            pixelMoverChain[ix].mover(currentDst, currentSrc, width);
        }

#line 980
        rwASSERT(currentDst == dstRow);
        dstRow -= dstPitch;
        srcRow -= srcPitch;
    }
}

/**
  \brief Walks a converter chain: with a CachePredictor (WALK_PREDICTMEMORY) to find the cache
         banks the conversion needs, with a CacheAllocator (WALK_DOCONVERT) to convert.








  Each step converts currentSource into currentTarget, both views of src with the step's formats
  and bank memory. A run of consecutive pixel movers is done in one pass, row by row, through at
  most two temporary row buffers; an image mover converts the whole image at once. Steps that
  must not (or must) work in place first copy their source to temporary (or target) memory.
  \param src                        Source image.
  \param dst                        Destination image.
  \param cache                      Bank memory: a predictor or an allocator.
  \param walkType                   Predict the memory or convert.
  \param numConverterChainElements  Number of steps.
  \param converterChain             The steps (ConstructImageConverterChain).
  \return                           0.
*/
// 0x8349AFE8
static int WalkConverterChain(const Image &src, Image &dst, IConvertCache *cache, WalkType walkType, unsigned int numConverterChainElements, ConverterChainElement *converterChain)
{
    /// Order in which a pixel mover run converts the rows.
    enum PixelMoveDirection
    {
        PIXELMOVE_FORWARD = 0,          ///< Top down.
        PIXELMOVE_BACKWARD = 1,         ///< Bottom up: the target's rows are longer.
        PIXELMOVE_FORCEENUMSIZEINT = 2147483647
    };

    Image currentSource;
    Image currentTarget;

    rwASSERT(cache != NULL);
    rwASSERT(numConverterChainElements > 0);


    rwASSERT(ImagesAreCompatible(src, dst));
    const unsigned int width = src.GetWidth();
    const unsigned int height = src.GetHeight();
    rwASSERT(width == dst.GetWidth());
    rwASSERT(height == dst.GetHeight());

    // Keep the source bank referenced for the whole walk, so that no temporary memory is
    // allocated from it.
    cache->AllocateBank(CACHETYPE_SRC);

    for (unsigned int ix = 0; ix < numConverterChainElements; ++ix)
    {
        CacheType tempMemBank = CACHETYPE_INVALID;
        void *tempMem = NULL;
        unsigned int lastIx = ix;

#line 1053
        rwASSERT(converterChain[ix].dstCache != CACHETYPE_SRC);
        if (ix == 0)
        {
            rwASSERT(converterChain[ix].srcCache == CACHETYPE_SRC);
            currentSource = src;
        }
        else
        {
            // The previous step's target, in the format it had.
            currentSource.GetImageDescriptor().SetPitch(Image::DefaultPitch);
        }

        currentTarget = dst;
        if (ix + 1 >= numConverterChainElements)
        {
#line 1066
            rwASSERT(converterChain[ix].dstCache == CACHETYPE_DST);
        }
        else
        {
            currentTarget.GetImageDescriptor().SetFormat(converterChain[ix].dstFormat);
            currentTarget.GetImageDescriptor().SetPitch(Image::DefaultPitch);
        }

        CacheType sourceMemBank = converterChain[ix].srcCache;
        void *sourceMem = cache->AllocateBank(sourceMemBank);
        currentSource.SetPixelBuffer(sourceMem);

        CacheType targetMemBank = converterChain[ix].dstCache;
        void *targetMem = cache->AllocateBank(targetMemBank);
        currentTarget.SetPixelBuffer(targetMem);

        if ((sourceMem == targetMem) && !(converterChain[ix].flags & ConverterChainElement::ALLOW_INPLACE))
        {
            // Source and target share a bank but the step cannot work in place: move the source
            // to temporary memory.
            Image tempImage(currentSource);

            tempImage.SetPixelBuffer(cache->Allocate(tempImage.GetPixelBufferSize(), &tempMemBank));
            if (walkType == WALK_DOCONVERT)
            {
                CopyPixelData(rw::Resource(), tempImage, currentSource);
            }

#line 1101
            rwASSERT(sourceMemBank != CACHETYPE_INVALID);
            cache->FreeBank(sourceMemBank);
            sourceMem = cache->AllocateBank(tempMemBank);
            sourceMemBank = tempMemBank;
            currentSource.SetPixelBuffer(sourceMem);
            cache->FreeBank(tempMemBank);
            tempMemBank = CACHETYPE_INVALID;
            tempMem = NULL;
        }

        if ((sourceMem != targetMem) && (converterChain[ix].flags & ConverterChainElement::FORCE_INPLACE))
        {
            // The step works in place only: copy the source into the target memory.
            Image tempImage(currentSource);

            tempImage.SetPixelBuffer(targetMem);
            if (walkType == WALK_DOCONVERT)
            {
                CopyPixelData(rw::Resource(), tempImage, currentSource);
            }

            cache->GrowBank(targetMemBank, tempImage.GetPixelBufferSize());

            rwASSERT(sourceMemBank != CACHETYPE_INVALID);
            cache->FreeBank(sourceMemBank);
            sourceMem = cache->AllocateBank(targetMemBank);
            sourceMemBank = targetMemBank;
            currentSource.SetPixelBuffer(sourceMem);
        }

        const bool inPlace = (currentTarget.GetPixelBuffer() == currentSource.GetPixelBuffer());
        const MoverContainer::MoverType moverType = converterChain[ix].moverContainer->moverType;

        if (moverType == MoverContainer::MOVER_PIXEL)
        {
            PixelMoverChainElement pixelMoverChain[kMaxChainElements];

            // The run of pixel movers that starts here.
            unsigned int consecutivePixelMoversEndIndex = ix;
            while ((consecutivePixelMoversEndIndex < numConverterChainElements) &&
                   (converterChain[consecutivePixelMoversEndIndex].moverContainer->moverType == MoverContainer::MOVER_PIXEL))
            {
                ++consecutivePixelMoversEndIndex;
            }

#line 1167
            rwASSERT(consecutivePixelMoversEndIndex > 0);

            // A run that ends the chain writes straight into the destination bank.
            if ((consecutivePixelMoversEndIndex == numConverterChainElements) && (ix + 1 != numConverterChainElements))
            {
                cache->FreeBank(targetMemBank);
                targetMemBank = CACHETYPE_DST;
                targetMem = cache->AllocateBank(targetMemBank);
                currentTarget.SetPixelBuffer(targetMem);
            }

#line 1181
            rwASSERT((walkType == WALK_PREDICTMEMORY) || (currentSource.GetFormat() == converterChain[ix].srcFormat));
            currentSource.GetImageDescriptor().SetFormat(converterChain[ix].srcFormat);
            currentTarget.GetImageDescriptor().SetFormat(converterChain[consecutivePixelMoversEndIndex - 1].dstFormat);
            const unsigned int sourcePitch = currentSource.GetPitch(0);
            unsigned int targetPitch = currentTarget.GetPitch(0);

            // The run's target is the source image in the run's last format, with the target's
            // palette when it holds the source's entries.
            void *const targetPalette = currentTarget.GetPalette();
            const unsigned int targetNumPaletteEntries = currentTarget.GetNumPaletteEntries();
            currentTarget = currentSource;
            currentTarget.SetPixelBuffer(targetMem);
            currentTarget.GetImageDescriptor().SetFormat(converterChain[consecutivePixelMoversEndIndex - 1].dstFormat);
            currentTarget.GetImageDescriptor().SetPitch(targetPitch);
            if (currentSource.GetNumPaletteEntries() <= targetNumPaletteEntries)
            {
                currentTarget.SetPalette(targetPalette);
                currentTarget.GetImageDescriptor().SetNumPaletteEntries(targetNumPaletteEntries);
            }

            // Converting in place into longer rows must start with the last row.
            const PixelMoveDirection pixelMoveDirection = (sourcePitch < targetPitch) ? PIXELMOVE_BACKWARD : PIXELMOVE_FORWARD;

            // The temporary row buffers hold the rows of every intermediate format.
            unsigned int tempPitch = targetPitch;
            if (pixelMoveDirection != PIXELMOVE_FORWARD)
            {
#line 1220
                rwASSERT(pixelMoveDirection == PIXELMOVE_BACKWARD);
                tempPitch = sourcePitch;
            }

            for (unsigned int i = ix; i < consecutivePixelMoversEndIndex - 1; ++i)
            {
                const unsigned int pitch = ImageFormatInfo::GetPitch(converterChain[i].dstFormat, width, 0);
                if (tempPitch <= pitch)
                {
                    tempPitch = pitch;
                }
            }

            const unsigned int numPixelMovers = consecutivePixelMoversEndIndex - ix;
#line 1233
            rwASSERT((consecutivePixelMoversEndIndex - ix) > 0);

            // One buffer per intermediate result, alternating: two at most.
            unsigned int numTempBuffers = numPixelMovers - 1;
            if (inPlace)
            {
                ++numTempBuffers;
            }
            if (numTempBuffers > 2)
            {
                numTempBuffers = 2;
            }

            const unsigned int tempMemSize = numTempBuffers * tempPitch;

#line 1246
            rwASSERT(tempMemBank == CACHETYPE_INVALID);
            tempMem = cache->Allocate(tempMemSize, &tempMemBank);

            if (walkType == WALK_DOCONVERT)
            {
                void *secondTempBuffer;
                if (numTempBuffers > 1)
                {
                    secondTempBuffer = MemAddByteOffset(tempMem, tempPitch);
                }
                else
                {
                    secondTempBuffer = tempMem;
                }

                for (unsigned int i = ix; i < consecutivePixelMoversEndIndex; ++i)
                {
                    PixelMoverChainElement &pixelMover = pixelMoverChain[i - ix];

                    pixelMover.mover = converterChain[i].moverContainer->pixelMover.mover;
                    if ((i - ix) & 1)
                    {
                        pixelMover.srcBuffer = tempMem;
                        pixelMover.dstBuffer = secondTempBuffer;
                    }
                    else
                    {
                        pixelMover.srcBuffer = secondTempBuffer;
                        pixelMover.dstBuffer = tempMem;
                    }

                    // The first mover reads the source row (unless in place backward, where the
                    // row is copied to its buffer first), the last writes the target row.
                    if ((i == ix) && (!inPlace || (pixelMoveDirection != PIXELMOVE_BACKWARD)))
                    {
                        pixelMover.srcBuffer = NULL;
                    }
                    if ((i == consecutivePixelMoversEndIndex - 1) && (!inPlace || (pixelMoveDirection != PIXELMOVE_FORWARD)))
                    {
                        pixelMover.dstBuffer = NULL;
                    }
                }

                const int step = (pixelMoveDirection == PIXELMOVE_FORWARD) ? 1 : -1;
                const int numMipmapLevels = currentSource.GetNumMipmapLevels();

                for (int mipmapLevel = (pixelMoveDirection == PIXELMOVE_FORWARD) ? 0 : numMipmapLevels - 1;
                     (mipmapLevel >= 0) && (mipmapLevel < numMipmapLevels);
                     mipmapLevel += step)
                {
                    unsigned int mipmapWidth = width >> mipmapLevel;
                    unsigned int mipmapHeight = height >> mipmapLevel;
                    if (mipmapWidth == 0)
                    {
                        mipmapWidth = 1;
                    }
                    if (mipmapHeight == 0)
                    {
                        mipmapHeight = 1;
                    }

                    Image::Locked sourceLock;
                    Image::Locked targetLock;
                    currentSource.Lock(Image::LOCK_READ, sourceLock, mipmapLevel, Image::CUBEFACES_FIRST);
                    currentTarget.Lock(Image::LOCK_WRITE, targetLock, mipmapLevel, Image::CUBEFACES_FIRST);

                    const int numSlices = sourceLock.volumeDepth;
                    for (int slice = (pixelMoveDirection == PIXELMOVE_FORWARD) ? 0 : numSlices - 1;
                         (slice >= 0) && (slice < numSlices);
                         slice += step)
                    {
                        const void *sourceSlice = static_cast<uint8_t *>(sourceLock.pixels) + slice * sourceLock.sliceOffset;
                        void *targetSlice = static_cast<uint8_t *>(targetLock.pixels) + slice * targetLock.sliceOffset;

                        if (pixelMoveDirection == PIXELMOVE_FORWARD)
                        {
                            ConvertForwardWithCache(pixelMoverChain, numPixelMovers, sourceSlice, sourceLock.pitch, targetSlice, targetLock.pitch, mipmapWidth, mipmapHeight);
                        }
                        else
                        {
#line 1335
                            rwASSERT(pixelMoveDirection == PIXELMOVE_BACKWARD);
                            ConvertBackwardWithCache(pixelMoverChain, numPixelMovers, sourceSlice, sourceLock.pitch, targetSlice, targetLock.pitch, mipmapWidth, mipmapHeight);
                        }
                    }

                    currentSource.Unlock(sourceLock);
                    currentTarget.Unlock(targetLock);
                }

                if (ImageFormatInfo::IsIndexed(currentSource.GetFormat()) && ImageFormatInfo::IsIndexed(currentTarget.GetFormat()))
                {
                    CopyPaletteData(currentTarget, currentSource);
                }
            }

            lastIx = consecutivePixelMoversEndIndex - 1;
        }
        else if (moverType == MoverContainer::MOVER_IMAGE)
        {
            int (*mover)(const rw::Resource &, Image &, const Image &) = converterChain[ix].moverContainer->imageMover.mover;
#line 1368
            rwASSERT(mover != NULL);

            if (converterChain[ix].moverContainer->imageMover.getResourceDescriptor != NULL)
            {
                // The descriptor is asked for but not used: the temporary memory taken below is
                // empty (as in the binary).
                const rw::ResourceDescriptor moverResourceDescriptor = converterChain[ix].moverContainer->imageMover.getResourceDescriptor(currentTarget, currentSource);
            }

            tempMem = cache->Allocate(0, &tempMemBank);
            if (walkType == WALK_DOCONVERT)
            {
                const int result = mover(rw::Resource(tempMem), currentTarget, currentSource);

                rwASSERT(RW_SUCCEEDED(result));
            }

        }
        else
        {
#line 1387
            rwASSERTM(0, ("Unknown mover type specified: %d.", moverType));
        }

        cache->GrowBank(converterChain[ix].srcCache, currentSource.GetPixelBufferSize());
        cache->GrowBank(converterChain[lastIx].dstCache, currentTarget.GetPixelBufferSize());

        // The target is the next step's source.
        currentSource = currentTarget;

        if (sourceMem != NULL)
        {



            rwASSERT(sourceMemBank != CACHETYPE_INVALID);
            cache->FreeBank(sourceMemBank);
        }

        if (targetMem != NULL)
        {
            rwASSERT(targetMemBank != CACHETYPE_INVALID);
            cache->FreeBank(targetMemBank);
        }

        if (tempMem != NULL)
        {
            rwASSERT(tempMemBank != CACHETYPE_INVALID);
            cache->FreeBank(tempMemBank);
        }

        ix = lastIx;
    }

    return 0;
}










/**
  \brief Copies the palette of in to out: shares it when either has none, otherwise copies the
         entries both hold (both palettes must be in the intermediate palette format).
  \param out  Destination image.
  \param in   Source image.
  \return     0.
*/
// 0x8345C478
static int CopyPaletteData(Image &out, const Image &in)
{
    if (in.GetPalette() == NULL)
    {
        out.SetPalette(in.GetPalette());
    }
    else if (out.GetPalette() == NULL)
    {
        out.SetPalette(in.GetPalette());
    }
    else if ((in.GetPaletteFormat() != Image::FORMAT_NA) && (in.GetPalette() != out.GetPalette()))
    {
        rwASSERT(in.GetPaletteFormat() == Convert::IntermediatePaletteFormat);
        rwASSERT(out.GetPaletteFormat() == Convert::IntermediatePaletteFormat);

        const unsigned int numPaletteEntries = (in.GetNumPaletteEntries() < out.GetNumPaletteEntries()) ? in.GetNumPaletteEntries() : out.GetNumPaletteEntries();
        const unsigned int numPalettes = (in.GetNumPalettes() < out.GetNumPalettes()) ? in.GetNumPalettes() : out.GetNumPalettes();

        RwMemcpy(out.GetPalette(), in.GetPalette(), sizeof(uint32_t) * numPaletteEntries * numPalettes);
    }

    return 0;
}







/**
  \brief Image mover that copies the pixels (and palette) of in to out, which have the same format
         and size: in one block when the pitches match, else row by row. Rows that grow are copied
         from the last mipmap level, slice and row back (memmove), so in can be out.
  \param out  Destination image.
  \param in   Source image.
  \return     0.
*/
// 0x83486AC0
static int CopyPixelData(const rw::Resource &, Image &out, const Image &in)
{
    rwASSERT(in.GetHeight() == out.GetHeight());
    rwASSERT(in.GetFormat() == out.GetFormat());
    rwASSERT(in.GetNumMipmapLevels() == out.GetNumMipmapLevels());
    rwASSERT(in.GetNumVolumeSlices() == out.GetNumVolumeSlices());

    ImageFormatInfo::BlockDesc blockDesc;
    ImageFormatInfo::GetBlockDescription(&blockDesc, in.GetFormat());

    if (in.GetPitch(0) == out.GetPitch(0))
    {
        if (in.GetPixelBuffer() != out.GetPixelBuffer())
        {


            RwMemcpy(out.GetPixelBuffer(), in.GetPixelBuffer(), in.GetPixelBufferSize());
        }
    }
    else
    {
        const bool copyForward = (out.GetPitch(0) <= in.GetPitch(0));
        const int numMipmaps = in.GetNumMipmapLevels();
        const int step = copyForward ? 1 : -1;

        for (int mipmapLevel = copyForward ? 0 : numMipmaps - 1; (mipmapLevel >= 0) && (mipmapLevel < numMipmaps); mipmapLevel += step)
        {
            // Rows of blocks in this level.
            unsigned int numRows = (in.GetHeight(0) / blockDesc.numVerticalPixels) >> mipmapLevel;
            if (numRows == 0)
            {
                numRows = 1;
            }

            Image::Locked srcLock;
            Image::Locked dstLock;
            in.Lock(Image::LOCK_READ, srcLock, mipmapLevel, Image::CUBEFACES_FIRST);
            out.Lock(Image::LOCK_WRITE, dstLock, mipmapLevel, Image::CUBEFACES_FIRST);

            const int numSlices = srcLock.volumeDepth;
            for (int slice = copyForward ? 0 : numSlices - 1; (slice >= 0) && (slice < numSlices); slice += step)
            {
                const uint8_t *srcBuffer = static_cast<uint8_t *>(srcLock.pixels) + slice * srcLock.sliceOffset;
                uint8_t *dstBuffer = static_cast<uint8_t *>(dstLock.pixels) + slice * dstLock.sliceOffset;

                if (copyForward)
                {
                    for (unsigned int row = 0; row < numRows; ++row)
                    {
#line 1531
                        RwMemcpy(dstBuffer, srcBuffer, dstLock.pitch);
                        srcBuffer += srcLock.pitch;
                        dstBuffer = MemAddByteOffset(dstBuffer, dstLock.pitch);
                    }
                }
                else
                {
                    // (The rows are walked back from the slice's first row, as in the binary.)
                    unsigned int row = numRows - 1;
                    do
                    {
                        memmove(dstBuffer, srcBuffer, srcLock.pitch);
                        srcBuffer -= srcLock.pitch;
                        dstBuffer -= dstLock.pitch;
                        if (row == 0)
                        {
                            break;
                        }

                        --row;
                    }
                    while (row < numRows);
                }
            }

            in.Unlock(srcLock);
            out.Unlock(dstLock);
        }
    }

    return CopyPaletteData(out, in);
}





































/**
  \brief Builds the converter chain from src to dst: one step per mover of FindMoverChain (a copy
         step when the formats match), with the flags of each step and the cache banks it reads
         and writes. The banks are given from the last step back: the last writes the destination,
         the first reads the source, and the steps between alternate between the two temporary
         banks unless a step can stay in its bank.
  \param outNumConvertersInChain  Receives the number of steps.
  \param converterChain           Receives the steps.
  \param src                      Source image.
  \param dst                      Destination image.
  \return                         0, or the error of FindMoverChain.
*/
// 0x8346E700
static int ConstructImageConverterChain(unsigned int *outNumConvertersInChain, ConverterChainElement *converterChain, const Image &src, const Image &dst)
{
    rwASSERT(outNumConvertersInChain != NULL);
    rwASSERT(converterChain != NULL);
    rwASSERT(ImagesAreCompatible(src, dst));

    const Image::Format srcFormat = src.GetFormat();
    const Image::Format dstFormat = dst.GetFormat();
    unsigned int numMoversInChain;
    const MoverContainer *moverChain[kMaxMoversInChain];
    Image::Format dstFormatChain[kMaxMoversInChain];

    const int result = FindMoverChain(&numMoversInChain, moverChain, dstFormatChain, srcFormat, dstFormat, src.GetNumPaletteEntries() > dst.GetNumPaletteEntries());
    if (result < 0)
    {
        return result;
    }

    unsigned int numConvertersInChain;
    if (numMoversInChain == 0)
    {
#line 1646
        rwASSERT(srcFormat == dstFormat);

        // Same format: copy the pixels.
        converterChain[0].moverContainer = &CopyPixelDataMover;
        converterChain[0].srcFormat = srcFormat;
        converterChain[0].dstFormat = dstFormat;
        converterChain[0].flags = ConverterChainElement::FLAGS_NONE;
        converterChain[0].srcCache = CACHETYPE_SRC;
        converterChain[0].dstCache = CACHETYPE_DST;
        numConvertersInChain = 1;
    }
    else
    {
        const unsigned int dstPitch = dst.GetPitch(0);
        Image::Format currentFormat = srcFormat;
        CacheType cache = CACHETYPE_DST;

        for (unsigned int i = 0; i < numMoversInChain; ++i)
        {
            ConverterChainElement &element = converterChain[i];

            element.flags = ConverterChainElement::FLAGS_NONE;
            element.srcFormat = currentFormat;
            currentFormat = dstFormatChain[i];
            element.dstFormat = currentFormat;
            element.moverContainer = moverChain[i];

            const MoverContainer::MoverType nextMoverType = (numMoversInChain - i - 1 == 0) ? MoverContainer::MOVER_INVALID : moverChain[i + 1]->moverType;

            switch (element.moverContainer->moverType)
            {
            case MoverContainer::MOVER_PIXEL:
                // A pixel mover works on rows in place; the last of a run leaves a whole image.
                element.flags = ConverterChainElement::ALLOW_INPLACE;
                if (nextMoverType != MoverContainer::MOVER_PIXEL)
                {
                    element.flags = ConverterChainElement::ALLOW_INPLACE | ConverterChainElement::IS_SNAPSHOT;
                }
                break;

            case MoverContainer::MOVER_IMAGE:
                if (element.moverContainer->imageMover.inPlace)
                {
                    element.flags = ConverterChainElement::ALLOW_INPLACE | ConverterChainElement::FORCE_INPLACE;
                }
                if (element.moverContainer->imageMover.getResourceDescriptor != NULL)
                {
                    element.flags |= ConverterChainElement::REQ_TEMP_MEM;
                }
                element.flags |= ConverterChainElement::IS_SNAPSHOT;
                break;

            default:
#line 1738
                rwASSERTM(0, ("Unknown mover type specified: %d.", element.moverContainer->moverType));
                break;
            }
        }

        for (unsigned int i = 0; i < numMoversInChain; ++i)
        {
            const unsigned int index = numMoversInChain - i - 1;
            ConverterChainElement &element = converterChain[index];

            element.dstCache = cache;
            if (index == 0)
            {
                cache = CACHETYPE_SRC;
            }
            else
            {
                // A step that is no snapshot, or works in place in a bank that holds its rows,
                // reads from the bank it writes; the others from the other temporary bank.
                bool sameBank = false;
                if (!(element.flags & ConverterChainElement::IS_SNAPSHOT))
                {
                    sameBank = true;
                }
                else if (element.flags & ConverterChainElement::ALLOW_INPLACE)
                {
                    if (cache != CACHETYPE_DST)
                    {
                        sameBank = true;
                    }
                    else
                    {
                        const unsigned int elementDstPitch = ImageFormatInfo::GetPitch(element.dstFormat, dst.GetWidth(0), 0);
                        const unsigned int elementSrcPitch = ImageFormatInfo::GetPitch(element.srcFormat, src.GetWidth(0), 0);
                        const unsigned int maxPitch = (elementDstPitch > elementSrcPitch) ? elementDstPitch : elementSrcPitch;
                        if (dstPitch >= maxPitch)
                        {
                            sameBank = true;
                        }
                    }
                }

                if (!sameBank)
                {
                    cache = (cache == CACHETYPE_BANK0) ? CACHETYPE_BANK1 : CACHETYPE_BANK0;
                }
            }

            element.srcCache = cache;
        }

        numConvertersInChain = numMoversInChain;
    }

    *outNumConvertersInChain = numConvertersInChain;
    return 0;
}

/**
  \brief Describes the palette of an image as an image of its own: one row per palette, one
         pixel per entry, in the palette format, over the palette memory.
  \param outPaletteImage  Receives the palette image.
  \param srcImage         The image whose palette it is.
*/
// 0x8345C608
static void MakeImageForPalette(Image &outPaletteImage, const Image &srcImage)
{
    Image::Descriptor &descriptor = outPaletteImage.GetImageDescriptor();

    descriptor.SetType(Image::NORMAL);
    descriptor.SetEndianness(srcImage.GetEndianness());
    descriptor.SetAlignment(Image::DefaultAlignment);
    descriptor.SetPitch(Image::DefaultPitch);
    descriptor.SetWidth(srcImage.GetNumPaletteEntries());
    descriptor.SetHeight(srcImage.GetNumPalettes());
    descriptor.SetNumVolumeSlices(1);
    descriptor.SetNumMipmapLevels(1);
    descriptor.SetFormat(srcImage.GetPaletteFormat());
    descriptor.SetPaletteFormat(Image::FORMAT_NA);
    outPaletteImage.SetPixelBuffer(srcImage.GetPalette());
    outPaletteImage.SetPalette(NULL);
}

/**
  \brief Tells whether an image's pixels must be swapped to have a byte order.
  \param image       The image.
  \param endianness  The byte order wanted.
  \return            true when the image is not in that order.
*/
// 0x8345C698
bool Convert::EndianSwapRequired(const Image &image, Image::Endianness endianness)
{
    return !image.GetImageDescriptor().QueryEndiannessIs(endianness);
}

#line 1896
/**
  \brief Swaps the pixels and palette of an image to a byte order, by the swap mode of each format
         (16 or 32 bit units), and flips the image's byte order flag.
  \param image       The image.
  \param endianness  The byte order wanted.
  \return            0, or the error of Image::Lock.
*/
// 0x83486FD8
int Convert::EndianSwapPixelBuffer(Image &image, Image::Endianness endianness)
{
    if (EndianSwapRequired(image, endianness))
    {
        const Image::Format format = image.GetFormat();
        const Image::EndianSwapMode swapMode = ImageFormatInfo::GetEndianSwapMode(format);
        ImageFormatInfo::BlockDesc blockDesc;
        ImageFormatInfo::GetBlockDescription(&blockDesc, format);

        for (unsigned int mipmapLevel = 0; mipmapLevel < image.GetNumMipmapLevels(); ++mipmapLevel)
        {
            Image::Locked lock;
            const int result = image.Lock(Image::LOCK_READWRITE, lock, mipmapLevel, Image::CUBEFACES_FIRST);
            if (result < 0)
            {
                return result;
            }

            unsigned int numRows = (image.GetHeight(0) / blockDesc.numVerticalPixels) >> mipmapLevel;
            numRows = (numRows > 1) ? numRows : 1;

            for (unsigned int slice = 0; slice < lock.volumeDepth; ++slice)
            {
                uint8_t *row = static_cast<uint8_t *>(lock.pixels) + slice * lock.sliceOffset;

                if (row != NULL)
                {
                    switch (swapMode)
                    {
                    case Image::ENDIANSWAP_NONE:
                        break;

                    case Image::ENDIANSWAP_16:
                        for (unsigned int y = 0; y < numRows; ++y)
                        {
                            uint16_t *values = reinterpret_cast<uint16_t *>(row);
                            for (unsigned int i = 0; i < lock.pitch / sizeof(uint16_t); ++i)
                            {
                                rw::ForcedEndianSwap16(values[i]);
                            }

                            row += lock.pitch;
                        }
                        break;

                    case Image::ENDIANSWAP_32:
                        for (unsigned int y = 0; y < numRows; ++y)
                        {
                            uint32_t *values = reinterpret_cast<uint32_t *>(row);
                            for (unsigned int i = 0; i < lock.pitch / sizeof(uint32_t); ++i)
                            {
                                rw::ForcedEndianSwap32(values[i]);
                            }

                            row += lock.pitch;
                        }
                        break;

                    default:
                        rwASSERTM(0, ("Unknown endian swap mode: %d.", swapMode));
                        break;
                    }
                }
            }

            image.Unlock(lock);
        }

        Image::Locked lock;
        const int result = image.Lock(Image::LOCK_READWRITE, lock, 0);
        if (result < 0)
        {
            return result;
        }

        const Image::EndianSwapMode paletteSwapMode = ImageFormatInfo::GetEndianSwapMode(image.GetPaletteFormat());
        if (lock.palette != NULL)
        {
            switch (paletteSwapMode)
            {
            case Image::ENDIANSWAP_NONE:
                break;

            case Image::ENDIANSWAP_16:
            {
                uint16_t *values = static_cast<uint16_t *>(lock.palette);
                for (unsigned int i = 0; i < image.GetPaletteSize() / sizeof(uint16_t); ++i)
                {
                    rw::ForcedEndianSwap16(values[i]);
                }
                break;
            }

            case Image::ENDIANSWAP_32:
            {
                uint32_t *values = static_cast<uint32_t *>(lock.palette);
                for (unsigned int i = 0; i < image.GetPaletteSize() / sizeof(uint32_t); ++i)
                {
                    rw::ForcedEndianSwap32(values[i]);
                }
                break;
            }

            default:
#line 1995
                rwASSERTM(0, ("Unknown endian swap mode: %d.", paletteSwapMode));
                break;
            }
        }

        image.Unlock(lock);

        // The data is now in the other order.
        image.GetImageDescriptor().SetEndianness(Image::ENDIAN_FORCE);
    }

    return 0;
}

/**
  \brief Tells whether a single pixel mover converts between two formats.
  \param srcFormat  Source format.
  \param dstFormat  Destination format.
  \return           true when the converter factory has one.
*/
// 0x8346EAF0
bool Convert::PixelMoverExists(Image::Format srcFormat, Image::Format dstFormat)
{
    IConverterFactory *converterFactory = Manager::GetConverterFactory();

    return converterFactory->GetMoverFunction(srcFormat, dstFormat) != NULL;
}

/**
  \brief Gives the pixel mover function between two formats.
  \param srcFormat  Source format.
  \param dstFormat  Destination format.
  \return           The function, or NULL when there is no mover.
*/
// 0x8346EB50
int (*Convert::FindPixelMover(Image::Format srcFormat, Image::Format dstFormat))(void *, const void *, unsigned int)
{
    IConverterFactory *converterFactory = Manager::GetConverterFactory();
    const MoverContainer *moverContainer = converterFactory->GetMoverFunction(srcFormat, dstFormat);

    if (moverContainer != NULL)
    {
        return moverContainer->pixelMover.mover;
    }

    return NULL;
}

/**
  \brief Tells whether an image can be converted from one format to another.
  \param srcFormat  Source format.
  \param dstFormat  Destination format.
  \return           true when the formats match or a mover chain connects them.
*/
// 0x8346EBB8
bool Convert::ConverterChainExists(Image::Format srcFormat, Image::Format dstFormat)
{
    if (srcFormat == dstFormat)
    {
        return true;
    }

    unsigned int numMoversInChain;
    const MoverContainer *moverChain[kMaxMoversInChain];
    Image::Format dstFormatChain[kMaxMoversInChain];

    return RW_SUCCEEDED(FindMoverChain(&numMoversInChain, moverChain, dstFormatChain, srcFormat, dstFormat, false));
}

/**
  \brief Chooses the supported format to convert an image format to: the format itself, its
         swapped (or channel-swapped float) twin, its data type's intermediate format, A8R8G8B8,
         else the convertible format of the source depth or more (else the deepest), with alpha
         when the source has alpha.
  \param outFormat         Receives the format.
  \param srcFormat         The image's format.
  \param supportedFormats  The formats the target supports.
  \return                  0, or -1 when no format is found.
*/
// 0x8346EC20
int Convert::AutoChooseFormat(Image::Format *outFormat, Image::Format srcFormat, const ISupportedFormats &supportedFormats)
{
    if (outFormat == NULL)
    {
        return -1;
    }

    if (supportedFormats.IsSupported(srcFormat))
    {
        *outFormat = srcFormat;
        return 0;
    }

    Image::Format testFormat;
    switch (srcFormat)
    {
    case Image::FORMAT_A32B32G32R32F:
        testFormat = Image::FORMAT_A32R32G32B32F;
        break;

    case Image::FORMAT_A32R32G32B32F:
        testFormat = Image::FORMAT_A32B32G32R32F;
        break;

    case Image::FORMAT_DXT1:
        testFormat = Image::FORMAT_DXT1_SWAPPED;
        break;

    case Image::FORMAT_DXT2:
        testFormat = Image::FORMAT_DXT2_SWAPPED;
        break;

    case Image::FORMAT_DXT3:
        testFormat = Image::FORMAT_DXT3_SWAPPED;
        break;

    case Image::FORMAT_DXT4:
        testFormat = Image::FORMAT_DXT4_SWAPPED;
        break;

    case Image::FORMAT_DXT5:
        testFormat = Image::FORMAT_DXT5_SWAPPED;
        break;

    default:
        testFormat = Image::FORMAT_NA;
        break;
    }

    if (supportedFormats.IsSupported(testFormat))
    {
        *outFormat = testFormat;
        return 0;
    }

    testFormat = FindRelatedIntermediateFormat(srcFormat);
    if (supportedFormats.IsSupported(testFormat))
    {
        *outFormat = testFormat;
        return 0;
    }

    testFormat = Convert::IntermediatePaletteFormat;
    if (supportedFormats.IsSupported(testFormat))
    {
        *outFormat = testFormat;
        return 0;
    }

    testFormat = Convert::DefaultImageFormat;
    if (supportedFormats.IsSupported(testFormat))
    {
        *outFormat = testFormat;
        return 0;
    }

    // The best convertible format with and without alpha: the first of the source depth or more,
    // else the deepest.
    Image::Format bestWithAlpha = Image::FORMAT_NA;
    Image::Format bestWithoutAlpha = Image::FORMAT_NA;
    const bool srcHasAlpha = ImageFormatInfo::SupportsAlpha(srcFormat);
    const unsigned int srcDepth = ImageFormatInfo::GetDepth(srcFormat);

    for (int index = 0; index < supportedFormats.GetNumImageTypes(); ++index)
    {
        const Image::Format format = supportedFormats.GetImageType(index);
        const unsigned int depth = ImageFormatInfo::GetDepth(format);
        if (Convert::ConverterChainExists(srcFormat, format))
        {
            Image::Format *best = ImageFormatInfo::SupportsAlpha(format) ? &bestWithAlpha : &bestWithoutAlpha;
            if ((*best == Image::FORMAT_NA) ||
                ((ImageFormatInfo::GetDepth(*best) < srcDepth) && ((depth > ImageFormatInfo::GetDepth(*best)) || (depth >= srcDepth))))
            {
                *best = format;
            }
        }
    }

    if (srcHasAlpha && (bestWithAlpha != Image::FORMAT_NA))
    {
        *outFormat = bestWithAlpha;
        return 0;
    }

    if (bestWithoutAlpha != Image::FORMAT_NA)
    {
        *outFormat = bestWithoutAlpha;
        return 0;
    }

    return -1;
}

#line 2308
/**
  \brief Gives the memory Initialize needs to convert src into dst: the Convert object, the
         converter chain, the two temporary banks the chain needs (found by walking it with a
         CachePredictor) and, for images with palettes in other formats, the palette converters
         and the intermediate palette.
  \param dst  Destination image.
  \param src  Source image.
  \return     The descriptor (empty when the images are not compatible or not convertible).
*/
// 0x8349C258
rw::ResourceDescriptor Convert::GetResourceDescriptor(Image &dst, const Image &src)
{
    ConverterChainElement converterChain[kMaxChainElements];
    CachePredictor predictor;
    rw::ResourceDescriptor srcPalConvertDesc;
    rw::ResourceDescriptor dstPalConvertDesc;

    if (!ImagesAreCompatible(src, dst))
    {
        rwMESSAGE(("Convert::GetResourceDescriptor failed because images are not compatible."));
        return rw::ResourceDescriptor();
    }

    unsigned int intermediatePaletteSize = 0;
    const bool convertSrcPalette = (src.GetPaletteFormat() != Image::FORMAT_NA) && (src.GetPaletteFormat() != Convert::IntermediatePaletteFormat);
    const bool convertDstPalette = (dst.GetPaletteFormat() != Image::FORMAT_NA) && (dst.GetPaletteFormat() != Convert::IntermediatePaletteFormat);
    const bool needIntermediatePalette = (convertSrcPalette && (dst.GetPaletteFormat() != Convert::IntermediatePaletteFormat)) ||
                                         (convertDstPalette && (src.GetPaletteFormat() != Convert::IntermediatePaletteFormat));

    if (convertSrcPalette || convertDstPalette)
    {
        Image srcPalImage;
        Image dstPalImage;
        rw::ResourceDescriptor convDescriptor;

        if (convertSrcPalette)
        {
            // Source palette to the intermediate palette format.
            MakeImageForPalette(srcPalImage, src);
            dstPalImage = srcPalImage;
            dstPalImage.GetImageDescriptor().SetFormat(Convert::IntermediatePaletteFormat);
            convDescriptor = GetResourceDescriptor(dstPalImage, srcPalImage);
            srcPalConvertDesc = convDescriptor;
        }

        if (convertDstPalette)
        {
            // Intermediate palette format to the destination palette.
            MakeImageForPalette(dstPalImage, dst);
            srcPalImage = dstPalImage;
            srcPalImage.GetImageDescriptor().SetFormat(Convert::IntermediatePaletteFormat);
            convDescriptor = GetResourceDescriptor(dstPalImage, srcPalImage);
            dstPalConvertDesc = convDescriptor;
        }

        if (needIntermediatePalette)
        {
            const unsigned int numPaletteEntries = (src.GetNumPaletteEntries() > dst.GetNumPaletteEntries()) ? src.GetNumPaletteEntries() : dst.GetNumPaletteEntries();
            dstPalImage.GetImageDescriptor().SetFormat(Convert::IntermediatePaletteFormat);
            dstPalImage.GetImageDescriptor().SetNumPaletteEntries(numPaletteEntries);
            intermediatePaletteSize = dstPalImage.GetPixelBufferSize();
        }
    }

    unsigned int numConverterChainElements;
    if (ConstructImageConverterChain(&numConverterChainElements, converterChain, src, dst) < 0)
    {
        return rw::ResourceDescriptor();
    }

    predictor.SetCache(CACHETYPE_SRC, FastGetPixelBufferSize(src), src.GetPixelBuffer());
    predictor.SetCache(CACHETYPE_DST, FastGetPixelBufferSize(dst), dst.GetPixelBuffer());
    if (WalkConverterChain(src, dst, &predictor, WALK_PREDICTMEMORY, numConverterChainElements, converterChain) < 0)
    {
        return rw::ResourceDescriptor();
    }

    unsigned int size = sizeof(Convert) +
                        rw::SizeAlign(numConverterChainElements * sizeof(ConverterChainElement), 4) +
                        rw::SizeAlign(predictor.GetCacheSize(CACHETYPE_BANK0), 4) +
                        rw::SizeAlign(predictor.GetCacheSize(CACHETYPE_BANK1), 4);
    if (convertSrcPalette || convertDstPalette)
    {
        size += rw::SizeAlign(intermediatePaletteSize, 4);
        size += rw::SizeAlign(srcPalConvertDesc.GetMemoryResourceDescriptor().GetSize(), srcPalConvertDesc.GetMemoryResourceDescriptor().GetAlignment());
        size += rw::SizeAlign(dstPalConvertDesc.GetMemoryResourceDescriptor().GetSize(), dstPalConvertDesc.GetMemoryResourceDescriptor().GetAlignment());
    }

    return rw::ResourceDescriptor(size, 4);
}

/**
  \brief Gives the memory Initialize needs to convert an image in place to another format.
  \param image      The image.
  \param dstFormat  The format to convert it to.
  \return           The descriptor.
*/
// 0x8349C7C0
rw::ResourceDescriptor Convert::GetResourceDescriptor(Image &image, Image::Format dstFormat)
{
    Image dstImage(image);

    dstImage.GetImageDescriptor().SetFormat(dstFormat);
    dstImage.GetImageDescriptor().SetPitch(Image::DefaultPitch);
    return GetResourceDescriptor(dstImage, image);
}

#line 2457
/**
  \brief Prepares the conversion of src into dst in the memory of resource (GetResourceDescriptor):
         the Convert object, the palette converters with the intermediate palette, the converter
         chain and the two temporary banks.
  \param resource  Memory for the conversion.
  \param dst       Destination image.
  \param src       Source image.
  \return          The conversion (Apply converts), or NULL when the images are not convertible.
*/
// 0x8349C890
Convert *Convert::Initialize(rw::Resource &resource, Image &dst, const Image &src)
{
    CachePredictor predictor;
    Image intermediatePalette;
    void *intermediatePaletteBuffer = NULL;

    rwASSERT(src.IsValid());
    rwASSERT(dst.IsValid());

    if (!ImagesAreCompatible(src, dst))
    {
        return NULL;
    }

    Convert *convert = static_cast<Convert *>(resource.GetMemoryResource());

    memset(convert, 0, sizeof(Convert));
    convert->mSourceImage = src;
    convert->mDestImage = dst;
    convert->mSrcPalConverter = NULL;
    convert->mDstPalConverter = NULL;

    // The memory after the Convert object, used in order.
    uint8_t *memory = reinterpret_cast<uint8_t *>(convert + 1);

    const bool convertSrcPalette = (src.GetPaletteFormat() != Image::FORMAT_NA) && (src.GetPaletteFormat() != Convert::IntermediatePaletteFormat);
    const bool convertDstPalette = (dst.GetPaletteFormat() != Image::FORMAT_NA) && (dst.GetPaletteFormat() != Convert::IntermediatePaletteFormat);
    const bool needIntermediatePalette = (convertSrcPalette && (dst.GetPaletteFormat() != Convert::IntermediatePaletteFormat)) ||
                                         (convertDstPalette && (src.GetPaletteFormat() != Convert::IntermediatePaletteFormat));

    if (needIntermediatePalette)
    {
        // A palette in the intermediate format between the two palette converters.
        const unsigned int width = (src.GetNumPaletteEntries() > dst.GetNumPaletteEntries()) ? src.GetNumPaletteEntries() : dst.GetNumPaletteEntries();
        const unsigned int height = (src.GetNumPalettes() > dst.GetNumPalettes()) ? src.GetNumPalettes() : dst.GetNumPalettes();

        intermediatePalette.GetImageDescriptor().SetWidth(width);
        intermediatePalette.GetImageDescriptor().SetHeight(height);
        intermediatePalette.GetImageDescriptor().SetFormat(Convert::IntermediatePaletteFormat);
        intermediatePalette.SetPixelBuffer(memory);
        memory += rw::SizeAlign(intermediatePalette.GetPixelBufferSize(), 4);
        intermediatePaletteBuffer = intermediatePalette.GetPixelBuffer();
    }

    if (convertSrcPalette)
    {
        // Source palette to the intermediate format, into dst's palette or the intermediate
        // palette; the source image then uses that palette.
        Image srcPalImage;
        Image dstPalImage;

        MakeImageForPalette(srcPalImage, src);
        dstPalImage = srcPalImage;
        dstPalImage.GetImageDescriptor().SetFormat(Convert::IntermediatePaletteFormat);
        if (!needIntermediatePalette)
        {



            rwASSERT(src.GetPaletteSize() <= dst.GetPaletteSize());
            rwASSERT(dst.GetPalette() != NULL);
            dstPalImage.SetPixelBuffer(dst.GetPalette());
        }
        else
        {
            dstPalImage.SetPixelBuffer(intermediatePaletteBuffer);
        }

        convert->mSourceImage.GetImageDescriptor().SetPaletteFormat(dstPalImage.GetFormat());
        convert->mSourceImage.SetPalette(dstPalImage.GetPixelBuffer());

        const rw::ResourceDescriptor paletteConvertDesc = GetResourceDescriptor(dstPalImage, srcPalImage);
        rw::Resource paletteConvertResource(memory);
        convert->mSrcPalConverter = Initialize(paletteConvertResource, dstPalImage, srcPalImage);
        memory += rw::SizeAlign(paletteConvertDesc.GetMemoryResourceDescriptor().GetSize(), paletteConvertDesc.GetMemoryResourceDescriptor().GetAlignment());
    }

    if (convertDstPalette)
    {
        // The intermediate palette (or src's palette) to the destination palette format; the
        // destination image is converted with that palette.
        Image dstPalImage;
        Image srcPalImage;

        MakeImageForPalette(dstPalImage, dst);
        srcPalImage = dstPalImage;
        srcPalImage.GetImageDescriptor().SetFormat(Convert::IntermediatePaletteFormat);
        if (!needIntermediatePalette)
        {
            srcPalImage.SetPixelBuffer(src.GetPalette());
        }
        else
        {
            srcPalImage.SetPixelBuffer(intermediatePaletteBuffer);
        }

        convert->mDestImage.GetImageDescriptor().SetPaletteFormat(srcPalImage.GetFormat());
        convert->mDestImage.SetPalette(srcPalImage.GetPixelBuffer());

        const rw::ResourceDescriptor paletteConvertDesc = GetResourceDescriptor(dstPalImage, srcPalImage);
        rw::Resource paletteConvertResource(memory);
        convert->mDstPalConverter = Initialize(paletteConvertResource, dstPalImage, srcPalImage);
        memory += rw::SizeAlign(paletteConvertDesc.GetMemoryResourceDescriptor().GetSize(), paletteConvertDesc.GetMemoryResourceDescriptor().GetAlignment());
    }

    unsigned int numConverterChainElements = 0;
    ConverterChainElement *converterChain = reinterpret_cast<ConverterChainElement *>(memory);
    if (ConstructImageConverterChain(&numConverterChainElements, converterChain, src, dst) < 0)
    {
        return NULL;
    }

    convert->mConverterChainStart = converterChain;
    convert->mNumConverterChainElements = numConverterChainElements;
    convert->mCacheStart = memory + rw::SizeAlign(numConverterChainElements * sizeof(ConverterChainElement), 4);

    predictor.SetCache(CACHETYPE_SRC, FastGetPixelBufferSize(src), src.GetPixelBuffer());
    predictor.SetCache(CACHETYPE_DST, FastGetPixelBufferSize(dst), dst.GetPixelBuffer());
    if (WalkConverterChain(src, dst, &predictor, WALK_PREDICTMEMORY, numConverterChainElements, converterChain) < 0)
    {
        return NULL;
    }

    convert->mCache0Size = predictor.GetCacheSize(CACHETYPE_BANK0);
    convert->mCache1Size = predictor.GetCacheSize(CACHETYPE_BANK1);
    return convert;
}

/**
  \brief Prepares the conversion of an image in place to another format. The image's descriptor
         takes the new format (without a palette unless the format is indexed) when it succeeds.
  \param resource   Memory for the conversion.
  \param image      The image.
  \param dstFormat  The format to convert it to.
  \return           The conversion, or NULL.
*/
// 0x8349CF60
Convert *Convert::Initialize(rw::Resource &resource, Image &image, Image::Format dstFormat)
{
    Image::Descriptor outImageDesc(image.GetImageDescriptor());
    Image outImage(image);

    outImageDesc.SetFormat(dstFormat);
    outImageDesc.SetPitch(Image::DefaultPitch);
    if (!ImageFormatInfo::IsIndexed(dstFormat))
    {
        outImageDesc.SetNumPaletteEntries(0);
        outImageDesc.SetPaletteFormat(Image::FORMAT_NA);
        outImage.SetPalette(NULL);
    }

    outImage.SetImageDescriptor(outImageDesc);
    Convert *convert = Initialize(resource, outImage, image);
    if (convert != NULL)
    {
        image.SetImageDescriptor(outImageDesc);
    }

    return convert;
}





























/**
  \brief Converts the source image into the destination image: the source palette first, then the
         pixels through the converter chain, then the destination palette.
  \return  0, or the error of a palette conversion.
*/
// 0x8349D0A8
int Convert::Apply()
{
    CacheAllocator allocator;

    rwASSERT(mSourceImage.IsValid());
    rwASSERT(mDestImage.IsValid());

    if (mSrcPalConverter != NULL)
    {
        const int result = mSrcPalConverter->Apply();
        if (result < 0)
        {

            rwMESSAGE(("Conversion of source image's palette failed"));
            return result;
        }
    }

    ConverterChainElement *converterChain = static_cast<ConverterChainElement *>(mConverterChainStart);
    allocator.SetCache(CACHETYPE_SRC, FastGetPixelBufferSize(mSourceImage), mSourceImage.GetPixelBuffer());
    allocator.SetCache(CACHETYPE_DST, FastGetPixelBufferSize(mDestImage), mDestImage.GetPixelBuffer());
    allocator.SetCache(CACHETYPE_BANK0, mCache0Size, mCacheStart);
    allocator.SetCache(CACHETYPE_BANK1, mCache1Size, rw::MemAlign(static_cast<uint8_t *>(mCacheStart) + mCache0Size, 4));

    int result = WalkConverterChain(mSourceImage, mDestImage, &allocator, WALK_DOCONVERT, mNumConverterChainElements, converterChain);
    if (result >= 0)
    {
        if (mDstPalConverter != NULL)
        {
            result = mDstPalConverter->Apply();
            if (result < 0)
            {
#line 2716
                rwMESSAGE(("Conversion to destination image's palette failed"));
            }
        }
    }

    return result;
}

/**
  \brief Releases the palette converters and forgets the chain and the cache memory.
*/
// 0x83445EE0
void Convert::Release()
{
    if (mSrcPalConverter != NULL)
    {
        mSrcPalConverter->Release();
    }

    if (mDstPalConverter != NULL)
    {
        mDstPalConverter->Release();
    }

    mNumConverterChainElements = 0;
    mConverterChainStart = NULL;
    mCache0Size = 0;
    mCache1Size = 0;
    mCacheStart = NULL;
    mSrcPalConverter = NULL;
    mDstPalConverter = NULL;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
