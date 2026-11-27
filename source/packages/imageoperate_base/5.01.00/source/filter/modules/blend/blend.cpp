// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::Blend: blends a detail image into a base image in place, per mode for
/// A8R8G8B8 (VMX) and 128-bit float texels, converting other formats row by row through a memory pool.

#include "private_rectangle.h"
#include "rw/core/debug/debug.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/blend.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "source/private_vectorutil.h"
#include <eabase/eabase.h>
#include <string.h>

#if defined(EA_PLATFORM_XENON)
/// vperm controls that spread channel A, R, G or B of four A8R8G8B8 texels (second operand) into the
/// low byte of each word, the other bytes from byte 0 of the first operand (a zero vector).
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_AAAA = { { 0, 0, 0, 0x10u, 0, 0, 0, 0x14u, 0, 0, 0, 0x18u, 0, 0, 0, 0x1cu } };
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_RRRR = { { 0, 0, 0, 0x11u, 0, 0, 0, 0x15u, 0, 0, 0, 0x19u, 0, 0, 0, 0x1du } };
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_GGGG = { { 0, 0, 0, 0x12u, 0, 0, 0, 0x16u, 0, 0, 0, 0x1au, 0, 0, 0, 0x1eu } };
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_BBBB = { { 0, 0, 0, 0x13u, 0, 0, 0, 0x17u, 0, 0, 0, 0x1bu, 0, 0, 0, 0x1fu } };
/// vperm control that packs four texels from the low bytes of alpha/red and green/blue halfwords.
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_PACK_AR_GB_HALFWORD = { { 1, 9, 0x11u, 0x19u, 3, 0xbu, 0x13u, 0x1bu, 5, 0xdu, 0x15u, 0x1du, 7, 0xfu, 0x17u, 0x1fu } };
#else
/// (PC) The same controls; each word's bytes are stored reversed so that the union's vector, a raw
/// memory image here, has the console byte order (port/compat/README.md, SK8_VMX_BYTES_INIT).
/// vperm controls that spread channel A, R, G or B of four A8R8G8B8 texels (second operand) into the
/// low byte of each word, the other bytes from byte 0 of the first operand (a zero vector).
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_AAAA = { { SK8_VMX_BYTES_INIT(0, 0, 0, 0x10u, 0, 0, 0, 0x14u, 0, 0, 0, 0x18u, 0, 0, 0, 0x1cu) } };
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_RRRR = { { SK8_VMX_BYTES_INIT(0, 0, 0, 0x11u, 0, 0, 0, 0x15u, 0, 0, 0, 0x19u, 0, 0, 0, 0x1du) } };
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_GGGG = { { SK8_VMX_BYTES_INIT(0, 0, 0, 0x12u, 0, 0, 0, 0x16u, 0, 0, 0, 0x1au, 0, 0, 0, 0x1eu) } };
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_UNPACK_CHANNEL_BBBB = { { SK8_VMX_BYTES_INIT(0, 0, 0, 0x13u, 0, 0, 0, 0x17u, 0, 0, 0, 0x1bu, 0, 0, 0, 0x1fu) } };
/// vperm control that packs four texels from the low bytes of alpha/red and green/blue halfwords.
static rw::graphics::imageoperate::RwImOpVector4Uint8ArrayUnion PERMUTE_PACK_AR_GB_HALFWORD = { { SK8_VMX_BYTES_INIT(1, 9, 0x11u, 0x19u, 3, 0xbu, 0x13u, 0x1bu, 5, 0xdu, 0x15u, 0x1du, 7, 0xfu, 0x17u, 0x1fu) } };
#endif
static rw::graphics::imageoperate::RwImOpVector4Uint32ArrayUnion SIGN_REMOVE_MASK = { { 0xffu, 0xffu, 0xffu, 0xffu } };  ///< Low byte of each word (unused).

