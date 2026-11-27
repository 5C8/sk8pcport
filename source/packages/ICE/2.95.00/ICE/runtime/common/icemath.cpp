// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE math: byte swapping, string hashing, scalar helpers, table-driven 16-bit angle trigonometry,
/// vector and matrix products, the camera lens model and colour space conversions.

#include "icemath.h"

#include "rw/math/fpu/constants.h"

#include <math.h>
#include <ppcintrinsics.h>

/// One segment of the arcsine table: the angle at the segment's start and the slope (angle units per
/// unit of sine, as a fraction of a turn) across it.
struct ASinTableEntry
{
    unsigned short Angle;
    float Slope;
};

// The segments of ASin (16 per level, each level halving the distance to sine 1).
static ASinTableEntry ASinTable[209] = {
    { 0, 0.159199998f },
    { 0x146u, 0.159299999f },
    { 0x28cu, 0.159600005f },
    { 0x3d3u, 0.160099998f },
    { 0x51bu, 0.160799995f },
    { 0x664u, 0.161599994f },
    { 0x7afu, 0.162499994f },
    { 0x8fcu, 0.163699999f },
    { 0xa4bu, 0.165099993f },
    { 0xb9du, 0.166700006f },
    { 0xcf3u, 0.168500006f },
    { 0xe4cu, 0.170499995f },
    { 0xfa9u, 0.172900006f },
    { 0x110bu, 0.175600007f },
    { 0x1273u, 0.178499997f },
    { 0x13e0u, 0.181899995f },
    { 0x1555u, 0.184799999f },
    { 0x1612u, 0.186800003f },
    { 0x16d1u, 0.188999996f },
    { 0x1793u, 0.191300005f },
    { 0x1857u, 0.193800002f },
    { 0x191du, 0.196400002f },
    { 0x19e6u, 0.199200004f },
    { 0x1ab2u, 0.202299997f },
    { 0x1b81u, 0.205599993f },
    { 0x1c54u, 0.209099993f },
    { 0x1d2au, 0.212899998f },
    { 0x1e04u, 0.216999993f },
    { 0x1ee2u, 0.221499994f },
    { 0x1fc5u, 0.226300001f },
    { 0x20adu, 0.231600001f },
    { 0x219au, 0.237499997f },
    { 0x228du, 0.242200002f },
    { 0x2309u, 0.245700002f },
    { 0x2387u, 0.249200001f },
    { 0x2407u, 0.252999991f },
    { 0x2488u, 0.256999999f },
    { 0x250cu, 0.261200011f },
    { 0x2591u, 0.265700012f },
    { 0x2619u, 0.270500004f },
    { 0x26a4u, 0.275599986f },
    { 0x2731u, 0.281100005f },
    { 0x27c1u, 0.286900014f },
    { 0x2854u, 0.293199986f },
    { 0x28eau, 0.300000012f },
    { 0x2984u, 0.307399988f },
    { 0x2a21u, 0.315400004f },
    { 0x2ac2u, 0.324099988f },
    { 0x2b68u, 0.331200004f },
    { 0x2bbdu, 0.336199999f },
    { 0x2c13u, 0.341500014f },
    { 0x2c6bu, 0.34709999f },
    { 0x2cc4u, 0.352999985f },
    { 0x2d1eu, 0.359200001f },
    { 0x2d7au, 0.365799993f },
    { 0x2dd8u, 0.372799993f },
    { 0x2e37u, 0.380299985f },
    { 0x2e98u, 0.388200015f },
    { 0x2efcu, 0.396800011f },
    { 0x2f61u, 0.405900002f },
    { 0x2fc9u, 0.415800005f },
    { 0x3034u, 0.426400006f },
    { 0x30a1u, 0.437999994f },
    { 0x3111u, 0.450700015f },
    { 0x3184u, 0.460900009f },
    { 0x31bfu, 0.468100011f },
    { 0x31fbu, 0.475800008f },
    { 0x3238u, 0.483799994f },
    { 0x3276u, 0.492300004f },
    { 0x32b5u, 0.50120002f },
    { 0x32f5u, 0.510699987f },
    { 0x3337u, 0.520799994f },
    { 0x3379u, 0.531400025f },
    { 0x33bdu, 0.542900026f },
    { 0x3403u, 0.555100024f },
    { 0x344au, 0.568199992f },
    { 0x3493u, 0.582300007f },
    { 0x34ddu, 0.597500026f },
    { 0x352au, 0.614000022f },
    { 0x3578u, 0.632099986f },
    { 0x35c9u, 0.646700025f },
    { 0x35f2u, 0.657000005f },
    { 0x361du, 0.667900026f },
    { 0x3647u, 0.67930001f },
    { 0x3673u, 0.691399992f },
    { 0x369fu, 0.704200029f },
    { 0x36ccu, 0.717700005f },
    { 0x36fau, 0.731999993f },
    { 0x3729u, 0.747200012f },
    { 0x3759u, 0.763499975f },
    { 0x378au, 0.780799985f },
    { 0x37bbu, 0.799499989f },
    { 0x37efu, 0.819500029f },
    { 0x3823u, 0.841199994f },
    { 0x3859u, 0.864700019f },
    { 0x3890u, 0.890299976f },
    { 0x38c9u, 0.911000013f },
    { 0x38e6u, 0.925700009f },
    { 0x3904u, 0.941100001f },
    { 0x3922u, 0.957400024f },
    { 0x3941u, 0.9745f },
    { 0x3960u, 0.992600024f },
    { 0x3980u, 1.01170003f },
    { 0x39a0u, 1.03209996f },
    { 0x39c1u, 1.05369997f },
    { 0x39e3u, 1.07669997f },
    { 0x3a05u, 1.1013f },
    { 0x3a29u, 1.12769997f },
    { 0x3a4du, 1.15620005f },
    { 0x3a72u, 1.18690002f },
    { 0x3a98u, 1.22019994f },
    { 0x3abfu, 1.25650001f },
    { 0x3ae7u, 1.28579998f },
    { 0x3afbu, 1.30659997f },
    { 0x3b10u, 1.32850003f },
    { 0x3b26u, 1.35150003f },
    { 0x3b3bu, 1.37580001f },
    { 0x3b51u, 1.40149999f },
    { 0x3b68u, 1.42859995f },
    { 0x3b7fu, 1.45739996f },
    { 0x3b96u, 1.48800004f },
    { 0x3baeu, 1.52059996f },
    { 0x3bc6u, 1.55550003f },
    { 0x3bdfu, 1.59290004f },
    { 0x3bf8u, 1.63310003f },
    { 0x3c12u, 1.67659998f },
    { 0x3c2du, 1.72370005f },
    { 0x3c49u, 1.77509999f },
    { 0x3c65u, 1.81669998f },
    { 0x3c74u, 1.84609997f },
    { 0x3c83u, 1.87709999f },
    { 0x3c92u, 1.90970004f },
    { 0x3ca1u, 1.94410002f },
    { 0x3cb0u, 1.98039997f },
    { 0x3cc0u, 2.01880002f },
    { 0x3cd0u, 2.05949998f },
    { 0x3ce1u, 2.10279989f },
    { 0x3cf2u, 2.14899993f },
    { 0x3d03u, 2.19829988f },
    { 0x3d14u, 2.2513001f },
    { 0x3d27u, 2.30819988f },
    { 0x3d39u, 2.36969995f },
    { 0x3d4cu, 2.43639994f },
    { 0x3d5fu, 2.50909996f },
    { 0x3d73u, 2.56789994f },
    { 0x3d7eu, 2.60960007f },
    { 0x3d88u, 2.65350008f },
    { 0x3d93u, 2.69959998f },
    { 0x3d9eu, 2.74819994f },
    { 0x3da9u, 2.79949999f },
    { 0x3db4u, 2.85389996f },
    { 0x3dbfu, 2.91149998f },
    { 0x3dcbu, 2.97280002f },
    { 0x3dd7u, 3.0381f },
    { 0x3de3u, 3.1078999f },
    { 0x3defu, 3.18280005f },
    { 0x3dfcu, 3.26329994f },
    { 0x3e09u, 3.35039997f },
    { 0x3e17u, 3.4447f },
    { 0x3e24u, 3.54760003f },
    { 0x3e33u, 3.63070011f },
    { 0x3e3au, 3.68969989f },
    { 0x3e41u, 3.75169992f },
    { 0x3e49u, 3.81699991f },
    { 0x3e50u, 3.88569999f },
    { 0x3e58u, 3.95830011f },
    { 0x3e60u, 4.03520012f },
    { 0x3e68u, 4.11670017f },
    { 0x3e70u, 4.20340014f },
    { 0x3e79u, 4.29580021f },
    { 0x3e81u, 4.39449978f },
    { 0x3e8au, 4.50040007f },
    { 0x3e93u, 4.61439991f },
    { 0x3e9cu, 4.73740005f },
    { 0x3ea6u, 4.87090015f },
    { 0x3eb0u, 5.01639986f },
    { 0x3ebau, 5.13399982f },
    { 0x3ebfu, 5.21750021f },
    { 0x3ec4u, 5.3052001f },
    { 0x3ec9u, 5.3973999f },
    { 0x3ecfu, 5.49469995f },
    { 0x3ed4u, 5.59740019f },
    { 0x3edau, 5.70609999f },
    { 0x3edfu, 5.82140017f },
    { 0x3ee5u, 5.94390011f },
    { 0x3eebu, 6.07460022f },
    { 0x3ef1u, 6.21430016f },
    { 0x3ef7u, 6.36409998f },
    { 0x3efeu, 6.52519989f },
    { 0x3f04u, 6.69929981f },
    { 0x3f0bu, 6.88810015f },
    { 0x3f12u, 7.09380007f },
    { 0x3f19u, 7.31920004f },
    { 0x3f20u, 7.56739998f },
    { 0x3f28u, 7.8428998f },
    { 0x3f30u, 8.15069962f },
    { 0x3f38u, 8.49800014f },
    { 0x3f40u, 8.89389992f },
    { 0x3f49u, 9.35079956f },
    { 0x3f53u, 9.88640022f },
    { 0x3f5du, 10.5261002f },
    { 0x3f67u, 11.3088999f },
    { 0x3f72u, 12.2976999f },
    { 0x3f7fu, 13.6025f },
    { 0x3f8cu, 15.4394999f },
    { 0x3f9cu, 18.3139992f },
    { 0x3faeu, 23.8672009f },
    { 0x3fc6u, 57.6203003f },
    { 0x3fffu, -0.000300000014f }
};

