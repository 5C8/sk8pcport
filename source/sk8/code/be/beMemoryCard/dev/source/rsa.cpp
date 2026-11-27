// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BigNum arithmetic, the RSA transform of the memory card signatures and its unit test.

#include "be/beMemoryCard/dev/include/rsa.h"

/**
  \brief Constructs the number from a small value.
  \param init  Value (the low limbs get its two halves).
*/
// 0x838F99E0: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9D70: BigNum<2048,unsigned int,unsigned __int64>
// 0x838FB048: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FB1B8: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
BigNum<N,T,U>::BigNum(U init)
{
    Set(init);
}

/**
  \brief Copy constructor.
  \param big  Number to copy.
*/
// 0x838FA868: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAC58: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
BigNum<N,T,U>::BigNum(const BigNum &big)
{
    Set(big);
}

/**
  \brief Constructs the number from one of another width (truncated or zero-extended).
  \param other  Number to copy.
*/
// 0x838FFC58: BigNum<2048,unsigned int,unsigned __int64>::BigNum<1024>
// 0x838FFD40: BigNum<1024,unsigned int,unsigned __int64>::BigNum<512>
// 0x838FFE28: BigNum<1056,unsigned int,unsigned __int64>::BigNum<1024>
// 0x838FFF10: BigNum<2080,unsigned int,unsigned __int64>::BigNum<2048>
template <int N, typename T, typename U>
template <int M>
BigNum<N,T,U>::BigNum(const BigNum<M,T,U> &other)
{
    Set(other);
}

/**
  \brief Constructs the number from little-endian bytes.
  \param bytes     Bytes, least significant first.
  \param numBytes  Number of bytes (at most N / 8 are used).
*/
// 0x838F94C0: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9750: BigNum<512,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
BigNum<N,T,U>::BigNum(unsigned char *bytes, int numBytes)
{
    if (numBytes > LEN * LIMB_BYTES)
        numBytes = LEN * LIMB_BYTES;

    Set(0);
    for (int copy = 0; copy < numBytes; ++copy)
    {
        int limbIndex = copy / LIMB_BYTES;
        int shift = copy % LIMB_BYTES;
        mLimb[limbIndex] |= bytes[copy] << (shift * 8);
    }
}

/**
  \brief Writes the number as little-endian bytes.
  \param dest  Receives N / 8 bytes, least significant first.
*/
// 0x838F95A0: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9830: BigNum<512,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Store(unsigned char *dest)
{
    int numBytes = LEN * LIMB_BYTES;
    for (int copy = 0; copy < numBytes; ++copy)
    {
        int limbIndex = copy / LIMB_BYTES;
        int shift = copy % LIMB_BYTES;
        dest[copy] = (unsigned char)(mLimb[limbIndex] >> (shift * 8));
    }
}

/**
  \brief Sets the number to a small value.
  \param val  Value.
*/
// 0x838F9A18: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9C98: BigNum<512,unsigned int,unsigned __int64>
// 0x838FA2A8: BigNum<2048,unsigned int,unsigned __int64>
// 0x838FB328: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FB380: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Set(U val)
{
    for (int i = 0; i < LEN; ++i)
    {
        mLimb[i] = (T)val;
        val >>= LIMB_BITS;
    }
}

/**
  \brief Copies a number of the same width.
  \param rhs  Number to copy.
*/
// 0x838F9F50: BigNum<1024,unsigned int,unsigned __int64>
// 0x838FA300: BigNum<2048,unsigned int,unsigned __int64>
// 0x838FB080: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FB1F0: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Set(const BigNum &rhs)
{
    for (int i = 0; i < LEN; ++i)
        mLimb[i] = rhs.mLimb[i];
}

/**
  \brief Copies a number of another width: the low limbs that fit, the rest cleared.
  \param other  Number to copy.
*/
// 0x838FFC90: BigNum<1024,unsigned int,unsigned __int64>::Set<2048>
// 0x838FFD78: BigNum<512,unsigned int,unsigned __int64>::Set<1024>
// 0x838FFE60: BigNum<1024,unsigned int,unsigned __int64>::Set<1056>
// 0x838FFF48: BigNum<2048,unsigned int,unsigned __int64>::Set<2080>
// 0x83906CB8: BigNum<2048,unsigned int,unsigned __int64>::Set<1024>
// 0x83906D68: BigNum<1024,unsigned int,unsigned __int64>::Set<512>
// 0x83906E18: BigNum<1056,unsigned int,unsigned __int64>::Set<1024>
// 0x83906EC8: BigNum<2080,unsigned int,unsigned __int64>::Set<2048>
template <int N, typename T, typename U>
template <int M>
void BigNum<N,T,U>::Set(const BigNum<M,T,U> &other)
{
    int numToCopy = BigNum<M,T,U>::LEN;
    if (numToCopy > LEN)
        numToCopy = LEN;

    for (int copy = 0; copy < numToCopy; ++copy)
        mLimb[copy] = other.mLimb[copy];
    for (int clear = numToCopy; clear < LEN; ++clear)
        mLimb[clear] = 0;
}

