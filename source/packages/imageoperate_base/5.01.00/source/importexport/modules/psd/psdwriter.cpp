// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PSD image writer module (module ID 9): writes A8R8G8B8 and R8G8B8 images as an Adobe Photoshop
/// file in RGB mode, 8 bit channels: each frame becomes a layer (name, blend mode, opacity and flags
/// from its meta data), or the composite image when its meta data has the composite flag.

#include "rw/graphics/imageoperate/iabout.h"
#include "private_psdcommon.h"

#include "rw/core/filesys/ifilestream.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagewriterinternals.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/psdwriter.h"
#include "rw/graphics/imageoperate/imagewriter.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {
namespace {

/// The layer record flags the writer sets.
enum
{
    PSD_LAYERFLAG_TRANSPARENCYPROTECTED = 1,
    PSD_LAYERFLAG_HIDDEN = 2,
    PSD_LAYERFLAG_PS5 = 8          ///< Photoshop 5 and later: bit 4 holds useful information.
};

/// A row buffer and its allocation (ProcessLine).
struct PSDBuffers
{
    unsigned char *mLineBuf;
    rw::Resource mRes;
};




/// \brief Tells whether the writer can store a format: A8R8G8B8 or R8G8B8.
// 0x834555A8
bool CheckFormatForPSD(Image::Format format)
{
    switch (format)
    {
    case Image::FORMAT_A8R8G8B8:
    case Image::FORMAT_R8G8B8:
        return true;
    default:
        return false;
    }
}



/// \brief Encodes cc bytes of source to dest with PackBits (Apple run-length), as libtiff's PackBitsEncode: runs of
///        2 to 128 equal bytes become a count (1 - n) and the byte, other bytes literal strings of up to 128 after a
///        count (n - 1); a literal-run-literal with a two byte run becomes one literal. Returns the packed size.
// 0x834555D8
static int PackBitsEncode(char *dest, char *source, int cc)
{
    // The last object written: none yet, a literal string, a run, a literal followed by a run.
    enum { BASE, LITERAL, RUN, LITERAL_RUN };

    unsigned char *bp = reinterpret_cast<unsigned char *>(source);
    unsigned char *op = reinterpret_cast<unsigned char *>(dest);
    unsigned char *lastliteral = NULL;
    int state = BASE;

    while (cc > 0)
    {
        // Find the longest string of identical bytes.
        int b = *bp++;
        cc--;
        int n = 1;
        for (; (cc > 0) && (b == *bp); cc--, bp++)
            n++;

    again:
        switch (state)
        {
        case BASE:
            if (n > 1)
            {
                state = RUN;
                if (n > 128)
                {
                    *op++ = static_cast<unsigned char>(-127);
                    *op++ = static_cast<unsigned char>(b);
                    n -= 128;
                    goto again;
                }

                *op++ = static_cast<unsigned char>(-(n - 1));
                *op++ = static_cast<unsigned char>(b);
            }
            else
            {
                lastliteral = op;
                *op++ = 0;
                *op++ = static_cast<unsigned char>(b);
                state = LITERAL;
            }
            break;

        case LITERAL:
            if (n > 1)
            {
                state = LITERAL_RUN;
                if (n > 128)
                {
                    *op++ = static_cast<unsigned char>(-127);
                    *op++ = static_cast<unsigned char>(b);
                    n -= 128;
                    goto again;
                }

                // Encode the run.
                *op++ = static_cast<unsigned char>(-(n - 1));
                *op++ = static_cast<unsigned char>(b);
            }
            else
            {
                // Extend the literal.
                if (++(*lastliteral) == 127)
                {
                    state = BASE;
                }

                *op++ = static_cast<unsigned char>(b);
            }
            break;

        case RUN:
            if (n > 1)
            {
                if (n > 128)
                {
                    *op++ = static_cast<unsigned char>(-127);
                    *op++ = static_cast<unsigned char>(b);
                    n -= 128;
                    goto again;
                }

                *op++ = static_cast<unsigned char>(-(n - 1));
                *op++ = static_cast<unsigned char>(b);
            }
            else
            {
                lastliteral = op;
                *op++ = 0;
                *op++ = static_cast<unsigned char>(b);
                state = LITERAL;
            }
            break;

        case LITERAL_RUN:
            // Check whether the previous run should become a literal: literal-run-literal then becomes
            // a single literal. The unsigned byte never equals (char)-1, so it never does (binary bug, kept).
            if ((n == 1) && (op[-2] == static_cast<char>(-1)) && (*lastliteral < 126))
            {
                state = (((*lastliteral) += 2) == 127) ? BASE : LITERAL;
                op[-2] = op[-1];    // replicate
            }
            else
            {
                state = RUN;
            }
            goto again;
        }
    }

    return static_cast<int>(reinterpret_cast<char *>(op) - dest);
}


/// \brief Copies one row of one channel (plane gPlaneOffsets[channel] of each bypp byte pixel) of the locked image
///        into buf.mLineBuf.
// 0x834557B0
void ProcessLine(int channel, PSDBuffers &buf, int width, int row, int bypp, Image::Locked &lock, PSDINFO * /* psd */)
{
    unsigned char *dst = buf.mLineBuf;
    const unsigned char *src = static_cast<unsigned char *>(lock.pixels) + lock.pitch * row + gPlaneOffsets[channel];

    for (int i = 0; i < width; ++i)
    {
        *dst++ = *src;
        src += bypp;
    }
}









/**
  \brief Copies all the rows of one channel of the locked image to running, which it advances. A layer's
         channels are written alpha first (the file's channel -1), each after a two byte compression
         tag (0, raw); a layer without alpha gets an opaque alpha channel.
  \param chan  The channel (0 to 3).
*/
// 0x83455808
void ProcessChannelData(int chan, unsigned char *&running, int width, int height, int bypp, Image::Locked &lock, PSDINFO *psd, bool islayer, bool hasAlpha)
{
    if (islayer)
    {
        if (chan == 0)
            chan = 3;
        else
            --chan;

        *running++ = 0;
        *running++ = 0;
    }

    for (int y = 0; y < height; ++y)
    {
        unsigned char *dst = running;
        const unsigned char *src = static_cast<unsigned char *>(lock.pixels) + lock.pitch * y + gPlaneOffsets[chan];
        for (int x = 0; x < width; ++x)
        {
            if ((chan == 3) && (hasAlpha == false) && (islayer == true))
                *dst = 0xFF;
            else
                *dst = *src;

            src += bypp;
            ++dst;
        }

        running += (psd->depth * width) / 8;
    }
}















/**
  \brief Gives the PSD channel count, depth and colour mode of a format: 4 or 3 channels of 8 bits, RGB mode,
         for A8R8G8B8 and R8G8B8; nothing is set for any other format.
*/
// 0x83455910
void IdentifyPSDFormat(Image::Format format, Image::Format /* palformat */, int &channels, int &depth, int &mode)
{
    switch (format)
    {
    case Image::FORMAT_A8R8G8B8:
        channels = 4;
        depth = 8;
        mode = PSD_MODE_RGB;
        break;
    case Image::FORMAT_R8G8B8:
        channels = 3;
        depth = 8;
        mode = PSD_MODE_RGB;
        break;
    default:
        break;
    }
}








/**
  \brief Adds an image as layer framenum - 1: sets the file's size, depth and mode from the first one, takes the
         layer's name, blend mode, opacity and flags from meta, and copies its channels (alpha, red, green,
         blue) to a new buffer.
  \param framecount  The number of frames: a single frame file also gets an alpha channel in the composite.
  \return            False for a format the writer cannot store or when an allocation fails.
*/
// 0x8348B5F0
bool PSDAddLayer(PSDINFO *psd, Meta *meta, Image &image, int framenum, int framecount)
{
    const unsigned int width = image.GetWidth(0);
    const unsigned int height = image.GetHeight(0);

    // The channels are copied as bytes: work on the little-endian order, swapped back at the end.
    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_LITTLE);