namespace rw {
namespace graphics {
namespace imageoperate {
/**
  \brief Blends a row of A8R8G8B8 texels (base 4-byte aligned) with BlendFunction, four at a time; the
         partial vectors at either end are merged into their aligned blocks. */
// 0x83457FA8: BlendPackedA8R8G8B8Row<&BlendIgnoreAlphaPackedA8R8G8B8>
// 0x83458198: BlendPackedA8R8G8B8Row<&BlendAlphaPackedA8R8G8B8>
// 0x834583F8: BlendPackedA8R8G8B8Row<&BlendCompositePackedA8R8G8B8>
// 0x83458658: BlendPackedA8R8G8B8Row<&BlendNormalMapPackedA8R8G8B8>
// 0x834588B8: BlendPackedA8R8G8B8Row<&BlendBurnPackedA8R8G8B8>
template <__vector4 (*BlendFunction)(const __vector4 &, const __vector4 &)>
void BlendPackedA8R8G8B8Row(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    rwASSERTM((reinterpret_cast<uintptr_t>(baseTexels) % 4) == 0, ("Starting base address must be 4 byte aligned"));

    const uintptr_t baseAddrUint = reinterpret_cast<uintptr_t>(baseTexels);
    const uintptr_t baseEndAddrUint = baseAddrUint + numTexels * 4;

    if (numTexels < 4)
    {
        // Fewer texels than a vector: blend one unaligned vector and store its words one by one,
        // rotated so that each word lines up with its address.
        const __vector4 detailTexels4 = LoadUnaligned(detailTexels, 0);
        const __vector4 baseTexels4 = LoadUnaligned(baseTexels, 0);
        const __vector4 result = BlendFunction(detailTexels4, baseTexels4);
        const __vector4 rotated = __vperm(result, result, __lvsr(baseTexels, 0));

        for (; numTexels != 0; --numTexels)
        {
            __stvewx(rotated, baseTexels, 0);
            baseTexels += 4;
        }
    }
    else
    {
        const uintptr_t backRemainingSize = baseEndAddrUint & 0xF;
        const uintptr_t frontUnalignedSize = (16 - (baseAddrUint & 0xF)) & 0xF;

        if (frontUnalignedSize != 0)
        {
            // Blend the first vector of texels and merge it into the aligned block that holds the
            // start of the row, after the bytes that come before the row.
            const __vector4 detailTexels4 = LoadUnaligned(detailTexels, 0);
            const __vector4 baseTexels4 = LoadUnaligned(baseTexels, 0);
            const __vector4 baseBlock = *reinterpret_cast<__vector4 *>(baseTexels);
            const __vector4 rotated = __vperm(baseBlock, baseBlock, __lvsl(baseTexels, 0));

            numTexels -= frontUnalignedSize >> 2;
            detailTexels += frontUnalignedSize;
            __stvx(__vperm(rotated, BlendFunction(detailTexels4, baseTexels4), __lvsr(baseTexels, 0)), baseTexels, 0);
            baseTexels += frontUnalignedSize;
        }

        while (numTexels >= 4)
        {
            const __vector4 detailTexels4 = LoadUnaligned(detailTexels, 0);
            numTexels -= 4;
            detailTexels += 16;
            const __vector4 baseTexels4 = *reinterpret_cast<__vector4 *>(baseTexels);
            __stvx(BlendFunction(detailTexels4, baseTexels4), baseTexels, 0);
            baseTexels += 16;
        }

        if (backRemainingSize != 0)
        {
            // Blend the last vector and keep the bytes of its block that come after the row.
            const __vector4 detailTexels4 = LoadUnaligned(detailTexels, 0);
            const __vector4 baseTexels4 = *reinterpret_cast<__vector4 *>(baseTexels);
            const __vector4 merged = __vperm(baseTexels4, BlendFunction(detailTexels4, baseTexels4), __lvsl(baseTexels, backRemainingSize));
            __stvx(__vperm(merged, merged, __lvsr(baseTexels, backRemainingSize)), baseTexels, 0);
        }
    }
}

/**
  \brief BLENDMODE_IGNOREALPHA on four packed A8R8G8B8 texels: the detail colors with the base alpha.
  \param detailTexels4  Four detail texels.
  \param baseTexels4    Four base texels.
  \return               The blended texels.
*/
// 0x83449B30
__vector4 BlendIgnoreAlphaPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4)
{
    // Byte 0 (alpha) of each texel from the base, bytes 1 to 3 (red, green, blue) from the detail.
#if defined(EA_PLATFORM_XENON)
    static const RwImOpVector4Uint8ArrayUnion permute = { {
        0x00, 0x11, 0x12, 0x13, 0x04, 0x15, 0x16, 0x17, 0x08, 0x19, 0x1a, 0x1b, 0x0c, 0x1d, 0x1e, 0x1f
    } };
#else
    static const RwImOpVector4Uint8ArrayUnion permute = { { SK8_VMX_BYTES_INIT(
        0x00, 0x11, 0x12, 0x13, 0x04, 0x15, 0x16, 0x17, 0x08, 0x19, 0x1a, 0x1b, 0x0c, 0x1d, 0x1e, 0x1f
    ) } };
#endif

    return __vperm(baseTexels4, detailTexels4, permute.vector);
}

/**
  \brief BLENDMODE_ALPHA on four packed A8R8G8B8 texels: the colors blended by the detail alpha
         (detail * alpha + base * (1 - alpha)), the base alpha kept.
  \param detailTexels4  Four detail texels.
  \param baseTexels4    Four base texels.
  \return               The blended texels.
*/
// 0x83449B50
__vector4 BlendAlphaPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4)
{
    static const __vector4 ONES = { 1.0f, 1.0f, 1.0f, 1.0f };
    static const __vector4 ONEOVER255 = { 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f };

    const __vector4 zero = __vspltisw(0);

    // Each channel of the four texels as a float per word.
    const __vector4 detailA = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector), 0);
    const __vector4 detailR = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 detailG = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 detailB = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);
    const __vector4 baseA = __vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector);
    const __vector4 baseR = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 baseG = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 baseB = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);

    const __vector4 alpha = __vmulfp(detailA, ONEOVER255);
    const __vector4 invAlpha = __vnmsubfp(detailA, ONEOVER255, ONES);

    const __vector4 red = __vmaddfp(invAlpha, baseR, __vmulfp(detailR, alpha));
    const __vector4 green = __vmaddfp(invAlpha, baseG, __vmulfp(detailG, alpha));
    const __vector4 blue = __vmaddfp(invAlpha, baseB, __vmulfp(detailB, alpha));

    const __vector4 alphaRed = __vpkuwum(baseA, __vctuxs(red, 0));
    const __vector4 greenBlue = __vpkuwum(__vctuxs(green, 0), __vctuxs(blue, 0));
    return __vperm(alphaRed, greenBlue, PERMUTE_PACK_AR_GB_HALFWORD.vector);
}

/**
  \brief BLENDMODE_COMPOSITE on four packed A8R8G8B8 texels: the detail composited over the base
         ("over" with both alphas); where the resulting alpha is 0 the base colors are kept.
  \param detailTexels4  Four detail texels.
  \param baseTexels4    Four base texels.
  \return               The blended texels.
*/
// 0x83449C18
__vector4 BlendCompositePackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4)
{
    static const __vector4 TWOFIVEFIVE = { 255.0f, 255.0f, 255.0f, 255.0f };
    static const __vector4 MINALPHA = { 0.0f, 0.0f, 0.0f, 0.0f };
    static const __vector4 ONES = { 1.0f, 1.0f, 1.0f, 1.0f };
    static const __vector4 ONEOVER255 = { 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f };

    const __vector4 zero = __vspltisw(0);

    const __vector4 detailA = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector), 0);
    const __vector4 detailR = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 detailG = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 detailB = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);
    const __vector4 baseA = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector), 0);
    const __vector4 baseR = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 baseG = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 baseB = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);

    const __vector4 detailAlpha = __vmulfp(detailA, ONEOVER255);
    const __vector4 baseAlpha = __vmulfp(baseA, ONEOVER255);
    const __vector4 invDetailAlpha = __vnmsubfp(detailA, ONEOVER255, ONES);

    // alpha = detailAlpha + baseAlpha * (1 - detailAlpha); each color is the alpha-weighted sum
    // divided by alpha (by its reciprocal estimate).
    const __vector4 alpha = __vmaddfp(invDetailAlpha, baseAlpha, detailAlpha);
    const __vector4 baseWeight = __vnmsubfp(detailAlpha, baseAlpha, baseAlpha);
    const __vector4 invAlpha = __vrefp(alpha);
    const __vector4 alphaIsPositive = __vcmpgtfp(alpha, MINALPHA);

    const __vector4 red = __vsel(baseR, __vmulfp(__vmaddfp(baseR, baseWeight, __vmulfp(detailR, detailAlpha)), invAlpha), alphaIsPositive);
    const __vector4 green = __vsel(baseG, __vmulfp(__vmaddfp(baseG, baseWeight, __vmulfp(detailG, detailAlpha)), invAlpha), alphaIsPositive);
    const __vector4 blue = __vsel(baseB, __vmulfp(__vmaddfp(baseB, baseWeight, __vmulfp(detailB, detailAlpha)), invAlpha), alphaIsPositive);

    const __vector4 alphaRed = __vpkuwum(__vctuxs(__vmulfp(alpha, TWOFIVEFIVE), 0), __vctuxs(red, 0));
    const __vector4 greenBlue = __vpkuwum(__vctuxs(green, 0), __vctuxs(blue, 0));
    return __vperm(alphaRed, greenBlue, PERMUTE_PACK_AR_GB_HALFWORD.vector);
}

