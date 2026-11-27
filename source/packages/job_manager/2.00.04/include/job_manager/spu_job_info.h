// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPU job information (PS3 only).
///
/// The library shipped without debug info. The Skate 1 PDB file lists name this header (included
/// next to entry_point.h), but no type, data or function of it reaches the Xbox 360 binary, and no
/// later version (Skate 2 PDB, Skate It DWARF) has one either: its declarations describe PS3 SPU jobs
/// and are compiled out on this platform. Kept as the (empty) header the original had.

#ifndef JOB_MANAGER_SPU_JOB_INFO_H
#define JOB_MANAGER_SPU_JOB_INFO_H

#if defined _MSC_VER
    #pragma once
#endif

#endif // JOB_MANAGER_SPU_JOB_INFO_H