    if (!psd->valuesset)
    {
        int psd_channels;
        int psd_depth;
        int psd_mode;
        IdentifyPSDFormat(image.GetFormat(), image.GetPaletteFormat(), psd_channels, psd_depth, psd_mode);
        psd->width = image.GetWidth(0);
        psd->height = image.GetHeight(0);
        if (framecount > 1)
            psd->channels = 3;
        else
            psd->channels = 4;
        psd->depth = static_cast<short>(psd_depth);
        psd->mode = static_cast<short>(psd_mode);
        psd->valuesset = true;
    }

    if (psd->layerinfo == NULL)
    {
        rw::ResourceDescriptor desc(sizeof(PSDLAYERINFO), 4);
        rw::Resource res = Manager::GetAllocator()->Allocate(desc, "imageoperate");
        psd->layerinfo = static_cast<PSDLAYERINFO *>(res.GetMemoryResource());
    }

    if (psd->layerinfo == NULL)
    {
        return false;
    }

    // The defaults: no offset or name, normal blending, opaque, visible.
    const int layer = framenum - 1;
    psd->layerinfo[layer].hasAlpha = true;
    psd->layerinfo[layer].left = 0;
    psd->layerinfo[layer].top = 0;
    psd->layerinfo[layer].name[0] = 0;
    psd->layerinfo[layer].blendmethod = MetaElementPsdLayerBlendMethod::NORMAL;
    psd->layerinfo[layer].opacity = 0xFF;
    psd->layerinfo[layer].flags = PSD_LAYERFLAG_PS5;

