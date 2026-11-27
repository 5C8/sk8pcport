// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ObjectiveHUD, the HUD component that shows the current objective (Apt screen ObjectiveHUD).

#ifndef FE_HUD2_COMPONENTS_OBJECTIVEHUD_H
#define FE_HUD2_COMPONENTS_OBJECTIVEHUD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/hud2/apthudcomponent.h"

namespace Sk8 {
namespace HUD {

/// The objective HUD: shows, hides and refreshes its Apt screen and remembers whether the objective failed.
class ObjectiveHUD : public AptHUDComponent
{
    bool mFailed;

public:
    ObjectiveHUD();

    virtual ~ObjectiveHUD()
    {
    }

    virtual void Show(bool show);

    virtual void Refresh();

    virtual void Clear();

    virtual void Update(unsigned int dT);

    void SetFailed(bool failed)
    {
        mFailed = failed;
    }

    bool IsFailed() const
    {
        return mFailed;
    }
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_COMPONENTS_OBJECTIVEHUD_H
