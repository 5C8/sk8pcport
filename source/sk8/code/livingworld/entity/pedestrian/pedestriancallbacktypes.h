// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Average animation callback counts per pedestrian, used to size the shared callback pools.

#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_PEDESTRIANCALLBACKTYPES_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_PEDESTRIANCALLBACKTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "user/acsshareduserinclude.h"

// The per-pedestrian animation command averages (AverageFetchesPerPedestrian ...) live in
// animcommandsystem user/acsshareduserinclude.h: their S_CONSTANT records are in exactly the 43 game
// modules that list that header, while only 3 modules list this one.

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_PEDESTRIANCALLBACKTYPES_H
