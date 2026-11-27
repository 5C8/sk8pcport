// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The PPM image reader module (module ID 4): reads the netpbm formats, portable bitmaps (P1, P4),
/// graymaps (P2, P5) and pixmaps (P3, P6, and P7 headers), ASCII or binary, as L8, L16, A8R8G8B8 or
/// A16R16G16B16 images, and its About (PpmAbout).
///
/// The asserts pass __LINE__: the functions sit on their lines of the original source (the PDB's), so
/// the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"
#include "private_ppmcommon.h"

#include "rw/core/debug/debug.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/detail/metabuilder.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/imagereader.h"
#include "rw/graphics/imageoperate/ppmmeta.h"
#include "rw/graphics/imageoperate/ppmreader.h"

/// Number of formats in PpmAbout::mSupportedFormats (named so in the binary's assert text).
#define PPM_FORMATS 3

namespace rw {
namespace graphics {
namespace imageoperate {


























































































/// The About of the PPM image module (Jef Poskanzer's portable pixmap formats): module ID 4, a streaming
/// format; imports and exports single images of the 3 formats in mSupportedFormats, up to 65535 x 65535,
/// no mipmaps; extension "ppm".
class PpmAbout : public IAbout
{
    static const Image::Format mSupportedFormats[3];

    virtual unsigned int GetModuleID() const { return 4; }                             // 0x83466998
    virtual int GetVersion() const { return 10000; }                                   // 0x834669A0
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }               // 0x834669A8
    virtual bool CanImport() const { return true; }                                    // 0x834669B0
    virtual bool CanExport() const { return true; }                                    // 0x834669B8
    virtual bool IsMultifile() const { return false; }                                 // 0x834669C0
    virtual bool SupportsMultiframe() const { return false; }                          // 0x834669C8
    virtual bool SupportsMultiSize() const { return true; }                            // 0x834669D0
    virtual bool IsStreamingFormat() const { return true; }                            // 0x834669D8
    virtual bool SupportsMipmaps() const { return false; }                             // 0x834669E0
    virtual int MaxColours() const { return 0; }                                       // 0x834669E8
    virtual int MaxNameLength() const { return 0; }                                    // 0x834669F0
    virtual int DefaultQuality() const { return 100; }                                 // 0x834669F8
    virtual int MaxAlphaBits() const { return 8; }                                     // 0x83466A00
    virtual int MaxRedBits() const { return 8; }                                       // 0x83466A08
    virtual int MaxGreenBits() const { return 8; }                                     // 0x83466A10
    virtual int MaxBlueBits() const { return 8; }                                      // 0x83466A18
    virtual int MaxWidth() const { return 0xFFFF; }                                    // 0x83466A20
    virtual int MaxHeight() const { return 0xFFFF; }                                   // 0x83466A30
    virtual int GetExtensionCount() const { return 1; }                                // 0x83466A40
    virtual const char *GetAuthor() const { return "Jef Poskanzer"; }                  // 0x83466A48
    virtual const char *GetAcronym() const { return "PPM"; }                           // 0x83466A58
    virtual const char *GetName() const { return "Ppm"; }                              // 0x83466A68
    virtual const char *GetLongName() const { return "Portable Pixmap"; }              // 0x83466A78
    // 0x83466A88
    virtual const char *GetExtension(int /* index */) const { return "ppm"; }

    virtual bool IsSupported(const Image::Format &type) const;

    virtual int GetNumImageTypes() const;

