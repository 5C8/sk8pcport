// graph/graph_internal.h - shared by the graph lane's files (graph/, input/): registration pieces and the log.
#pragma once

#include "offboard_hooks.h"

namespace Mods {
namespace OffBoard {

/// "[offboard] graph: <message>\n" to the debugger output (OutputDebugStringA), printf-style.
void GraphLog(const char *format, ...);

int RegisterOBSubclasses();               // graph/ob_subclasses.cpp: OB_PhysFilteredState, OB_CameraChooseShot,
                                          // OB_ControlAirLegExtension (OB_PlayAnimation: the port)
int RegisterUndecompiledGraphClasses();   // graph/ob_subclasses.cpp: MovingObject, InitMovingObjects, IsMovingObject,
                                          // IsPreviousShot
int RegisterRetailGraphClasses();         // graph/ob_retail_graph.cpp: the retail graph's new classes (phase C)

} // namespace OffBoard
} // namespace Mods
