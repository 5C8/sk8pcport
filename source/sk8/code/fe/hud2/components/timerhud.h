// (c) Electronic Arts. All Rights Reserved.
/// \file
/// TimerHUD, the HUD component that shows a challenge or mission timer or distance readout.

#ifndef FE_HUD2_COMPONENTS_TIMERHUD_H
#define FE_HUD2_COMPONENTS_TIMERHUD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/hud2/apthudcomponent.h"

namespace Sk8 {
namespace HUD {

/// The timer HUD: formats the elapsed time or distance into mTimeBuffer for its Apt screen, drawn red or white.
class TimerHUD : public AptHUDComponent
{
    unsigned int mTicks;
    float mTime;
    char mTimeBuffer[32];
    eTimerMode mMode;
    eTimerColour mColour;

public:
    TimerHUD();

    virtual ~TimerHUD()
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

    void SetTimerMode(eTimerMode mode)
    {
        mMode = mode;
        Refresh();
    }

    eTimerMode GetTimerMode() const;

    eTimerColour GetTimerColour() const
    {
        return mColour;
    }

private:
    void UpdateDistance();

    void UpdateTime();
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_COMPONENTS_TIMERHUD_H
