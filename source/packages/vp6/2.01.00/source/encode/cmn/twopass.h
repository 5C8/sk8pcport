// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's two-pass statistics (twopass.c): the first pass's per-frame statistics file and their totals,
/// and the second pass's rate setup from them.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\encode\cmn\twopass.h, listed by twopass.cpp and vfwcomp_if.cpp); parameter names are Skate 2's, the
/// contents an inference (UNPROVEN).

#ifndef VP6_TWOPASS_H
#define VP6_TWOPASS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>

#include "../../decode/cmn/compdll.h"

void ZeroStats(FIRSTPASS_STATS *section);
void AccumulateStats(FIRSTPASS_STATS *section, FIRSTPASS_STATS *frame);
void AvgStats(FIRSTPASS_STATS *section);
void OutputStats(FILE *f, FIRSTPASS_STATS *stats);
void InputStats(FILE *f, FIRSTPASS_STATS *stats);
void Pass2Initialize(CP_INSTANCE *cpi, COMP_CONFIG_VP6 *CompConfig);
void Pass2Control(CP_INSTANCE *cpi);
void Pass1Output(CP_INSTANCE *cpi);

#endif // VP6_TWOPASS_H
