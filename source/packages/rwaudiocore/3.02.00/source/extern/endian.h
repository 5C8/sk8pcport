// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ENDIAN: byte order helpers of rwaudiocore and its SND9 code (writing values big- or little-endian, aligned or
/// to possibly unaligned memory).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (rwaudiocore 4.04.00, source\extern\endian.h), the class name from the
/// Skate 2 PDB (a class with no listed members), the member templates from their mangled names and instances. The
/// target is big-endian (Xenon), so the big-endian writes are plain copies. Every instance in the binary is an
/// unreferenced COMDAT copy (no caller kept them out of line), so the bodies are checked only against those copies.

#ifndef ENDIAN_H
#define ENDIAN_H

#if defined _MSC_VER
    #pragma once
#endif

/// Byte order conversion: PutB/PutL write src to dst big/little-endian, Put/PutU choose by a flag; the U forms
/// copy byte by byte (dst may be unaligned and may be a byte array).
#include "eabase/eabase.h"     // EA_SYSTEM_LITTLE_ENDIAN / EA_SYSTEM_BIG_ENDIAN

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#include <string.h>

/// PC (little-endian host): the same interface with the host's order. The console's bodies assume a big-endian
/// host (big-endian = plain copy, little-endian = reversed); here big-endian stores reverse and little-endian ones
/// copy. Every form stores the value src in sizeof(T) bytes of dst in the stated order (a one-byte destination
/// takes the value), byte by byte, so dst may be unaligned or a byte array.
class ENDIAN
{
public:
    template <class T, class U> static void PutB(T &dst, U src) { StoreBig(dst, src); }
    template <class T, class U> static void PutUB(T &dst, U &src) { StoreBig(dst, src); }
    template <class T, class U> static void PutL(T &dst, U src) { StoreLittle(dst, src); }
    template <class T, class U> static void PutUL(T &dst, U &src) { StoreLittle(dst, src); }
    template <class T, class U> static void Put(bool bigEndian, T &dst, U src)
    {
        if (bigEndian == true)
            StoreBig(dst, src);
        else
            StoreLittle(dst, src);
    }
    template <class T, class U> static void PutU(bool bigEndian, T &dst, U &src)
    {
        if (bigEndian == true)
            StoreBig(dst, src);
        else
            StoreLittle(dst, src);
    }

private:
    template <class U> static unsigned long long ValueOf(const U &src)
    {
        unsigned long long v = 0;
        memcpy(&v, &src, sizeof(U) < sizeof(v) ? sizeof(U) : sizeof(v));
        return v;
    }
    template <class T, class U> static void StoreBig(T &dst, const U &src)
    {
        const unsigned long long v = ValueOf(src);
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned int n = sizeof(T);
        for (unsigned int i = 0; i < n; ++i)
            pDst[i] = static_cast<unsigned char>(v >> (8 * (n - 1 - i)));
    }
    template <class T, class U> static void StoreLittle(T &dst, const U &src)
    {
        const unsigned long long v = ValueOf(src);
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        for (unsigned int i = 0; i < sizeof(T); ++i)
            pDst[i] = static_cast<unsigned char>(v >> (8 * i));
    }
};
#else
class ENDIAN
{
public:
    /**
      \brief Writes src to dst in big-endian (native) order.
    */
    // 0x831764A8: PutB<int,int>
    // 0x831765A0: PutB<short,short>
    template <class T, class U>
    static void PutB(T &dst, U src)
    {
        Copy(dst, src);
    }

    /**
      \brief Writes src to dst in big-endian (native) order, byte by byte.
    */
    // 0x831764B0: PutUB<int,unsigned int>
    // 0x831764D8: PutUB<int,int>
    // 0x83176500: PutUB<short,short>
    // 0x831765A8: PutUB<unsigned short,unsigned short>
    // 0x831765C0: PutUB<unsigned int,unsigned int>
    // 0x831768E0: PutUB<char [4],int>
    // 0x83176908: PutUB<char [2],unsigned short>
    // 0x83176920: PutUB<signed char [1],int>
    // 0x83176930: PutUB<char [2],int>
    // 0x83177DB0: PutUB<unsigned long,unsigned long>
    // 0x83177DD8: PutUB<short,unsigned short>
    template <class T, class U>
    static void PutUB(T &dst, U &src)
    {
        CopyU(dst, src);
    }

