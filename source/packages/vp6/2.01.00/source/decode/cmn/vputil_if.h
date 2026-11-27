// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The decoder's interface to vputil.c (the shared reconstruction and filter helpers).
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (vp6 2.02.01:
/// every module that includes pbdll.h lists it, vputil.cpp too). Which functions it declared is UNPROVEN; it holds
/// vputil.c's functions and function pointers, and the two uoptsystemdependant.c functions vputil.c calls.

#ifndef VP6_VPUTIL_IF_H
#define VP6_VPUTIL_IF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/type_aliases.h"

// vputil.c: the function pointers UtilMachineSpecificConfig installs.
extern void (*FilterBlockBil_8)(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT8 *ReconRefPtr, UINT32 PixelsPerLine,
                                INT32 ModX, INT32 ModY);
extern void (*fdct_short)(INT16 *InputData, INT16 *OutputData);
/// Restores the processor state after vector code (ClearSysState_C does nothing on Xenon; UtilMachineSpecificConfig sets it).
extern void (*ClearSysState)(void);
extern void (*SubtractBlock)(UINT8 *SrcBlock, INT16 *DestPtr, UINT32 LineStep);
extern void (*idctc[65])(INT16 *InputData, INT16 *QuantMatrix, INT16 *OutputData);

// vputil.c functions.
void ClearSysState_C(void);
void UnpackBlock_C(UINT8 *ReconPtr, INT16 *ReconRefPtr, UINT32 ReconPixelsPerLine);
void SubtractBlock_C(UINT8 *SrcBlock, INT16 *DestPtr, UINT32 LineStep);
void InitVPUtil(void);
void FilterBlock1d(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep, UINT32 OutputHeight,
                   UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dFirstPass(UINT8 *SrcPtr, INT32 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                            UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dSecondPass(INT32 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                             UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2d(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, INT32 *HFilter, INT32 *VFilter);
void FilterBlock1dBil(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                      UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dBil_FirstPass(UINT8 *SrcPtr, INT32 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dBil_SecondPass(INT32 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                 UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dBil(UINT8 *SrcPtr, UINT16 *OutputPtr, UINT32 SrcPixelsPerLine, INT32 *HFilter, INT32 *VFilter);
void FilterBlock_C(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT16 *ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX,
                   INT32 ModY, BOOL UseBicubic);
void FilterBlock1dBil_8(UINT8 *SrcPtr, UINT8 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                        UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dBil_SecondPass_8(INT32 *SrcPtr, UINT8 *OutputPtr, UINT32 SrcPixelsPerLine, UINT32 PixelStep,
                                   UINT32 OutputHeight, UINT32 OutputWidth, INT32 *Filter);
void FilterBlock2dBil_8(UINT8 *SrcPtr, UINT8 *OutputPtr, UINT32 SrcPixelsPerLine, INT32 *HFilter, INT32 *VFilter);
void FilterBlockBil_8_C(UINT8 *ReconPtr1, UINT8 *ReconPtr2, UINT8 *ReconRefPtr, UINT32 PixelsPerLine, INT32 ModX,
                        INT32 ModY);

// uoptsystemdependant.c (InitVPUtil calls them).
void fillidctconstants(void);
void UtilMachineSpecificConfig(void);

#endif // VP6_VPUTIL_IF_H
