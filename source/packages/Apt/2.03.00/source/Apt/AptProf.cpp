// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptProf: Apt's profiling hooks, empty in this build (no APT_DO_PROFILE; nothing calls them).
/// Apt.lib shipped without debug info: rebuilt from the binary (two empty functions); Apt 3.02.02
/// AptProf.cpp compiles to nothing without APT_DO_PROFILE.

#include "AptProf.h"

// 0x839EE8D8
void APT_PROFILE_Init(void)
{
}

// 0x839EE8E0
void APT_PROFILE_Shutdown(void)
{
}