    if (meta != NULL)
    {
        // The image offset is not supported: the layer stays at the origin.
        if (meta->GetMetaElement(Meta::METANAME_IMAGEOFFSET) != NULL)
        {
            psd->layerinfo[layer].left = 0;
            psd->layerinfo[layer].top = 0;
        }

        MetaElementName *nameElement = static_cast<MetaElementName *>(meta->GetMetaElement(Meta::METANAME_NAME));
        if (nameElement != NULL)
        {
            if (strlen(nameElement->name) > 255)
            {
                strncpy(psd->layerinfo[layer].name, nameElement->name, 254);
                psd->layerinfo[layer].name[254] = 0;
            }
            else
            {
                strcpy(psd->layerinfo[layer].name, nameElement->name);
            }
        }

        MetaElementPsdLayerBlendMethod *blendElement =
            static_cast<MetaElementPsdLayerBlendMethod *>(meta->GetMetaElement(METANAME_PSDLAYERBLENDMETHOD));
        if (blendElement != NULL)
        {
            psd->layerinfo[layer].blendmethod = blendElement->blendMethod;
        }

        MetaElementLayerOpacity *opacityElement =
            static_cast<MetaElementLayerOpacity *>(meta->GetMetaElement(METANAME_PSDLAYEROPACITY));
        if (opacityElement != NULL)
        {
            psd->layerinfo[layer].opacity = opacityElement->opacity;
        }

        // A flag element too small to hold its value counts as set.
        MetaElementPsdVisibleLayerFlag *visibleElement =
            static_cast<MetaElementPsdVisibleLayerFlag *>(meta->GetMetaElement(METANAME_PSDVISIBLEFLAG));
        if (visibleElement != NULL)
        {
            if ((visibleElement->mSize < sizeof(MetaElementPsdVisibleLayerFlag)) || (visibleElement->visibleFlag != 0))
                psd->layerinfo[layer].flags &= (PSD_LAYERFLAG_TRANSPARENCYPROTECTED | PSD_LAYERFLAG_PS5);
            else
                psd->layerinfo[layer].flags |= PSD_LAYERFLAG_HIDDEN;
        }

        MetaElementPsdTransparencyLockFlag *lockElement =
            static_cast<MetaElementPsdTransparencyLockFlag *>(meta->GetMetaElement(METANAME_PSDTRANSPARENCYFLAG));
        if (lockElement != NULL)
        {
            if ((lockElement->mSize < sizeof(MetaElementPsdTransparencyLockFlag)) || (lockElement->transparencyFlag != 0))
                psd->layerinfo[layer].flags |= PSD_LAYERFLAG_TRANSPARENCYPROTECTED;
            else
                psd->layerinfo[layer].flags &= (PSD_LAYERFLAG_HIDDEN | PSD_LAYERFLAG_PS5);
        }
    }