/**
  \brief BLENDMODE_NORMALMAP on four packed A8R8G8B8 texels: the colors blended by the detail alpha
         as in BLENDMODE_ALPHA, then each (red, green, blue) scaled to length 255; the base alpha kept.
  \param detailTexels4  Four detail texels.
  \param baseTexels4    Four base texels.
  \return               The blended texels.
*/
// 0x83449D38
__vector4 BlendNormalMapPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4)
{
    static const __vector4 TWOFIVEFIVE = { 255.0f, 255.0f, 255.0f, 255.0f };
    static const __vector4 ONEOVER255 = { 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f };
    static const __vector4 ONES = { 1.0f, 1.0f, 1.0f, 1.0f };

    const __vector4 zero = __vspltisw(0);

    const __vector4 detailA = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector), 0);
    const __vector4 detailR = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 detailG = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 detailB = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);
    const __vector4 baseA = __vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector);
    const __vector4 baseR = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 baseG = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 baseB = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);

    const __vector4 invAlpha = __vnmsubfp(detailA, ONEOVER255, ONES);
    const __vector4 alpha = __vmulfp(detailA, ONEOVER255);

    const __vector4 red = __vmaddfp(detailR, alpha, __vmulfp(baseR, invAlpha));
    const __vector4 green = __vmaddfp(detailG, alpha, __vmulfp(baseG, invAlpha));
    const __vector4 blue = __vmaddfp(detailB, alpha, __vmulfp(baseB, invAlpha));

    // Scale to length 255 with the reciprocal square root estimate of the squared length.
    const __vector4 lengthSquared = __vmaddfp(blue, blue, __vmaddfp(green, green, __vmulfp(red, red)));
    const __vector4 scale = __vmulfp(__vrsqrtefp(lengthSquared), TWOFIVEFIVE);

    const __vector4 alphaRed = __vpkuwum(baseA, __vctuxs(__vmulfp(red, scale), 0));
    const __vector4 greenBlue = __vpkuwum(__vctuxs(__vmulfp(green, scale), 0), __vctuxs(__vmulfp(blue, scale), 0));
    return __vperm(alphaRed, greenBlue, PERMUTE_PACK_AR_GB_HALFWORD.vector);
}

/**
  \brief BLENDMODE_BURN on four packed A8R8G8B8 texels: the base colors scaled by the luminance of
         the detail (0.3 red + 0.59 green + 0.11 blue, as a fraction of 255); the base alpha kept.
  \param detailTexels4  Four detail texels.
  \param baseTexels4    Four base texels.
  \return               The blended texels.
*/
// 0x83449E30
__vector4 BlendBurnPackedA8R8G8B8(const __vector4 &detailTexels4, const __vector4 &baseTexels4)
{
    static const __vector4 LUMINANCEFACTORBLUE = { 0.11f / 255.0f, 0.11f / 255.0f, 0.11f / 255.0f, 0.11f / 255.0f };
    static const __vector4 LUMINANCEFACTORGREEN = { 0.59f / 255.0f, 0.59f / 255.0f, 0.59f / 255.0f, 0.59f / 255.0f };
    static const __vector4 LUMINANCEFACTORRED = { 0.3f / 255.0f, 0.3f / 255.0f, 0.3f / 255.0f, 0.3f / 255.0f };

    const __vector4 zero = __vspltisw(0);

    const __vector4 detailR = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 detailG = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 detailB = __vcfux(__vperm(zero, detailTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);
    const __vector4 baseA = __vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_AAAA.vector);
    const __vector4 baseR = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_RRRR.vector), 0);
    const __vector4 baseG = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_GGGG.vector), 0);
    const __vector4 baseB = __vcfux(__vperm(zero, baseTexels4, PERMUTE_UNPACK_CHANNEL_BBBB.vector), 0);

    const __vector4 luminance = __vmaddfp(detailB, LUMINANCEFACTORBLUE, __vmaddfp(detailG, LUMINANCEFACTORGREEN, __vmulfp(detailR, LUMINANCEFACTORRED)));

    const __vector4 alphaRed = __vpkuwum(baseA, __vctuxs(__vmulfp(baseR, luminance), 0));
    const __vector4 greenBlue = __vpkuwum(__vctuxs(__vmulfp(baseG, luminance), 0), __vctuxs(__vmulfp(baseB, luminance), 0));
    return __vperm(alphaRed, greenBlue, PERMUTE_PACK_AR_GB_HALFWORD.vector);
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

namespace {

/// The alpha from which BLENDMODE_ALPHATEST copies an 8-bit detail texel (128, half of 256).
const unsigned char AlphaTransparentThresh = 0x80;

#line 438
/**
  \brief BLENDMODE_OFF for A8R8G8B8 texels: copies the detail texels.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels (not overlapping the base texels).
  \param numTexels     The number of texels.
*/
// 0x83449EF8
inline void BlendTexelsModeOff(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    const unsigned int texelSize = 4;

    RwMemcpy(baseTexels, detailTexels, texelSize * numTexels);
}

/**
  \brief BLENDMODE_ALPHATEST for A8R8G8B8 texels: copies the detail texels whose alpha is at least
         128.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x83449F88
void BlendTexelsModeAlphaTest(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    const unsigned int texelSize = 4;

    for (; numTexels != 0; --numTexels)
    {
        // Byte 0 of a texel is its alpha.
        if (detailTexels[0] >= AlphaTransparentThresh)
        {
            *reinterpret_cast<uint32_t *>(baseTexels) = *reinterpret_cast<const uint32_t *>(detailTexels);
        }

        baseTexels += texelSize;
        detailTexels += texelSize;
    }
}

/// One 128-bit float texel (red, green, blue, alpha), copied as a whole.
struct Texel128F
{
    float r;
    float g;
    float b;
    float a;
};

#line 693
/**
  \brief BLENDMODE_OFF for 128-bit float texels: copies the detail texels.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels (not overlapping the base texels).
  \param numTexels     The number of texels.
*/
// 0x83449FC0
inline void BlendTexelsModeOff128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    const unsigned int texelSize = 16;

