// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path debug header of the game's ai\aipaths code.
///
/// Recreated (files1): the PDB names it in the file lists of 39 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines). AIPATH_WARNING (game217) is the macro the
/// ai\aipaths files' two-part warnings come from; its name is a reconstruction.

#ifndef SK8_AIPATHS_AIPATHDEBUG_H
#define SK8_AIPATHS_AIPATHDEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/print.h"

/// Prints an AI path warning on the AiPath channel when expr is false: a line naming expr, then the
/// message (printf-style). Both prints report the line of the macro (in the binary each warning's two
/// XCORE_PRINTs pass one __LINE__ and the stringized expression, "0" for unconditional warnings).
#define AIPATH_WARNING(expr, ...) \
    do \
    { \
        if (!(expr)) \
        { \
            XCORE_PRINT("AiPath", "[AIPath][WARNING] (%s): ", #expr); XCORE_PRINT("AiPath", __VA_ARGS__); \
        } \
    } while (0)

#endif // SK8_AIPATHS_AIPATHDEBUG_H
