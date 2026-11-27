// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CAC_TimeController: time controller of the create-a-skater presentation.

#ifndef MAIN_SIMPRES_CACTIMECONTROLLER_H
#define MAIN_SIMPRES_CACTIMECONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/interfaces/itimecontroller.h"

namespace Sk8 {

/// Time controller of the create-a-skater (CaC) presentation: ignores the pads, never replays, and its tick count is
/// the last frame number the presentation data system wrote.
class CAC_TimeController : public IgnoreInputTimeController
{
public:
    CAC_TimeController();

    virtual ~CAC_TimeController();

    virtual ITimeController::TimeInfo GetTickCount() const;

    virtual void Update(float dT);

    virtual bool IsInReplay() const;
};

} // namespace Sk8

#endif // MAIN_SIMPRES_CACTIMECONTROLLER_H
