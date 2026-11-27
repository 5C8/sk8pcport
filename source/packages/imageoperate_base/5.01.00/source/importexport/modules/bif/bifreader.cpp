// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The BIF image reader module (module ID 10): reads the raw pixel file that a BIF file (Handmade
/// Software's Binary Information File, a text file of "field value" pairs) describes, and its About
/// (BifAbout). The BIF* text helpers parse the field values: strings with C escapes, and integers in
/// a radix given by a prefix, a suffix or "radix$digits".
///
/// The asserts and messages pass __LINE__: the functions that have them sit on their lines of the
/// original source (the PDB's), so the line numbers are the ones the game passes.

#include "rw/graphics/imageoperate/iabout.h"

#include "rw/core/base/endianswap.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/filesys/ifilestream.h"
#include "rw/graphics/imageoperate/argb.h"
#include "rw/graphics/imageoperate/bifreader.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/detail/imagereaderinternals.h"
#include "rw/graphics/imageoperate/detail/metabuilder.h"
#include "rw/graphics/imageoperate/detail/metaelements_inl.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagereader.h"
#include "rw/core/filesys/ifilestream.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

































































































/**
  \brief Tells whether a character is a decimal digit.
  \param c  The character.
  \return   1 for '0' to '9', else 0.
*/
// 0x83450868
int BIFisdigit(int c)
{
    int result = 0;

    if ((c >= '0') && (c <= '9'))
    {
        result = 1;
    }

    return result;
}

/**
  \brief Reads a field value into buf: a double-quoted string (with C escapes and octal escapes of
         up to three digits; adjacent strings are joined), a single-quoted string, or a word that ends
         at a blank, ';' or ','. As in the binary, an escaped '"' ends the string, and a value or
         word that starts with '\' is an error.
  \param buf  Receives the value (zero-terminated).
  \param s    The text.
  \return     The text after the value, or "" on an error (an octal escape over 255 or with an 8 or 9).
*/
// 0x83450880
char *BIFgetstring(char *buf, char *s)
{
    int error = 0;
    const char first = *s;
    char c;

    if (first == '"')
    {
        do
        {
            ++s;
            do
            {
                c = *s++;
                if (c == '\\')
                {
                    c = *s++;
                    switch (c)
                    {
                    case '"':
                        *buf++ = '"';
                        break;
                    case '\'':
                        *buf++ = '\'';
                        break;
                    case '<':
                        *buf++ = '<';
                        break;
                    case '\\':
                        *buf++ = '\\';
                        break;
                    case 'b':
                        *buf++ = '\b';
                        break;
                    case 'f':
                        *buf++ = '\f';
                        break;
                    case 'n':
                        *buf++ = '\n';
                        break;
                    case 'r':
                        *buf++ = '\r';
                        break;
                    case 't':
                        *buf++ = '\t';
                        break;
                    default:
                        {
                            // An octal escape of up to three digits; any other character after the
                            // '\' is read again as itself.
                            char digit = c - '0';
                            char value;

                            if ((unsigned char)digit < 8)
                            {
                                value = digit;
                                digit = *s++ - '0';
                                if ((unsigned char)digit < 8)
                                {
                                    value = value * 8 + digit;
                                    digit = *s++ - '0';
                                    if ((unsigned char)digit < 8)
                                    {
                                        if ((unsigned char)value >= 32)
                                        {
                                            // Over 255.
                                            error = 1;
                                            value = 0;
                                            digit = 0;
                                        }
                                        ++s;
                                        value = value * 8 + digit;
                                    }
                                }
                                *buf++ = value;
                            }
                            if ((digit == 8) || (digit == 9))
                            {
                                error = 2;
                            }
                            --s;
                            c = '0';
                        }
                        break;
                    }
                }
                else
                {
                    *buf++ = c;
                }
            }
            while ((c != '\0') && (c != '"'));
        }
        while (*s == '"');

        if (c == '"')
        {
            buf[-1] = '\0';
        }
        else
        {
            --s;
        }
        if (error)
        {
            return "";
        }
    }
    else if (first == '\'')
    {
        do
        {
            ++s;
            do
            {
                c = *s++;
                *buf++ = c;
            }
            while ((c != '\0') && (c != '\''));
        }
        while (*s == '\'');

        if (c == '\'')
        {
            buf[-1] = '\0';
        }
        else
        {
            --s;
        }
    }
    else
    {
        if (first == '\\')
        {
            ++s;
        }
        do
        {
            c = *s++;
            *buf++ = c;
        }
        while ((c > ' ') && (c != ';') && (c != ','));

        if (c != '\0')
        {
            // Drop the terminator, and a '\' before it.
            buf[-1] = '\0';
            if (buf[-2] == '\\')
            {
                buf[-2] = '\0';
            }
        }
        else
        {
            --s;
        }
        if (first == '\\')
        {
            return "";
        }
    }

    return s;
}

