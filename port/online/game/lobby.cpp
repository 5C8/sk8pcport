// port/online/game/lobby.cpp - the room host's options on the lobby phone (docs/online/README.md, "Matchmaking on the
// PC").

#include "online_hooks.h"

namespace Sk8Online {

bool HostStartsAlone()
{
    return Enabled();
}

} // namespace Sk8Online
