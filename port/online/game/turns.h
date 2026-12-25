// port/online/game/turns.h - the challenge stream: online challenges run by one console, replayed by the others
// (turns.cpp).
#ifndef SK8ONLINE_TURNS_H
#define SK8ONLINE_TURNS_H

namespace Sk8Online {

// Another player's piece of the challenge script stream (the hub's SK1NET_EVENT_SCRIPTED).
void ScriptReceived(unsigned long long userId, const unsigned char *data, unsigned int size);

// An online challenge runs here under the stream: every console's graph takes the same messages, so the other
// players' challenge states come from it, not from their frames' facts.
bool TurnsRunning();

// Whether this console's skater plays the round now: the stream runs a graph and the local player paces it (its turn
// in a game of turns; every player where everyone plays at once). Its frames go out in shorter runs meanwhile.
bool LocalPlays();
// Whether the other players watch this console's skater: its turn in a game of turns, which films the turn player on
// every console. Each tick of its frames carries its pose and camera meanwhile.
bool LocalWatched();

// The online game ended or was left: the stream is forgotten.
void TurnsReset();

// The host's End Challenge (SK1NET_EVENT_CHALLENGE_ENDED): the Spot Battle in play ends at one point of the stream on
// every console (the console that runs the game puts the end in its group; the others replay it there).
void HostEndedChallenge();
// A reset into lobby skate or a challenge (SK1NET_EVENT_RESET): an end the host asked for was the last challenge's.
void TurnsChallengeReset();
// The host may end the challenge in play: a Spot Battle runs under the stream and has not ended (End Challenge, in the
// pause menu and on the phone).
bool SpotBattleInPlay();

// The moment a remote player's skater shows (puppets.cpp), in that player's ticks: false while it does not show.
bool RemoteSkaterMoment(int playerIndex, double *moment);

} // namespace Sk8Online

#endif // SK8ONLINE_TURNS_H
