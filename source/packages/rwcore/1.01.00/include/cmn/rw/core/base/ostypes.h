// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare base types and macros: memory alignment helpers, colour and point
/// types, and the status codes returned by the API.

#ifndef RW_CORE_BASE_OSTYPES_H
#define RW_CORE_BASE_OSTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

// Byte orders, the values of rwTARGET_ENDIAN (targtype.h).
#define rwNAENDIAN (0)
#define rwLIENDIAN (1)
#define rwBIENDIAN (2)

#include "rw/core/base/targtype.h"

#include "rw/core/base/detail/hosttype.h"

// The sized float type (as rwcore 1.04.02 ostypes.h); rwphysics' assertion strings name it.
typedef float float32_t;

/* RWCHECKIGNORE */
#ifndef FALSE
#define FALSE   0
#endif

#ifndef TRUE
#define TRUE    (!FALSE)
#endif

#ifndef NULL
#define NULL    0
#endif
/* RWCHECKIGNOREEND */

/**
 Gives an enumeration the size of an int: the largest positive int, as its last enumerator.
*/
#ifndef RWFORCEENUMSIZEINT
#define RWFORCEENUMSIZEINT ((int)((~((unsigned int)0)) >> 1))
#endif /* !RWFORCEENUMSIZEINT */

/**
 Rounds an integer number up to be a multiple of another integer number.
 The round value must be a power of two.

 \param N The number to round up.
 \param R The value to round N to.
*/
#ifndef RwRoundUp
#define RwRoundUp(N, R) (((N) + ((R) - 1)) & ~((R) - 1))
#endif /* RwRoundUp */

/**
 Rounds an integer number down to be a multiple of another integer number.
 The round value must be a power of two.

 \param N The number to round down.
 \param R The value to round N to.
*/
#ifndef RwRoundDown
#define RwRoundDown(N, R) ((N) & ~((R) - 1))
#endif /* RwRoundDown */

/**
 Aligns an address to a given alignment. The alignment must be a power of two.

 \param M The address to align.
 \param A The alignment. This must be a non-negative power of 2 (not enforced).
*/
#ifndef RwMemAlign
#define RwMemAlign(M, A)    \
    ((void *)(((rw::HostPtr)(M) + ((rw::HostPtr)(A) - 1)) & ~((rw::HostPtr)(A) - 1)))
#endif /* RwMemAlign */

// ***********************************************************************************************************
// Memory alignment