/**
  \brief Tests one bit.
  \param bitIndex  Bit number, 0 the least significant.
  \return          True when the bit is set (false for an index outside the number).
*/
// 0x838F9A70: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9CF0: BigNum<512,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
bool BigNum<N,T,U>::IsBitSet(int bitIndex) const
{
    if (bitIndex < 0 || bitIndex >= N)
        return false;

    int limbIndex = bitIndex / LIMB_BITS;
    T bitInLimb = 1 << (bitIndex - limbIndex * LIMB_BITS);
    return mLimb[limbIndex] & bitInLimb;
}

/**
  \brief Subtracts a number (the caller makes sure it is not larger).
  \param rhs  Number to subtract.
*/
// 0x838FA8A0: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAC90: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Sub(const BigNum &rhs)
{
    T borrow = 0;
    for (int i = 0; i < LEN; ++i)
    {
        U top = mLimb[i];
        U bot = rhs.mLimb[i] + borrow;

        // Borrows RADIX from the next limb (RADIX converts to U sign-extended, as the binary adds it).
        if (top < bot)
        {
            top += RADIX;
            borrow = 1;
        }
        else
        {
            borrow = 0;
        }

        mLimb[i] = (T)(top - bot);
    }
}

/**
  \brief Multiplies by a number; the product is truncated to N bits.
  \param rhs  Factor.
*/
// 0x838F9AF0: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9DA8: BigNum<2048,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Mul(const BigNum &rhs)
{
    BigNum acc(0);
    for (int i = 0; i < LEN; ++i)
    {
        U carryMul = 0;
        U carryAdd = 0;

        // Only the limbs i + j < LEN of the product are kept. The limb products are T * T, so they are
        // computed in limb width before widening (as in the binary).
        for (int j = 0; j < LEN - i; ++j)
        {
            U prod = mLimb[i] * rhs.mLimb[j] + carryMul;
            carryMul = prod >> LIMB_BITS;

            U sum = acc.mLimb[i + j] + (T)prod + carryAdd;
            carryAdd = sum >> LIMB_BITS;
            acc.mLimb[i + j] = (T)sum;
        }
    }

    Set(acc);
}

/**
  \brief Multiplies by one limb.
  \param val  Factor.
*/
// 0x838FA968: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAD58: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Mul(T val)
{
    if (val == 1)
        return;

    U carry = 0;
    for (int i = 0; i < LEN; ++i)
    {
        // T * T: the limb product is computed in limb width before widening (as in the binary).
        U prod = mLimb[i] * val + carry;
        carry = prod >> LIMB_BITS;
        mLimb[i] = (T)prod;
    }
}

/**
  \brief Divides by one limb (the remainder is dropped).
  \param divisor  Divisor.
*/
// 0x838FAA00: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FADF0: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Div(T divisor)
{
    BigNum quotient(0);
    T remainder;
    DoDivision(*this, divisor, quotient, remainder);
    Set(quotient);
}

/**
  \brief Reduces the number modulo another.
  \param modulus  Modulus.
*/
// 0x838F9C38: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F9EF0: BigNum<2048,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::Mod(const BigNum &modulus)
{
    BigNum quotient(0);
    BigNum remainder(0);
    DoDivision(*this, modulus, quotient, remainder);
    Set(remainder);
}

/**
  \brief Modular exponentiation: this = this ^ exponent mod modulus, by square and multiply in double width.
  \param exponent  Exponent.
  \param modulus   Modulus.
*/
// 0x838F9638: BigNum<1024,unsigned int,unsigned __int64>
// 0x838F98C8: BigNum<512,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::ExpMod(const BigNum &exponent, const BigNum &modulus)
{
    int topBit = N - 1;
    while (topBit > 0 && !exponent.IsBitSet(topBit))
        --topBit;

    DoubleNum pow(*this);
    DoubleNum mod(modulus);
    DoubleNum acc(1);

    // pow runs through this ^ (2 ^ onBit); acc collects the powers of the exponent's set bits.
    for (int onBit = 0; onBit <= topBit; ++onBit)
    {
        if (onBit > 0)
        {
            pow.Mul(pow);
            pow.Mod(mod);
        }

        if (exponent.IsBitSet(onBit))
        {
            acc.Mul(pow);
            acc.Mod(mod);
        }
    }

    Set(acc);
}