/**
  \brief Parses an integer. The text is a single digit of the radix; a number with a radix prefix
         ("0x" and '$' or '&' hexadecimal, '@' octal, '%' binary; a decimal or hexadecimal number may
         separate digit groups with '_'); "radix$digits"; a decimal number with a radix suffix (b, d,
         h, o or q); a character constant of up to 4 characters ('ab' is 0x6162); or a control
         character ("^A" is 1). A number that starts with a letter needs a radix over 10.
  \param s      The text (a suffix is removed and put back while the number is parsed).
  \param Radix  The radix of a number without prefix or suffix.
  \return       The value, or 0 for text that is no number.
*/
// 0x83450C88
int BIFatoiradix(char *s, int Radix)
{
    if ((*s <= '@') || (Radix > 10))
    {
        char *p = s + 1;

        if (*p == '\0')
        {
            // A single character: a digit of the radix.
            char digit = *s - '0';

            if ((unsigned char)digit >= 10)
            {
                digit = ((digit + '0') | 0x20) - ('a' - 10);
            }
            if ((unsigned char)digit < (unsigned char)Radix)
            {
                return digit;
            }
        }
        else
        {
            int radix = Radix;
            int result = 0;
            const char first = *s;
            char c;

            if (first >= '0')
            {
                p = s;
                if (first == '0')
                {
                    // 'x' is a digit from radix 34 on.
                    if ((s[1] == 'x') && (Radix < 34))
                    {
                        radix = 16;
                        p = s + 2;
                    }
                }
                else if (first == '@')
                {
                    radix = 8;
                    p = s + 1;
                }
            }
            else
            {
                radix = 16;
                if (first != '$')
                {
                    switch (first)
                    {
                    case '\0':
                        return 0;

                    case '"':
                    case '\'':
                        {
                            // A character constant: the characters' codes, the first in the high byte.
                            char buf[512];
                            int value = 0;
                            const char *end = BIFgetstring(buf, s);

                            if ((end[-1] == '"') || (end[-1] == '\''))
                            {
                                int length = (int)strlen(buf);

                                if (length <= 4)
                                {
                                    for (const char *q = buf; length != 0; --length)
                                    {
                                        value = (value << 8) | (unsigned char)*q++;
                                    }
                                }
                            }
                            return value;
                        }

                    case '%':
                        radix = 2;
                        break;

                    case '&':
                        radix = 16;
                        break;

                    default:
                        radix = 0;
                        break;
                    }
                }
            }

            c = *p++;
            if (radix == 10)
            {
                unsigned char digit = c - '0';

                if (digit < 10)
                {
                    result = digit;
                    while ((digit = *p++ - '0') < 10)
                    {
                        result = result * 10 + digit;
                    }
                    if (p[-1] == '\0')
                    {
                        return result;
                    }
                }
            }
            else if (radix == 16)
            {
                char digit = c - '0';

                if ((unsigned char)digit >= 10)
                {
                    digit = ((digit + '0') | 0x20) - ('a' - 10);
                }
                if ((unsigned char)digit < 16)
                {
                    do
                    {
                        result = result * 16 + (unsigned char)digit;
                        digit = *p++ - '0';
                        if ((unsigned char)digit >= 10)
                        {
                            digit = ((digit + '0') | 0x20) - ('a' - 10);
                        }
                        if (((unsigned char)digit >= 16) && (p[-1] == '_'))
                        {
                            // A '_' between digit groups.
                            digit = *p++ - '0';
                            if ((unsigned char)digit >= 10)
                            {
                                digit = ((digit + '0') | 0x20) - ('a' - 10);
                            }
                        }
                    }
                    while ((unsigned char)digit < 16);
                    if (p[-1] == '\0')
                    {
                        return result;
                    }
                }
            }
            else
            {
                // As in the binary, a '_' here is not skipped: its value is tried again as a character.
                while (c != '\0')
                {
                    c -= '0';
                    if ((unsigned char)c >= 10)
                    {
                        c = ((c + '0') | 0x20) - ('a' - 10);
                    }
                    if ((unsigned char)c < (unsigned char)radix)
                    {
                        result = result * radix + (unsigned char)c;
                        c = *p++;
                    }
                    else if (p[-1] != '_')
                    {
                        break;
                    }
                }
                if (p[-1] == '\0')
                {
                    return result;
                }
            }

            // Not a number of that radix: "radix$digits", or a decimal number with a radix suffix.
            if ((p[-1] == '$') && ((unsigned int)(result - 2) <= 32))
            {
                return BIFatoiradix(p, result);
            }
            if ((unsigned int)(*s - '0') <= 9)
            {
                char *last = s;

                while (*last != '\0')
                {
                    ++last;
                }
                --last;

                const char suffix = *last;
                *last = '\0';
                switch (suffix | 0x20)
                {
                case 'b':
                    result = BIFatoiradix(s, 2);
                    *last = suffix;
                    return result;

                case 'd':
                    result = BIFatoiradix(s, 10);
                    *last = suffix;
                    return result;

                case 'h':
                    result = BIFatoiradix(s, 16);
                    *last = suffix;
                    return result;

                case 'o':
                case 'q':
                    result = BIFatoiradix(s, 8);
                    *last = suffix;
                    return result;

                default:
                    *last = suffix;
                    break;
                }
            }
        }
    }

    // A control character: "^A" (1) to "^Z" (26).
    if ((*s != '\0') && (*s == '^') && (s[2] == '\0'))
    {
        const char control = (s[1] | 0x20) - '`';

        if ((unsigned char)control < 27)
        {
            return control;
        }
    }

    return 0;
}
















