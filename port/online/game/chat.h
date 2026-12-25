// port/online/game/chat.h - the lobby chat (chat.cpp).
#ifndef SK8ONLINE_CHAT_H
#define SK8ONLINE_CHAT_H

namespace Sk8Online {

// The prompt takes the keyboard ahead of the game (once, as the hub starts).
void ChatInit();
// Once a frame (the hub's idle): whether T may open the prompt, the lines typed sent, the prompt shown.
void ChatUpdate();
// SK1NET_EVENT_CHAT_ENABLED: this player's skater is in the game's world, its lines go out.
void ChatEnabled();
// SK1NET_EVENT_CHAT: a member's line (this player's own too), into the online event log.
void ChatReceived(unsigned long long userId, const char *text);
// A line of the game's own for the online event log (the host's Challenge Options and End Challenge), with no name.
void ChatNotice(const char *text);
// A game joined or left, the connection gone: no chat until the server enables it again; an open prompt closes.
void ChatReset();

} // namespace Sk8Online

#endif // SK8ONLINE_CHAT_H
