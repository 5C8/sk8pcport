// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::OnlineFreeSkateMissionBackEnd: mission back end of online free skate.

#ifndef BE_MISSIONS_BE_ONLINEFREESKATEMISSION_H
#define BE_MISSIONS_BE_ONLINEFREESKATEMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Mission back end of online free skate (no objectives; title, race HUD title and icon only).
class OnlineFreeSkateMissionBackEnd : public BaseMissionBackEnd
{
public:
    OnlineFreeSkateMissionBackEnd();

    virtual ~OnlineFreeSkateMissionBackEnd();

    virtual void GrabDataFromDatabase();

    // 0x838EA788
    virtual const char *GetTitle()
    {
        return "ID_MISSION_TEMPLATE_ONLINE_FREESKATE_TITLE";
    }

    virtual const char *GetRaceHUDTitle();

    virtual const char *GetIconString();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_ONLINEFREESKATEMISSION_H
