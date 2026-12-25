// port/online/game/browser.h - the phone's Lobby Browser (browser.cpp).
#ifndef SK8ONLINE_BROWSER_H
#define SK8ONLINE_BROWSER_H

#include "sk1net.h"

namespace Sk8Online {

// The text the browser shows in place of a string id, or NULL (MenuText).
const char *BrowserText(const char *id, unsigned int colour);

// The hub's SK1NET_EVENT_LOBBIES and SK1NET_EVENT_LOBBY_JOIN.
void LobbiesReceived(const Sk1NetEvent &event);
void LobbyJoinAnswered(unsigned int game, unsigned int result);

} // namespace Sk8Online

#endif // SK8ONLINE_BROWSER_H
