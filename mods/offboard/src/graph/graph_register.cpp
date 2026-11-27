// graph/graph_register.cpp - Mods::OffBoard::RegisterGraphClasses (graph/graph_register.h) and the graph lane's log.
//
// The ported graph classes (src/port/src/skater/state/*.cpp, sk8gamecamera/cameragraph_offboard.cpp) register through
// one function per file (port_fixes: their sk83 static initialisers became RegisterGraphClasses_<file>()); those files
// are compiled only with SK8_MOD_OFFBOARD_PORT, which must then also define SK8_MOD_OFFBOARD_PORT=1 for this TU.

#include "glue/port_prelude.h"
#include "graph/graph_register.h"
#include "graph/graph_internal.h"

#include <stdarg.h>
#include <stdio.h>

extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char *lpOutputString);

#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
namespace Sk8 {
namespace OB {
namespace Conditions {
int RegisterGraphClasses_ActionGraphConditions();   // PhysicsRequestsDismount, IsLandingOnBoard, IsInLocomotion
int RegisterGraphClasses_IsGrabbingObject();        // IsGrabbingObject
int RegisterGraphClasses_ConditionsBoard();         // IsHoldingSkateboard, IsDroppingSkateboard, IsRetrievingSkateboard
int RegisterGraphClasses_ConditionsE2();            // ApexReached, IsDroppingIn, IsHippyHurdling, OBTimeToLand
int RegisterGraphClasses_ConditionsOffBoard();      // LocoState ... AngleAdjustByAnimationEndLessThan (10)
} // namespace Conditions
namespace Behaviours {
int RegisterGraphClasses_BehavioursE2();            // AirDismounting, LandOnBoard, MonitorUnderflip, HippyJumpAntic
int RegisterGraphClasses_BehavioursOffBoard();      // ToggleBoard ... Shove (7) + OB_PlayAnimation
} // namespace Behaviours
namespace Camera {
int RegisterGraphClasses_Camera();                  // IsOffboard, IsAirOffboard, SkaterIs* (7)
} // namespace Camera
} // namespace OB
} // namespace Sk8
#endif

namespace Mods {
namespace OffBoard {

void GraphLog(const char *format, ...)
{
    char line[512];
    int n = _snprintf(line, sizeof(line) - 2, "[offboard] graph: ");
    va_list args;
    va_start(args, format);
    const int m = _vsnprintf(line + n, sizeof(line) - 2 - n, format, args);
    va_end(args);
    n = (m < 0 || n + m > static_cast<int>(sizeof(line)) - 2) ? static_cast<int>(sizeof(line)) - 2 : n + m;
    line[n] = '\n';
    line[n + 1] = 0;
    OutputDebugStringA(line);
}

void RegisterGraphClasses()
{
    static bool sRegistered = false;
    if (sRegistered)
        return;
    sRegistered = true;

    int port = 0;
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
    port += ::Sk8::OB::Conditions::RegisterGraphClasses_ActionGraphConditions();
    port += ::Sk8::OB::Conditions::RegisterGraphClasses_IsGrabbingObject();
    port += ::Sk8::OB::Conditions::RegisterGraphClasses_ConditionsBoard();
    port += ::Sk8::OB::Conditions::RegisterGraphClasses_ConditionsE2();
    port += ::Sk8::OB::Conditions::RegisterGraphClasses_ConditionsOffBoard();
    port += ::Sk8::OB::Behaviours::RegisterGraphClasses_BehavioursE2();
    port += ::Sk8::OB::Behaviours::RegisterGraphClasses_BehavioursOffBoard();
    port += ::Sk8::OB::Camera::RegisterGraphClasses_Camera();
#endif
    const int subclasses = RegisterOBSubclasses();
    const int placeholders = RegisterUndecompiledGraphClasses();
    const int retail = RegisterRetailGraphClasses();   // RETAIL (phase C): 9 conditions + 2 behaviours
    // Expected with the port: 47 = offboard_data graph/factory_names_to_add.tsv (13 behaviours + 30 conditions + the
    // 4 OB_ renames): 40 ported (39 sk83 classes + OB_PlayAnimation) + 3 OB_ + 4 placeholders.
    GraphLog("%d classes registered (%d ported decomp classes incl. OB_PlayAnimation, %d OB_ subclasses, %d placeholders "
             "for undecompiled pushing / camera names, %d retail graph classes)%s",
             port + subclasses + placeholders + retail, port, subclasses, placeholders, retail,
             port == 0 ? "; PORT NOT BUILT: the OffBoard graphs will not load (SK8_MOD_OFFBOARD_PORT)" : "");
}

} // namespace OffBoard
} // namespace Mods
