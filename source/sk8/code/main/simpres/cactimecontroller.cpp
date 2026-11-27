// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CAC_TimeController: time controller of the create-a-skater presentation.

#include "cactimecontroller.h"

#include "main/simpres/interfaces/idatasysclient.h"
#include "presentation/presentation.h"

namespace Sk8 {

// 0x82CB01E0
CAC_TimeController::CAC_TimeController()
{
}

// 0x82CAE5E0
CAC_TimeController::~CAC_TimeController()
{
}

// 0x82CAE5F8
ITimeController::TimeInfo CAC_TimeController::GetTickCount() const
{
    // The CaC presentation always runs forward at full rate, one frame per tick, at whatever frame
    // the presentation data system wrote last.
    static ITimeController::eTimeControllerTimeDirection timedirection = ITimeController::kTimeControllerTimeDirection_Advancing;

    return ITimeController::TimeInfo(Presentation::Get()->GetDataSys().GetLastFrameNumberWritten(), 1.0f, 1.0f, timedirection);
}

// 0x82CAE690
void CAC_TimeController::Update(float dT)
{
}

// 0x82CAE698
bool CAC_TimeController::IsInReplay() const
{
    return false;
}

} // namespace Sk8
