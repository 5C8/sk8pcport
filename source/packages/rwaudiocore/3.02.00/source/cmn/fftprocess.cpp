// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The FFT itself: table set-up (FFT_Init) and the in-place forward/inverse transforms of complex data (radix-2
/// decimation in time with the first three stages and the trivial butterflies unrolled) and of real data (a complex
/// transform of half the length plus a split/merge pass).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the order of the definitions follow the Skate 2 PDB (rwaudiocore 4.04.00 fftprocess.cpp:
/// FFT_Init line 78, FFT_ForwardComplex 522, FFT_ForwardReal 2516, FFT_InverseComplex 2941, FFT_InverseReal 5050).
/// The bodies are EAAudioCore's later unrolled scalar versions (FFT_ForwardComplexUnoptimized and
/// FFT_InverseComplexUnoptimized there), which this version uses as FFT_ForwardComplex / FFT_InverseComplex: no VMX
/// path, no System or StackAllocator parameters.

#include <math.h>
#include "rw/audio/core/private/fft.h"
#include "rw/audio/core/private/pbase.h"

namespace rw {
namespace audio {
namespace core {

/*======================================================================*
    Types
*======================================================================*/

/// Working view of an FFT instance block: its header values and table pointers.
struct FFTInstance
{
    // 0x83142DF8
    FFTInstance(void *pData)
    {
        FFTInstanceHeader *pInstance = static_cast<FFTInstanceHeader *>(pData);
        nOrder = pInstance->nOrder;
        tableLength = pInstance->tableLength;
        nLength = pInstance->nLength;
        pCosTable = reinterpret_cast<float *>(static_cast<char *>(pData) + pInstance->cosTableOffset);
        pSinTable = reinterpret_cast<float *>(static_cast<char *>(pData) + pInstance->sinTableOffset);
        pBitRevTable = reinterpret_cast<int *>(static_cast<char *>(pData) + pInstance->bitRevTableOffset);
    }

