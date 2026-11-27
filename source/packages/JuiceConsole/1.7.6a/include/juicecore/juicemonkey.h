// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMonkey: the pad monkey, which presses Juice pad buttons on its own for automated testing.

#ifndef JUICECORE_JUICEMONKEY_H
#define JUICECORE_JUICEMONKEY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"

namespace Juice {

/// Singleton that, while enabled, presses Juice pad buttons each CheckMonkey call: at random or in
/// button order (eMonkeyState), each button weighted by its mFrequency entry (default 100, one
/// per eJuiceButtonNames up to LAST_BUTTON). The server drives it through PadConfigManager.
class JuiceMonkey
{
public:
    static JuiceMonkey *(*Instance)();
private:
    eMonkeyState mMonkeyState;
    bool mEnabled;
    unsigned int mFrequency[21];

public:
    void CheckMonkey();

    void SetMonkeyState(eMonkeyState state);

    void ActivatePadMonkey(unsigned int randSeed);

    void DeactivatePadMonkey();

    void SetButtonFrequency(eJuiceButtonNames button, unsigned int frequency);

private:
    static JuiceMonkey *InstanceFunction();

    JuiceMonkey();

    void Sequential();

    void Random();
};

} // namespace Juice

#endif // JUICECORE_JUICEMONKEY_H
