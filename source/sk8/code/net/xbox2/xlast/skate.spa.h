// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skate spa header of the game's net\xbox2\xlast code.
///
/// Recreated (files1): the PDB names it in the file lists of 1 module (net_lib.obj), but no function or line
/// record of the binary comes from it, so no code from it survives. game196: the context macros below are
/// reconstructed from the values xbox2/NetPresence.cpp passes to XUserSetContext.

#ifndef SK8_XLAST_SKATE_SPA_H
#define SK8_XLAST_SKATE_SPA_H

#if defined _MSC_VER
    #pragma once
#endif

// The rich presence contexts the game sets (xbox2/NetPresence.cpp). Values from the binary; the names are
// reconstructed in the XLAST spa header style (the original's are unknown; macros leave no trace in the PDB).

// Presence modes (context X_CONTEXT_PRESENCE)
#define CONTEXT_PRESENCE_MAINMENU                   0
#define CONTEXT_PRESENCE_SKATESHOP                  1
#define CONTEXT_PRESENCE_SIDEKICK                   2
#define CONTEXT_PRESENCE_PAUSEMENU                  3
#define CONTEXT_PRESENCE_SKATING                    4
#define CONTEXT_PRESENCE_BACKPACK                   5
#define CONTEXT_PRESENCE_UNRANKEDTRICKCHALLENGE     6
#define CONTEXT_PRESENCE_UNRANKEDRACEEVENT          7
#define CONTEXT_PRESENCE_SKATETV                    8
#define CONTEXT_PRESENCE_RANKEDTRICKCHALLENGE       9
#define CONTEXT_PRESENCE_RANKEDRACEEVENT            10
#define CONTEXT_PRESENCE_ONLINEFREESKATING          11
#define CONTEXT_PRESENCE_CAC                        12
#define CONTEXT_PRESENCE_INACTIVE                   13

// Context ids
#define CONTEXT_DISTRICT                            0
#define CONTEXT_GAME_MODE                           1

// Values of CONTEXT_DISTRICT
#define CONTEXT_DISTRICT_FINANCIAL                  0
#define CONTEXT_DISTRICT_URBAN                      1
#define CONTEXT_DISTRICT_OLDTOWN                    2
#define CONTEXT_DISTRICT_SUBURBS                    3
#define CONTEXT_DISTRICT_XGAMES                     4
#define CONTEXT_DISTRICT_PLANB                      5

// Values of CONTEXT_GAME_MODE
#define CONTEXT_GAME_MODE_CAREER                    0
#define CONTEXT_GAME_MODE_FREESKATE                 1
#define CONTEXT_GAME_MODE_PARTYPLAY                 2
#define CONTEXT_GAME_MODE_ONLINE                    3
#define CONTEXT_GAME_MODE_TUTORIAL                  4

#endif // SK8_XLAST_SKATE_SPA_H