// ATan: the angle (65536 units per turn) at each 1/256 step of tan 0..1, plus one entry to interpolate towards.
static unsigned short FastATanTable[258] = {
    0, 0x0029, 0x0051, 0x007A, 0x00A3, 0x00CC, 0x00F4, 0x011D, 0x0146, 0x016F, 0x0197, 0x01C0,
    0x01E9, 0x0211, 0x023A, 0x0262, 0x028B, 0x02B4, 0x02DC, 0x0305, 0x032D, 0x0356, 0x037E, 0x03A7,
    0x03CF, 0x03F7, 0x0420, 0x0448, 0x0470, 0x0499, 0x04C1, 0x04E9, 0x0511, 0x0539, 0x0561, 0x0589,
    0x05B1, 0x05D9, 0x0601, 0x0629, 0x0651, 0x0678, 0x06A0, 0x06C8, 0x06EF, 0x0717, 0x073E, 0x0766,
    0x078D, 0x07B5, 0x07DC, 0x0803, 0x082A, 0x0851, 0x0878, 0x089F, 0x08C6, 0x08ED, 0x0914, 0x093B,
    0x0961, 0x0988, 0x09AE, 0x09D5, 0x09FB, 0x0A22, 0x0A48, 0x0A6E, 0x0A94, 0x0ABA, 0x0AE0, 0x0B06,
    0x0B2C, 0x0B51, 0x0B77, 0x0B9D, 0x0BC2, 0x0BE7, 0x0C0D, 0x0C32, 0x0C57, 0x0C7C, 0x0CA1, 0x0CC6,
    0x0CEB, 0x0D10, 0x0D34, 0x0D59, 0x0D7D, 0x0DA2, 0x0DC6, 0x0DEA, 0x0E0F, 0x0E33, 0x0E56, 0x0E7A,
    0x0E9E, 0x0EC2, 0x0EE5, 0x0F09, 0x0F2C, 0x0F50, 0x0F73, 0x0F96, 0x0FB9, 0x0FDC, 0x0FFF, 0x1021,
    0x1044, 0x1067, 0x1089, 0x10AB, 0x10CE, 0x10F0, 0x1112, 0x1134, 0x1156, 0x1177, 0x1199, 0x11BB,
    0x11DC, 0x11FD, 0x121F, 0x1240, 0x1261, 0x1282, 0x12A3, 0x12C3, 0x12E4, 0x1305, 0x1325, 0x1345,
    0x1366, 0x1386, 0x13A6, 0x13C6, 0x13E6, 0x1405, 0x1425, 0x1444, 0x1464, 0x1483, 0x14A2, 0x14C1,
    0x14E0, 0x14FF, 0x151E, 0x153D, 0x155B, 0x157A, 0x1598, 0x15B7, 0x15D5, 0x15F3, 0x1611, 0x162F,
    0x164C, 0x166A, 0x1688, 0x16A5, 0x16C2, 0x16E0, 0x16FD, 0x171A, 0x1737, 0x1754, 0x1770, 0x178D,
    0x17AA, 0x17C6, 0x17E2, 0x17FE, 0x181B, 0x1837, 0x1853, 0x186E, 0x188A, 0x18A6, 0x18C1, 0x18DD,
    0x18F8, 0x1913, 0x192E, 0x1949, 0x1964, 0x197F, 0x199A, 0x19B4, 0x19CF, 0x19E9, 0x1A04, 0x1A1E,
    0x1A38, 0x1A52, 0x1A6C, 0x1A86, 0x1A9F, 0x1AB9, 0x1AD3, 0x1AEC, 0x1B05, 0x1B1F, 0x1B38, 0x1B51,
    0x1B6A, 0x1B83, 0x1B9C, 0x1BB4, 0x1BCD, 0x1BE5, 0x1BFE, 0x1C16, 0x1C2E, 0x1C46, 0x1C5E, 0x1C76,
    0x1C8E, 0x1CA6, 0x1CBE, 0x1CD5, 0x1CED, 0x1D04, 0x1D1B, 0x1D33, 0x1D4A, 0x1D61, 0x1D78, 0x1D8E,
    0x1DA5, 0x1DBC, 0x1DD3, 0x1DE9, 0x1DFF, 0x1E16, 0x1E2C, 0x1E42, 0x1E58, 0x1E6E, 0x1E84, 0x1E9A,
    0x1EB0, 0x1EC5, 0x1EDB, 0x1EF0, 0x1F06, 0x1F1B, 0x1F30, 0x1F45, 0x1F5A, 0x1F6F, 0x1F84, 0x1F99,
    0x1FAE, 0x1FC3, 0x1FD7, 0x1FEC, 0x2000, 0x2000
};

