// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Creation and deletion of the VP6 decoder instance (PB_INSTANCE) and its block work buffers, and the library's
/// initialization.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it pb_globals.c; parameter and local names are Skate 2's and Skate It's; the asserts sit on the lines the
/// binary passes, 141, 145 and 149).

#include "vp6/type_aliases.h"

#include <assert.h>
#include <string.h>

#include "pbdll.h"
#include "duck_mem.h"

/**
  \brief Frees the block work buffers (VP6_AllocateTmpBuffers) and clears their pointers.
  \param pbi  The decoder instance.
*/
// 0x83CCEDB0
void VP6_DeleteTmpBuffers(PB_INSTANCE *pbi)
{
    if (pbi->ReconDataBuffer)
        duck_freeAlign(pbi->ReconDataBuffer);
    if (pbi->TmpDataBuffer)
        duck_freeAlign(pbi->TmpDataBuffer);
    if (pbi->TmpReconBuffer)
        duck_freeAlign(pbi->TmpReconBuffer);
    if (pbi->tempAlignedBuffer)
        duck_freeAlign(pbi->tempAlignedBuffer);

    pbi->ReconDataBuffer = 0;
    pbi->TmpDataBuffer = 0;
    pbi->TmpReconBuffer = 0;
    pbi->tempAlignedBuffer = 0;
}

// (Blank lines: VP6_AllocateTmpBuffers' asserts pass the line numbers of the original file, 141 .. 149.)

/// Which coding modes predict from a motion vector (VP6_ReconstructBlock filters the prediction for them).
// 0x8253C42C (a pb_globals.obj symbol in the map)
const int VP6_ModeUsesMC[] = { 0, 0, 1, 1, 1, 0, 1, 1, 1, 1 };


















































































/**
  \brief Allocates the block work buffers, 128-byte aligned: three blocks of 64 coefficients (reconstruction data,
         temporary data, temporary reconstruction) and 128 words of aligned scratch memory. Frees the previous
         buffers first; on failure frees all of them.
  \param pbi  The decoder instance.
  \return     1 when every buffer was allocated, 0 otherwise.
*/
// 0x83CCEE30
int VP6_AllocateTmpBuffers(PB_INSTANCE *pbi)
{
    VP6_DeleteTmpBuffers(pbi);

    pbi->ReconDataBuffer = (short *)duck_mallocAlign(64 * sizeof(short), 128, DMEM_GENERAL);
    if (!pbi->ReconDataBuffer) { VP6_DeleteTmpBuffers(pbi); return 0; }
    assert(((long)pbi->ReconDataBuffer & (128-1)) == 0);

    pbi->TmpDataBuffer = (short *)duck_mallocAlign(64 * sizeof(short), 128, DMEM_GENERAL);
    if (!pbi->TmpDataBuffer) { VP6_DeleteTmpBuffers(pbi); return 0; }
    assert(((long)pbi->TmpDataBuffer & (128-1)) == 0);

    pbi->TmpReconBuffer = (short *)duck_mallocAlign(64 * sizeof(short), 128, DMEM_GENERAL);
    if (!pbi->TmpReconBuffer) { VP6_DeleteTmpBuffers(pbi); return 0; }
    assert(((long)pbi->TmpReconBuffer & (128-1)) == 0);

    pbi->tempAlignedBuffer = (int *)duck_mallocAlign(128 * sizeof(int), 128, DMEM_GENERAL);
    if (!pbi->tempAlignedBuffer) { VP6_DeleteTmpBuffers(pbi); return 0; }

    return 1;
}

/**
  \brief Deletes a decoder instance: its block work buffers, quantizer and frame geometry, then the instance itself.
  \param pbi  The instance; cleared.
*/
// 0x83CCEF48
void VP6_DeletePBInstance(PB_INSTANCE **pbi)
{
    if (*pbi)
    {
        VP6_DeleteTmpBuffers(*pbi);
        VP6_DeleteQuantizer(&(*pbi)->quantizer);
        DeleteFrameInfoInstance(&(*pbi)->frameinfo);
    }

    duck_freeAlign(*pbi);
    *pbi = 0;
}

/**
  \brief Creates a decoder instance (16-byte aligned, cleared) with its block work buffers, an empty configuration,
         no post-processing, cleared DC and AC probabilities, and the decoder (not encoder) role.
  \return  The instance, or 0 when an allocation failed.
*/
// 0x83CCEFA8
PB_INSTANCE *VP6_CreatePBInstance(void)
{
    PB_INSTANCE *pbi;
    CONFIG_TYPE ConfigurationInit = { 0, 0, 0, 0, 0 };

    pbi = (PB_INSTANCE *)duck_mallocAlign(sizeof(PB_INSTANCE), 16, DMEM_GENERAL);
    if (!pbi)
        return 0;

    memset((void *)pbi, 0, sizeof(PB_INSTANCE));
    memcpy((void *)&pbi->Configuration, &ConfigurationInit, sizeof(CONFIG_TYPE));

    if (!VP6_AllocateTmpBuffers(pbi))
    {
        duck_freeAlign(pbi);
        return 0;
    }

    pbi->PostProcessingLevel = 0;
    memset((void *)pbi->DcProbs, 0, sizeof(pbi->DcProbs));
    memset((void *)pbi->AcProbs, 0, sizeof(pbi->AcProbs));
    pbi->UsingEncoder = 0;

    return pbi;
}

/**
  \brief Initializes the decoder library: selects the machine-specific functions and builds the shared tables.
*/
// 0x83CCF070
void VP6_VPInitLibrary()
{
    VP6_DMachineSpecificConfig();
    InitVPUtil();
}

/**
  \brief Shuts the decoder library down (nothing to do).
*/
// 0x83CCF098
void VP6_VPDeInitLibrary()
{
}