    RwMemcpy(baseTexels, detailTexels, texelSize * numTexels);
}

/**
  \brief BLENDMODE_ALPHATEST for 128-bit float texels: copies the detail texels whose alpha is at
         least 0.5.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x8344A050
void BlendTexelsModeAlphaTest128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    Texel128F *base = reinterpret_cast<Texel128F *>(baseTexels);
    const Texel128F *detail = reinterpret_cast<const Texel128F *>(detailTexels);

    for (unsigned int i = 0; i < numTexels; ++i)
    {
        if (detail->a >= 0.5f)
        {
            *base = *detail;
        }

        ++base;
        ++detail;
    }
}

/**
  \brief BLENDMODE_IGNOREALPHA for 128-bit float texels: copies the detail colors, keeping the base
         alpha.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x8344A1B0
void BlendTexelsModeIgnoreAlpha128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    float *base = reinterpret_cast<float *>(baseTexels);
    const float *detail = reinterpret_cast<const float *>(detailTexels);

    for (unsigned int i = 0; i < numTexels; ++i)
    {
        base[0] = detail[0];
        base[1] = detail[1];
        base[2] = detail[2];

        base += 4;
        detail += 4;
    }
}

/**
  \brief BLENDMODE_ALPHA for 128-bit float texels: the colors blended by the detail alpha
         (detail * alpha + base * (1 - alpha)), the base alpha kept.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x8344A290
void BlendTexelsModeAlpha128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    float *base = reinterpret_cast<float *>(baseTexels);
    const float *detail = reinterpret_cast<const float *>(detailTexels);

    for (unsigned int i = 0; i < numTexels; ++i)
    {
        const float alpha = detail[3];

        base[0] = detail[0] * alpha + base[0] * (1.0f - alpha);
        base[1] = base[1] * (1.0f - alpha) + alpha * detail[1];
        base[2] = detail[2] * alpha + base[2] * (1.0f - alpha);

        base += 4;
        detail += 4;
    }
}

/**
  \brief BLENDMODE_COMPOSITE for 128-bit float texels: the detail composited over the base ("over"
         with both alphas); where the resulting alpha is 0 the base colors are kept.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x8345E768
void BlendTexelsModeComposite128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    float *base = reinterpret_cast<float *>(baseTexels);
    const float *detail = reinterpret_cast<const float *>(detailTexels);

    for (unsigned int i = 0; i < numTexels; ++i)
    {
        const float detailAlpha = detail[3];
        const float invDetailAlpha = 1.0f - detailAlpha;
        const float baseAlpha = base[3];
        const float alpha = invDetailAlpha * baseAlpha + detailAlpha;

        base[3] = alpha;
        if (!rw::math::fpu::IsZero(alpha, rw::math::fpu::EPSILON))
        {
            const float invAlpha = 1.0f / alpha;

            base[0] = (base[0] * baseAlpha * invDetailAlpha + detail[0] * detailAlpha) * invAlpha;
            base[1] = (baseAlpha * base[1] * invDetailAlpha + detail[1] * detailAlpha) * invAlpha;
            base[2] = (base[2] * baseAlpha * invDetailAlpha + detail[2] * detailAlpha) * invAlpha;
        }

        base += 4;
        detail += 4;
    }
}

/**
  \brief BLENDMODE_NORMALMAP for 128-bit float texels: the colors blended by the detail alpha as in
         BLENDMODE_ALPHA, then normalized as a vector (red, green, blue); the base alpha kept.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x83470FB8
void BlendTexelsModeNormalMap128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    float *base = reinterpret_cast<float *>(baseTexels);
    const float *detail = reinterpret_cast<const float *>(detailTexels);

    for (; numTexels != 0; --numTexels)
    {
        const float alpha = detail[3];
        const float invAlpha = 1.0f - alpha;
        rw::math::vpu::Vector3 normal(detail[0] * alpha + base[0] * invAlpha,
                                      base[1] * invAlpha + detail[1] * alpha,
                                      detail[2] * alpha + base[2] * invAlpha);

        normal = rw::math::vpu::Normalize(normal);
        base[0] = normal.GetX();
        base[1] = normal.GetY();
        base[2] = normal.GetZ();

        base += 4;
        detail += 4;
    }
}

/**
  \brief BLENDMODE_BURN for 128-bit float texels: the base colors scaled by the luminance of the
         detail (0.3 red + 0.59 green + 0.11 blue); the base alpha kept.
  \param baseTexels    The base texels.
  \param detailTexels  The detail texels.
  \param numTexels     The number of texels.
*/
// 0x8344A460
void BlendTexelsModeBurn128F(unsigned char *baseTexels, const unsigned char *detailTexels, unsigned int numTexels, void * /* customData */)
{
    float *base = reinterpret_cast<float *>(baseTexels);
    const float *detail = reinterpret_cast<const float *>(detailTexels);

    for (unsigned int i = 0; i < numTexels; ++i)
    {
        const float luminance = detail[0] * 0.3f + (detail[2] * 0.11f + detail[1] * 0.59f);

        base[0] = base[0] * luminance;
        base[1] = luminance * base[1];
        base[2] = luminance * base[2];

        base += 4;
        detail += 4;
    }
}

/**
  \brief Blends the rows of a detail rectangle into the base image with a blend function.
  \param detailRect      The detail rectangle (its width is the texels per row, its height the rows).
  \param baseRowPtr      The first base row.
  \param baseRowBytes    The base pitch.
  \param detailRowPtr    The first detail row.
  \param detailRowBytes  The detail pitch.
  \param blendFunc       The blend function.
  \param customData      Passed to the blend function.
*/
// 0x8344A628
void BlendDetailRows(const rw::graphics::imageoperate::Rectangle &detailRect, unsigned char *baseRowPtr, unsigned int baseRowBytes, const unsigned char *detailRowPtr, unsigned int detailRowBytes, void (*blendFunc)(unsigned char *, const unsigned char *, unsigned int, void *), void *customData)
{
    const unsigned int numTexels = detailRect.Width();

    for (int y = detailRect.Top(); y < detailRect.Bottom(); ++y)
    {
        blendFunc(baseRowPtr, detailRowPtr, numTexels, customData);
        baseRowPtr += baseRowBytes;
        detailRowPtr += detailRowBytes;
    }
}