/**
  \brief Parses an integer as BIFatoiradix does, decimal unless a prefix or suffix says otherwise.
  \param s  The text.
  \return   The value, or 0 for text that is no number.
*/
// 0x83451288
int BIFatoi(char *s)
{
    return BIFatoiradix(s, 10);
}

/**
  \brief Finds a field in a BIF text and copies its value: the word after the first word that starts
         with the field name.
  \param parsebuf  Receives the value (zero-terminated).
  \param biffile   The BIF text.
  \param field     The field name.
  \return          parsebuf, or NULL when the text has no such field.
*/
// 0x83451878
static char *BIFgetcharfield(char *parsebuf, char *biffile, char *field)
{
    const int fieldLength = (int)strlen(field);
    unsigned char *p = reinterpret_cast<unsigned char *>(biffile);

    while (*p != '\0')
    {
        while ((*p != '\0') && (*p <= ' '))
        {
            ++p;
        }
        if (strncmp(reinterpret_cast<char *>(p), field, fieldLength) == 0)
        {
            char *value = parsebuf;

            // Skip the field name and the blanks after it, copy the value.
            while ((*p != '\0') && (*p > ' '))
            {
                ++p;
            }
            while ((*p != '\0') && (*p <= ' '))
            {
                ++p;
            }
            while ((*p != '\0') && (*p > ' '))
            {
                *value++ = *p++;
            }
            *value = '\0';
            return parsebuf;
        }
        while ((*p != '\0') && (*p > ' '))
        {
            ++p;
        }
    }

    return NULL;
}