/**
  \brief Counts the limbs up to the highest non-zero one.
  \return  Number of limbs in use (at least 1).
*/
// 0x838FAA50: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAE40: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
int BigNum<N,T,U>::GetLimbsUsed() const
{
    for (int i = LEN - 1; i > 0; --i)
    {
        if (mLimb[i] != 0)
            return i + 1;
    }

    return 1;
}

/**
  \brief Compares with another number.
  \param rhs  Number to compare with.
  \return     -1, 0 or 1 when this number is smaller, equal or larger.
*/
// 0x838FA658: BigNum<1024,unsigned int,unsigned __int64>
// 0x838FA760: BigNum<2048,unsigned int,unsigned __int64>
// 0x838FAAA8: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAE98: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
int BigNum<N,T,U>::Compare(const BigNum &rhs) const
{
    for (int i = LEN - 1; i >= 0; --i)
    {
        if (mLimb[i] < rhs.mLimb[i])
            return -1;
        else if (mLimb[i] > rhs.mLimb[i])
            return 1;
    }

    return 0;
}

/**
  \brief Shifts the number down by whole limbs.
  \param numPos  Number of limbs.
*/
// 0x838FAB48: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAF38: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::ShiftDown(int numPos)
{
    for (int i = 0; i < LEN - numPos; ++i)
        mLimb[i] = mLimb[i + numPos];
    for (int i = LEN - numPos; i < LEN; ++i)
        mLimb[i] = 0;
}

/**
  \brief Shifts the number up by one limb.
  \param lowLimb  New lowest limb.
*/
// 0x838FA6F8: BigNum<1024,unsigned int,unsigned __int64>
// 0x838FA800: BigNum<2048,unsigned int,unsigned __int64>
// 0x838FABF0: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FAFE0: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::ShiftUpOne(T lowLimb)
{
    for (int i = LEN - 1; i > 0; --i)
        mLimb[i] = mLimb[i - 1];
    mLimb[0] = lowLimb;
}

/**
  \brief Divides by one limb, top limb down.
  \param dividend   Dividend.
  \param divisor    Divisor.
  \param quotient   Receives the quotient.
  \param remainder  Receives the remainder.
*/
// 0x838FB0D8: BigNum<1056,unsigned int,unsigned __int64>
// 0x838FB248: BigNum<2080,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::DoDivision(const BigNum &dividend, T divisor, BigNum &quotient, T &remainder)
{
    quotient.Set(0);

    U rem = 0;
    for (int i = LEN - 1; i >= 0; --i)
    {
        rem <<= LIMB_BITS;
        rem += dividend.mLimb[i];
        quotient.mLimb[i] = (T)(rem / divisor);
        rem %= divisor;
    }

    remainder = (T)rem;
}

/**
  \brief Long division (Knuth's algorithm D style: normalize, guess each quotient limb from the top limbs,
         correct it, subtract).
  \param dividend   Dividend.
  \param divisor    Divisor.
  \param quotient   Receives the quotient (shifted in limb by limb).
  \param remainder  Receives the remainder.
*/
// 0x838F9FA8: BigNum<1024,unsigned int,unsigned __int64>
// 0x838FA358: BigNum<2048,unsigned int,unsigned __int64>
template <int N, typename T, typename U>
void BigNum<N,T,U>::DoDivision(const BigNum &dividend, const BigNum &divisor, BigNum &quotient, BigNum &remainder)
{
    if (dividend.Compare(divisor) < 0)
    {
        quotient.Set(0);
        remainder.Set(dividend);
        return;
    }

    // One extra limb takes the overflow of the normalization.
    BiggerNum num(dividend);
    BiggerNum den(divisor);
    int denLimbs = den.GetLimbsUsed();
    T *denTopLimb = &den.mLimb[denLimbs - 1];

    // Normalization factor; the binary computes 1 / (top + 1) + RADIX in limb width.
    T norm = 1 / (*denTopLimb + 1) + RADIX;
    num.Mul(norm);
    den.Mul(norm);

    int numLimbs = num.GetLimbsUsed();
    int numExtra = numLimbs - denLimbs;
    BiggerNum partial(num);
    partial.ShiftDown(numExtra);

    for (int onQuot = 0; onQuot <= numExtra; ++onQuot)
    {
        T guess = 0;
        if (partial.Compare(den) >= 0)
        {
            int partLimbs = partial.GetLimbsUsed();
            int partTopIdx = partLimbs > denLimbs ? partLimbs - 1 : partLimbs;
            U partTopLimb = partTopIdx < partLimbs ? partial.mLimb[partTopIdx] : 0;
            U partTopTwo = partTopLimb * RADIX + 1 + partial.mLimb[partTopIdx - 1];
            U ratio = partTopTwo / *denTopLimb;
            if (ratio >= RADIX + 1)
                guess = RADIX;
            else
                guess = (T)ratio;

            if (guess != 0)
            {
                // The guess can be too large: lower it until guess * den fits under the partial remainder.
                BiggerNum product(den);
                if (guess != 1)
                    product.Mul(guess);
                while (product.Compare(partial) > 0)
                {
                    --guess;
                    product.Sub(den);
                }

                partial.Sub(product);
            }
        }

        quotient.ShiftUpOne(guess);

        int nextPartialIdx = numExtra - (onQuot + 1);
        if (nextPartialIdx >= 0)
            partial.ShiftUpOne(num.mLimb[nextPartialIdx]);
    }

    // Undo the normalization.
    partial.Div(norm);
    remainder.Set(partial);
}

