// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptProf: Apt's profiling hooks; this build has none (APT_DO_PROFILE undefined), so the init and
/// shutdown functions are empty.
/// Apt.lib shipped without debug info: rebuilt from the binary's symbols and the Apt 3.02.02
/// AptProf.h. Location UNPROVEN (Apt 3.02.02's).

#ifndef APT_APTPROF_H
#define APT_APTPROF_H

#if defined _MSC_VER
    #pragma once
#endif

void APT_PROFILE_Init(void);

void APT_PROFILE_Shutdown(void);

#endif // APT_APTPROF_H
