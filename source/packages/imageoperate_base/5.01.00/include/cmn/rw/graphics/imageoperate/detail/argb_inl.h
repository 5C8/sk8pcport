// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::ArgbTemplate: a colour of alpha, red, green and blue channels (8 bit,
/// 16 bit or float) with conversions to and from the RenderWare colour types, luminance and YUV;
/// and its inline members.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_ARGB_INL_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_ARGB_INL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/math/fpu/scalar.h"
#include "rw/graphics/imageoperate/argb.h"

namespace rw {
namespace graphics {

struct RwHSV;
struct RwYUV;

namespace imageoperate {

/// The storage of an ArgbTemplate: the four channels, overlaid with the whole colour as one
/// integer U of the same size. In memory the channels run blue, green, red, alpha.
template <typename T, typename U>
struct ArgbMembers
{
    union
    {
        struct
        {
            T mB;
            T mG;
            T mR;
            T mA;
        } mData;

        U mUIntData;
    };
};

#if defined(EA_PLATFORM_XENON)
/// 8 bit channels run alpha, red, green, blue in memory, so that mUIntData reads 0xAARRGGBB on this
/// big-endian platform.
template <>
struct ArgbMembers<unsigned char, unsigned int>
{
    union
    {
        struct
        {
            unsigned char mA;
            unsigned char mR;
            unsigned char mG;
            unsigned char mB;
        } mData;

        unsigned int mUIntData;
    };
};
#else
// PC (little-endian): the general template above (blue, green, red, alpha in memory) is what makes
// mUIntData read 0xAARRGGBB, the value the pixel movers and the VMX kernels (texel = one word,
// alpha in its top byte) work on; it is also the D3D A8R8G8B8 / DXGI B8G8R8A8 memory layout of
// locked textures. port/compat/README.md, byte-view audit.
#endif

/// A colour of four channels of type T whose full intensity is N, also readable as one integer U.
/// The game has ArgbTemplate<unsigned char, unsigned int, 255> (the common 8888 colour),
/// <unsigned short, unsigned __int64, 65535> and <float, rw::int128_t, 1>.
template <typename T, typename U, int N>
class ArgbTemplate : private ArgbMembers<T, U>
{
    typedef T ChannelType;
    typedef U UIntType;
public:
    static const T OpaqueAlpha;

    ArgbTemplate(const ArgbTemplate<T, U, N> &other);

    ArgbTemplate(T alpha, T red, T green, T blue);

    ArgbTemplate(const U &uintargb);

    ArgbTemplate();

    ~ArgbTemplate();

    bool IsTransparent() const;

    U AsUInt() const;

    RwRGBTag AsRGB() const;

    RwRGBATag AsRGBA() const;

    RwRGBA16Tag AsRGBA16() const;

    RwRGBRealTag AsRGBReal() const;

    RwRGBARealTag AsRGBAReal() const;

    unsigned char AsL8() const;

    unsigned short AsL16() const;

    float AsL32F() const;

    rw::graphics::RwHSV AsHSV() const;

    rw::graphics::RwYUV AsYUV() const;

    T GetA() const;

    T GetR() const;

    T GetG() const;

    T GetB() const;

    void Get(T *alpha, T *red, T *green, T *blue) const;

    void FromUInt(const U &uintargb);

    void FromRGB(const RwRGBTag &texel);

    void FromRGBA(const RwRGBATag &texel);

    void FromRGBA16(const RwRGBA16Tag &texel);

    void FromRGBReal(const RwRGBRealTag &texel);

    void FromRGBAReal(const RwRGBARealTag &texel);

    void FromL8(const unsigned char &luminance);

    void FromL16(const unsigned short &luminance);

    void FromL32F(const float &luminance);

    void FromHSV(const rw::graphics::RwHSV &texel);

    void FromYUV(const rw::graphics::RwYUV &texel);

    void SetA(const T &alpha);

    void SetR(const T &red);

    void SetG(const T &green);

    void SetB(const T &blue);

    void Set(const T &alpha, const T &red, const T &green, const T &blue);

    ArgbTemplate<T, U, N> &operator=(const ArgbTemplate<T, U, N> &argb);

