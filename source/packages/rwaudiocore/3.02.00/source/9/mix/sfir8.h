// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's 8-tap FIR filter loop (sfir8.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\mix\sfir8.h); which declarations it held is UNPROVEN.

#ifndef SFIR8_H
#define SFIR8_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sfir.h"

/// Runs the 8-tap FIR filter over frames, from psrcp to pdstp (sfir8.cpp).
void SNDI_fir8(SNDFIRSTATE *pfir, int frames, void *psrcp, void *pdstp);

#endif // SFIR8_H
