// port/online/game/name.h - the online name from the game's own menus (name.cpp).
#ifndef SK8ONLINE_NAME_H
#define SK8ONLINE_NAME_H

namespace Sk8Online {

// Every frame (the hub, and the sign-in while it waits for a name): opens the keyboard asked for once it can.
void NameUpdate();

// The server's answer to a rename (the hub): accepted, and the name now in effect.
void NameAnswered(bool accepted, const char *name);

// The server closed the connection over the name signed in with (the hub, before it tells the game): the name is
// forgotten, and the sign-in asks for another.
void NameRefusedAtSignIn();

} // namespace Sk8Online

#endif // SK8ONLINE_NAME_H