    bool operator==(const ArgbTemplate<T, U, N> &argb) const;

    bool operator!=(const ArgbTemplate<T, U, N> &argb) const;

    ArgbTemplate<T, U, N> operator*(float scale) const;

    ArgbTemplate<T, U, N> operator*(const ArgbTemplate<T, U, N> &argb) const;

    ArgbTemplate<T, U, N> operator+(const ArgbTemplate<T, U, N> &argb) const;
};

/// The alpha of an opaque colour: full intensity.
template <typename T, typename U, int N>
const T ArgbTemplate<T, U, N>::OpaqueAlpha = static_cast<T>(N);

/**
  \brief Constructs a dim grey: every channel, alpha included, at 0.4 of full intensity.
*/
// 0x83457990: ArgbTemplate<unsigned char, unsigned int, 255> (0x66 in every channel)
// 0x83457D48: ArgbTemplate<unsigned short, unsigned __int64, 65535> (0x6666)
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N>::ArgbTemplate()
{
    // The float instance has no code in the game; 0.4 * N is the value the two integer ones store.
    this->mData.mA = static_cast<T>(N * 0.4f);
    this->mData.mR = static_cast<T>(N * 0.4f);
    this->mData.mG = static_cast<T>(N * 0.4f);
    this->mData.mB = static_cast<T>(N * 0.4f);
}

/**
  \brief Constructs a colour from its integer form.
  \param uintargb  The colour as one integer (0xAARRGGBB for 8 bit channels).
*/
// 0x83457980: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N>::ArgbTemplate(const U &uintargb)
{
    this->mUIntData = uintargb;
}

/**
  \brief Copies a colour.
  \param other  The colour to copy.
*/
// 0x83457970: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N>::ArgbTemplate(const ArgbTemplate<T, U, N> &other)
{
    this->mUIntData = other.mUIntData;
}

/**
  \brief Constructs a colour from its channels.
  \param alpha  The alpha channel.
  \param red    The red channel.
  \param green  The green channel.
  \param blue   The blue channel.
*/
// 0x82EEE880: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N>::ArgbTemplate(T alpha, T red, T green, T blue)
{
    this->mData.mA = alpha;
    this->mData.mR = red;
    this->mData.mG = green;
    this->mData.mB = blue;
}

/**
  \brief Destroys the colour (nothing to release).
*/
// 0x82EEE8A0: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457D60: ArgbTemplate<unsigned short, unsigned __int64, 65535>
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N>::~ArgbTemplate()
{
}

/**
  \brief Gets the colour as one integer.
  \return  The colour (0xAARRGGBB for 8 bit channels).
*/
// 0x834579A8: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline U ArgbTemplate<T, U, N>::AsUInt() const
{
    return this->mUIntData;
}

/**
  \brief Gets the colour as 8 bit red, green and blue (alpha is dropped).
  \return  The colour, each channel scaled from [0, N] to [0, 255].
*/
// 0x8345AE90: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline RwRGBTag ArgbTemplate<T, U, N>::AsRGB() const
{
    RwRGBTag rgb;

    rgb.red = static_cast<unsigned char>(this->mData.mR * (255.0f / N));
    rgb.green = static_cast<unsigned char>(this->mData.mG * (255.0f / N));
    rgb.blue = static_cast<unsigned char>(this->mData.mB * (255.0f / N));
    return rgb;
}

/**
  \brief Gets the colour as 8 bit red, green and blue (alpha is dropped): the channels as they are.
  \return  The colour.
*/
// 0x83444B98
template <>
inline RwRGBTag ArgbTemplate<unsigned char, unsigned int, 255>::AsRGB() const
{
    RwRGBTag rgb;

    rgb.red = mData.mR;
    rgb.green = mData.mG;
    rgb.blue = mData.mB;
    return rgb;
}

/**
  \brief Gets the colour as 16 bit red, green, blue and alpha: the channels as they are.
  \return  The colour.
*/
// 0x83444BB8
template <>
inline RwRGBA16Tag ArgbTemplate<unsigned short, unsigned __int64, 65535>::AsRGBA16() const
{
    RwRGBA16Tag rgba;

    rgba.red = mData.mR;
    rgba.green = mData.mG;
    rgba.blue = mData.mB;
    rgba.alpha = mData.mA;
    return rgba;
}

/**
  \brief Gets the colour as float red, green, blue and alpha.
  \return  The colour, each channel scaled from [0, N] to [0, 1].
*/
// 0x834579B0: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline RwRGBARealTag ArgbTemplate<T, U, N>::AsRGBAReal() const
{
    RwRGBARealTag rgba;

    rgba.red = this->mData.mR * (1.0f / N);
    rgba.green = this->mData.mG * (1.0f / N);
    rgba.blue = this->mData.mB * (1.0f / N);
    rgba.alpha = this->mData.mA * (1.0f / N);
    return rgba;
}

/**
  \brief Gets the luminance of the colour as 8 bits: 0.30 red + 0.59 green + 0.11 blue, in 8.8
         fixed point from the 8 bit colour, rounded.
  \return  The luminance.
*/
// 0x83457A30: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x8346BFE0: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline unsigned char ArgbTemplate<T, U, N>::AsL8() const
{
    const RwRGBTag rgb = AsRGB();

    return static_cast<unsigned char>((77 * rgb.red + 151 * rgb.green + 28 * rgb.blue + 128) >> 8);
}

/**
  \brief Gets the luminance of the colour as 16 bits: 0.30 red + 0.59 green + 0.11 blue, in 16.16
         fixed point from the 16 bit colour, rounded.
  \return  The luminance.
*/
// 0x83457D68: ArgbTemplate<unsigned short, unsigned __int64, 65535>
template <typename T, typename U, int N>
inline unsigned short ArgbTemplate<T, U, N>::AsL16() const
{
    const RwRGBA16Tag rgba = AsRGBA16();

    // The sum passes INT_MAX for bright colours; the 16 bits kept after the shift are still right.
    return static_cast<unsigned short>((19661 * rgba.red + 38666 * rgba.green + 7209 * rgba.blue + 32768) >> 16);
}

/**
  \brief Gets the colour as YUV (alpha is dropped).
  \return  The colour, converted from its 8 bit RGB form.
*/
// 0x83457A60: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x8346C048: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline rw::graphics::RwYUV ArgbTemplate<T, U, N>::AsYUV() const
{
    rw::graphics::RwYUV yuv;

    RGBToYUV(&yuv, AsRGB());
    return yuv;
}

/**
  \brief Gets the alpha channel.
  \return  The alpha channel.
*/
// 0x83457AB0: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457E00: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline T ArgbTemplate<T, U, N>::GetA() const
{
    return this->mData.mA;
}

/**
  \brief Gets the red channel.
  \return  The red channel.
*/
// 0x83457AB8: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DA8: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457E08: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline T ArgbTemplate<T, U, N>::GetR() const
{
    return this->mData.mR;
}

/**
  \brief Gets the green channel.
  \return  The green channel.
*/
// 0x83457AC0: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DB0: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457E10: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline T ArgbTemplate<T, U, N>::GetG() const
{
    return this->mData.mG;
}

/**
  \brief Gets the blue channel.
  \return  The blue channel.
*/
// 0x83457AC8: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DB8: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457E18: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline T ArgbTemplate<T, U, N>::GetB() const
{
    return this->mData.mB;
}

/**
  \brief Sets the colour from its integer form.
  \param uintargb  The colour as one integer (0xAARRGGBB for 8 bit channels).
*/
// 0x83457AD0: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::FromUInt(const U &uintargb)
{
    this->mUIntData = uintargb;
}

/**
  \brief Sets red, green and blue from an 8 bit colour (alpha is left as it is).
  \param texel  The colour.
*/
// 0x83444BE0
template <>
inline void ArgbTemplate<unsigned char, unsigned int, 255>::FromRGB(const RwRGBTag &texel)
{
    mData.mR = texel.red;
    mData.mG = texel.green;
    mData.mB = texel.blue;
}

/**
  \brief Sets the colour from float red, green, blue and alpha.
  \param texel  The colour; each component is scaled from [0, 1] to [0, N] and clamped to that range.
*/
// 0x83457AE0: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457E20: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::FromRGBAReal(const RwRGBARealTag &texel)
{
    this->mData.mR = static_cast<T>(rw::math::fpu::Clamp(texel.red * N, 0.0f, static_cast<float>(N)));
    this->mData.mG = static_cast<T>(rw::math::fpu::Clamp(texel.green * N, 0.0f, static_cast<float>(N)));
    this->mData.mB = static_cast<T>(rw::math::fpu::Clamp(texel.blue * N, 0.0f, static_cast<float>(N)));
    this->mData.mA = static_cast<T>(rw::math::fpu::Clamp(texel.alpha * N, 0.0f, static_cast<float>(N)));
}

/**
  \brief Sets red, green and blue from a YUV colour (alpha is left as it is).
  \param texel  The colour.
*/
// 0x83481210: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::FromYUV(const rw::graphics::RwYUV &texel)
{
    RwRGBTag rgb;

    YUVToRGB(&rgb, texel);
    FromRGB(rgb);
}

/**
  \brief Sets the alpha channel.
  \param alpha  The alpha channel.
*/
// 0x83457B98: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DC0: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457E98: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::SetA(const T &alpha)
{
    this->mData.mA = alpha;
}

/**
  \brief Sets the red channel.
  \param red  The red channel.
*/
// 0x83457BA8: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DD0: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457EA8: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::SetR(const T &red)
{
    this->mData.mR = red;
}

/**
  \brief Sets the green channel.
  \param green  The green channel.
*/
// 0x83457BB8: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DE0: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457EB8: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::SetG(const T &green)
{
    this->mData.mG = green;
}

/**
  \brief Sets the blue channel.
  \param blue  The blue channel.
*/
// 0x83457BC8: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457DF0: ArgbTemplate<unsigned short, unsigned __int64, 65535>
// 0x83457EC8: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::SetB(const T &blue)
{
    this->mData.mB = blue;
}

/**
  \brief Sets all four channels.
  \param alpha  The alpha channel.
  \param red    The red channel.
  \param green  The green channel.
  \param blue   The blue channel.
*/
// 0x83457BD8: ArgbTemplate<unsigned char, unsigned int, 255>
// 0x83457ED8: ArgbTemplate<float, rw::int128_t, 1>
template <typename T, typename U, int N>
inline void ArgbTemplate<T, U, N>::Set(const T &alpha, const T &red, const T &green, const T &blue)
{
    this->mData.mA = alpha;
    this->mData.mR = red;
    this->mData.mG = green;
    this->mData.mB = blue;
}

/**
  \brief Assigns another colour.
  \param argb  The colour to copy.
  \return      This colour.
*/
// 0x83457C00: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N> &ArgbTemplate<T, U, N>::operator=(const ArgbTemplate<T, U, N> &argb)
{
    if (&argb != this)
    {
        this->mUIntData = argb.mUIntData;
    }

    return *this;
}

/**
  \brief Scales the colour channels (alpha is kept).
  \param scale  The factor.
  \return       The scaled colour, each channel clamped to [0, N].
*/
// 0x83457C18: ArgbTemplate<unsigned char, unsigned int, 255>
template <typename T, typename U, int N>
inline ArgbTemplate<T, U, N> ArgbTemplate<T, U, N>::operator*(float alpha) const
{
    ArgbTemplate<T, U, N> result;

    result.mData.mA = this->mData.mA;

    // The products are converted to the channel type before the clamp, as in the game's code (so
    // an 8 bit product past 255 wraps instead of saturating).
    const float red = static_cast<T>(this->mData.mR * alpha);
    const float green = static_cast<T>(this->mData.mG * alpha);
    const float blue = static_cast<T>(this->mData.mB * alpha);

    result.mData.mR = static_cast<T>((red > N) ? N : ((red < 0.0f) ? 0.0f : red));
    result.mData.mG = static_cast<T>((green > N) ? N : ((green < 0.0f) ? 0.0f : green));
    result.mData.mB = static_cast<T>((blue > N) ? N : ((blue < 0.0f) ? 0.0f : blue));
    return result;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_ARGB_INL_H
