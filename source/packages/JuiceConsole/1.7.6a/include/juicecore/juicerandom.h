// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceRandom: Juice's own random number generator.

#ifndef JUICECORE_JUICERANDOM_H
#define JUICECORE_JUICERANDOM_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {

/// Singleton random number generator (used by the pad monkey): six 16-bit words of state in
/// mSimSeed, advanced by an add-with-carry step on each GetRandom.
class JuiceRandom
{
    unsigned int mSimSeed[6];

public:
    void SetSeed(unsigned int Seedboy);

    unsigned int GetRandom();

    static JuiceRandom *Instance();

private:
    JuiceRandom();
};

} // namespace Juice

#endif // JUICECORE_JUICERANDOM_H