namespace rw
{
/**
 \brief Checks that a pointer is aligned to a given alignment.
 \param ptr    The address to check.
 \param align  The alignment. This must be a non-negative power of 2 (not enforced).
 \return       Nonzero (1) when ptr is a multiple of align, or align is 0 or 1.
*/
// 0x829E6C80
inline unsigned int IsMemAligned(const void *ptr, unsigned int align)
{
    if (align <= 1)
    {
        return true;
    }

    const HostPtr alignMask = align - 1;
    return (reinterpret_cast<HostPtr>(ptr) & alignMask) == 0;
}

/**
 \brief Aligns a size to a given alignment by rounding up.
 \param size   The size to align.
 \param align  The alignment. This must be a non-negative power of 2 (not enforced).
 \return       size rounded up to a multiple of align (size itself when align is 0 or 1).
*/
// 0x833BADB0
inline unsigned int SizeAlign(unsigned int size, unsigned int align)
{
    if (align <= 1)
    {
        return size;
    }

    const unsigned int alignMask = align - 1;
    return (size + alignMask) & ~alignMask;
}

/**
 \brief Aligns a size to a given alignment by rounding down.
 \param size   The size to align.
 \param align  The alignment. This must be a non-zero power of 2 (not enforced).
 \return       size rounded down to a multiple of align.
*/
// 0x8390FB10
inline unsigned int SizeAlignDown(unsigned int size, unsigned int align)
{
    // -align is the mask of the bits at and above the alignment bit.
    return (0 - align) & size;
}

/**
 \brief Aligns an address to a given alignment by rounding up.
 \param ptr    The address to align.
 \param align  The alignment. This must be a non-negative power of 2 (not enforced).
 \return       ptr rounded up to a multiple of align (ptr itself when align is 0 or 1).
*/
// 0x833C04C8: MemAlign<void>
// 0x833C04E0: MemAlign<unsigned char>
// 0x833E14F0: MemAlign<rw::core::arena::ArenaSectionManifest>
// 0x833FFDB0: MemAlign<renderengine::ProgramVariableHandle>
// 0x833FFE00: MemAlign<renderengine::ProgramVariableHandle const>
// 0x8342DC00: MemAlign<rw::physics::Assembly>
template <typename T>
inline T *MemAlign(T *ptr, unsigned int align)
{
    if (align <= 1)
    {
        return ptr;
    }

    const HostPtr alignMask = align - 1;
    return reinterpret_cast<T *>((reinterpret_cast<HostPtr>(ptr) + alignMask) & ~alignMask);
}

/**
 \brief Aligns an address to a given alignment by rounding down.
 \param ptr    The address to align.
 \param align  The alignment. This must be a non-zero power of 2 (not enforced).
 \return       ptr rounded down to a multiple of align.
*/
template <typename T>
inline T *MemAlignDown(T *ptr, unsigned int align)
{
    return reinterpret_cast<T *>((0 - align) & reinterpret_cast<HostPtr>(ptr));
}

/**
 \brief Adds an offset (in bytes) to a pointer.
 \param ptr     The pointer to which the offset is added.
 \param offset  The offset in bytes.
 \return        A pointer whose address is ptr + offset.
*/
// 0x833C04C0: MemAddOffset<void>
// 0x833E14C0: MemAddOffset<void const>
// 0x833E1568: MemAddOffset<rw::core::arena::ArenaSectionExternalArenas>
// 0x833E15B0: MemAddOffset<rw::core::arena::ArenaSectionManifest>
// 0x833E15B8: MemAddOffset<rw::core::arena::ArenaSectionTypes>
// 0x833E15C0: MemAddOffset<rw::core::arena::ArenaSectionSubreferences>
// 0x8342DBF8: MemAddOffset<rw::physics::Assembly>
template <typename ValueType>
inline ValueType *MemAddOffset(ValueType *ptr, HostPtr offset)
{
    return reinterpret_cast<ValueType *>(reinterpret_cast<HostPtr>(ptr) + offset);
}

/**
 \brief Subtracts an offset (in bytes) from a pointer.
 \param ptr     The pointer.
 \param offset  The offset in bytes.
 \return        A pointer whose address is ptr - offset.
*/
// 0x833FFD98: MemSubtractOffset<void>
template <typename ValueType>
inline ValueType *MemSubtractOffset(ValueType *ptr, HostPtr offset)
{
    return reinterpret_cast<ValueType *>(reinterpret_cast<HostPtr>(ptr) - offset);
}

/**
 \brief Calculates the offset (in bytes) between two pointers.
 \param first   The pointer. Must be greater than second (not enforced).
 \param second  The pointer.
 \return        The offset first - second in bytes.
*/
// 0x833BADC8
inline HostPtr MemCalculateOffset(const void *first, const void *second)
{
    return reinterpret_cast<HostPtr>(first) - reinterpret_cast<HostPtr>(second);
}

/**
 \brief Adds an offset pointer (an offset held in a pointer) to a base pointer.
 \param ptr   The offset pointer.
 \param base  The base pointer.
 \return      A pointer whose address is ptr + base.
*/
// 0x833E1518: MemAddBasePtr<rw::core::arena::ArenaSectionManifest, rw::core::arena::ArenaSectionManifest>
// 0x833E1588: MemAddBasePtr<rw::core::arena::ArenaSectionSubreferences, rw::core::arena::ArenaSectionManifest>
template <typename ValueType, typename OtherValueType>
inline ValueType *MemAddBasePtr(ValueType *ptr, OtherValueType *base)
{
    return reinterpret_cast<ValueType *>(reinterpret_cast<HostPtr>(ptr) + reinterpret_cast<HostPtr>(base));
}

/**
 \brief Gives the offset pointer of a pointer from a base pointer.
 \param ptr   The pointer. Must be greater than base (not enforced).
 \param base  The base pointer to subtract from ptr.
 \return      ptr - base (in bytes), as a pointer.
*/
template <typename ValueType, typename OtherValueType>
inline ValueType *MemSubtractBasePtr(ValueType *ptr, OtherValueType *base)
{
    return reinterpret_cast<ValueType *>(reinterpret_cast<HostPtr>(ptr) - reinterpret_cast<HostPtr>(base));
}

} // namespace rw