namespace ICE {

/**
  \brief Reverses the byte order of a 32-bit value in place.
  \param value  The value.
*/
// 0x83932300
void EndianSwap32(void *value)
{
    unsigned int word = *(unsigned int *)value;
    unsigned char *bytes = (unsigned char *)value;

    bytes[0] = (unsigned char)word;
    bytes[1] = (unsigned char)(word >> 8);
    bytes[2] = (unsigned char)(word >> 16);
    bytes[3] = (unsigned char)(word >> 24);
}

/**
  \brief Reverses the byte order of a 16-bit value in place.
  \param value  The value.
*/
// 0x83932328
void EndianSwap16(void *value)
{
    unsigned short halfword = *(unsigned short *)value;
    unsigned char *bytes = (unsigned char *)value;

    bytes[0] = (unsigned char)halfword;
    bytes[1] = (unsigned char)(halfword >> 8);
}

/**
  \brief Hashes a string (hash * 33 + character, starting from 0xFFFFFFFF): the scene and group hashes.
  \param text  The string.
  \return      The hash.
*/
// 0x83932340
unsigned int StringHash(const char *text)
{
    unsigned int hash = 0xFFFFFFFF;

    while (*text != '\0')
        hash = hash * 33 + (unsigned char)*text++;
    return hash;
}

// 0x83932378
float Abs(float x)
{
    return __fabs(x);
}

// 0x83932380
float Sqrt(float x)
{
    return __fsqrts(x);
}

// 0x83932388
float Max(float a, float b)
{
    return (a > b) ? a : b;
}

// 0x83932398
float Min(float a, float b)
{
    return (a < b) ? a : b;
}

// 0x839323A8
int Max(int a, int b)
{
    return (a > b) ? a : b;
}

// 0x839323B8
int Min(int a, int b)
{
    return (a < b) ? a : b;
}

// 0x839323C8
float Clamp(float a, float min, float max)
{
    return Min(max, Max(a, min));
}

// 0x839323F0
int Clamp(int a, int min, int max)
{
    return Min(max, Max(a, min));
}

/**
  \brief Clamps each component of a vector to a range.
  \param dst  The vector.
  \param min  The lower bounds.
  \param max  The upper bounds.
*/
// 0x83932418
void Clamp(Vector3 *dst, const Vector3 *min, const Vector3 *max)
{
    float x = Clamp(dst->x, min->x, max->x);
    float y = Clamp(dst->y, min->y, max->y);
    float z = Clamp(dst->z, min->z, max->z);

    dst->x = x;
    dst->y = y;
    dst->z = z;
}

/**
  \brief Wraps a value around a range: above max gives min, below min gives max.
  \param a    The value.
  \param min  The lower end.
  \param max  The upper end.
  \return     The wrapped value.
*/
// 0x839324A8
float Roll(float a, float min, float max)
{
    if (a > max)
        return min;
    if (a < min)
        return max;
    return a;
}

/**
  \brief Wraps a value around a range: above max gives min, below min gives max.
  \param a    The value.
  \param min  The lower end.
  \param max  The upper end.
  \return     The wrapped value.
*/
// 0x839324D8
int Roll(int a, int min, int max)
{
    if (a > max)
        return min;
    if (a < min)
        return max;
    return a;
}

/**
  \brief Floating-point modulo with the sign of the modulus ignored.
  \param a  The dividend.
  \param b  The modulus.
  \return   a modulo |b|, in 0..|b|.
*/
// 0x83932500
float FMod(float a, float b)
{
    b = Abs(b);
    float quotient = a / b;
    return (quotient - Floor(quotient)) * b;
}

/**
  \brief Integer modulo that is never negative.
  \param a  The dividend.
  \param b  The modulus.
  \return   a modulo b in 0..b-1, or 0 when b is not positive.
*/
// 0x83932550
int SignedMod(int a, int b)
{
    if (b > 0)
    {
        while (a < 0)
            a += b;
        return a % b;
    }
    return 0;
}

/**
  \brief Sine of a 16-bit angle: the angle is brought into -90..90 degrees (negating the result for the
         middle half turn) and the Taylor series is summed to the 9th power.
  \param angle  The angle (65536 units per turn).
  \return       Its sine.
*/
// 0x83932598
float Sin(unsigned short angle)
{
    float sign = 1.0f;
    float x = AngToRad(angle);

    if (x >= TWO_PI * 0.75f)
    {
        x -= TWO_PI;
    }
    else if (x >= TWO_PI * 0.25f)
    {
        x -= TWO_PI * 0.5f;
        sign = -1.0f;
    }

    float x2 = x * x;
    float x3 = x2 * x;
    float x5 = x3 * x2;
    float x7 = x5 * x2;
    float x9 = x7 * x2;
    return (x - x3 / 6.0f + x5 / 120.0f - x7 / 5040.0f + x9 / 362880.0f) * sign;
}

/**
  \brief Sine and cosine of a 16-bit angle (as Sin; the cosine series is summed to the 10th power).
  \param presult_sin  Receives the sine.
  \param presult_cos  Receives the cosine.
  \param angle        The angle (65536 units per turn).
*/
// 0x83932650
void SinCos(float *presult_sin, float *presult_cos, unsigned short angle)
{
    float sign = 1.0f;
    float x = AngToRad(angle);

    if (x >= TWO_PI * 0.75f)
    {
        x -= TWO_PI;
    }
    else if (x >= TWO_PI * 0.25f)
    {
        x -= TWO_PI * 0.5f;
        sign = -1.0f;
    }

    float x2 = x * x;
    float x3 = x2 * x;
    float x4 = x2 * x2;
    float x5 = x3 * x2;
    float x6 = x4 * x2;
    float x7 = x5 * x2;
    float x8 = x6 * x2;
    float x9 = x7 * x2;
    float x10 = x8 * x2;
    *presult_sin = (x - x3 / 6.0f + x5 / 120.0f - x7 / 5040.0f + x9 / 362880.0f) * sign;
    *presult_cos = (1.0f - x2 / 2.0f + x4 / 24.0f - x6 / 720.0f + x8 / 40320.0f - x10 / 3628800.0f) * sign;
}

/**
  \brief Arcsine as a 16-bit angle, from ASinTable: the sine (in 1/65536 units) picks a segment, finer the
         nearer the sine is to 1, and the segment's slope interpolates inside it.
  \param x  The sine (-1..1; values beyond give +-90 degrees).
  \return   The angle (65536 units per turn, -90..90 degrees).
*/
// 0x83932778
unsigned short ASin(float x)
{
    int negative = 0;
    if (x < 0.0f)
    {
        x = -x;
        negative = 1;
    }

    if (x >= 1.0f)
        return negative ? (unsigned short)0xC000 : (unsigned short)0x4000;

    // Find the halving level: each level halves the remaining distance to sine 1.
    int fixedSine = FloatToInt(x * TWO_PI_ANGLE);
    int level = 0;
    int step = 0x8000;
    int levelEnd = 0x8000;
    while (fixedSine >= levelEnd)
    {
        if (level >= 11)
            break;
        step >>= 1;
        level++;
        levelEnd += step;
    }

    // 16 segments per level.
    int levelStart = levelEnd - step;
    int segment = (fixedSine - levelStart) >> (11 - level);
    int segmentStart = (step >> 4) * segment + levelStart;
    unsigned short angle = ASinTable[level * 16 + segment].Angle
                         - FloatToInt((x - IntToFloat(segmentStart) / 65536.0f) * ASinTable[level * 16 + segment].Slope * -65536.0f);
    if (negative)
        return -angle;
    return angle;
}

/**
  \brief Angle of the vector (x, y), from FastATanTable: the smaller over the larger component is looked up
         (linear interpolation between 257 entries for 0..45 degrees) and mapped to the vector's octant.
  \param x  The x component.
  \param y  The y component.
  \return   The angle (65536 units per turn; 0 along +x, a quarter turn along +y).
*/
// 0x839328A8
unsigned short ATan(float x, float y)
{
    // Bit 0: x negative; bit 1 toggled with bit 0 by a negative y (0 first quadrant, 1 second, 2 third, 3 fourth).
    int quadrant = 0;
    if (x < 0.0f)
    {
        quadrant = 1;
        x = -x;
    }
    if (y < 0.0f)
    {
        quadrant ^= 3;
        y = -y;
    }

    unsigned short angle;
    if (x > y)
    {
        int ratio = FloatToInt(y / x * TWO_PI_ANGLE);
        const unsigned short *entry = &FastATanTable[ratio >> 8];
        angle = (((entry[1] - entry[0]) * (ratio & 0xFF)) >> 8) + entry[0];
    }
    else if (y > x)
    {
        int ratio = FloatToInt(x / y * TWO_PI_ANGLE);
        const unsigned short *entry = &FastATanTable[ratio >> 8];
        angle = 0x4000 - (((entry[1] - entry[0]) * (ratio & 0xFF)) >> 8) - entry[0];
    }
    else
    {
        // On the diagonal: 45 degrees, or 0 for the zero vector.
        if (y == 0.0f)
            angle = 0;
        else
            angle = 0x2000;
    }

    if (quadrant == 0)
        return angle;
    if (quadrant == 3)
        return -angle;
    if (quadrant == 1)
        return 0x8000 - angle;
    return angle + 0x8000;
}

/**
  \brief Distance between two points.
  \param v1  The first point.
  \param v2  The second point.
  \return    The distance.
*/
// 0x839329F8
float DistBetween(const Vector3 *v1, const Vector3 *v2)
{
    float dx = v1->x - v2->x;
    float dy = v1->y - v2->y;
    float dz = v1->z - v2->z;
    return Sqrt(dx * dx + dy * dy + dz * dz);
}

/**
  \brief Normalizes a vector; the zero vector gives the x axis.
  \param dst  Receives the unit vector (may be src).
  \param src  The vector.
*/
// 0x83937290
void Normalize(Vector3 *dst, const Vector3 *src)
{
    float x = src->x;
    float y = src->y;
    float z = src->z;
    float length = Sqrt(x * x + y * y + z * z);

    if (length != 0.0f)
    {
        float scale = 1.0f / length;
        dst->x = x * scale;
        dst->y = y * scale;
        dst->z = z * scale;
    }
    else
    {
        dst->x = 1.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    }
}

/**
  \brief Cross product.
  \param dst  Receives v1 x v2 (may be v1 or v2).
  \param v1   The first vector.
  \param v2   The second vector.
*/
// 0x83932A30
void Cross(Vector3 *dst, const Vector3 *v1, const Vector3 *v2)
{
    float x = v1->y * v2->z - v2->y * v1->z;
    float y = v2->x * v1->z - v1->x * v2->z;
    float z = v2->y * v1->x - v1->y * v2->x;

    dst->x = x;
    dst->y = y;
    dst->z = z;
}

/**
  \brief Adds a scaled vector: dst = v1 + v2 * scale.
  \param dst    Receives the result.
  \param v1     The vector added to.
  \param v2     The vector scaled.
  \param scale  The scale.
*/
// 0x83932A70
void ScaleAdd(Vector3 *dst, const Vector3 *v1, const Vector3 *v2, float scale)
{
    float x = v2->x * scale + v1->x;
    float y = v2->y * scale + v1->y;
    float z = v2->z * scale + v1->z;

    dst->x = x;
    dst->y = y;
    dst->z = z;
}

/**
  \brief Matrix product: each row of b transformed by a (b applied first, row vectors).
  \param dst  Receives the product (may be a or b).
  \param a    The second transformation.
  \param b    The first transformation.
*/
// 0x83932AA8
void MulMatrix(Matrix4 *dst, const Matrix4 *a, const Matrix4 *b)
{
    float m0x = b->v0.x * a->v0.x + b->v0.y * a->v1.x + b->v0.z * a->v2.x + b->v0.w * a->v3.x;
    float m0y = b->v0.x * a->v0.y + b->v0.y * a->v1.y + b->v0.z * a->v2.y + b->v0.w * a->v3.y;
    float m0z = b->v0.x * a->v0.z + b->v0.y * a->v1.z + b->v0.z * a->v2.z + b->v0.w * a->v3.z;
    float m0w = b->v0.x * a->v0.w + b->v0.y * a->v1.w + b->v0.z * a->v2.w + b->v0.w * a->v3.w;
    float m1x = b->v1.x * a->v0.x + b->v1.y * a->v1.x + b->v1.z * a->v2.x + b->v1.w * a->v3.x;
    float m1y = b->v1.x * a->v0.y + b->v1.y * a->v1.y + b->v1.z * a->v2.y + b->v1.w * a->v3.y;
    float m1z = b->v1.x * a->v0.z + b->v1.y * a->v1.z + b->v1.z * a->v2.z + b->v1.w * a->v3.z;
    float m1w = b->v1.x * a->v0.w + b->v1.y * a->v1.w + b->v1.z * a->v2.w + b->v1.w * a->v3.w;
    float m2x = b->v2.x * a->v0.x + b->v2.y * a->v1.x + b->v2.z * a->v2.x + b->v2.w * a->v3.x;
    float m2y = b->v2.x * a->v0.y + b->v2.y * a->v1.y + b->v2.z * a->v2.y + b->v2.w * a->v3.y;
    float m2z = b->v2.x * a->v0.z + b->v2.y * a->v1.z + b->v2.z * a->v2.z + b->v2.w * a->v3.z;
    float m2w = b->v2.x * a->v0.w + b->v2.y * a->v1.w + b->v2.z * a->v2.w + b->v2.w * a->v3.w;
    float m3x = b->v3.x * a->v0.x + b->v3.y * a->v1.x + b->v3.z * a->v2.x + b->v3.w * a->v3.x;
    float m3y = b->v3.x * a->v0.y + b->v3.y * a->v1.y + b->v3.z * a->v2.y + b->v3.w * a->v3.y;
    float m3z = b->v3.x * a->v0.z + b->v3.y * a->v1.z + b->v3.z * a->v2.z + b->v3.w * a->v3.z;
    float m3w = b->v3.x * a->v0.w + b->v3.y * a->v1.w + b->v3.z * a->v2.w + b->v3.w * a->v3.w;

    dst->v0.x = m0x;
    dst->v0.y = m0y;
    dst->v0.z = m0z;
    dst->v0.w = m0w;
    dst->v1.x = m1x;
    dst->v1.y = m1y;
    dst->v1.z = m1z;
    dst->v1.w = m1w;
    dst->v2.x = m2x;
    dst->v2.y = m2y;
    dst->v2.z = m2z;
    dst->v2.w = m2w;
    dst->v3.x = m3x;
    dst->v3.y = m3y;
    dst->v3.z = m3z;
    dst->v3.w = m3w;
}

/**
  \brief Transforms a 4D row vector by a matrix.
  \param dst  Receives v * m (may be v).
  \param m    The matrix.
  \param v    The vector.
*/
// 0x83932CD0
void MulMatrix(Vector4 *dst, const Matrix4 *m, const Vector4 *v)
{
    float x = m->v0.x * v->x + m->v1.x * v->y + m->v2.x * v->z + m->v3.x * v->w;
    float y = m->v0.y * v->x + m->v1.y * v->y + m->v2.y * v->z + m->v3.y * v->w;
    float z = m->v0.z * v->x + m->v1.z * v->y + m->v2.z * v->z + m->v3.z * v->w;
    float w = m->v0.w * v->x + m->v1.w * v->y + m->v2.w * v->z + m->v3.w * v->w;

    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->w = w;
}

/**
  \brief Transforms a point by a matrix (rotation, then the matrix's position v3).
  \param dst  Receives the transformed point (may be v).
  \param m    The matrix.
  \param v    The point.
*/
// 0x83932D98
void MulMatrix(Vector3 *dst, const Matrix4 *m, const Vector3 *v)
{
    float x = m->v0.x * v->x + m->v1.x * v->y + m->v2.x * v->z + m->v3.x;
    float y = m->v0.y * v->x + m->v1.y * v->y + m->v2.y * v->z + m->v3.y;
    float z = m->v0.z * v->x + m->v1.z * v->y + m->v2.z * v->z + m->v3.z;

    dst->x = x;
    dst->y = y;
    dst->z = z;
}

/**
  \brief Transposes the rotation part (the upper 3x3) of a matrix; the w column and the position row are
         copied unchanged.
  \param dst  Receives the result (may be src).
  \param src  The matrix.
*/
// 0x83932E20
void TransposeMatrix(Matrix4 *dst, const Matrix4 *src)
{
    // Read everything first: dst may be src (v0.x stays in place).
    float m0y = src->v0.y;
    float m0z = src->v0.z;
    float m0w = src->v0.w;
    float m1x = src->v1.x;
    float m1y = src->v1.y;
    float m1z = src->v1.z;
    float m1w = src->v1.w;
    float m2x = src->v2.x;
    float m2y = src->v2.y;
    float m2z = src->v2.z;
    float m2w = src->v2.w;
    float m3x = src->v3.x;
    float m3y = src->v3.y;
    float m3z = src->v3.z;
    float m3w = src->v3.w;

    dst->v0.x = src->v0.x;
    dst->v1.x = m0y;
    dst->v2.x = m0z;
    dst->v0.w = m0w;
    dst->v0.y = m1x;
    dst->v1.y = m1y;
    dst->v2.y = m1z;
    dst->v1.w = m1w;
    dst->v0.z = m2x;
    dst->v1.z = m2y;
    dst->v2.z = m2z;
    dst->v2.w = m2w;
    dst->v3.x = m3x;
    dst->v3.y = m3y;
    dst->v3.z = m3z;
    dst->v3.w = m3w;
}

/**
  \brief Inverts a rigid transformation (orthonormal rotation and a position): the transposed rotation
         applied after moving by minus the position.
  \param dst  Receives the inverse.
  \param src  The transformation.
*/
// 0x83932EB8
void InvertTransformationMatrix(Matrix4 *dst, const Matrix4 *src)
{
    Matrix4 rotation;
    rotation.v0.x = src->v0.x;
    rotation.v0.y = src->v1.x;
    rotation.v0.z = src->v2.x;
    rotation.v0.w = src->v0.w;
    rotation.v1.x = src->v0.y;
    rotation.v1.y = src->v1.y;
    rotation.v1.z = src->v2.y;
    rotation.v1.w = src->v1.w;
    rotation.v2.x = src->v0.z;
    rotation.v2.y = src->v1.z;
    rotation.v2.z = src->v2.z;
    rotation.v2.w = src->v2.w;
    rotation.v3.x = 0.0f;
    rotation.v3.y = 0.0f;
    rotation.v3.z = 0.0f;
    rotation.v3.w = 1.0f;

    Matrix4 translation;
    translation.v0.x = 1.0f;
    translation.v0.y = 0.0f;
    translation.v0.z = 0.0f;
    translation.v0.w = 0.0f;
    translation.v1.x = 0.0f;
    translation.v1.y = 1.0f;
    translation.v1.z = 0.0f;
    translation.v1.w = 0.0f;
    translation.v2.x = 0.0f;
    translation.v2.y = 0.0f;
    translation.v2.z = 1.0f;
    translation.v2.w = 0.0f;
    translation.v3.x = -src->v3.x;
    translation.v3.y = -src->v3.y;
    translation.v3.z = -src->v3.z;
    translation.v3.w = 1.0f;

    MulMatrix(dst, &rotation, &translation);
}

/**
  \brief Rotates a matrix about the x axis (the rotation applied first).
  \param dst    Receives the result.
  \param src    The matrix.
  \param angle  The angle (65536 units per turn).
*/
// 0x83932FC0
void RotateX(Matrix4 *dst, const Matrix4 *src, unsigned short angle)
{
    float s;
    float c;
    SinCos(&s, &c, angle);

    Matrix4 rotation;
    rotation.v0.x = 1.0f;
    rotation.v0.y = 0.0f;
    rotation.v0.z = 0.0f;
    rotation.v0.w = 0.0f;
    rotation.v1.x = 0.0f;
    rotation.v1.y = c;
    rotation.v1.z = s;
    rotation.v1.w = 0.0f;
    rotation.v2.x = 0.0f;
    rotation.v2.y = -s;
    rotation.v2.z = c;
    rotation.v2.w = 0.0f;
    rotation.v3.x = 0.0f;
    rotation.v3.y = 0.0f;
    rotation.v3.z = 0.0f;
    rotation.v3.w = 1.0f;
    MulMatrix(dst, src, &rotation);
}

/**
  \brief Rotates a matrix about the y axis (the rotation applied first).
  \param dst    Receives the result.
  \param src    The matrix.
  \param angle  The angle (65536 units per turn).
*/
// 0x83933060
void RotateY(Matrix4 *dst, const Matrix4 *src, unsigned short angle)
{
    float s;
    float c;
    SinCos(&s, &c, angle);

    Matrix4 rotation;
    rotation.v0.x = c;
    rotation.v0.y = 0.0f;
    rotation.v0.z = -s;
    rotation.v0.w = 0.0f;
    rotation.v1.x = 0.0f;
    rotation.v1.y = 1.0f;
    rotation.v1.z = 0.0f;
    rotation.v1.w = 0.0f;
    rotation.v2.x = s;
    rotation.v2.y = 0.0f;
    rotation.v2.z = c;
    rotation.v2.w = 0.0f;
    rotation.v3.x = 0.0f;
    rotation.v3.y = 0.0f;
    rotation.v3.z = 0.0f;
    rotation.v3.w = 1.0f;
    MulMatrix(dst, src, &rotation);
}

/**
  \brief Rotates a matrix about the z axis (the rotation applied first).
  \param dst    Receives the result.
  \param src    The matrix.
  \param angle  The angle (65536 units per turn).
*/
// 0x83933100
void RotateZ(Matrix4 *dst, const Matrix4 *src, unsigned short angle)
{
    float s;
    float c;
    SinCos(&s, &c, angle);

    Matrix4 rotation;
    rotation.v0.x = c;
    rotation.v0.y = s;
    rotation.v0.z = 0.0f;
    rotation.v0.w = 0.0f;
    rotation.v1.x = -s;
    rotation.v1.y = c;
    rotation.v1.z = 0.0f;
    rotation.v1.w = 0.0f;
    rotation.v2.x = 0.0f;
    rotation.v2.y = 0.0f;
    rotation.v2.z = 1.0f;
    rotation.v2.w = 0.0f;
    rotation.v3.x = 0.0f;
    rotation.v3.y = 0.0f;
    rotation.v3.z = 0.0f;
    rotation.v3.w = 1.0f;
    MulMatrix(dst, src, &rotation);
}

/**
  \brief Converts a unit quaternion to a rotation matrix (no translation).
  \param m  Receives the matrix.
  \param q  The quaternion.
*/
// 0x839331A0
void QuatToMatrix(Matrix4 *m, const Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;

    m->v3.x = 0.0f;
    m->v3.y = 0.0f;
    m->v3.z = 0.0f;
    m->v0.w = 0.0f;
    m->v1.w = 0.0f;
    m->v2.w = 0.0f;
    m->v3.w = 1.0f;

    float x2 = x * 2.0f;
    float y2 = y * 2.0f;
    float z2 = z * 2.0f;
    float xx = x * x2;
    float yy = y * y2;
    float zz = z * z2;
    float xy = x * y2;
    float xz = x * z2;
    float yz = y * z2;
    float wx = w * x2;
    float wy = w * y2;
    float wz = w * z2;

    m->v0.x = 1.0f - yy - zz;
    m->v0.y = wz + xy;
    m->v0.z = xz - wy;
    m->v1.x = xy - wz;
    m->v1.y = 1.0f - xx - zz;
    m->v1.z = wx + yz;
    m->v2.x = wy + xz;
    m->v2.y = yz - wx;
    m->v2.z = 1.0f - xx - yy;
}

/**
  \brief Field of view of a lens: twice the angle subtended by half the frame width (LENS_BASE * ASPECT_X)
         at the focal length.
  \param f_lens_mm  The focal length in mm.
  \return           The field of view (65536 units per turn).
*/
// 0x83933268
unsigned short ConvertLensLengthToFovAngle(float f_lens_mm)
{
    return 2 * ATan(f_lens_mm, LENS_BASE * ASPECT_X);
}

/**
  \brief Focal length of a field of view (the inverse of ConvertLensLengthToFovAngle).
  \param a_fov  The field of view (65536 units per turn).
  \return       The focal length in mm.
*/
// 0x839372F8
float ConvertFovAngleToLensLength(unsigned short a_fov)
{
    float tanHalfFov = Tan(a_fov >> 1);
    if (tanHalfFov <= 0.0f)
        tanHalfFov = 0.0001f;
    return LENS_BASE * ASPECT_X / tanHalfFov;
}

/**
  \brief Rate of change of the field of view for a rate of change of the focal length (from a step of 1/100
         of it).
  \param f_lens_mm     The focal length in mm.
  \param f_lens_slope  Its rate of change.
  \return              The rate of change of the field of view (angle units).
*/
// 0x83933298
float ConvertLensDeltaToFovDelta(float f_lens_mm, float f_lens_slope)
{
    float fovAfter = SignExtendAng(ConvertLensLengthToFovAngle(f_lens_mm + f_lens_slope * 0.01f));
    float fovBefore = SignExtendAng(ConvertLensLengthToFovAngle(f_lens_mm));
    return (fovAfter - fovBefore) * 100.0f;
}

/**
  \brief F-stop of an aperture number: aperture n is f/2^(n/6) (sixth stops from f/1), n rounded and clamped
         to 0..36 (f/64).
  \param aperture  The aperture number.
  \return          The f-number.
*/
// 0x83933330
float ConvertApertureNumberToFStop(float aperture)
{
    float fStops[37] = {
        1.0f,        1.12246203f, 1.25992107f, 1.41421354f, 1.58740103f, 1.78179741f,
        2.0f,        2.24492407f, 2.51984215f, 2.82842708f, 3.17480206f, 3.56359482f,
        4.0f,        4.48984814f, 5.0396843f,  5.65685415f, 6.34960413f, 7.12718964f,
        8.0f,        8.97969627f, 10.0793686f, 11.3137083f, 12.6992083f, 14.2543793f,
        16.0f,       17.9593925f, 20.1587372f, 22.6274166f, 25.3984165f, 28.5087585f,
        32.0f,       35.9187851f, 40.3174744f, 45.2548332f, 50.796833f,  57.0175171f,
        64.0f
    };

    return fStops[Clamp(FloatToInt(aperture + 0.5f), 0, 36)];
}

/**
  \brief Converts an RGB colour to hue, saturation and value (all 0..1).
  \param r  Red.
  \param g  Green.
  \param b  Blue.
  \param h  Receives the hue (0 when the colour is grey).
  \param s  Receives the saturation.
  \param v  Receives the value.
*/
// 0x83933548
void RGB2HSV(float r, float g, float b, float &h, float &s, float &v)
{
    float maxComponent = Max(Max(r, g), b);
    float minComponent = Min(Min(r, g), b);
    float delta = maxComponent - minComponent;

    v = maxComponent;
    s = delta / maxComponent;

    if (delta > 0.0f)
    {
        if (maxComponent == r)
        {
            h = (g - b) / delta / 6.0f;
            if (h < 0.0f)
                h = h + 1.0f;
        }
        else if (maxComponent == g)
        {
            h = ((b - r) / delta + 2.0f) / 6.0f;
        }
        else
        {
            h = ((r - g) / delta + 4.0f) / 6.0f;
        }
    }
    else
    {
        h = 0.0f;
    }
}

/**
  \brief Converts hue, saturation and value (all 0..1) to an RGB colour.
  \param h  The hue.
  \param s  The saturation.
  \param v  The value.
  \param r  Receives red.
  \param g  Receives green.
  \param b  Receives blue.
*/
// 0x83933648
void HSV2RGB(float h, float s, float v, float &r, float &g, float &b)
{
    int int_h = FloatToInt(h * 6.0f);
    float fraction = h * 6.0f - IntToFloat(int_h);
    float p = (1.0f - s) * v;                       // lowest component
    float q = (1.0f - fraction * s) * v;            // falling component
    float t = (1.0f - (1.0f - fraction) * s) * v;   // rising component

    switch (int_h)
    {
        case 0:
        case 6:
            r = v;
            g = t;
            b = p;
            break;
        case 1:
            r = q;
            g = v;
            b = p;
            break;
        case 2:
            r = p;
            g = v;
            b = t;
            break;
        case 3:
            r = p;
            g = q;
            b = v;
            break;
        case 4:
            r = t;
            g = p;
            b = v;
            break;
        case 5:
            r = v;
            g = p;
            b = q;
            break;
    }
}

/**
  \brief Maps hue and saturation to a point on the colour wheel (hue as the angle, saturation as the radius)
         and value to the height.
  \param h  The hue (0..1, a full turn).
  \param s  The saturation.
  \param v  The value.
  \param x  Receives sin(hue) * saturation.
  \param y  Receives cos(hue) * saturation.
  \param z  Receives the value.
*/
// 0x83937358
void HSV2XYZ(float h, float s, float v, float &x, float &y, float &z)
{
    x = Sin(RevToAng(h)) * s;
    y = Sin(0x4000 - RevToAng(-h)) * s;
    z = v;
}

/**
  \brief The inverse of HSV2XYZ; the saturation is limited to 1.
  \param x  The x coordinate on the colour wheel.
  \param y  The y coordinate on the colour wheel.
  \param z  The height.
  \param h  Receives the hue.
  \param s  Receives the saturation.
  \param v  Receives the value.
*/
// 0x83933740
void XYZ2HSV(float x, float y, float z, float &h, float &s, float &v)
{
    h = AngToRev(ATan(y, x));
    s = Sqrt(x * x + y * y);
    if (s > 1.0f)
        s = 1.0f;
    v = z;
}

} // namespace ICE