    /**
      \brief Writes src to dst in little-endian order.
    */
    // 0x83183DC0: PutL<short,short>
    // 0x83184830: PutL<int,int>
    template <class T, class U>
    static void PutL(T &dst, U src)
    {
        Reverse(dst, src);
    }

    /**
      \brief Writes src to dst in little-endian order, byte by byte.
    */
    // 0x83183D80: PutUL<unsigned int,unsigned int>
    // 0x83183DA8: PutUL<unsigned short,unsigned short>
    // 0x831841A8: PutUL<short,short>
    // 0x83184858: PutUL<unsigned long,unsigned long>
    // 0x83184880: PutUL<short,unsigned short>
    template <class T, class U>
    static void PutUL(T &dst, U &src)
    {
        Reverse(dst, src);
    }

    /**
      \brief Writes src to dst in big-endian order when bigEndian is true, else little-endian.
    */
    // 0x8318DE38: Put<int,int>
    template <class T, class U>
    static void Put(bool bigEndian, T &dst, U src)
    {
        if (bigEndian == true)
            Copy(dst, src);
        else
            Reverse(dst, src);
    }

    /**
      \brief Writes src to dst byte by byte, big-endian when bigEndian is true, else little-endian.
    */
    // 0x8318DDA8: PutU<short,short>
    // 0x8318DDE0: PutU<unsigned int,unsigned int>
    // 0x8318DE78: PutU<unsigned long,unsigned long>
    // 0x8318DED0: PutU<short,unsigned short>
    template <class T, class U>
    static void PutU(bool bigEndian, T &dst, U &src)
    {
        if (bigEndian == true)
            CopyU(dst, src);
        else
            Reverse(dst, src);
    }

private:
    /// Aligned native-order store.
    // 0x831644E0: Copy<int,int>
    // 0x83164550: Copy<short,short>
    template <class T, class U>
    static void Copy(T &dst, U src)
    {
        dst = src;
    }

    /// Native-order store of sizeof(T) bytes, byte by byte (a one-byte destination takes the value).
    // 0x831644E8: CopyU<int,unsigned int>
    // 0x83164510: CopyU<int,int>
    // 0x83164538: CopyU<short,short>
    // 0x83164558: CopyU<unsigned short,unsigned short>
    // 0x83164570: CopyU<unsigned int,unsigned int>
    // 0x831645A8: CopyU<char [4],int>
    // 0x831645D0: CopyU<char [2],unsigned short>
    // 0x831645E8: CopyU<signed char [1],int>
    // 0x831645F8: CopyU<char [2],int>
    // 0x831647A0: CopyU<unsigned long,unsigned long>
    // 0x831647C8: CopyU<short,unsigned short>
    template <class T, class U>
    static void CopyU(T &dst, U &src)
    {
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned char *pSrc = reinterpret_cast<const unsigned char *>(&src);

        // Spelled out per size, not a loop: AiffWriter::Process (0x83181698) unrolls its sample loop around an
        // inlined PutUB<short,short>, which this compiler does not do around an inner loop.
        if (sizeof(T) == 1)
        {
            pDst[0] = static_cast<unsigned char>(src);
        }
        else if (sizeof(T) == 2)
        {
            pDst[0] = pSrc[0];
            pDst[1] = pSrc[1];
        }
        else if (sizeof(T) == 4)
        {
            pDst[0] = pSrc[0];
            pDst[1] = pSrc[1];
            pDst[2] = pSrc[2];
            pDst[3] = pSrc[3];
        }
    }

    // The ReverseN_M helpers write the low N bytes of an M-byte source to dst in reversed byte order.

    // 0x83164610: Reverse2_2<unsigned int,unsigned int>
    // 0x831646D8: Reverse2_2<unsigned short,unsigned short>
    // 0x831647E0: Reverse2_2<short,short>
    // 0x831648A8: Reverse2_2<int,int>
    // 0x83164970: Reverse2_2<unsigned long,unsigned long>
    // 0x83164A38: Reverse2_2<short,unsigned short>
    template <class T, class U>
    static void Reverse2_2(T &dst, U &src)
    {
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned char *pSrc = reinterpret_cast<const unsigned char *>(&src);
        pDst[0] = pSrc[1];
        pDst[1] = pSrc[0];
    }