    int nOrder;
    int tableLength;
    int nLength;
    float *pCosTable;
    float *pSinTable;
    int *pBitRevTable;
};

/*======================================================================*
    Constants
 *======================================================================*/

#define COS_PI_BY_4         0.70710678f

/*======================================================================*
    Functions
 *======================================================================*/

/**
  \brief Initializes the sine, cosine and bit reverse tables of an FFT instance allocated by FFT_Alloc.
  \param pInstance  The instance block.
  \return           0.
*/
// 0x83142E38
int FFT_Init(void *pInstance)
{
    // A literal (not pbase.h's PI object): the binary loads it as a constant pool float.
    const float pi = 3.14159274f;
    FFTInstance f = FFTInstance(pInstance);

    // Initialize the cosine table
    for (int i = 0; i < f.tableLength; i++)
    {
        f.pCosTable[i] = cosf((pi * i) / f.nLength);
        f.pSinTable[i] = sinf((pi * i) / f.nLength);
    }

    // Initialize the bit reverse table
    for (int i = 0; i < f.nLength; i++)
    {
        unsigned int nTemp = static_cast<unsigned int>(i);
        f.pBitRevTable[i] = 0;

        for (int j = 0; j < f.nOrder; j++)
        {
            f.pBitRevTable[i] <<= 1;
            f.pBitRevTable[i] |= nTemp & 1;
            nTemp >>= 1;
        }
    }

    f.pBitRevTable[f.nLength] = static_cast<int>(f.nLength);
    f.pBitRevTable[f.nLength + 1] = static_cast<int>(f.nLength + 1);

    return 0;
}

/**
  \brief Calculates the FFT of a complex signal in place resulting in a complex signal.
  \param pInstance  The FFT instance (FFT_Alloc with isComplex, FFT_Init).
  \param pData      2^nOrder interleaved real and imaginary values.
*/
// 0x83142F78
void FFT_ForwardComplex(void *pInstance, float *pData)
{
    FFTInstance f = FFTInstance(pInstance);
    float *pCos, *pSin;
    int *pBitRev;
    float fRealA, fRealB, fImagA, fImagB;
    float fCos, fSin;
    float fTemp1, fTemp2;
    int nBlocks, nPoints, nBaseA, nBaseB;
    int nLength;
    int i, j, k, m, r;

    // Set the table pointers
    pCos = f.pCosTable;
    pSin = f.pSinTable;
    pBitRev = f.pBitRevTable;

    // Set the transform length
    nLength = 1 << f.nOrder;

    // Bit reverse the data
    for (i = 0, j = 0; i < nLength; i++, j += 2)
    {
        if (i < pBitRev[i])
        {
            fRealA = pData[j];
            fImagA = pData[j + 1];

            k = pBitRev[i] << 1;

            pData[j] = pData[k];
            pData[j + 1] = pData[k + 1];
            pData[k] = fRealA;
            pData[k + 1] = fImagA;
        }
    }

    // Calculate the first stage
    for (j = 0; j < nLength << 1; j += 4)
    {
        // Butterfly 1
        fRealA = pData[j];
        fImagA = pData[j + 1];
        fRealB = pData[j + 2];
        fImagB = pData[j + 3];

        pData[j] = fRealA + fRealB;
        pData[j + 1] = fImagA + fImagB;
        pData[j + 2] = fRealA - fRealB;
        pData[j + 3] = fImagA - fImagB;
    }

    // Calculate the second stage
    for (j = 0; j < nLength << 1; j += 8)
    {
        // Butterfly 1
        fRealA = pData[j];
        fImagA = pData[j + 1];
        fRealB = pData[j + 4];
        fImagB = pData[j + 5];

        pData[j] = fRealA + fRealB;
        pData[j + 1] = fImagA + fImagB;
        pData[j + 4] = fRealA - fRealB;
        pData[j + 5] = fImagA - fImagB;

        // Butterfly 2
        fRealA = pData[j + 2];
        fImagA = pData[j + 3];
        fRealB = pData[j + 6];
        fImagB = pData[j + 7];

        pData[j + 2] = fRealA + fImagB;
        pData[j + 3] = fImagA - fRealB;
        pData[j + 6] = fRealA - fImagB;
        pData[j + 7] = fImagA + fRealB;
    }

    // Calculate the third stage
    for (j = 0; j < nLength << 1; j += 16)
    {
        // Butterfly 1
        fRealA = pData[j];
        fImagA = pData[j + 1];
        fRealB = pData[j + 8];
        fImagB = pData[j + 9];

        pData[j] = fRealA + fRealB;
        pData[j + 1] = fImagA + fImagB;
        pData[j + 8] = fRealA - fRealB;
        pData[j + 9] = fImagA - fImagB;

        // Butterfly 2
        fRealA = pData[j + 4];
        fImagA = pData[j + 5];
        fRealB = pData[j + 12];
        fImagB = pData[j + 13];

        pData[j + 4] = fRealA + fImagB;
        pData[j + 5] = fImagA - fRealB;
        pData[j + 12] = fRealA - fImagB;
        pData[j + 13] = fImagA + fRealB;

        // Butterfly 3
        fRealA = pData[j + 2];
        fImagA = pData[j + 3];
        fTemp1 = COS_PI_BY_4 * pData[j + 10];
        fTemp2 = COS_PI_BY_4 * pData[j + 11];
        fRealB = fTemp1 + fTemp2;
        fImagB = fTemp1 - fTemp2;

        pData[j + 2] = fRealA + fRealB;
        pData[j + 3] = fImagA - fImagB;
        pData[j + 10] = fRealA - fRealB;
        pData[j + 11] = fImagA + fImagB;
        // Butterfly 4
        fRealA = pData[j + 6];
        fImagA = pData[j + 7];
        fTemp1 = COS_PI_BY_4 * pData[j + 14];
        fTemp2 = COS_PI_BY_4 * pData[j + 15];
        fRealB = fTemp1 - fTemp2;
        fImagB = fTemp1 + fTemp2;

        pData[j + 6] = fRealA - fRealB;
        pData[j + 7] = fImagA - fImagB;
        pData[j + 14] = fRealA + fRealB;
        pData[j + 15] = fImagA + fImagB;
    }

    // Calculate the remaining stages
    nBlocks = nLength >> 4;
    nPoints = 16;

    for (i = 0; i < f.nOrder - 3; i++)
    {
        nBaseA = 0;

        for (j = 0; j < nBlocks; j++)
        {
            nBaseB = nBaseA + nPoints;

            // Calculate the trivial butterflies

            // Butterfly 1
            fRealA = pData[nBaseA];
            fImagA = pData[nBaseA + 1];
            fRealB = pData[nBaseB];
            fImagB = pData[nBaseB + 1];

            pData[nBaseA] = fRealA + fRealB;
            pData[nBaseA + 1] = fImagA + fImagB;
            pData[nBaseB] = fRealA - fRealB;
            pData[nBaseB + 1] = fImagA - fImagB;

            // Butterfly 2
            m = nPoints >> 1;

            fRealA = pData[nBaseA + m];
            fImagA = pData[nBaseA + m + 1];
            fRealB = pData[nBaseB + m];
            fImagB = pData[nBaseB + m + 1];

            pData[nBaseA + m] = fRealA + fImagB;
            pData[nBaseA + m + 1] = fImagA - fRealB;
            pData[nBaseB + m] = fRealA - fImagB;
            pData[nBaseB + m + 1] = fImagA + fRealB;

            // Butterfly 3
            m = nPoints >> 2;

            fRealA = pData[nBaseA + m];
            fImagA = pData[nBaseA + m + 1];
            fTemp1 = COS_PI_BY_4 * pData[nBaseB + m];
            fTemp2 = COS_PI_BY_4 * pData[nBaseB + m + 1];
            fRealB = fTemp1 + fTemp2;
            fImagB = fTemp1 - fTemp2;

            pData[nBaseA + m] = fRealA + fRealB;
            pData[nBaseA + m + 1] = fImagA - fImagB;
            pData[nBaseB + m] = fRealA - fRealB;
            pData[nBaseB + m + 1] = fImagA + fImagB;

            // Butterfly 4
            m = (nPoints >> 1) + (nPoints >> 2);

            fRealA = pData[nBaseA + m];
            fImagA = pData[nBaseA + m + 1];
            fTemp1 = COS_PI_BY_4 * pData[nBaseB + m];
            fTemp2 = COS_PI_BY_4 * pData[nBaseB + m + 1];
            fRealB = fTemp1 - fTemp2;
            fImagB = fTemp1 + fTemp2;

            pData[nBaseA + m] = fRealA - fRealB;
            pData[nBaseA + m + 1] = fImagA - fImagB;
            pData[nBaseB + m] = fRealA + fRealB;
            pData[nBaseB + m + 1] = fImagA + fImagB;

            // Calculate the remaining butterflies
            for (k = 2; k < nPoints >> 2; k += 2)
            {
                r = k * nBlocks;
                fCos = pCos[r];
                fSin = pSin[r];

                // Butterfly 1
                fRealA = pData[nBaseA + k];
                fImagA = pData[nBaseA + k + 1];
                fRealB = fCos * pData[nBaseB + k] + fSin * pData[nBaseB + k + 1];
                fImagB = fCos * pData[nBaseB + k + 1] - fSin * pData[nBaseB + k];

                pData[nBaseA + k] = fRealA + fRealB;
                pData[nBaseA + k + 1] = fImagA + fImagB;
                pData[nBaseB + k] = fRealA - fRealB;
                pData[nBaseB + k + 1] = fImagA - fImagB;

                // Butterfly 2
                m = nPoints - k;

                fRealA = pData[nBaseA + m];
                fImagA = pData[nBaseA + m + 1];
                fRealB = - fCos * pData[nBaseB + m] + fSin * pData[nBaseB + m + 1];
                fImagB = - fCos * pData[nBaseB + m + 1] - fSin * pData[nBaseB + m];

                pData[nBaseA + m] = fRealA + fRealB;
                pData[nBaseA + m + 1] = fImagA + fImagB;
                pData[nBaseB + m] = fRealA - fRealB;
                pData[nBaseB + m + 1] = fImagA - fImagB;

                // Butterfly 3
                m = (nPoints >> 1) - k;

                fRealA = pData[nBaseA + m];
                fImagA = pData[nBaseA + m + 1];
                fRealB = fSin * pData[nBaseB + m] + fCos * pData[nBaseB + m + 1];
                fImagB = fSin * pData[nBaseB + m + 1] - fCos * pData[nBaseB + m];

                pData[nBaseA + m] = fRealA + fRealB;
                pData[nBaseA + m + 1] = fImagA + fImagB;
                pData[nBaseB + m] = fRealA - fRealB;
                pData[nBaseB + m + 1] = fImagA - fImagB;

                // Butterfly 4
                m = (nPoints >> 1) + k;

                fRealA = pData[nBaseA + m];
                fImagA = pData[nBaseA + m + 1];
                fRealB = - fSin * pData[nBaseB + m] + fCos * pData[nBaseB + m + 1];
                fImagB = - fSin * pData[nBaseB + m + 1] - fCos * pData[nBaseB + m];

                pData[nBaseA + m] = fRealA + fRealB;
                pData[nBaseA + m + 1] = fImagA + fImagB;
                pData[nBaseB + m] = fRealA - fRealB;
                pData[nBaseB + m + 1] = fImagA - fImagB;
            }

            nBaseA += nPoints << 1;
        }

        nBlocks >>= 1;
        nPoints <<= 1;
    }
}

/**
  \brief Calculates the FFT of a real signal in place: a complex FFT of half the length, then the split into the
         spectrum of the real signal.
  \param pInstance  The FFT instance (FFT_Alloc without isComplex, FFT_Init).
  \param pData      2^(nOrder + 1) real samples, plus room for two more values (the Nyquist bin).
*/
// 0x831436F0
void FFT_ForwardReal(void *pInstance, float *pData)
{
    FFTInstance f = FFTInstance(pInstance);
    float *pCos, *pSin;
    float fRealA, fRealB, fImagA, fImagB, fCos, fSin, fTemp1, fTemp2, fTemp3, fTemp4;
    int nLength;
    int i, j;

    // Perform the half length complex FFT
    FFT_ForwardComplex(pInstance, pData);

    // Set the table pointers
    pCos = f.pCosTable;
    pSin = f.pSinTable;

    // Set the actual transform length
    nLength = 1 << (f.nOrder + 1);

    // Required for symmetry
    pData[nLength] = pData[0];
    pData[nLength + 1] = pData[1];

    // Transform the data from a complex FFT of half the length
    for (i = 0, j = 0; i <= nLength >> 1; i += 2, j++)
    {
        fRealA = pData[i] + pData[nLength - i];
        fRealB = pData[i] - pData[nLength - i];
        fImagA = pData[i + 1] + pData[nLength - i + 1];
        fImagB = pData[i + 1] - pData[nLength - i + 1];

        fCos = pCos[j];
        fSin = pSin[j];

        fTemp1 = fSin * fRealB;
        fTemp2 = fCos * fRealB;
        fTemp3 = fSin * fImagA;
        fTemp4 = fCos * fImagA;

        pData[i] = (fRealA - fTemp1 + fTemp4) / 2;
        pData[i + 1] = (fImagB - fTemp2 - fTemp3) / 2;
        pData[nLength - i] = (fRealA + fTemp1 - fTemp4) / 2;
        pData[nLength - i + 1] = (- fImagB - fTemp2 - fTemp3) / 2;
    }
}

/**
  \brief Calculates the inverse FFT of a complex signal in place resulting in a complex signal, normalized by
         1 / length.
  \param pInstance  The FFT instance.
  \param pData      2^nOrder interleaved real and imaginary values.
*/
// 0x83143800
void FFT_InverseComplex(void *pInstance, float *pData)
{
    FFTInstance f = FFTInstance(pInstance);
    float *pCos, *pSin;
    int *pBitRev;
    float fRealA, fRealB, fImagA, fImagB;
    float fCos, fSin;
    float fTemp1, fTemp2;
    int nBlocks, nPoints, nBaseA, nBaseB;
    int nLength;
    int i, j, k, m, r;

    // Set the table pointers
    pCos = f.pCosTable;
    pSin = f.pSinTable;
    pBitRev = f.pBitRevTable;

    // Set the transform length
    nLength = 1 << f.nOrder;

    // Calculate length inverse for efficient normalization
    float nLengthInverse = 1.0f / (static_cast<float>(nLength));

    // Bit reverse the data
    for (i = 0, j = 0; i < nLength; i++, j += 2)
    {
        if (i < pBitRev[i])
        {
            fRealA = pData[j];
            fImagA = pData[j + 1];

            k = pBitRev[i] << 1;

            pData[j] = pData[k];
            pData[j + 1] = pData[k + 1];
            pData[k] = fRealA;
            pData[k + 1] = fImagA;
        }
    }

    // Perform the inverse FFT (Decimation in Time)

    // Calculate the first stage and normalize to fft length nLength
    // (i.e., either the FFT and iFFT must each include a multiplicative
    //  factor of 1/(N^.5), or one of the two only must include a
    //  multiplicative factor of 1/N. The latter is more efficient, and so
    //  we multiply by 1/N here)
    for (j = 0; j < nLength << 1; j += 4)
    {
        // Butterfly 1
        fRealA = pData[j];
        fImagA = pData[j + 1];
        fRealB = pData[j + 2];
        fImagB = pData[j + 3];

        pData[j] = (fRealA + fRealB) * nLengthInverse;
        pData[j + 1] = (fImagA + fImagB) * nLengthInverse;
        pData[j + 2] = (fRealA - fRealB) * nLengthInverse;
        pData[j + 3] = (fImagA - fImagB) * nLengthInverse;
    }

    // Calculate the second stage
    for (j = 0; j < nLength << 1; j += 8)
    {
        // Butterfly 1
        fRealA = pData[j];
        fImagA = pData[j + 1];
        fRealB = pData[j + 4];
        fImagB = pData[j + 5];

        pData[j] = fRealA + fRealB;
        pData[j + 1] = fImagA + fImagB;
        pData[j + 4] = fRealA - fRealB;
        pData[j + 5] = fImagA - fImagB;

        // Butterfly 2
        fRealA = pData[j + 2];
        fImagA = pData[j + 3];
        fRealB = pData[j + 6];
        fImagB = pData[j + 7];

        pData[j + 2] = fRealA - fImagB;
        pData[j + 3] = fImagA + fRealB;
        pData[j + 6] = fRealA + fImagB;
        pData[j + 7] = fImagA - fRealB;
    }

    // Calculate the third stage
    for (j = 0; j < nLength << 1; j += 16)
    {
        // Butterfly 1
        fRealA = pData[j];
        fImagA = pData[j + 1];
        fRealB = pData[j + 8];
        fImagB = pData[j + 9];

        pData[j] = fRealA + fRealB;
        pData[j + 1] = fImagA + fImagB;
        pData[j + 8] = fRealA - fRealB;
        pData[j + 9] = fImagA - fImagB;

        // Butterfly 2
        fRealA = pData[j + 4];
        fImagA = pData[j + 5];
        fRealB = pData[j + 12];
        fImagB = pData[j + 13];

        pData[j + 4] = fRealA - fImagB;
        pData[j + 5] = fImagA + fRealB;
        pData[j + 12] = fRealA + fImagB;
        pData[j + 13] = fImagA - fRealB;

        // Butterfly 3
        fRealA = pData[j + 2];
        fImagA = pData[j + 3];
        fTemp1 = COS_PI_BY_4 * pData[j + 10];
        fTemp2 = COS_PI_BY_4 * pData[j + 11];
        fRealB = fTemp1 - fTemp2;
        fImagB = fTemp1 + fTemp2;

        pData[j + 2] = fRealA + fRealB;
        pData[j + 3] = fImagA + fImagB;
        pData[j + 10] = fRealA - fRealB;
        pData[j + 11] = fImagA - fImagB;

        // Butterfly 4
        fRealA = pData[j + 6];
        fImagA = pData[j + 7];
        fTemp1 = COS_PI_BY_4 * pData[j + 14];
        fTemp2 = COS_PI_BY_4 * pData[j + 15];
        fRealB = fTemp1 + fTemp2;
        fImagB = fTemp1 - fTemp2;

        pData[j + 6] = fRealA - fRealB;
        pData[j + 7] = fImagA + fImagB;
        pData[j + 14] = fRealA + fRealB;
        pData[j + 15] = fImagA - fImagB;
    }

    // Calculate the remaining stages
    nBlocks = nLength >> 4;
    nPoints = 16;

    for (i = 0; i < f.nOrder - 3; i++)
    {
        nBaseA = 0;

        for (j = 0; j < nBlocks; j++)
        {
            nBaseB = nBaseA + nPoints;

            // Calculate the trivial butterflies

            // Butterfly 1
            fRealA = pData[nBaseA];
            fImagA = pData[nBaseA + 1];
            fRealB = pData[nBaseB];
            fImagB = pData[nBaseB + 1];

            pData[nBaseA] = fRealA + fRealB;
            pData[nBaseA + 1] = fImagA + fImagB;
            pData[nBaseB] = fRealA - fRealB;
            pData[nBaseB + 1] = fImagA - fImagB;

            // Butterfly 2
            m = nPoints >> 1;

            fRealA = pData[nBaseA + m];
            fImagA = pData[nBaseA + m + 1];
            fRealB = pData[nBaseB + m];
            fImagB = pData[nBaseB + m + 1];

            pData[nBaseA + m] = fRealA - fImagB;
            pData[nBaseA + m + 1] = fImagA + fRealB;
            pData[nBaseB + m] = fRealA + fImagB;
            pData[nBaseB + m + 1] = fImagA - fRealB;

            // Butterfly 3
            m = nPoints >> 2;

            fRealA = pData[nBaseA + m];
            fImagA = pData[nBaseA + m + 1];
            fTemp1 = COS_PI_BY_4 * pData[nBaseB + m];
            fTemp2 = COS_PI_BY_4 * pData[nBaseB + m + 1];
            fRealB = fTemp1 - fTemp2;
            fImagB = fTemp1 + fTemp2;

            pData[nBaseA + m] = fRealA + fRealB;
            pData[nBaseA + m + 1] = fImagA + fImagB;
            pData[nBaseB + m] = fRealA - fRealB;
            pData[nBaseB + m + 1] = fImagA - fImagB;

            // Butterfly 4
            m = (nPoints >> 1) + (nPoints >> 2);

            fRealA = pData[nBaseA + m];
            fImagA = pData[nBaseA + m + 1];
            fTemp1 = COS_PI_BY_4 * pData[nBaseB + m];
            fTemp2 = COS_PI_BY_4 * pData[nBaseB + m + 1];
            fRealB = fTemp1 + fTemp2;
            fImagB = fTemp1 - fTemp2;

            pData[nBaseA + m] = fRealA - fRealB;
            pData[nBaseA + m + 1] = fImagA + fImagB;
            pData[nBaseB + m] = fRealA + fRealB;
            pData[nBaseB + m + 1] = fImagA - fImagB;

            // Calculate the remaining butterflies
            for (k = 2; k < nPoints >> 2; k += 2)
            {
                r = k * nBlocks;
                fCos = pCos[r];
                fSin = pSin[r];

                // Butterfly 1
                fRealA = pData[nBaseA + k];
                fImagA = pData[nBaseA + k + 1];
                fRealB = fCos * pData[nBaseB + k] - fSin * pData[nBaseB + k + 1];
                fImagB = fCos * pData[nBaseB + k + 1] + fSin * pData[nBaseB + k];

                pData[nBaseA + k] = fRealA + fRealB;
                pData[nBaseA + k + 1] = fImagA + fImagB;
                pData[nBaseB + k] = fRealA - fRealB;
                pData[nBaseB + k + 1] = fImagA - fImagB;

                // Butterfly 2
                m = nPoints - k;

                fRealA = pData[nBaseA + m];
                fImagA = pData[nBaseA + m + 1];
                fRealB = - fCos * pData[nBaseB + m] - fSin * pData[nBaseB + m + 1];
                fImagB = - fCos * pData[nBaseB + m + 1] + fSin * pData[nBaseB + m];

                pData[nBaseA + m] = fRealA + fRealB;
                pData[nBaseA + m + 1] = fImagA + fImagB;
                pData[nBaseB + m] = fRealA - fRealB;
                pData[nBaseB + m + 1] = fImagA - fImagB;

                // Butterfly 3
                m = (nPoints >> 1) - k;

                fRealA = pData[nBaseA + m];
                fImagA = pData[nBaseA + m + 1];
                fRealB = fSin * pData[nBaseB + m] - fCos * pData[nBaseB + m + 1];
                fImagB = fSin * pData[nBaseB + m + 1] + fCos * pData[nBaseB + m];

                pData[nBaseA + m] = fRealA + fRealB;
                pData[nBaseA + m + 1] = fImagA + fImagB;
                pData[nBaseB + m] = fRealA - fRealB;
                pData[nBaseB + m + 1] = fImagA - fImagB;

                // Butterfly 4
                m = (nPoints >> 1) + k;

                fRealA = pData[nBaseA + m];
                fImagA = pData[nBaseA + m + 1];
                fRealB = - fSin * pData[nBaseB + m] - fCos * pData[nBaseB + m + 1];
                fImagB = - fSin * pData[nBaseB + m + 1] + fCos * pData[nBaseB + m];

                pData[nBaseA + m] = fRealA + fRealB;
                pData[nBaseA + m + 1] = fImagA + fImagB;
                pData[nBaseB + m] = fRealA - fRealB;
                pData[nBaseB + m + 1] = fImagA - fImagB;
            }

            nBaseA += nPoints << 1;
        }

        nBlocks >>= 1;
        nPoints <<= 1;
    }
}

/**
  \brief Calculates the inverse FFT of a complex conjugate symmetric signal in place resulting in a real signal.
  \param pInstance  The FFT instance (FFT_Alloc without isComplex, FFT_Init).
  \param pData      The spectrum as FFT_ForwardReal leaves it; receives the real samples.
*/
// 0x83143FA8
void FFT_InverseReal(void *pInstance, float *pData)
{
    FFTInstance f = FFTInstance(pInstance);
    float *pCos, *pSin;
    float fRealA, fRealB, fImagA, fImagB;
    float fCos, fSin;
    float fTemp1, fTemp2, fTemp3, fTemp4;
    int nLength;
    int i;

    // Set the table pointers
    pCos = f.pCosTable;
    pSin = f.pSinTable;

    // Set the actual transform length
    nLength = 1 << (f.nOrder + 1);

    // Transform the data to a complex inverse FFT of half the length
    for (i = 0; i <= nLength >> 1; i += 2)
    {
        fRealA = pData[i] + pData[nLength - i];
        fRealB = pData[i] - pData[nLength - i];
        fImagA = pData[i + 1] + pData[nLength - i + 1];
        fImagB = pData[i + 1] - pData[nLength - i + 1];

        fCos = pCos[i >> 1];
        fSin = pSin[i >> 1];

        fTemp1 = fSin * fRealB;
        fTemp2 = fCos * fRealB;
        fTemp3 = fSin * fImagA;
        fTemp4 = fCos * fImagA;

        pData[i] = fRealA - fTemp1 - fTemp4;
        pData[i + 1] = fImagB + fTemp2 - fTemp3;
        pData[nLength - i] = fRealA + fTemp1 + fTemp4;
        pData[nLength - i + 1] = - fImagB + fTemp2 - fTemp3;
    }

    // Perform the half length complex inverse FFT
    FFT_InverseComplex(pInstance, pData);
}

} // namespace core
} // namespace audio
} // namespace rw
