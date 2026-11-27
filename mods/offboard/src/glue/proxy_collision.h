// glue/proxy_collision.h - the off-board proxy collision push-out (see proxy_collision.cpp).
#pragma once

#include "glue/player.h"
#include "glue/ob_skeleton.h"

namespace Mods {
namespace OffBoard {

/// After the physics step, off board: sk83 Skeleton +0x3F20 / +0x3F30 (the Biped's inner / outer collision push-out)
/// from the proxy capsules' rest positions against the world.
void UpdateProxyCollision(Player &p, OBP::Skeleton &skel, bool inAir);

} // namespace OffBoard
} // namespace Mods
