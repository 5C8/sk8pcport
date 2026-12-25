// port/online/hub/hub.h - the Plasma service hub of the PC's online play.
//
// Fesl::HubSingle (hub/hubsingle_pc.cpp, the PC twin of the SDK's hubsingle.cpp) hands the game these objects in
// place of the SDK's: the connection, the users, the game browser, the game manager and the services the game's
// transactions run on, all over the port's own online client (port/online/rust, sk1net.h). The SDK's hub is still
// made and kept unconnected: the achievements, telemetry and title parameters stay its own. docs/online/README.md.
//
// These functions are the twin's only way in: it is compiled inside PlasmaSDK, whose private EASTL the game's
// headers must not meet.
#ifndef SK8ONLINE_HUB_H
#define SK8ONLINE_HUB_H

namespace Fesl {

class Connection;
class ServiceHub;
class TitleParameters;

} // namespace Fesl

namespace Sk8Online {

// Online play is compiled in and not switched off for this run (SK8_ONLINE=0).
bool Enabled();

// After the SDK's HubSingle::Init made its hub (sdkHub): makes the PC hub. 0 on success.
int HubInit(Fesl::ServiceHub *sdkHub, const Fesl::TitleParameters *titleParams);
void HubDestroy();
// Once a frame from HubSingle::Idle (the main thread, under the Fesl lock): the client's events.
void HubIdle();

Fesl::ServiceHub *HubInstance();
Fesl::Connection *HubConnection();

} // namespace Sk8Online

#endif // SK8ONLINE_HUB_H