// include endian swap macros and functions (they use the types above)
#include "rw/core/base/endianswap.h"

// ***********************************************************************************************************
// Colour, rectangle and point types

/// A rectangle: position and size.
struct RwRect32Tag
{
    float x;
    float y;
    float w;
    float h;
};
typedef struct RwRect32Tag RwRect32;

/// A colour of 8 bit red, green and blue components.
struct RwRGBTag
{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};
typedef struct RwRGBTag RwRGB;

/// A colour of 8 bit red, green, blue and alpha components.
struct RwRGBATag
{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;
};
typedef struct RwRGBATag RwRGBA;

namespace rw
{
/**
 A colour of 8 bit red, green, blue and alpha components packed in a 32 bit word: red in the
 least significant byte, then green, blue and alpha (so the order in memory does not depend on
 the byte order of the host).
*/
class RGBA
{
public:
    /**
     \brief Constructs an uninitialized colour.
    */
    RGBA()
    {
    }

    /**
     \brief Constructs a colour from an RwRGBA.
     \param rgba  The colour.
    */
    explicit RGBA(RwRGBA rgba)
    {
        m_rgba  = (unsigned int)rgba.red   << 0;
        m_rgba |= (unsigned int)rgba.green << 8;
        m_rgba |= (unsigned int)rgba.blue  << 16;
        m_rgba |= (unsigned int)rgba.alpha << 24;
    }

    /**
     \brief Constructs a colour from its components.
     \param r  Red.
     \param g  Green.
     \param b  Blue.
     \param a  Alpha (opaque by default).
    */
    // 0x82EE2D90
    RGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 0xff)
    {
        m_rgba  = (unsigned int)r << 0;
        m_rgba |= (unsigned int)g << 8;
        m_rgba |= (unsigned int)b << 16;
        m_rgba |= (unsigned int)a << 24;
    }

    /**
     \brief Constructs a colour from an RwRGB and an alpha.
     \param rgb  The colour.
     \param a    Alpha (opaque by default).
    */
    RGBA(RwRGB rgb, unsigned char a = 0xff)
    {
        m_rgba  = (unsigned int)rgb.red   << 0;
        m_rgba |= (unsigned int)rgb.green << 8;
        m_rgba |= (unsigned int)rgb.blue  << 16;
        m_rgba |= (unsigned int)a         << 24;
    }

    /**
     \brief The colour as an RwRGBA.
    */
    RwRGBA GetRwRGBA() const
    {
        RwRGBA rgba;

        rgba.red   = (unsigned char)(m_rgba >>  0);
        rgba.green = (unsigned char)(m_rgba >>  8);
        rgba.blue  = (unsigned char)(m_rgba >> 16);
        rgba.alpha = (unsigned char)(m_rgba >> 24);

        return rgba;
    }

    /**
     \brief Sets the colour from an RwRGBA.
    */
    void Set(RwRGBA rgba)
    {
        m_rgba  = (unsigned int)rgba.red   << 0;
        m_rgba |= (unsigned int)rgba.green << 8;
        m_rgba |= (unsigned int)rgba.blue  << 16;
        m_rgba |= (unsigned int)rgba.alpha << 24;
    }

    // The setters clear their component and then OR in the new value.

    // 0x82EE2DB0
    unsigned char GetRed() const
    {
        return (unsigned char)(m_rgba >> 0);
    }

    // 0x837328F8
    void SetRed(unsigned char value)
    {
        m_rgba &= ~(0xff << 0);
        m_rgba |= ((unsigned int)value << 0);
    }