/**
  \brief Gets the integer value of a field of a BIF text (BIFatoi).
  \param biffile  The BIF text.
  \param field    The field name.
  \return         The value; 0 for an empty value, -1 when the text has no such field.
*/
// 0x834519C8
static int BIFgetintfield(char *biffile, char *field)
{
    int value = -1;
    char parsebuf[80];
    char *text = BIFgetcharfield(parsebuf, biffile, field);

    if (text != NULL)
    {
        if (*text != '\0')
        {
            return BIFatoi(text);
        }
        return 0;
    }

    return value;
}



/// The About of the BIF image module (Handmade Software's Binary Information File): module ID 10, imports and
/// exports single images of the 8 formats in sSupportedFormats, up to 65535 x 65535, no mipmaps; extension "bif".
class BifAbout : public IAbout
{
    static const int NumBifFormats = 8; // 0x823688B8 (a COMDAT, like the other in-class constants)
    static const Image::Format sSupportedFormats[8];
    virtual unsigned int GetModuleID() const { return 10; }                          // 0x83465D28
    virtual int GetVersion() const { return 10000; }                                 // 0x83465D30
    virtual IAbout::ModuleType GetModuleType() const { return TEXTURE; }             // 0x83465D38
    virtual bool CanImport() const { return true; }                                  // 0x83465D40
    virtual bool CanExport() const { return true; }                                  // 0x83465D48
    virtual bool IsMultifile() const { return false; }                               // 0x83465D50
    virtual bool SupportsMultiframe() const { return false; }                        // 0x83465D58
    virtual bool SupportsMultiSize() const { return true; }                          // 0x83465D60
    virtual bool IsStreamingFormat() const { return false; }                         // 0x83465D68
    virtual bool SupportsMipmaps() const { return false; }                           // 0x83465D70
    virtual int MaxColours() const { return 0; }                                     // 0x83465D78
    virtual int MaxNameLength() const { return 0; }                                  // 0x83465D80
    virtual int DefaultQuality() const { return 100; }                               // 0x83465D88
    virtual int MaxAlphaBits() const { return 8; }                                   // 0x83465D90
    virtual int MaxRedBits() const { return 8; }                                     // 0x83465D98
    virtual int MaxGreenBits() const { return 8; }                                   // 0x83465DA0
    virtual int MaxBlueBits() const { return 8; }                                    // 0x83465DA8
    virtual int MaxWidth() const { return 0xFFFF; }                                  // 0x83465DB0
    virtual int MaxHeight() const { return 0xFFFF; }                                 // 0x83465DC0
    virtual int GetExtensionCount() const { return 4; }                              // 0x83465DD0
    virtual const char *GetAuthor() const { return "Handmade Software Inc."; }       // 0x83465DD8
    virtual const char *GetAcronym() const { return "BIF"; }                         // 0x83465DE8
    virtual const char *GetName() const { return "Bif"; }                            // 0x83465DF8
    virtual const char *GetLongName() const { return "Binary Information File"; }    // 0x83465E08
    // 0x83465E18: GetExtensionCount says 4, but every index gives "bif".
    virtual const char *GetExtension(int /* index */) const { return "bif"; }

    virtual bool IsSupported(const Image::Format &type) const;

    virtual int GetNumImageTypes() const;

    virtual Image::Format GetImageType(int index) const;
};



/// The formats a BIF file can describe (8 bit L8, RGB and RGBA layouts, 32 bit float RGB(A)).
const Image::Format BifAbout::sSupportedFormats[8] = {
    Image::FORMAT_A8R8G8B8, Image::FORMAT_B8G8R8A8, Image::FORMAT_R8G8B8A8, Image::FORMAT_A32R32G32B32F,
    Image::FORMAT_A32B32G32R32F, Image::FORMAT_L8, Image::FORMAT_R8G8B8, Image::FORMAT_B8G8R8
};

