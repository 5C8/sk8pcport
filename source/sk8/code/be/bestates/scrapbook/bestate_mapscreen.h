// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MapScreen: back-end state of the city map screen.

#ifndef BE_BESTATES_SCRAPBOOK_BESTATE_MAPSCREEN_H
#define BE_BESTATES_SCRAPBOOK_BESTATE_MAPSCREEN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the map screen (eSk8FEScreenState_Map_Main): starts at the high level view of the
/// districts, input switches between the BE::eMapScreenState views (detail, popup, set marker, legend);
/// OnUpdate keeps the left stick position (0.15 dead zone) in mInputX/mInputY for the map's command translator.
class BackEndState_MapScreen : public BackEndState
{
    float mInputX;
    float mInputY;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void SetInternalState(BE::eMapScreenState intState);

    float GetInputX() const
    {
        return mInputX;
    }

    float GetInputY() const
    {
        return mInputY;
    }

    void AllowInput(bool bEnable);

    float GetSkaterOrientation();

private:
    void SetInitialDistrict();
};

} // namespace Sk8

#endif // BE_BESTATES_SCRAPBOOK_BESTATE_MAPSCREEN_H