    psd->layerinfo[layer].right = psd->layerinfo[layer].left + image.GetWidth(0);
    psd->layerinfo[layer].bottom = image.GetHeight(0) + psd->layerinfo[layer].top;

    if (!CheckFormatForPSD(image.GetFormat()))
    {
        return false;
    }

    // Every layer has four channels; an R8G8B8 one gets an opaque alpha.
    psd->layerinfo[layer].channels = 4;
    psd->depth = 8;
    psd->layerinfo[layer].hasAlpha = (image.GetFormat() != Image::FORMAT_R8G8B8);

    Image::Locked lock;
    image.Lock(Image::LOCK_READ, lock, 0);

    // Each channel: its compression tag and its rows.
    rw::ResourceDescriptor desc(psd->layerinfo[layer].channels * ((psd->depth * width) / 8 * height + 2), 4);
    rw::Resource layerResource = Manager::GetAllocator()->Allocate(desc, "imageoperate");
    psd->layerinfo[layer].data = static_cast<unsigned char *>(layerResource.GetMemoryResource());
    if (psd->layerinfo[layer].data == NULL)
    {
        // The image stays locked and little-endian (binary bug, kept).
        return false;
    }

    unsigned char *running = psd->layerinfo[layer].data;
    const int bypp = ImageFormatInfo::GetDepth(image.GetFormat()) >> 3;
    for (int chan = 0; chan < psd->layerinfo[layer].channels; ++chan)
    {
        ProcessChannelData(chan, running, width, height, bypp, lock, psd, true, psd->layerinfo[layer].hasAlpha);
    }

    image.Unlock(lock);
    psd->layerinfo[layer].packed = 0;
    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST);
    return true;
}









































































/**
  \brief Sets the file's size, channels, depth and mode from an image and copies its channels (planar, raw) as
         the composite image data.
  \return  False for a format the writer cannot store or when the allocation fails.
*/
// 0x8348BB28
bool PSDAddCompositeData(WriterHandle &handle, PSDINFO *psd, Meta * /* meta */, Image &image, int /* unused */)
{
    if (!CheckFormatForPSD(image.GetFormat()))
    {
        return false;
    }

    const int framecount = handle.GetFrameCount();
    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_LITTLE);
    if (framecount > 0)
    {
        Image::Locked lock;
        image.Lock(Image::LOCK_READ, lock, 0);
        const unsigned int width = image.GetWidth(0);
        const unsigned int height = image.GetHeight(0);

        int psd_channels;
        int psd_depth;
        int psd_mode;
        IdentifyPSDFormat(image.GetFormat(), image.GetPaletteFormat(), psd_channels, psd_depth, psd_mode);
        psd->depth = static_cast<short>(psd_depth);
        psd->width = width;
        psd->height = height;
        psd->mode = static_cast<short>(psd_mode);
        psd->packed = 0;
        psd->valuesset = true;
        psd->channels = static_cast<short>(psd_channels);

        rw::ResourceDescriptor desc((psd_depth * width) / 8 * psd_channels * height, 4);
        rw::Resource compositeResource = Manager::GetAllocator()->Allocate(desc, "imageoperate");
        psd->data = static_cast<unsigned char *>(compositeResource.GetMemoryResource());
        if (psd->data == NULL)
        {
            return false;
        }

        int channels = psd->channels;
        if (channels > 4)
            channels = 4;
        else if (channels < 1)
            channels = 1;

        const int bypp = ImageFormatInfo::GetDepth(image.GetFormat()) >> 3;
        unsigned char *running = psd->data;
        for (int chan = 0; chan < channels; ++chan)
        {
            ProcessChannelData(chan, running, width, height, bypp, lock, psd, false, false);
        }

        image.Unlock(lock);
    }

    Convert::EndianSwapPixelBuffer(image, Image::ENDIAN_HOST);
    return true;
}

} // namespace












































