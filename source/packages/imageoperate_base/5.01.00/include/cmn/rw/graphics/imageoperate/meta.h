// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Meta: the list of named metadata elements (comment, name, compression, hotspots, DPI, ...)
/// attached to an image.

#ifndef RW_GRAPHICS_IMAGEOPERATE_META_H
#define RW_GRAPHICS_IMAGEOPERATE_META_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace graphics {
namespace imageoperate {

/// Metadata of an image (8 bytes): a singly linked list of Elements and the list of elements it has to free. The
/// METANAME_ strings are the names of the standard elements.
class Meta
{
public:
    /// One named metadata value: name, data type, flags, size, data pointer and the next element (20 bytes).
    struct Element
    {
        /// Type of the data an Element points at.
        enum DataType
        {
            DATATYPE_UINT8 = 0,
            DATATYPE_UINT16 = 1,
            DATATYPE_UINT32 = 2,
            DATATYPE_UINT64 = 3,
            DATATYPE_INT8 = 16,
            DATATYPE_INT16 = 17,
            DATATYPE_INT32 = 18,
            DATATYPE_INT64 = 19,
            DATATYPE_FLOAT32 = 34,
            DATATYPE_STRING8 = 48,
            DATATYPE_BOOL32 = 66,
            DATATYPE_FORCENUMSIZEINT = 2147483647,
        };

        /// Flags of an Element; MUSTFREE marks an element that owns its memory.
        enum Flags
        {
            MUSTFREE = 1,
            FLAGS_FORCEENUMSIZEINT = 2147483647,
        };

        const char *mName;
        unsigned short mDataType;
        unsigned short mFlags;
        unsigned int mSize;
        void *mData;
        Meta::Element *mNext;

        Element();

        void Initialize(const char *name, Meta::Element::DataType dataType, unsigned int size, void *metadata);

        bool IsFlagOn(Meta::Element::Flags flag) const;

        void TurnFlagOn(Meta::Element::Flags flag);

        void TurnFlagOff(Meta::Element::Flags flag);

        Meta::Element *Clone(unsigned int alignment) const;
    };

    static const char *METANAME_UNKNOWN;
    static const char *METANAME_COMMENT;
    static const char *METANAME_NAME;
    static const char *METANAME_COMPRESSION;
    static const char *METANAME_HOTSPOTS;
    static const char *METANAME_IMAGEOFFSET;
    static const char *METANAME_QUALITY;
    static const char *METANAME_DPI;
    static const char *METANAME_FPS;
    static const unsigned int METAELEMENT_ALIGNMENT;
private:
    // MetaBuilder::Finish links its elements in directly.
    friend class MetaBuilder;

    Meta::Element *mElements;
    Meta::Element *mElementsToFree;

    Meta(const Meta &);

    Meta &operator=(const Meta &);

public:
    Meta();

    ~Meta();

    Meta::Element *GetFirstElement() const;

    Meta::Element *GetMetaElement(const char *name) const;

    void SetMetaElement(Meta::Element *element);

    bool RemoveMetaElement(const char *name);

    void RemoveAll();

    Meta *Clone() const;
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_META_H