/// \brief Tells whether the module reads and writes a format (one of sSupportedFormats).
// 0x83451A48
bool BifAbout::IsSupported(const Image::Format &type) const
{
    for (int i = 0; i < NumBifFormats; ++i)
    {
        if (type == sSupportedFormats[i])
        {
            return true;
        }
    }

    return false;
}

// 0x83451A88: gets the number of formats the module reads and writes.
int BifAbout::GetNumImageTypes() const
{
    return NumBifFormats;
}

/// \brief Gets a format the module reads and writes (index 0 to NumBifFormats - 1).
// 0x83451A90
Image::Format BifAbout::GetImageType(int index) const
{
    // index counts from 0 to GetNumImageTypes() - 1.
    rwASSERT(index >= 0 && index < BifAbout::NumBifFormats);
    return sSupportedFormats[index];
}

/// The About of the module (About<10>).
// 0x841FBEB8: dynamic initializer
static BifAbout ModuleBifAboutObject;

/**
  \brief Opens the module for a BIF file: allocates its state (a BIFModule, filled by ReadMeta).
  \param file    The BIF file (read by ReadMeta).
  \param handle  The reader's handle.
  \return        0.
*/
// 0x83478608
template <>
int ReadOpen<10>(rw::core::filesys::IFileStream * /* file */, ReaderHandle *handle)
{
    rw::ResourceDescriptor stateDesc(sizeof(BIFModule), 4);
    rw::Resource stateResource = Manager::GetAllocator()->Allocate(stateDesc, "imageoperate");
    handle->SetModuleState(stateResource.GetMemoryResource());
    handle->SetCurrentFrame(0);
    handle->SetFrameCount(0);
    return 0;
}

/**
  \brief Gets the number of frames: a BIF file is read as one frame.
  \param handle      The reader's handle.
  \param framecount  Receives 1.
  \return            0.
*/
// 0x83451B20
template <>
int ReadFrameCount<10>(ReaderHandle & /* handle */, int *framecount)
{
    *framecount = 1;
    return 0;
}

