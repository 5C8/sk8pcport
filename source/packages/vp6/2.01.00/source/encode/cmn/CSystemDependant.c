// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's machine-specific setup: installs the C versions of the error, subtraction, quantization and
/// transform functions behind the encoder's function pointers.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary.

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/dct.h"
#include "../../decode/cmn/quantize.h"
#include "../../decode/cmn/vputil_if.h"
#include "mcomp.h"

unsigned int (*GetMBFieldVertVar)(CP_INSTANCE *cpi);
unsigned int (*GetBlockReconErr)(CP_INSTANCE *cpi);
unsigned int (*GetMBFrameVertVar)(CP_INSTANCE *cpi);

/**
  \brief Installs the encoder's functions: the C error measures, block subtractions, quantizer and forward DCT, and
         the inverse DCT per number of coded coefficients (DC only for up to 1, the 10-coefficient version for up to
         10, the full transform above).
*/
// 0x83CE74F8
void CMachineSpecificConfig(void)
{
    int i;

    GetSAD = GetSumAbsDiffs;
    GetSAD16 = GetSumAbsDiffs16;
    GetSadHalfPixel = GetHalfPixelSumAbsDiffs;
    GetInterError = GetInterErr;
    GetIntraError = GetIntraErrorC;
    Sub8 = SUB8;
    Sub8_128 = SUB8_128;
    Sub8Av2 = SUB8AV2;
    VP6_quantize = VP6_quantize_c;
    GetMBFrameVertVar = GetMBFrameVerticalVariance;
    GetMBFieldVertVar = GetMBFieldVerticalVariance;
    FiltBlockBilGetSad = FiltBlockBilGetSad_C;
    GetBlockReconErr = ComputeBlockReconError;

    for (i = 0; i <= 64; i++)
    {
        if (i <= 1)
            idctc[i] = IDct1;
        else if (i <= 10)
            idctc[i] = IDct10;
        else
            idctc[i] = IDctSlow;
    }

    fdct_short = fdct_short_C;
}
