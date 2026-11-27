// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Test HUD component: a debug HUD screen that shows an elapsed time.

#ifndef FE_HUD2_COMPONENTS_TESTCOMPONENT_H
#define FE_HUD2_COMPONENTS_TESTCOMPONENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/hud2/apthudcomponent.h"

namespace Sk8 {
namespace HUD {

/// Debug HUD component on the TestHUD screen: counts ticks and time and formats the time into mTimeBuffer.
class TestComponent : public AptHUDComponent
{
protected:
    unsigned int mTicks;
    float mTime;
    char mTimeBuffer[32];

public:
    TestComponent();

    virtual ~TestComponent()
    {
    }

    virtual void Show(bool show);

    virtual void Refresh();

    virtual void Clear();

    virtual void Update(unsigned int dT);

    const char *GetTimeBuf() const
    {
        return mTimeBuffer;
    }

    void LocalizeTime(float time);
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_COMPONENTS_TESTCOMPONENT_H