/**
  \brief Reads the BIF text into the module state (pixel file name, channel order and type, size,
         paddings, flags) and describes the image: its format comes from the channel type (uint8 or
         float32), the number of channels and their order.
  \param handle           The reader's handle.
  \param framenum         The frame (0).
  \param imageDescriptor  Receives the description of the image.
  \param meta             Receives the pixel file name as a name element; may be NULL.
  \return                 0 (also when the BIF text cannot be read); -1 for an unknown channel type or
                          order (the BIF text not freed, as in the binary); -1000 for a frame not 0.
*/
// 0x83478670
template <>
int ReadMeta<10>(ReaderHandle &handle, int framenum, Image::Descriptor *imageDescriptor, Meta *meta)
{
    // A BIF file has one frame.
    enum { kResultBadFrame = -1000 };

    BIFModule *module = static_cast<BIFModule *>(handle.GetModuleState());

    if (framenum != 0)
    {
        return kResultBadFrame;
    }

    rw::core::filesys::IFileStream *file = handle.GetStream();
    rwASSERTM(file != 0, ("BIF: File stream is null"));

    // The whole BIF text, zero-terminated.
    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    const unsigned int size = (unsigned int)file->Size();
    rw::ResourceDescriptor bifDesc(size + 1, 4);
    rw::Resource bifResource = Manager::GetAllocator()->Allocate(bifDesc, "imageoperate");
    char *bif = static_cast<char *>(bifResource.GetMemoryResource());

    if (bif == NULL)
    {
        return 0;
    }
    bif[size] = '\0';

    if (file->Read(bif, size) != 0)
    {
        char parsebuf[80];

        // As in the binary, a missing text field is not checked for (BIFgetcharfield gives NULL).
        strcpy(module->filename, BIFgetcharfield(parsebuf, bif, "filename"));
        strcpy(module->order, BIFgetcharfield(parsebuf, bif, "order"));
        strcpy(module->channeltype, BIFgetcharfield(parsebuf, bif, "channeltype"));
        module->width = BIFgetintfield(bif, "width");
        module->height = BIFgetintfield(bif, "height");
        module->header = BIFgetintfield(bif, "header");
        module->channels = BIFgetintfield(bif, "channels");
        module->leftpadding = BIFgetintfield(bif, "leftpadding");
        module->rightpadding = BIFgetintfield(bif, "rightpadding");
        module->upsidedown = BIFgetintfield(bif, "upsidedown");
        module->intel = BIFgetintfield(bif, "intel");
        module->imageplanes = BIFgetintfield(bif, "imageplanes");
        module->framepadding = BIFgetintfield(bif, "framepadding");
        module->frames = BIFgetintfield(bif, "frames");

        // Defaults of the fields left out (BIFgetintfield gives -1).
        if (module->frames <= 0)
        {
            module->frames = 1;
        }
        if (module->channels < 0)
        {
            module->channels = BIFgetintfield(bif, "planes");
        }
        if (module->channels < 0)
        {
            module->channels = 3;
        }
        if (module->leftpadding < 0)
        {
            module->leftpadding = 0;
        }
        if (module->rightpadding < 0)
        {
            module->rightpadding = 0;
        }
        if (module->imageplanes < 0)
        {
            module->imageplanes = 1;
        }
        if (module->framepadding < 0)
        {
            module->framepadding = 0;
        }

        Image::Format format = Image::FORMAT_NA;
        imageDescriptor->SetWidth(module->width);
        imageDescriptor->SetHeight(module->height);
        imageDescriptor->SetType(Image::NORMAL);
        imageDescriptor->SetNumVolumeSlices(1);
        imageDescriptor->SetNumMipmapLevels(1);

        int bitsPerTexel;
        if (strcmp(module->channeltype, "float32") == 0)
        {
            bitsPerTexel = module->channels * 32;
        }
        else if (strcmp(module->channeltype, "uint8") == 0)
        {
            bitsPerTexel = module->channels * 8;
        }
        else
        {
            rwMESSAGE(("Channel type incorrectly specified"));
            return -1;
        }

        switch (bitsPerTexel)
        {
        case 8:
            format = Image::FORMAT_L8;
            break;
        case 24:
            if (strcmp("rgb", module->order) == 0)
            {
                format = Image::FORMAT_R8G8B8;
            }
            else if (strcmp("bgr", module->order) == 0)
            {
                format = Image::FORMAT_B8G8R8;
            }
            else
            {
                rwMESSAGE(("Channel order incorrectly specified"));
                return -1;
            }
            break;
        case 32:
            if (strcmp("argb", module->order) == 0)
            {
                format = Image::FORMAT_A8R8G8B8;
            }
            else if (strcmp("bgra", module->order) == 0)
            {
                format = Image::FORMAT_B8G8R8A8;
            }
            else if (strcmp("rgba", module->order) == 0)
            {
                format = Image::FORMAT_R8G8B8A8;
            }
            else if (strcmp("abgr", module->order) == 0)
            {
                // As in the binary: not A8B8G8R8.
                format = Image::FORMAT_R8G8B8A8;
            }
            else
            {
                rwMESSAGE(("Channel order incorrectly specified"));
                return -1;
            }
            break;
        case 96: // three float channels, read into four (alpha 1)
            if (strcmp("rgb", module->order) == 0)
            {
                format = Image::FORMAT_A32R32G32B32F;
            }
            else if (strcmp("bgr", module->order) == 0)
            {
                format = Image::FORMAT_A32B32G32R32F;
            }
            else
            {
                rwMESSAGE(("Channel order incorrectly specified"));
                return -1;
            }
            break;
        case 128:
            if (strcmp("argb", module->order) == 0)
            {
                format = Image::FORMAT_A32R32G32B32F;
            }
            else if (strcmp("abgr", module->order) == 0)
            {
                format = Image::FORMAT_A32B32G32R32F;
            }
            else
            {
                rwMESSAGE(("Channel order incorrectly specified"));
                return -1;
            }
            break;
        }

        imageDescriptor->SetFormat(format);

        if (meta != NULL)
        {
            const unsigned int elementSize = (sizeof(MetaElementName) + strlen(module->filename) + 1 + 3) & ~3;
            MetaBuilder builder(meta, elementSize, NULL);

            static_cast<MetaElementName *>(builder.GetNextElementHeader(elementSize))->Initialize(module->filename);
            builder.Finish();
        }
    }

    Manager::GetAllocator()->Free(rw::Resource(bif));

    return 0;
}


