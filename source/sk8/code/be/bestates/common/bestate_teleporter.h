// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Teleporter: back-end state of the teleporter HUD (action overlay and popup).

#ifndef BE_BESTATES_COMMON_BESTATE_TELEPORTER_H
#define BE_BESTATES_COMMON_BESTATE_TELEPORTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "fe/fe_thumbnail.h"

namespace Sk8 {

/// Back-end state of the teleporter HUD: shows the action overlay and the teleport popup (title and
/// description) of the active teleporter type.
class BackEndState_Teleporter : public BackEndState
{
    FE::eSk8HUDTeleporterType mTeleporterType;
    char mActionOverlayTitle[128];
    char mPopupTitle[128];
    char mPopupDescription[128];
    static char mTextHolder[128];

public:
    // 0x838EAB28
    BackEndState_Teleporter()
    {
    }

    // 0x838EABB0
    virtual ~BackEndState_Teleporter()
    {
    }

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    virtual void OnLoaded();

    virtual void OnOutroDone();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    void SetTeleporterType(FE::eSk8HUDTeleporterType type);

    void SetActiveTeleporterInfo(unsigned __int64);

    const char *GetActionOverlayTitle();

    const char *GetTitle();

    const char *GetDescription();
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_TELEPORTER_H