    // 0x82EE2DC0
    unsigned char GetGreen() const
    {
        return (unsigned char)(m_rgba >> 8);
    }

    // 0x83732918
    void SetGreen(unsigned char value)
    {
        m_rgba &= ~(0xff << 8);
        m_rgba |= ((unsigned int)value << 8);
    }

    // 0x82EE2DD8
    unsigned char GetBlue() const
    {
        return (unsigned char)(m_rgba >> 16);
    }

    // 0x83732938
    void SetBlue(unsigned char value)
    {
        m_rgba &= ~(0xff << 16);
        m_rgba |= ((unsigned int)value << 16);
    }

    // 0x82EE2DE8
    unsigned char GetAlpha() const
    {
        return (unsigned char)(m_rgba >> 24);
    }

    // 0x83732958
    void SetAlpha(unsigned char value)
    {
        m_rgba &= ~(0xff << 24);
        m_rgba |= ((unsigned int)value << 24);
    }

    bool operator==(const RGBA &other) const
    {
        return (m_rgba == other.m_rgba);
    }

private:
    unsigned int m_rgba;    ///< Red in bits 0-7, green 8-15, blue 16-23, alpha 24-31.
};

} // namespace rw

/// A colour of 16 bit red, green, blue and alpha components.
struct RwRGBA16Tag
{
    unsigned short red;
    unsigned short green;
    unsigned short blue;
    unsigned short alpha;
};
typedef struct RwRGBA16Tag RwRGBA16;

/// A colour of floating point red, green and blue components.
struct RwRGBRealTag
{
    float red;
    float green;
    float blue;
};
typedef struct RwRGBRealTag RwRGBReal;

/// A colour of floating point red, green, blue and alpha components.
struct RwRGBARealTag
{
    float red;
    float green;
    float blue;
    float alpha;

    bool operator==(const RwRGBARealTag &other) const
    {
        return red == other.red && green == other.green && blue == other.blue && alpha == other.alpha;
    }
};
typedef struct RwRGBARealTag RwRGBAReal;

namespace rw
{
/**
 A 2D point with coordinates of type TYPE.
*/
template <typename TYPE>
class Point2Template
{
public:
    /// Constructs an uninitialized point.
    Point2Template()
    {
    }

    Point2Template(TYPE x, TYPE y) : m_x(x), m_y(y)
    {
    }

    TYPE X() const
    {
        return m_x;
    }

    TYPE Y() const
    {
        return m_y;
    }

    TYPE GetX() const
    {
        return m_x;
    }

    TYPE GetY() const
    {
        return m_y;
    }

    void SetX(TYPE x)
    {
        m_x = x;
    }

    void SetY(TYPE y)
    {
        m_y = y;
    }

    void Set(TYPE x, TYPE y)
    {
        m_x = x;
        m_y = y;
    }

private:
    TYPE m_x;
    TYPE m_y;
};

typedef Point2Template<unsigned short> Point2_16;

// ***********************************************************************************************************
// Bit access, mutable pointers, status codes

/**
 The bits of a float, readable as an integer.
*/
union SplitBits
{
    float nReal;
    volatile int nInt;
    volatile unsigned int nUInt;
};

/**
 A pointer that may be read as const or non-const (to drop the const of a pointer without a cast).
*/
union MutablePointer
{
    const void *cptr;
    void *ptr;
};

/**
 This enumeration is used as a function's result values. It encapsulates API level
 error handling and status code.

 \enum STATUS_NA                  Not applicable.
 \enum STATUS_FAIL                The operation failed
 \enum STATUS_SUCCESS             The operation was successful.
*/
enum Status
{
    STATUS_NA = -2,

    STATUS_FAIL = false,
    STATUS_SUCCESS = true,

    STATUS_FORCEENUMSIZEINT = RWFORCEENUMSIZEINT
};

} // namespace rw

// The old (RenderWare 4.0) names of rw::SplitBits and rw::MutablePointer.
typedef rw::SplitBits RwSplitBits;
typedef rw::MutablePointer RwMutablePointer;

#endif // RW_CORE_BASE_OSTYPES_H