#line 986
/**
  \brief Blends the rows of a detail rectangle into the base image with a blend function, converting
         each detail row and each base row to the blend format first and the base row back after.
  \param detailRect         The detail rectangle (its width is the texels per row, its height the rows).
  \param baseRowPtr         The first base row.
  \param baseRowBytes       The base pitch.
  \param detailRowPtr       The first detail row.
  \param detailRowBytes     The detail pitch.
  \param convertFromDetail  Pixel mover from the detail format, or NULL to blend the detail rows as they are.
  \param detailRowMemPool   Memory for a converted detail row.
  \param convertFromBase    Pixel mover from the base format, or NULL to blend the base rows in place.
  \param convertToBase      Pixel mover back to the base format (NULL exactly when convertFromBase is).
  \param baseRowMemPool     Memory for a converted base row.
  \param blendFunc          The blend function.
  \param customData         Passed to the blend function.
*/
// 0x8344A6A0
void BlendDetailRowsConvert(const rw::graphics::imageoperate::Rectangle &detailRect, unsigned char *baseRowPtr, unsigned int baseRowBytes, const unsigned char *detailRowPtr, unsigned int detailRowBytes, int (*convertFromDetail)(void *, const void *, unsigned int), void *detailRowMemPool, int (*convertFromBase)(void *, const void *, unsigned int), int (*convertToBase)(void *, const void *, unsigned int), void *baseRowMemPool, void (*blendFunc)(unsigned char *, const unsigned char *, unsigned int, void *), void *customData)
{
    rwASSERTM((convertFromBase != 0 && convertToBase != 0) || (convertFromBase == 0 && convertToBase == 0), ("Both or neither of the base converters must be defined"));


    rwASSERTM((convertFromDetail == 0 || detailRowMemPool != 0), ("Detail conversion requested, must provide temporary memory pool"));


    rwASSERTM((convertFromBase == 0 || baseRowMemPool != 0), ("Base conversion requested, must provide temporary memory pool"));

    const unsigned int numTexels = detailRect.Width();

    for (int y = detailRect.Top(); y < detailRect.Bottom(); ++y)
    {
        const unsigned char *detailTexels;
        unsigned char *baseTexels;

        if (convertFromDetail != NULL)
        {
            convertFromDetail(detailRowMemPool, detailRowPtr, numTexels);
            detailTexels = static_cast<const unsigned char *>(detailRowMemPool);
        }
        else
        {
            detailTexels = detailRowPtr;
        }

        if (convertFromBase != NULL)
        {
            convertFromBase(baseRowMemPool, baseRowPtr, numTexels);
            baseTexels = static_cast<unsigned char *>(baseRowMemPool);
        }
        else
        {
            baseTexels = baseRowPtr;
        }

        blendFunc(baseTexels, detailTexels, numTexels, customData);

        if (convertToBase != NULL)
        {
            convertToBase(baseRowPtr, baseRowMemPool, detailRect.Width());
        }

        baseRowPtr += baseRowBytes;
        detailRowPtr += detailRowBytes;
    }
}

/// The blend function of each Blend::BlendMode for A8R8G8B8 texels (none for BLENDMODE_CUSTOM).
static void (*const gBlendFunctions[8])(unsigned char *, const unsigned char *, unsigned int, void *) = {
    BlendTexelsModeOff,
    BlendTexelsModeAlphaTest,
    rw::graphics::imageoperate::BlendPackedA8R8G8B8Row<&rw::graphics::imageoperate::BlendIgnoreAlphaPackedA8R8G8B8>,
    rw::graphics::imageoperate::BlendPackedA8R8G8B8Row<&rw::graphics::imageoperate::BlendAlphaPackedA8R8G8B8>,
    rw::graphics::imageoperate::BlendPackedA8R8G8B8Row<&rw::graphics::imageoperate::BlendCompositePackedA8R8G8B8>,
    rw::graphics::imageoperate::BlendPackedA8R8G8B8Row<&rw::graphics::imageoperate::BlendNormalMapPackedA8R8G8B8>,
    rw::graphics::imageoperate::BlendPackedA8R8G8B8Row<&rw::graphics::imageoperate::BlendBurnPackedA8R8G8B8>,
    NULL
};

/// The blend function of each Blend::BlendMode for 128-bit float texels (none for BLENDMODE_CUSTOM).
static void (*const gBlendFunctions128F[8])(unsigned char *, const unsigned char *, unsigned int, void *) = {
    BlendTexelsModeOff128F,
    BlendTexelsModeAlphaTest128F,
    BlendTexelsModeIgnoreAlpha128F,
    BlendTexelsModeAlpha128F,
    BlendTexelsModeComposite128F,
    BlendTexelsModeNormalMap128F,
    BlendTexelsModeBurn128F,
    NULL
};

/// The formats the blend filter blends directly (the others are converted to one of them).
static const rw::graphics::imageoperate::Image::Format BLENDSUPPORTEDFORMATS[4] = {
    rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8,
    rw::graphics::imageoperate::Image::FORMAT_A8B8G8R8,
    rw::graphics::imageoperate::Image::FORMAT_A32R32G32B32F,
    rw::graphics::imageoperate::Image::FORMAT_A32B32G32R32F
};
const int NUMBLENDSUPPORTEDFORMATS = sizeof(BLENDSUPPORTEDFORMATS) / sizeof(BLENDSUPPORTEDFORMATS[0]);

/// The About of the Blend filter (gBlendAbout): an official runtime filter that needs a memory pool
/// but no output image, for the BLENDSUPPORTEDFORMATS.
class BlendAbout : public rw::graphics::imageoperate::IFilterAbout
{
public:
    /// The filter takes a memory pool (GetMemoryPoolDescriptor gives its size).
    // 0x834710D0
    virtual bool RequiresMemoryPool() const
    {
        return true;
    }