    // 0x83164628: Reverse2_4<unsigned int,unsigned int>
    // 0x831646F0: Reverse2_4<unsigned short,unsigned short>
    // 0x831647F8: Reverse2_4<short,short>
    // 0x831648C0: Reverse2_4<int,int>
    // 0x83164988: Reverse2_4<unsigned long,unsigned long>
    // 0x83164A50: Reverse2_4<short,unsigned short>
    template <class T, class U>
    static void Reverse2_4(T &dst, U &src)
    {
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned char *pSrc = reinterpret_cast<const unsigned char *>(&src);
        pDst[0] = pSrc[3];
        pDst[1] = pSrc[2];
    }

    // 0x83164640: Reverse4_4<unsigned int,unsigned int>
    // 0x83164708: Reverse4_4<unsigned short,unsigned short>
    // 0x83164810: Reverse4_4<short,short>
    // 0x831648D8: Reverse4_4<int,int>
    // 0x831649A0: Reverse4_4<unsigned long,unsigned long>
    // 0x83164A68: Reverse4_4<short,unsigned short>
    template <class T, class U>
    static void Reverse4_4(T &dst, U &src)
    {
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned char *pSrc = reinterpret_cast<const unsigned char *>(&src);
        pDst[0] = pSrc[3];
        pDst[1] = pSrc[2];
        pDst[2] = pSrc[1];
        pDst[3] = pSrc[0];
    }

    // 0x83164668: Reverse4_8<unsigned int,unsigned int>
    // 0x83164730: Reverse4_8<unsigned short,unsigned short>
    // 0x83164838: Reverse4_8<short,short>
    // 0x83164900: Reverse4_8<int,int>
    // 0x831649C8: Reverse4_8<unsigned long,unsigned long>
    // 0x83164A90: Reverse4_8<short,unsigned short>
    template <class T, class U>
    static void Reverse4_8(T &dst, U &src)
    {
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned char *pSrc = reinterpret_cast<const unsigned char *>(&src);
        pDst[0] = pSrc[7];
        pDst[1] = pSrc[6];
        pDst[2] = pSrc[5];
        pDst[3] = pSrc[4];
    }

    // 0x83164690: Reverse8_8<unsigned int,unsigned int>
    // 0x83164758: Reverse8_8<unsigned short,unsigned short>
    // 0x83164860: Reverse8_8<short,short>
    // 0x83164928: Reverse8_8<int,int>
    // 0x831649F0: Reverse8_8<unsigned long,unsigned long>
    // 0x83164AB8: Reverse8_8<short,unsigned short>
    template <class T, class U>
    static void Reverse8_8(T &dst, U &src)
    {
        unsigned char *pDst = reinterpret_cast<unsigned char *>(&dst);
        const unsigned char *pSrc = reinterpret_cast<const unsigned char *>(&src);
        pDst[0] = pSrc[7];
        pDst[1] = pSrc[6];
        pDst[2] = pSrc[5];
        pDst[3] = pSrc[4];
        pDst[4] = pSrc[3];
        pDst[5] = pSrc[2];
        pDst[6] = pSrc[1];
        pDst[7] = pSrc[0];
    }

    /// Byte-reversed store, choosing the helper by the sizes of dst and src (every instance names all five).
    // 0x83177D70: Reverse<unsigned int,unsigned int>
    // 0x83177D98: Reverse<unsigned short,unsigned short>
    // 0x83177DF0: Reverse<short,short>
    // 0x83177E08: Reverse<int,int>
    // 0x83177E30: Reverse<unsigned long,unsigned long>
    // 0x83177E58: Reverse<short,unsigned short>
    template <class T, class U>
    static void Reverse(T &dst, U &src)
    {
        if (sizeof(T) == 2 && sizeof(U) == 2)
            Reverse2_2(dst, src);
        else if (sizeof(T) == 2 && sizeof(U) == 4)
            Reverse2_4(dst, src);
        else if (sizeof(T) == 4 && sizeof(U) == 4)
            Reverse4_4(dst, src);
        else if (sizeof(T) == 4 && sizeof(U) == 8)
            Reverse4_8(dst, src);
        else if (sizeof(T) == 8 && sizeof(U) == 8)
            Reverse8_8(dst, src);
    }
};
#endif // EA_SYSTEM_LITTLE_ENDIAN

#endif // ENDIAN_H
