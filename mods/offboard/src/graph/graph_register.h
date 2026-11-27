// graph/graph_register.h - registration of the OffBoard state graph classes with Skate 1's public factories.
#pragma once

namespace Mods {
namespace OffBoard {

/// Registers the 43 new condition / behaviour names the merged OffBoard graphs use (lane F: graph/factory_names_to_add.tsv)
/// and the 4 renamed Skate 1 classes (OB_PlayAnimation, OB_PhysFilteredState, OB_CameraChooseShot,
/// OB_ControlAirLegExtension) with tConditionFactorySingleton / tBehaviourFactorySingleton, the factories Skate 1's
/// own state/content and CameraGraph.cpp register into. Call once from OnBoot (H01), before the first graph load.
/// Idempotent (a second call does nothing: the factories assert on a duplicate name). Every name is new: no Skate 1
/// registration is replaced. Logs "[offboard] graph: N classes registered".
void RegisterGraphClasses();

} // namespace OffBoard
} // namespace Mods