    /// The filter blends in place.
    // 0x834710D8
    virtual bool RequiresOutputImage() const
    {
        return false;
    }

    /// An official filter for runtime use.
    // 0x834710E0
    virtual rw::graphics::imageoperate::IFilterAbout::Status GetStatus() const
    {
        return STATUS_OFFICIAL_RUNTIME;
    }

    /// Whether the filter blends type directly.
    // 0x834710E8
    virtual bool IsSupported(const rw::graphics::imageoperate::Image::Format &type) const
    {
        for (int i = 0; i < NUMBLENDSUPPORTEDFORMATS; ++i)
        {
            if (BLENDSUPPORTEDFORMATS[i] == type)
            {
                return true;
            }
        }

        return false;
    }

    /// The number of formats the filter blends directly.
    // 0x83471128
    virtual int GetNumImageTypes() const
    {
        return NUMBLENDSUPPORTEDFORMATS;
    }





































    /// The format at index of the formats the filter blends directly.
    // 0x83471130
    virtual rw::graphics::imageoperate::Image::Format GetImageType(int index) const
    {
        rwASSERT((index >= 0) && (index < NUMBLENDSUPPORTEDFORMATS));
        return BLENDSUPPORTEDFORMATS[index];
    }

    /// Destructor.
    // 0x8345EB00
    virtual ~BlendAbout()
    {
    }
};

// 0x841FBB40: dynamic initializer (registers the destructor with atexit)
BlendAbout gBlendAbout;

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the filter: position (0, 0), no detail image, BLENDMODE_OFF, A8R8G8B8 custom
         formats, no custom blend function or data.
*/
// 0x83471200
Blend::Blend()
: mX(0),
  mY(0),
  mBlendMode(BLENDMODE_OFF),
  mCustomDetailFormat(Image::FORMAT_A8R8G8B8),
  mCustomBaseFormat(Image::FORMAT_A8R8G8B8),
  mCustomBlendFunction(NULL),
  mCustomBlendData(NULL)
{
}

/**
  \brief Copy constructor (the detail image is shared, not owned).
*/
// 0x83471280
Blend::Blend(const Blend &other)
: mX(other.mX),
  mY(other.mY),
  mBlendMode(other.mBlendMode),
  mCustomDetailFormat(other.mCustomDetailFormat),
  mCustomBaseFormat(other.mCustomBaseFormat),
  mCustomBlendFunction(other.mCustomBlendFunction),
  mCustomBlendData(other.mCustomBlendData)
{
    mDetail = other.mDetail;
}

/**
  \brief Destructor.
*/
// 0x8344A8C0
Blend::~Blend()
{
}

/**
  \brief Assignment (the detail image is shared, not owned).
*/
// 0x8345EB68
Blend &Blend::operator=(const Blend &other)
{
    if (this != &other)
    {
        mX = other.mX;
        mY = other.mY;
        mDetail = other.mDetail;
        mBlendMode = other.mBlendMode;
        mCustomDetailFormat = other.mCustomDetailFormat;
        mCustomBaseFormat = other.mCustomBaseFormat;
        mCustomBlendFunction = other.mCustomBlendFunction;
        mCustomBlendData = other.mCustomBlendData;
    }

    return *this;
}

#line 1296
/**
  \brief Gives the memory pool Apply needs for image: none when the detail and base formats can be
         blended directly, else room for one detail row and one base row in the blend formats.
  \param desc   Receives the memory pool descriptor.
  \param image  The base image.
  \return       0, -1 when desc is NULL or a format cannot be converted, -3040 without a valid
                detail image.
*/
// 0x83471368
int Blend::GetMemoryPoolDescriptor(rw::ResourceDescriptor *desc, const Image &image)
{
    if (desc == NULL)
    {
        rwMESSAGE(("Desc must point to a valid image descriptor."));
        return -1;
    }
    if (!mDetail.IsValid())
    {
        rwMESSAGE(("The detail image has not been set to a valid image."));
        return -3040;
    }

    // Same supported format on both sides: blended directly, no memory needed.
    if ((mBlendMode != BLENDMODE_CUSTOM)
        && ((mDetail.GetFormat() == Image::FORMAT_A8R8G8B8 && image.GetFormat() == Image::FORMAT_A8R8G8B8)
            || (mDetail.GetFormat() == Image::FORMAT_A8B8G8R8 && image.GetFormat() == Image::FORMAT_A8B8G8R8)
            || (mDetail.GetFormat() == Image::FORMAT_A32B32G32R32F && image.GetFormat() == Image::FORMAT_A32B32G32R32F)
            || (mDetail.GetFormat() == Image::FORMAT_A32R32G32B32F && image.GetFormat() == Image::FORMAT_A32R32G32B32F)))
    {
        *desc = rw::ResourceDescriptor(0, 1);
        return 0;
    }
    else if ((mBlendMode == BLENDMODE_CUSTOM) && (mDetail.GetFormat() == mCustomDetailFormat) && (image.GetFormat() == mCustomBaseFormat))
    {
        *desc = rw::ResourceDescriptor(0, 1);
        return 0;
    }

    int result = 0;
    const unsigned int alignment = image.GetAlignment();
    unsigned int size = 0;
    Image::Format detailFormat = Image::FORMAT_A8R8G8B8;
    Image::Format baseFormat = Image::FORMAT_A8R8G8B8;

    if (image.GetDepth() > 32)
    {
        detailFormat = Image::FORMAT_A32B32G32R32F;
        baseFormat = Image::FORMAT_A32B32G32R32F;
    }

    if (mBlendMode == BLENDMODE_CUSTOM)
    {
        detailFormat = mCustomDetailFormat;
        baseFormat = mCustomBaseFormat;
    }

    if (mDetail.GetFormat() != detailFormat)
    {
        if (Convert::PixelMoverExists(mDetail.GetFormat(), detailFormat))
        {
            size = rw::SizeAlign((mDetail.GetWidth() * ImageFormatInfo::GetDepth(detailFormat)) >> 3, alignment);
        }
        else
        {
#line 1372
            rwMESSAGE(("Failed to convert detail image to intermediate format."));
            result = -1;
        }
    }

    if (image.GetFormat() != baseFormat)
    {
        if (Convert::PixelMoverExists(image.GetFormat(), baseFormat) && Convert::PixelMoverExists(baseFormat, image.GetFormat()))
        {
            size += rw::SizeAlign((image.GetWidth() * ImageFormatInfo::GetDepth(baseFormat)) >> 3, alignment);
        }
        else
        {


            rwMESSAGE(("Failed to convert base image to intermediate format."));
            result = -1;
        }
    }

    *desc = rw::ResourceDescriptor(size, alignment);

    return result;
}