/**
  \brief Opens the writer: a new module state, with room for framecount layer records when there is more
         than one frame.
  \return  0.
*/
// 0x8347B418
template <>
int WriteOpen<9>(rw::core::filesys::IFileStream *file, int framecount, WriterHandle *handle)
{
    handle->SetStream(file);
    handle->SetFrameCount(framecount);
    handle->SetCurrentFrame(0);

    rw::ResourceDescriptor stateDesc(sizeof(PSDINFO), 4);
    rw::Resource stateResource = Manager::GetAllocator()->Allocate(stateDesc, "imageoperate");
    PSDINFO *psd = static_cast<PSDINFO *>(stateResource.GetMemoryResource());
    if (psd != NULL)
    {
        memset(psd, 0, sizeof(PSDINFO));
        psd->numlayers = 0;
        psd->valuesset = false;
        if (framecount > 1)
        {
            rw::ResourceDescriptor desc(framecount * sizeof(PSDLAYERINFO), 4);
            rw::Resource res = Manager::GetAllocator()->Allocate(desc, "imageoperate");
            psd->layerinfo = static_cast<PSDLAYERINFO *>(res.GetMemoryResource());
        }
        else
        {
            psd->layerinfo = NULL;
        }

        handle->SetModuleState(psd);
    }
    else
    {
        handle->SetModuleState(NULL);
    }

    return 0;
}

















/**
  \brief Adds a frame: the composite image when meta has a set composite flag, else the next layer. The first
         dpi meta element seen sets the file's resolution.
  \return  0; -1500 for a format the writer cannot store, -1 when the frame cannot be added.
*/
// 0x8348BD30
template <>
int Write<9>(WriterHandle &handle, Image &image, Meta *meta)
{
    const int framecount = handle.GetFrameCount();
    const int frame = handle.GetCurrentFrame();

    if (!CheckFormatForPSD(image.GetFormat()))
    {
        return -1500;
    }

    PSDINFO *psd = static_cast<PSDINFO *>(handle.GetModuleState());
    bool ok = true;

    if ((psd->dpi == 0) && (meta != NULL))
    {
        MetaElementDpi *dpiElement = static_cast<MetaElementDpi *>(meta->GetMetaElement(Meta::METANAME_DPI));
        if (dpiElement != NULL)
        {
            // 16.16 fixed point.
            psd->dpi = static_cast<int>(dpiElement->dpi * 65536.0f);
        }
    }

    if (frame < framecount)
    {
        MetaElementPsdCompositeFlag *compositeElement;
        if ((meta != NULL) &&
            ((compositeElement = static_cast<MetaElementPsdCompositeFlag *>(meta->GetMetaElement(METANAME_PSDCOMPOSITEFLAG))) != NULL) &&
            ((compositeElement->mSize < sizeof(MetaElementPsdCompositeFlag)) || (compositeElement->compositeFlag != 0)))
        {
            ok = PSDAddCompositeData(handle, psd, meta, image, 0);
        }
        else
        {
            handle.SetCurrentFrame(frame + 1);
            ok = PSDAddLayer(psd, meta, image, frame + 1, framecount);
            ++psd->numlayers;
        }
    }

    return ok ? 0 : -1;
}






























