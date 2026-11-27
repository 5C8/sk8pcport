// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Names of skater animations the motion graph behaviours look up (file-local copies per includer).

#ifndef STATE_CONTENT_SKATERANIMNAMES_H
#define STATE_CONTENT_SKATERANIMNAMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"

// The definitions sit on the PDB lines of their dynamic initializers.
#line 10
static Util::FastString<36> PumpingSkaterAnim("B_PUMP");
static Util::FastString<36> GestureBothSkaterAnim("GestureBoth");
static Util::FastString<36> GestureLeftSkaterAnim("GestureLeft");
static Util::FastString<36> GestureRightSkaterAnim("GestureRight");
static Util::FastString<36> BsWallSkaterAnim("WALLS_RIDE_BS_CYC");
static Util::FastString<36> FsWallSkaterAnim("WALLS_RIDE_FS_CYC");
static Util::FastString<36> FakieSkaterAnim("B_FAKIE_CHANNEL");
static Util::FastString<36> BsBodySpinSkaterAnim("IA_BODYSPIN_OLLIE_BS_0_N");
static Util::FastString<36> FsBodySpinSkaterAnim("IA_BODYSPIN_OLLIE_FS_0_N");

#endif // STATE_CONTENT_SKATERANIMNAMES_H