/**
  \brief Gives the filter's About.
*/
// 0x8344A8C8
const IFilterAbout &Blend::About() const
{
    return gBlendAbout;
}





























/**
  \brief Blends the detail image into image at (mX, mY), clipped to image, slice by slice.
  \param image       The base image, blended in place.
  \param memoryPool  Memory for the converted rows (GetMemoryPoolDescriptor), used only when the
                     formats need converting.
  \return            0 or a lock result; -3000 for an invalid base image, -3040 for an invalid
                     detail image or blend mode, -3010 when both images share the pixel buffer,
                     -3050 without a memory pool, -3060 when a format cannot be converted.
*/
// 0x834716E0
int Blend::Apply(Image &image, const rw::Resource &memoryPool)
{
    typedef int PixelMoverFunction(void *, const void *, unsigned int);

    Image::Format detailConvertedFormat = Image::FORMAT_A8R8G8B8;
    Image::Format baseConvertedFormat = Image::FORMAT_A8R8G8B8;
    Rectangle detailRect;
    PixelMoverFunction *pixelMoverFromDetail = NULL;
    PixelMoverFunction *pixelMoverFromBase = NULL;
    PixelMoverFunction *pixelMoverToBase = NULL;

    if (!image.IsValid())
    {
        rwMESSAGE(("Attempt to blend to a non-existent base image"));
        return -3000;
    }
    if (!mDetail.IsValid())
    {
        rwMESSAGE(("Attempt to blend from a non-existent detail image"));
        return -3040;
    }
    if (mDetail.GetPixelBuffer() == image.GetPixelBuffer())
    {
        rwMESSAGE(("Can't use the base image pixel data as the detail image"));
        return -3010;
    }
    if ((mBlendMode < BLENDMODE_OFF) || (mBlendMode >= BLENDMODE_INTERNALNUMMODES))
    {
        rwMESSAGE(("Invalid blending mode"));
        return -3040;
    }
    if ((mBlendMode == BLENDMODE_CUSTOM) && (mCustomBlendFunction == NULL))
    {
        rwMESSAGE(("A custom blend mode was specified, but the custom blend function wasn't provided"));
        return -3040;
    }

    // The rows are converted unless both images are in a format the mode blends directly.
    bool conversionRequired;
    if (mBlendMode != BLENDMODE_CUSTOM)
    {
        conversionRequired = !((mDetail.GetFormat() == Image::FORMAT_A8R8G8B8 && image.GetFormat() == Image::FORMAT_A8R8G8B8)
                                 || (mDetail.GetFormat() == Image::FORMAT_A8B8G8R8 && image.GetFormat() == Image::FORMAT_A8B8G8R8)
                                 || (mDetail.GetFormat() == Image::FORMAT_A32B32G32R32F && image.GetFormat() == Image::FORMAT_A32B32G32R32F)
                                 || (mDetail.GetFormat() == Image::FORMAT_A32R32G32B32F && image.GetFormat() == Image::FORMAT_A32R32G32B32F));
    }
    else
    {
        conversionRequired = !((mDetail.GetFormat() == mCustomDetailFormat) && (image.GetFormat() == mCustomBaseFormat));
    }

    if (conversionRequired)
    {
        if (mBlendMode == BLENDMODE_CUSTOM)
        {
            detailConvertedFormat = mCustomDetailFormat;
            baseConvertedFormat = mCustomBaseFormat;
        }

        if (memoryPool.GetMemoryResource() == NULL)
        {
#line 1508
            rwMESSAGE(("Memory pool is NULL, but is needed for temporary conversion memory"));
            return -3050;
        }

        if (image.GetDepth() > 32)
        {
            detailConvertedFormat = Image::FORMAT_A32B32G32R32F;
            baseConvertedFormat = Image::FORMAT_A32B32G32R32F;
        }

        if (mDetail.GetFormat() != detailConvertedFormat)
        {
            pixelMoverFromDetail = Convert::FindPixelMover(mDetail.GetFormat(), detailConvertedFormat);
            if (pixelMoverFromDetail == NULL)
            {


                rwMESSAGE(("No pixel mover from detail image format"));
                return -3060;
            }
        }

        if (image.GetFormat() != baseConvertedFormat)
        {
            pixelMoverFromBase = Convert::FindPixelMover(image.GetFormat(), baseConvertedFormat);
            pixelMoverToBase = Convert::FindPixelMover(baseConvertedFormat, image.GetFormat());
            if ((pixelMoverFromBase == NULL) || (pixelMoverToBase == NULL))
            {

                rwMESSAGE(("No conversions to intermediate format and back"));
                return -3060;
            }
        }
    }

    const unsigned int baseWidth = image.GetWidth();
    const unsigned int baseHeight = image.GetHeight();

    // The part of the detail image that lies on the base image, in detail coordinates, and the
    // base position of its first texel.
    detailRect.SetRect(0, 0, mDetail.GetWidth(), mDetail.GetHeight());
    detailRect.ClipToRectangle(Rectangle(-mX, -mY, baseWidth, baseHeight));

    int originX = mX;
    int originY = mY;
    Rectangle(0, 0, baseWidth, baseHeight).ClipPoint(originX, originY);

    Image::Locked baseLock;
    int result = image.Lock(Image::LOCK_READWRITE, baseLock, 0, Image::CUBEFACES_FIRST);
    if (result < 0)
    {
        return result;
    }

    Image::Locked detailLock;
    result = mDetail.Lock(Image::LOCK_READ, detailLock, 0, Image::CUBEFACES_FIRST);
    if (result < 0)
    {
        // Unlocks the detail image with the base image's lock (it clears the detail image's write
        // lock flag when the base lock is a write lock).
        mDetail.Unlock(baseLock);
        return result;
    }

    const unsigned int numSlices = rw::math::fpu::Min(baseLock.volumeDepth, detailLock.volumeDepth);

    Blend::BlendTexelsFunction *blendModeFunction;
    if (image.GetDepth() <= 32)
    {
        blendModeFunction = gBlendFunctions[mBlendMode];
    }
    else if (image.GetDepth() == 128)
    {
        blendModeFunction = gBlendFunctions128F[mBlendMode];
    }
    else
    {
        blendModeFunction = NULL;
    }

    for (unsigned int slice = 0; slice < numSlices; ++slice)
    {
        unsigned char *baseRowPtr = static_cast<unsigned char *>(baseLock.pixels) + slice * baseLock.sliceOffset
                                    + originY * baseLock.pitch + ((image.GetDepth() * originX) >> 3);
        const unsigned char *detailRowPtr = static_cast<const unsigned char *>(detailLock.pixels) + slice * detailLock.sliceOffset
                                            + detailRect.Top() * detailLock.pitch + ((mDetail.GetDepth() * detailRect.Left()) >> 3);

        if (!conversionRequired)
        {
#line 1628
            rwASSERT(mBlendMode >= 0 && mBlendMode < BLENDMODE_INTERNALNUMMODES);
            Blend::BlendTexelsFunction *blendFunc = (mBlendMode == BLENDMODE_CUSTOM) ? mCustomBlendFunction : blendModeFunction;

            BlendDetailRows(detailRect, baseRowPtr, baseLock.pitch, detailRowPtr, detailLock.pitch, blendFunc, mCustomBlendData);
        }
        else
        {
            // The memory pool holds the converted detail row, then the converted base row.
            void *detailRowMemPool = NULL;
            unsigned int detailRowBytes = 0;
            void *baseRowMemPool = NULL;

            if (pixelMoverFromDetail != NULL)
            {
                detailRowBytes = (detailRect.Width() * ImageFormatInfo::GetDepth(detailConvertedFormat)) >> 3;
                detailRowMemPool = memoryPool.GetMemoryResource();
            }

            if (pixelMoverFromBase != NULL)
            {
                baseRowMemPool = static_cast<unsigned char *>(memoryPool.GetMemoryResource()) + rw::SizeAlign(detailRowBytes, image.GetAlignment());
            }

#line 1663
            rwASSERT(mBlendMode >= 0 && mBlendMode < BLENDMODE_INTERNALNUMMODES);
            Blend::BlendTexelsFunction *blendFunc = (mBlendMode == BLENDMODE_CUSTOM) ? mCustomBlendFunction : blendModeFunction;

            BlendDetailRowsConvert(detailRect, baseRowPtr, baseLock.pitch, detailRowPtr, detailLock.pitch,
                                   pixelMoverFromDetail, detailRowMemPool, pixelMoverFromBase, pixelMoverToBase, baseRowMemPool,
                                   blendFunc, mCustomBlendData);
        }
    }

    image.Unlock(baseLock);
    mDetail.Unlock(detailLock);

    return result;
}