/**
  \brief Writes the file and closes the writer: the header, an empty colour mode section (none for the indexed
         and duotone modes), the resolution resource, the layer records and their channel data, then the
         composite image (the image given as the composite, else the single layer's channels, else an empty
         PackBits image), and frees the state.
  \return  0, or -1 when the header or the colour mode section cannot be written.
*/
// 0x8347B510
template <>
int WriteClose<9>(WriterHandle &handle)
{
    unsigned char buf[4];
    unsigned char buf2[2];
    unsigned char buf1[1];
    PSDResourceBlockHdr dpiResourceBlockHeader;
    PSDDpiResource dpiResourceBlock;
    PSDHeaderStruct psdheader;

    const int framecount = handle.GetFrameCount();
    PSDINFO *psd = static_cast<PSDINFO *>(handle.GetModuleState());
    rw::core::filesys::IFileStream *file = handle.GetStream();

    if (framecount > 0)
    {
        // The file header: signature, version 1, the size, channels, depth and colour mode.
        memset(&psdheader, 0, sizeof(PSDHeaderStruct));
        PSD_INT16(psdheader.version) = 1;
        PSD_INT32(psdheader.signature) = PSD_SIGNATURE_8BPS;
        PSD_INT32(psdheader.rows) = psd->height;
        PSD_INT32(psdheader.columns) = psd->width;
        PSD_INT16(psdheader.channels) = psd->channels;
        PSD_INT16(psdheader.depth) = psd->depth;
        PSD_INT16(psdheader.mode) = psd->mode;
        if (file->Write(&psdheader, sizeof(PSDHeaderStruct)) != sizeof(PSDHeaderStruct))
        {
            return -1;
        }

        // The colour mode data: empty (the palette of an indexed file is not written).
        if ((psd->mode != PSD_MODE_INDEXED) && (psd->mode != PSD_MODE_DUOTONE))
        {
            PSD_INT32(buf) = 0;
            if (file->Write(buf, 4) != 4)
            {
                return -1;
            }
        }

        // The image resources: the resolution info, when there is a resolution.
        if (psd->dpi != 0)
        {
            PSD_INT32(buf) = sizeof(PSDResourceBlockHdr) + sizeof(PSDDpiResource);
            file->Write(buf, 4);
            PSD_INT32(dpiResourceBlockHeader.signature) = PSD_SIGNATURE_8BIM;
            PSD_INT16(dpiResourceBlockHeader.identifier) = PSD_RESOURCE_RESOLUTIONINFO;
            PSD_INT16(dpiResourceBlockHeader.name) = 0;
            PSD_INT32(dpiResourceBlockHeader.length) = sizeof(PSDDpiResource);
            PSD_INT32(dpiResourceBlock.xdpi) = psd->dpi;
            PSD_INT16(dpiResourceBlock.xmeasure) = 1;     // pixels per inch
            PSD_INT16(dpiResourceBlock.xflag) = 1;        // shown in inches
            PSD_INT32(dpiResourceBlock.ydpi) = psd->dpi;
            PSD_INT16(dpiResourceBlock.ymeasure) = 1;
            PSD_INT16(dpiResourceBlock.yflag) = 1;
            file->Write(&dpiResourceBlockHeader, sizeof(PSDResourceBlockHdr));
            file->Write(&dpiResourceBlock, sizeof(PSDDpiResource));
        }
        else
        {
            PSD_INT32(buf) = 0;
            file->Write(buf, 4);
        }

        // The layer and mask information and the layer info sections; their sizes are written at the end.
        const int layerMaskStart = static_cast<int>(file->Tell());
        PSD_INT32(buf) = 0;
        file->Write(buf, 4);
        const int layerInfoStart = static_cast<int>(file->Tell());
        PSD_INT32(buf) = 0;
        file->Write(buf, 4);
        if (psd->numlayers > 0)
        {
            PSD_INT16(buf2) = static_cast<short>(psd->numlayers);
            file->Write(buf2, 2);
        }

        // The layer records: bounds, the four channels (alpha, red, green, blue: compression tag and rows),
        // blend mode, opacity, flags, then the extra data (no mask, no blending ranges, the padded name).
        for (int i = 0; i < psd->numlayers; ++i)
        {
            PSD_INT32(buf) = psd->layerinfo[i].top;
            file->Write(buf, 4);
            PSD_INT32(buf) = psd->layerinfo[i].left;
            file->Write(buf, 4);
            PSD_INT32(buf) = psd->layerinfo[i].bottom;
            file->Write(buf, 4);
            PSD_INT32(buf) = psd->layerinfo[i].right;
            file->Write(buf, 4);
            PSD_INT16(buf2) = psd->layerinfo[i].channels;
            file->Write(buf2, 2);

            PSD_INT16(buf2) = -1;
            file->Write(buf2, 2);
            PSD_INT32(buf) = (psd->layerinfo[i].right - psd->layerinfo[i].left) * psd->depth / 8 *
                             (psd->layerinfo[i].bottom - psd->layerinfo[i].top) + 2;
            file->Write(buf, 4);
            for (int j = 0; j < 3; ++j)
            {
                PSD_INT16(buf2) = static_cast<short>(j);
                file->Write(buf2, 2);
                PSD_INT32(buf) = (psd->layerinfo[i].right - psd->layerinfo[i].left) * psd->depth / 8 *
                                 (psd->layerinfo[i].bottom - psd->layerinfo[i].top) + 2;
                file->Write(buf, 4);
            }

            strncpy(reinterpret_cast<char *>(buf), "8BIM", 4);
            file->Write(buf, 4);

            const char *blendKey;
            switch (psd->layerinfo[i].blendmethod)
            {
            case MetaElementPsdLayerBlendMethod::SUBTRACT: blendKey = "dark"; break;
            case MetaElementPsdLayerBlendMethod::REMOVE: blendKey = "diff"; break;
            case MetaElementPsdLayerBlendMethod::ADD: blendKey = "lite"; break;
            case MetaElementPsdLayerBlendMethod::MULTIPLY: blendKey = "mul "; break;
            case MetaElementPsdLayerBlendMethod::SCREEN: blendKey = "scrn"; break;
            case MetaElementPsdLayerBlendMethod::OVERLAY: blendKey = "over"; break;
            default: blendKey = "norm"; break;
            }

            strncpy(reinterpret_cast<char *>(buf), blendKey, 4);
            file->Write(buf, 4);
            buf1[0] = psd->layerinfo[i].opacity;
            file->Write(buf1, 1);
            buf1[0] = 0;    // clipping: base
            file->Write(buf1, 1);
            buf1[0] = psd->layerinfo[i].flags;
            file->Write(buf1, 1);
            buf1[0] = 0;    // filler
            file->Write(buf1, 1);

            PSD_INT32(buf) = 4 * ((strlen(psd->layerinfo[i].name) + 1 + 3) / 4 + 2);
            file->Write(buf, 4);
            PSD_INT32(buf) = 0;
            file->Write(buf, 4);
            PSD_INT32(buf) = 0;
            file->Write(buf, 4);

            // The name, a Pascal string padded to a multiple of 4 bytes.
            buf[0] = static_cast<unsigned char>(strlen(psd->layerinfo[i].name));
            file->Write(buf, 1);
            const int nameLength = strlen(psd->layerinfo[i].name);
            if (nameLength != 0)
            {
                file->Write(psd->layerinfo[i].name, nameLength);
            }

            buf[0] = 0;
            int pad = 4 - ((strlen(psd->layerinfo[i].name) + 1) & 3);
            if ((pad < 4) && (pad != 0))
            {
                while (pad-- != 0)
                {
                    file->Write(buf, 1);
                }
            }
        }

        // The channel image data of each layer, padded to an even size.
        for (int i = 0; i < psd->numlayers; ++i)
        {
            const int size = (psd->layerinfo[i].right - psd->layerinfo[i].left) * psd->depth / 8 *
                             (psd->layerinfo[i].bottom - psd->layerinfo[i].top) * psd->layerinfo[i].channels + 8;
            file->Write(psd->layerinfo[i].data, size);
            if ((size % 2) == 1)
            {
                buf1[0] = 0;
                file->Write(buf1, 1);
            }
        }

        // The section sizes.
        const int layerInfoEnd = static_cast<int>(file->Tell());
        file->Seek(layerInfoStart, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        PSD_INT32(buf) = layerInfoEnd - layerInfoStart - 4;
        file->Write(buf, 4);
        file->Seek(layerInfoEnd, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        file->Tell();
        PSD_INT32(buf) = 0;     // the global layer mask info: none
        file->Write(buf, 4);
        const int layerMaskEnd = static_cast<int>(file->Tell());
        file->Seek(layerMaskStart, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        PSD_INT32(buf) = layerMaskEnd - layerMaskStart - 4;
        file->Write(buf, 4);
        file->Seek(layerMaskEnd, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);

        // The composite image data.
        if (psd->data != NULL)
        {
            PSD_INT16(buf2) = PSD_COMPRESSION_RAW;
            file->Write(buf2, 2);
            file->Write(psd->data, psd->depth * psd->height * psd->width / 8 * psd->channels);
        }
        else if (framecount == 1)
        {
            // The single layer's red, green, blue and alpha planes (each after its compression tag).
            PSD_INT16(buf2) = PSD_COMPRESSION_RAW;
            file->Write(buf2, 2);
            const PSDLAYERINFO *layer = psd->layerinfo;
            const int planeSize = (layer->right - layer->left) * psd->depth / 8 * (layer->bottom - layer->top);
            unsigned char *alpha = layer->data + 2;
            unsigned char *red = alpha + planeSize + 2;
            unsigned char *green = red + planeSize + 2;
            file->Write(red, planeSize);
            file->Write(green, planeSize);
            file->Write(green + planeSize + 2, planeSize);
            file->Write(alpha, planeSize);
        }
        else
        {
            // An empty (zero) image, PackBits compressed: the row table, then each channel's rows.
            const unsigned int rowSize = psd->depth * psd->width / 8;
            const unsigned int rowTblSize = psd->channels * psd->height * 2;
            rw::ResourceDescriptor lineDesc(rowSize, 4);
            unsigned char *line = static_cast<unsigned char *>(
                Manager::GetAllocator()->Allocate(lineDesc, "imageoperate").GetMemoryResource());
            rw::ResourceDescriptor packedDesc(rowSize * 200, 4);
            char *packed = static_cast<char *>(
                Manager::GetAllocator()->Allocate(packedDesc, "imageoperate").GetMemoryResource());
            rw::ResourceDescriptor rowTblDesc(rowTblSize, 4);
            unsigned short *rowTbl = static_cast<unsigned short *>(
                Manager::GetAllocator()->Allocate(rowTblDesc, "imageoperate").GetMemoryResource());

            PSD_INT16(buf2) = PSD_COMPRESSION_RLE;
            file->Write(buf2, 2);
            memset(line, 0, rowSize);
            const int rowTblPos = static_cast<int>(file->Tell());
            file->Write(rowTbl, rowTblSize);
            for (int chan = 0; chan < psd->channels; ++chan)
            {
                for (int row = 0; row < psd->height; ++row)
                {
                    const int packedSize = PackBitsEncode(packed, reinterpret_cast<char *>(line), psd->depth * psd->width / 8);
                    file->Write(packed, packedSize);
                    rowTbl[psd->height * chan + row] = static_cast<unsigned short>(packedSize);
                }
            }

            file->Seek(rowTblPos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
            file->Write(rowTbl, rowTblSize);
            Manager::GetAllocator()->Free(rw::Resource(line));
            Manager::GetAllocator()->Free(rw::Resource(packed));
            Manager::GetAllocator()->Free(rw::Resource(rowTbl));
        }
    }

    if (psd != NULL)
    {
        if (psd->layerinfo != NULL)
        {
            for (int i = 0; i < psd->numlayers; ++i)
            {
                if (psd->layerinfo[i].data != NULL)
                {
                    Manager::GetAllocator()->Free(rw::Resource(psd->layerinfo[i].data));
                }
            }

            Manager::GetAllocator()->Free(rw::Resource(psd->layerinfo));
        }

        if (psd->data != NULL)
        {
            Manager::GetAllocator()->Free(rw::Resource(psd->data));
        }

        Manager::GetAllocator()->Free(rw::Resource(psd));
    }

    return 0;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
