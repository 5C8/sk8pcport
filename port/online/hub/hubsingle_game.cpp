// port/online/hub/hubsingle_game.cpp - Fesl::HubSingle as the game sees it while online play is compiled in.
//
// The game's libraries are compiled with HubSingle spelled HubSingleGame (online.cmake's sk8online_hub.h), so every
// Fesl::HubSingle the game names is this class: it hands out the PC hub's connection and services (hub.h) while
// online play is on, and the SDK's otherwise. The SDK's own code keeps the real Fesl::HubSingle and with it its own
// objects (it casts them to its implementations). This unit is compiled without the rename, so it sees both.

#include "fesl/hubsingle.h"

#include "hub/hub.h"

namespace Fesl {

class HubSingleGame
{
public:
    static int Init(const TitleParameters *titleParams);

    static ServiceHub *Instance();

    static Connection *ConnInstance();

    virtual ~HubSingleGame();

    static void Destroy();

    static void Idle();

private:
    HubSingleGame();
};

int HubSingleGame::Init(const TitleParameters *titleParams)
{
    return HubSingle::Init(titleParams);
}

ServiceHub *HubSingleGame::Instance()
{
    if (ServiceHub *hub = Sk8Online::HubInstance())
        return hub;
    return HubSingle::Instance();
}

Connection *HubSingleGame::ConnInstance()
{
    if (Connection *connection = Sk8Online::HubConnection())
        return connection;
    return HubSingle::ConnInstance();
}

HubSingleGame::HubSingleGame()
{
}

HubSingleGame::~HubSingleGame()
{
}

void HubSingleGame::Destroy()
{
    HubSingle::Destroy();
}

void HubSingleGame::Idle()
{
    HubSingle::Idle();
}

} // namespace Fesl