/**
  \brief Gets the x position of the detail image on the base image.
*/
// 0x8344A8D8
int Blend::GetX() const
{
    return mX;
}

/**
  \brief Gets the y position of the detail image on the base image.
*/
// 0x8344A8E0
int Blend::GetY() const
{
    return mY;
}

/**
  \brief Gets the detail image.
*/
// 0x8344A8E8
const Image &Blend::GetDetailImage() const
{
    return mDetail;
}

/**
  \brief Gets the blend mode.
*/
// 0x8344A8F0
const Blend::BlendMode &Blend::GetBlendMode() const
{
    return mBlendMode;
}

/**
  \brief Gets the detail format of BLENDMODE_CUSTOM.
*/
// 0x8344A8F8
Image::Format Blend::GetCustomDetailFormat() const
{
    return mCustomDetailFormat;
}

/**
  \brief Gets the base format of BLENDMODE_CUSTOM.
*/
// 0x8344A900
Image::Format Blend::GetCustomBaseFormat() const
{
    return mCustomBaseFormat;
}

/**
  \brief Gets the blend function of BLENDMODE_CUSTOM.
*/
// 0x8344A908
Blend::BlendTexelsFunction *Blend::GetCustomBlendFunction() const
{
    return mCustomBlendFunction;
}

/**
  \brief Gets the data passed to the custom blend function.
*/
// 0x8344A910
void *Blend::GetCustomBlendData() const
{
    return mCustomBlendData;
}

/**
  \brief Sets the x position of the detail image on the base image.
  \return  0.
*/
// 0x8344A918
int Blend::SetX(int x)
{
    mX = x;
    return 0;
}

/**
  \brief Sets the y position of the detail image on the base image.
  \return  0.
*/
// 0x8344A928
int Blend::SetY(int y)
{
    mY = y;
    return 0;
}

/**
  \brief Sets the detail image (shared, not owned).
  \return  0.
*/
// 0x8345EBF0
int Blend::SetDetailImage(const Image &detailImage)
{
    mDetail = detailImage;
    return 0;
}

/**
  \brief Sets the blend mode.
  \return  0.
*/
// 0x8344A938
int Blend::SetBlendMode(const Blend::BlendMode &blendMode)
{
    mBlendMode = blendMode;
    return 0;
}

/**
  \brief Sets the detail and base formats of BLENDMODE_CUSTOM (the rows are converted to them).
*/
// 0x8344A950
void Blend::SetCustomBlendFormats(Image::Format detailFormat, Image::Format baseFormat)
{
    mCustomBaseFormat = baseFormat;
    mCustomDetailFormat = detailFormat;
}

/**
  \brief Sets the blend function of BLENDMODE_CUSTOM.
*/
// 0x8344A960
void Blend::SetCustomBlendFunction(void (*blendFunction)(unsigned char *, const unsigned char *, unsigned int, void *))
{
    mCustomBlendFunction = blendFunction;
}

/**
  \brief Sets the data passed to the custom blend function.
*/
// 0x8344A968
void Blend::SetCustomBlendData(void *customData)
{
    mCustomBlendData = customData;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

// No PDB source line; formerly in the generator's copy of the unit file (bb_runtime.imageoperatebase.cpp).
/// 1/255: scales an 8-bit channel to [0, 1] (.rdata 0x8234FFD4). The binary has a second constant
/// of this name at 0x82355268, next to boundPadding (maprectangle.cpp's, in rw::graphics::imageoperate).
static const float OneOver255 = 0.00392156886f;

/// The transparency threshold for alpha, 0.5 (the 128 of its name as a fraction of 256; .data
/// 0x84492E7C).
static const float AlphaTransparentThresh128F = 0.5f;
