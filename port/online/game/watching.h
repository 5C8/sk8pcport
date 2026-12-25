// port/online/game/watching.h - what a console shows of the player a challenge watches (watching.cpp).
#ifndef SK8ONLINE_WATCHING_H
#define SK8ONLINE_WATCHING_H

namespace Sk8Online {

// The words of the local skater's trick HUD record and visual director record in its frames (after its challenge
// state).
const unsigned int kHudWords = 25;
const unsigned int kVisualWords = 10;

// The local skater's records for its frame of this tick: their words, written to words (the count returned).
unsigned int LocalHud(unsigned int *words);
unsigned int LocalVisuals(unsigned int *words);

// A remote player's records, from the frame its skater shows this tick (its words after the challenge state; tick: the
// sender's tick shown), or shown false while its skater does not show.
void TakeRemoteRecords(int playerIndex, const unsigned int *words, unsigned int count, unsigned int tick, bool shown);

// The game was left, or replay frames went off: every record is forgotten.
void ForgetRecords();

// (puppets.cpp) This console sends and shows replay frames: it is in an online game's world.
bool ReplayFramesOn();
// (puppets.cpp) The remote player whose skater this console watches: a challenge's camera switch moved the skater
// manager's local index to it, and its skater shows here; -1 otherwise.
int WatchedPlayer();

} // namespace Sk8Online

#endif // SK8ONLINE_WATCHING_H
