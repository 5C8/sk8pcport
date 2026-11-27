// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BigNum, EA::Memcard::RSA: big number arithmetic and RSA transform of the memory card signatures, and
/// RSA_UnitTest, their unit test.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_RSA_H
#define BE_BEMEMORYCARD_DEV_INCLUDE_RSA_H

#if defined _MSC_VER
    #pragma once
#endif

/// Fixed-width unsigned big number of N bits as an array of T limbs (U is the double-width type of the limb
/// arithmetic), for the RSA of the memory card signatures: set, add, subtract, multiply, divide, modulo and modular
/// exponentiation. 1024 bits is the signature size (512, 1056, 2048 and 2080 bits hold the intermediates).
template <int N, typename T, typename U>
class BigNum
{
public:
    enum
    {
        LIMB_BYTES = sizeof(T),
        LIMB_BITS = LIMB_BYTES * 8,
        LEN = N / LIMB_BITS,
        RADIX = 1 << (LIMB_BITS - 1),
    };

    typedef BigNum<N + 32,T,U> BiggerNum;
    typedef BigNum<N * 2,T,U> DoubleNum;
    T mLimb[LEN];

    BigNum(unsigned char *bytes, int numBytes);

    BigNum(U init);

    BigNum(const BigNum &big);

    template <int M>
    BigNum(const BigNum<M,T,U> &other);

    void Store(unsigned char *dest);

    void Set(const BigNum &rhs);

    template <int M>
    void Set(const BigNum<M,T,U> &other);

    void Set(U init);

    bool IsBitSet(int bitIndex) const;

    void Add(T val);

    void Add(const BigNum &rhs);

    void Sub(T val);

    void Sub(const BigNum &rhs);

    void Mul(T val);

    void Mul(const BigNum &rhs);

    void Div(T divisor);

    void Div(const BigNum &divisor);

    void Mod(const BigNum &modulus);

    void ExpMod(const BigNum &exponent, const BigNum &modulus);

    int GetLimbsUsed() const;

    int Compare(const BigNum &rhs) const;

    void ShiftDown(int numPos);

    void ShiftUpOne(T lowLimb);

    static void DoDivision(const BigNum &dividend, const BigNum &divisor, BigNum &quotient, BigNum &remainder);

    static void DoDivision(const BigNum &dividend, T divisor, BigNum &quotient, T &remainder);
};

namespace EA {
namespace Memcard {

template <int N>
/// RSA transform of the N-bit memory card signature: dest = base ^ exponent mod modulus (BigNum<N>::ExpMod).
struct RSA
{
    static void Transform(unsigned char *base, unsigned char *modulus, unsigned char *exponent, unsigned char *dest);
};

} // namespace Memcard
} // namespace EA

// Runs the RSA and BigNum self test of the memory card library.
void RSA_UnitTest();

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_RSA_H