/**
  \brief Encrypts a text with a 512-bit test key pair and decrypts it again (the result is not checked).
*/
// 0x838E14E8
void RSA_UnitTest()
{
    const int keyBits = 512;
    const int keyBytes = keyBits / 8;

    unsigned char plainText[keyBytes] = "Lorem ipsum dolor sit amet, consectetur adipisicing elit, etc.";
    unsigned char modulus[keyBytes] =
    {
        0xED, 0x3F, 0x4C, 0xE0, 0x74, 0xCE, 0xC7, 0xCB, 0xDB, 0xCB, 0xE2, 0xC5, 0x47, 0xE7, 0xC4, 0xB3,
        0x68, 0x76, 0x61, 0x37, 0x54, 0x63, 0x75, 0xFB, 0x05, 0xE9, 0x4B, 0x84, 0x17, 0x83, 0x04, 0x64,
        0x47, 0x9D, 0x83, 0xF5, 0x12, 0xD8, 0xD3, 0xC7, 0xF1, 0x9D, 0xD1, 0x37, 0xC1, 0xE0, 0x8F, 0x33,
        0x29, 0x4A, 0x0E, 0x02, 0x78, 0xF6, 0x6D, 0xC9, 0xC6, 0x66, 0xDF, 0x98, 0x59, 0x2E, 0x4F, 0xDC,
    };
    unsigned char privateKey[keyBytes] =
    {
        0xA1, 0x01, 0xE3, 0x1D, 0xE1, 0xD1, 0x6A, 0x06, 0xFC, 0x99, 0x6D, 0x3F, 0x44, 0x69, 0xE0, 0x86,
        0x15, 0x1E, 0x38, 0xD5, 0xD3, 0x5F, 0xE6, 0xAA, 0x2A, 0xD7, 0x99, 0x4A, 0xBA, 0x4D, 0x52, 0x0E,
        0x75, 0x7C, 0xE7, 0x1A, 0x50, 0x53, 0x57, 0x73, 0xFB, 0x79, 0x8F, 0xE7, 0xBE, 0x31, 0x23, 0xD9,
        0x7B, 0xB7, 0xEA, 0x01, 0xD2, 0xEF, 0xAB, 0x23, 0x85, 0xB0, 0x14, 0xE9, 0x98, 0x62, 0x59, 0x52,
    };
    unsigned char publicKey[keyBytes] = { 0x01, 0x00, 0x01 };     // 65537
    unsigned char cipherText[keyBytes] = { 0 };
    unsigned char recovered[keyBytes] = { 0 };

    EA::Memcard::RSA<keyBits>::Transform(plainText, modulus, publicKey, cipherText);
    EA::Memcard::RSA<keyBits>::Transform(cipherText, modulus, privateKey, recovered);
}

namespace EA {
namespace Memcard {

/**
  \brief RSA transform of one N-bit block: dest = src ^ exp mod mod.
  \param src   Input block, N / 8 bytes, least significant first.
  \param mod   Modulus, N / 8 bytes.
  \param exp   Exponent, N / 8 bytes.
  \param dest  Receives the N / 8 result bytes.
*/
// 0x838F6C80: RSA<1024>
// 0x838F6CF8: RSA<512>
template <int N>
void RSA<N>::Transform(unsigned char *src, unsigned char *mod, unsigned char *exp, unsigned char *dest)
{
    BigNum<N,unsigned int,unsigned __int64> text(src, N / 8);
    BigNum<N,unsigned int,unsigned __int64> key(exp, N / 8);
    BigNum<N,unsigned int,unsigned __int64> modulus(mod, N / 8);
    text.ExpMod(key, modulus);
    text.Store(dest);
}

} // namespace Memcard
} // namespace EA