    virtual Image::Format GetImageType(int index) const;
};

/// The formats the module reads and writes.
const Image::Format PpmAbout::mSupportedFormats[3] = { Image::FORMAT_L8, Image::FORMAT_L16, Image::FORMAT_A8R8G8B8 };

/// \brief Tells whether the module reads and writes a format (one of mSupportedFormats).
// 0x83453EF8
bool PpmAbout::IsSupported(const Image::Format &type) const
{
    for (int i = 0; i < PPM_FORMATS; ++i)
    {
        if (type == mSupportedFormats[i])
        {
            return true;
        }
    }

    return false;
}

// 0x83453F38: gets the number of formats the module reads and writes.
int PpmAbout::GetNumImageTypes() const
{
    return PPM_FORMATS;
}

/// \brief Gets a format the module reads and writes (index 0 to PPM_FORMATS - 1).
// 0x83453F40
Image::Format PpmAbout::GetImageType(int index) const
{
    // index counts from 0 to GetNumImageTypes() - 1.
    rwASSERT(index >= 0 && index < PPM_FORMATS);
    return mSupportedFormats[index];
}

static PpmAbout ModulePpmAboutObject;  // 0x841FBEE8: dynamic initializer. The About of the module (About<4>).

/// The name of the PPM encoding meta element (MetaElementPPMEncoding).
const char *METANAME_PPMENCODING = "ppmencoding";

namespace {
/**
  \brief Reads one value of a PPM file.
  \param asciimode  0: one byte, binary; 1: an ASCII number (comments skipped), and the whitespace
                    after it; 2: an ASCII number and the single line end after it (the maximum value
                    of a binary file's header, which the pixel bytes follow).
  \param file       The stream.
  \return           The value, or -1 at the end of the file.
*/
// 0x83453FC0
int __PPMreadval(int asciimode, rw::core::filesys::IFileStream *file)
{
    unsigned char buf[2];
    int value = 0;
    unsigned __int64 bytesRead;





    while ((bytesRead = file->Read(&buf[0], 1)) != 0)
    {
        if (asciimode == 0)
        {
            value = buf[0];
            break;
        }
        if (buf[0] == '#')
        {
            // A comment, to the end of its line (or a NUL).
            do
            {
                if ((buf[0] == '\n') || (buf[0] == '\r') || (bytesRead == 0))
                {
                    break;
                }
                bytesRead = file->Read(&buf[0], 1);
            } while (buf[0] != '\0');

            if (bytesRead != 0)
            {
                // A CR LF or LF CR line end is one line end; put back anything else.
                unsigned __int64 pos = file->Tell();
                unsigned __int64 nextRead = file->Read(&buf[1], 1);
                if (((buf[0] != '\n') || (buf[1] != '\r')) && ((buf[0] != '\r') || (buf[1] != '\n') || (nextRead == 0)))
                {
                    file->Seek(pos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
                }
            }
        }
        else
        {
            int digit = buf[0] - '0';
            if ((unsigned char)digit > 9)
            {
                break;
            }
            value = value * 10 + digit;
        }
    }

    if (asciimode == 2)
    {
        if (bytesRead == 0)
        {
            return -1;
        }
        // The single line end (CR LF and LF CR count as one) after the value.
        unsigned __int64 pos = file->Tell();
        bytesRead = file->Read(&buf[1], 1);
        if ((buf[0] != '\n') || (buf[1] != '\r'))
        {
            if ((buf[0] == '\r') && (buf[1] == '\n') && (bytesRead != 0))
            {
                return value;
            }
            file->Seek(pos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        }
    }
    else if (asciimode == 1)
    {
        if (bytesRead == 0)
        {
            return -1;
        }
        // Skip the whitespace up to the next value.
        unsigned __int64 pos;
        do
        {
            pos = file->Tell();
            bytesRead = file->Read(&buf[1], 1);
        } while (((buf[1] == '\n') || (buf[1] == '\r') || (buf[1] == ' ') || (buf[1] == '\t')) && (bytesRead != 0));
        file->Seek(pos, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
        return value;
    }

    return (bytesRead != 0) ? value : -1;
}

// 0x83454260: tells whether a header character is whitespace (or a NUL) to skip.
bool IsJunk(char &c)
{
    return (c == ' ') || (c == '\t') || (c == '\n') || (c == '\r') || (c == '\0');
}

/// \brief Tells whether a comment goes on after a character (it is no line end).
// 0x834542A0
bool IsNotCommentEnd(char &c)
{
    return (c != '\n') && (c != '\r');
}

// 0x834542C8: reads from the file's start past whitespace and comments; returns the next character ('P').
char ScanToHeader(rw::core::filesys::IFileStream *file)

{
    __int64 size = file->Size();
    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    int count = 0;
    char c = 0;

    do
    {
        file->Read(&c, 1);
        ++count;

        if (c == '#')
        {
            do
            {
                file->Read(&c, 1);
                ++count;
            } while ((count < size) && IsNotCommentEnd(c));
        }
    } while ((count < size) && IsJunk(c));

    return c;
}

} // namespace









/// \brief Opens the module for a PPM file (the module keeps no state).
// 0x834543F0
template <>
int ReadOpen<4>(rw::core::filesys::IFileStream * /* file */, ReaderHandle *handle)
{
    handle->SetModuleState(NULL);
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(0);
    return 0;
}

/// \brief Gets the number of frames: a PPM file has one.
// 0x83454408
template <>
int ReadFrameCount<4>(ReaderHandle & /* handle */, int *framecount)
{
    *framecount = 1;
    return 0;
}

/// \brief Reads the header and describes the image (format, width, height); meta gets the encoding.
/// \return 0, or -1000 for a frame other than 0.
// 0x83479F08
template <>
int ReadMeta<4>(ReaderHandle &handle, int framenum, Image::Descriptor *desc, Meta *meta)
{
    if (framenum != 0)
    {
        return -1000;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    rwASSERTM(file != 0, ("PPM: File stream is null"));
    ScanToHeader(file);

    // The magic number's digit: P1 to P3 are ASCII, P4 to P7 binary.
    int type = __PPMreadval(1, file);
    int asciimode = (type <= 3) ? 1 : 0;
    int width = __PPMreadval(1, file);
    int height = __PPMreadval(1, file);
    // ASCII: the value and the whitespace after it; binary: the value and one line end.
    int maxval = __PPMreadval(2 - asciimode, file);

    // Bits per sample of the file's maximum value when the header gives none.
    int bits;
    switch (type)
    {
    case 1: case 4: bits = 1; break;
    case 2: case 5: bits = 8; break;
    case 3: case 6: case 7: bits = 24; break;   // own cases: the jump table covers P1 to P7
    default: bits = 24; break;
    }

    if ((maxval <= 0) || (maxval > 0xFFFF))
    {
        maxval = (1 << bits) - 1;
    }

    Image::Format format;
    switch (type)
    {
    case 1: case 2: case 4: case 5:
        format = (maxval > 255) ? Image::FORMAT_L16 : Image::FORMAT_L8;
        break;
    case 3: case 6: case 7:
        format = (maxval > 255) ? Image::FORMAT_A16R16G16B16 : Image::FORMAT_A8R8G8B8;
        break;
    default:
        format = Image::FORMAT_A8R8G8B8;
        break;
    }

    desc->SetFormat(format);
    desc->SetWidth(width);
    desc->SetHeight(height);

    if (meta != NULL)
    {
        MetaBuilder builder(meta, sizeof(MetaElementPPMEncoding), NULL);
        static_cast<MetaElementPPMEncoding *>(builder.GetNextElementHeader(sizeof(MetaElementPPMEncoding)))
            ->Initialize(asciimode ? MetaElementPPMEncoding::ASCII : MetaElementPPMEncoding::BINARY);
        builder.Finish();
    }

    return 0;
}


// 0x8348AAF8: reads the pixels, each sample scaled from the file's maximum value to the image's: bits
// (P1, P4: a byte per pixel, 0 or 0xFF for a set bit of P4), grey (L8, L16) or RGB with an opaque
// alpha (A8R8G8B8, A16R16G16B16). Returns 0, or -1 when the image cannot be locked.
template <>
int Read<4>(ReaderHandle &handle, int /* framenum */, Image &image)
{
    Image::Locked lock;
    if (image.Lock(Image::LOCK_READ, lock, 0) < 0)
    {
        return -1;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    ScanToHeader(file);
    int type = __PPMreadval(1, file);
    int ok = 1;
    int asciimode = 1;
    if (type > 3)
    {
        asciimode = 0;
    }
    int width = __PPMreadval(1, file);
    int height = __PPMreadval(1, file);
    int maxval = __PPMreadval(2 - asciimode, file);

    int bits;
    switch (type)
    {
    case 1: case 4: bits = 1; break;
    case 2: case 5: bits = 8; break;
    case 3: case 6: case 7: bits = 24; break;   // own cases: the jump table covers P1 to P7
    default: bits = 24; break;










    }

    // The image's maximum sample value.
    int maxout = 0xFFFF;
    if ((maxval <= 0) || (maxval > 0xFFFF))
    {
        maxval = (1 << bits) - 1;
    }
    if ((image.GetFormat() != Image::FORMAT_A16R16G16B16) && (image.GetFormat() != Image::FORMAT_L16))
    {
        maxout = 255;
    }

    unsigned int pitch = image.GetPitch(0);
    unsigned char *row = static_cast<unsigned char *>(lock.pixels);
    for (int y = 0; (y < height) && ok; ++y)
    {
        unsigned char *p = row;
        for (int x = 0; x < width; ++x)
        {
            int value;
            if (bits == 1)
            {
                value = __PPMreadval(asciimode, file);
                if (asciimode)
                {
                    *p++ = static_cast<unsigned char>(value);
                }
                else
                {
                    // A byte of P4 holds 8 pixels, the first in the top bit.
                    for (int bit = 0; (bit < 8) && (x + bit < width); ++bit)
                    {
                        *p++ = static_cast<unsigned char>(-((value >> 7) & 1));
                        value = (value << 1) & 0xFE;
                    }
                    x += 7;
                }
            }
            else if (bits <= 8)
            {
                if (maxout > 255)
                {
                    int low = __PPMreadval(asciimode, file);
                    int high = __PPMreadval(asciimode, file);
                    value = ((high << 8) | low) * (maxout / maxval);
                    *reinterpret_cast<unsigned short *>(p) = static_cast<unsigned short>(value);
                    p += 2;
                }
                else
                {
                    value = __PPMreadval(asciimode, file) * maxout / maxval;
                    *p++ = static_cast<unsigned char>(value);
                }
            }
            else
            {
                value = __PPMreadval(asciimode, file) * maxout / maxval;
                int green = __PPMreadval(asciimode, file) * maxout / maxval;
                int blue = __PPMreadval(asciimode, file) * maxout / maxval;
                if (maxout > 255)
                {
                    unsigned short *channels = reinterpret_cast<unsigned short *>(p);
                    channels[3] = static_cast<unsigned short>(maxout);
                    channels[1] = static_cast<unsigned short>(green);
                    channels[0] = static_cast<unsigned short>(blue);
                    channels[2] = static_cast<unsigned short>(value);
                }
                else
                {
                    p[0] = static_cast<unsigned char>(maxout);
                    p[1] = static_cast<unsigned char>(value);
                    p[2] = static_cast<unsigned char>(green);
                    p[3] = static_cast<unsigned char>(blue);
                }
                p += 4;
            }

            // __PPMreadval gives -1 at the end of the file.
            if (value < 0)
            {
                ok = 0;
            }
        }
        row += pitch;
    }

    image.Unlock(lock);
    return 0;
}

























/// \brief Closes the module: nothing to release.
// 0x83454418
template <>
int ReadClose<4>(ReaderHandle & /* handle */)
{
    return 0;
}

/// \brief Gets the module's About.
// 0x83454420
template <>
const IAbout *About<4>()
{
    return &ModulePpmAboutObject;
}

/// \brief Tells how sure the module is that a file is a PPM file.
/// \return 80 for P1 to P6, 79 for P7, else 0.
// 0x83454430
template <>
int ReadMatch<4>(rw::core::filesys::IFileStream *file)
{
    int confidence = 0;

    __int64 size = file->Size();
    if (size > 10)
    {
        // The magic number: 'P' (header[0] stays unset), then the digit and the whitespace after it.
        char header[4];
        if (ScanToHeader(file) != 'P')
        {
            return 0;
        }

        if (file->Read(&header[1], 3) == 3)
        {
            if ((header[1] >= '1') && (header[1] <= '6') && (header[2] <= ' '))
            {
                confidence = 80;
            }
            if ((header[1] == '7') && (header[2] == ' '))
            {
                confidence = 79;
            }
        }
    }

    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