/**
  \brief Reads the pixels from the pixel file the BIF text names: each row of each image plane is
         read through a line buffer (the paddings skipped) and converted to the image's format;
         float images are byte swapped for a big-endian image.
  \param handle    The reader's handle (after ReadMeta).
  \param framenum  The frame (selects the frame's data in the pixel file).
  \param image     The image, with the format and size ReadMeta described.
  \return          The number of bytes of the last row read; -1 when the pixel file cannot be opened.
*/
// 0x83479060
template <>
int Read<10>(ReaderHandle &handle, int framenum, Image &image)
{
    typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    int ok = 0;
    rw::core::filesys::DefaultFileStream fs;
    BIFModule *module = static_cast<BIFModule *>(handle.GetModuleState());

    if ((module != NULL) && (fs.Open(module->filename, 0) != 0))
    {
        return -1;
    }

    const int fileSize = (int)fs.Size();
    int header = module->header;
    const int leftpadding = module->leftpadding;
    const int width = module->width;
    const int height = module->height;
    const int upsidedown = module->upsidedown;
    const int framepadding = module->framepadding;
    const int channels = module->channels;
    const int rightpadding = module->rightpadding;
    const int imageplanes = module->imageplanes;

    // A negative header: the pixel data is at the end of the file.
    if (header < 0)
    {
        header = fileSize - (channels * width + rightpadding + leftpadding) * imageplanes * height;
    }

    int rowBytes;
    int bpp;
    int pitch;
    if (strcmp(module->channeltype, "float32") == 0)
    {
        rowBytes = channels * width * 4;
        bpp = channels * 32;
        pitch = width * 16;
    }
    else
    {
        rowBytes = channels * width;
        bpp = channels * 8;
        pitch = rowBytes;
    }

    const unsigned int lineSize = rowBytes + rightpadding + leftpadding;
    const int planeSize = lineSize * height;
    rw::ResourceDescriptor linebufDesc(lineSize, 4);
    rw::Resource linebufResource = Manager::GetAllocator()->Allocate(linebufDesc, "imageoperate");
    unsigned char *pixels = static_cast<unsigned char *>(image.GetPixelBuffer());
    unsigned char *linebuf = static_cast<unsigned char *>(linebufResource.GetMemoryResource());

    if (linebuf != NULL)
    {
        for (int plane = 0; plane < imageplanes; ++plane)
        {
            // The rows go top down, or bottom up unless upsidedown is negative.
            unsigned char *topRow = pixels;
            unsigned char *bottomRow = pixels + (height - 1) * pitch;
            int offset = (planeSize + framepadding) * framenum + plane * planeSize + header;

            for (int y = 0; y < height; ++y)
            {
                unsigned char *dst = (upsidedown < 0) ? topRow : bottomRow;

                fs.Seek(offset, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
                ok = (int)fs.Read(linebuf, lineSize);

                const unsigned char *src = linebuf + leftpadding;
                for (int x = 0; x < width; ++x)
                {
                    switch (bpp)
                    {
                    case 8:
                        *dst++ = *src++;
                        break;

                    case 24:
                        if ((image.GetFormat() == Image::FORMAT_B8G8R8) || (image.GetFormat() == Image::FORMAT_R8G8B8))
                        {
                            *dst++ = src[2];
                            *dst++ = src[1];
                            *dst++ = src[0];
                            src += 3;
                        }
                        break;

                    case 32:
                        switch (image.GetFormat())
                        {
                        case Image::FORMAT_A8B8G8R8:
                        case Image::FORMAT_A8R8G8B8:
                        case Image::FORMAT_B8G8R8A8:
                        case Image::FORMAT_R8G8B8A8:
                            {
                                const Argb temp(src[0], src[1], src[2], src[3]);

                                *reinterpret_cast<Argb *>(dst) = temp;
                                dst += 4;
                                src += 4;
                            }
                            break;
                        }
                        break;

                    case 96:
                        {
                            // Alpha 1, byte swapped as the whole image is below (as in the binary,
                            // only right for a big-endian image).
                            float OpaqueAlpha = 1.0f;
                            rw::ForcedEndianSwap32(OpaqueAlpha);

                            const float *srcFloat = reinterpret_cast<const float *>(src);
                            float *dstFloat = reinterpret_cast<float *>(dst);
                            if (image.GetFormat() == Image::FORMAT_A32B32G32R32F)
                            {
                                dstFloat[3] = OpaqueAlpha;
                                dstFloat[0] = srcFloat[0];
                                dstFloat[1] = srcFloat[1];
                                dstFloat[2] = srcFloat[2];
                            }
                            else if (image.GetFormat() == Image::FORMAT_A32R32G32B32F)
                            {
                                dstFloat[3] = OpaqueAlpha;
                                dstFloat[2] = srcFloat[0];
                                dstFloat[1] = srcFloat[1];
                                dstFloat[0] = srcFloat[2];
                            }
                            src += 12;
                            dst += 16;
                        }
                        break;

                    case 128:
                        {
                            const float *srcFloat = reinterpret_cast<const float *>(src);
                            float *dstFloat = reinterpret_cast<float *>(dst);
                            if (image.GetFormat() == Image::FORMAT_A32B32G32R32F)
                            {
                                dstFloat[3] = srcFloat[3];
                                dstFloat[0] = srcFloat[0];
                                dstFloat[1] = srcFloat[1];
                                dstFloat[2] = srcFloat[2];
                            }
                            else if (image.GetFormat() == Image::FORMAT_A32R32G32B32F)
                            {
                                dstFloat[3] = srcFloat[3];
                                dstFloat[2] = srcFloat[0];
                                dstFloat[1] = srcFloat[1];
                                dstFloat[0] = srcFloat[2];
                            }
                            src += 16;
                            dst += 16;
                        }
                        break;
                    }
                }

                topRow += pitch;
                bottomRow -= pitch;
                offset += lineSize;
            }
        }

        // The pixel file's floats are little endian.
        if ((image.GetEndianness() != Image::ENDIAN_LITTLE) && ((bpp == 96) || (bpp == 128)))
        {
            unsigned int *word = static_cast<unsigned int *>(image.GetPixelBuffer());

            for (unsigned int i = 4 * height * width; i != 0; --i, ++word)
            {
                rw::ForcedEndianSwap32(*word);
            }
        }

        Manager::GetAllocator()->Free(linebuf);
    }

    return ok;
}




































/**
  \brief Closes the module: frees its state.
  \param handle  The reader's handle.
  \return        0.
*/
// 0x83465E80
template <>
int ReadClose<10>(ReaderHandle &handle)
{
    void *state = handle.GetModuleState();

    if (state != NULL)
    {
        Manager::GetAllocator()->Free(rw::Resource(state));
    }

    return 0;
}

/**
  \brief Gets the About of the module.
  \return  ModuleBifAboutObject.
*/
// 0x83451B30
template <>
const IAbout *About<10>()
{
    return &ModuleBifAboutObject;
}

/**
  \brief Tells whether a file is a BIF file: it starts with "BIF".
  \param file  The file.
  \return      The confidence: 100 for a BIF file, else 0.
*/
// 0x83451B40
template <>
int ReadMatch<10>(rw::core::filesys::IFileStream *file)
{
    int confidence = 0;
    unsigned char bifheader[4];

    file->Seek(0, rw::core::filesys::IFileStream::SEEKORIGIN_BEGINNING);
    if ((file->Read(bifheader, 4) != 0) && (bifheader[0] == 'B') && (bifheader[1] == 'I') && (bifheader[2] == 'F'))
    {
        confidence = 100;
    }

    return confidence;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
