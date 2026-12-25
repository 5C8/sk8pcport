// port/online/game/facts.h - a player's challenge state as its replay frames carry it (facts.cpp).
#ifndef SK8ONLINE_FACTS_H
#define SK8ONLINE_FACTS_H

namespace Sk8Online {

// The most words a player's challenge state takes.
const unsigned int kMostFactWords = 16;

// The local player's challenge state this tick (cChallengeStatus's SkaterInfo) into words: their count, 0 outside a
// challenge.
unsigned int LocalFacts(int playerIndex, unsigned int *words);

// A remote player's challenge state, from the frame its skater shows, onto this console's challenge status.
void ApplyFacts(int playerIndex, const unsigned int *words, unsigned int count);

// The words of the challenge state a frame's game words begin with: 0 when they begin with none.
unsigned int FactWords(const unsigned int *words, unsigned int count);

} // namespace Sk8Online

#endif // SK8ONLINE_FACTS_H
