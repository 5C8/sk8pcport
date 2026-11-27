// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::InviteChyron: the invite banner of the online front end.

#ifndef FE_ONLINE_PS3_INVITE_CHYRON_H
#define FE_ONLINE_PS3_INVITE_CHYRON_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"

namespace Sk8 {
namespace FE {

/// Banner ("chyron", the PS3 invite one, shown through Apt) with a header and a body text: Display shows it, from a popup
/// template or from two texts, and it goes away by itself after kInviteChyronTimeout (5000 ms); DisplayPersistent keeps it
/// until PlayOutro closes it. Update shows the persistent "ID_EANATION" / "ID_ONLINE_LATENCY" banner while the simulation
/// of an online game is stalled and closes it when the simulation runs again.
class InviteChyron
{
    unsigned int mTimeDisplayed;
    bool mbShowing;
    bool mbPersistent;

public:
    InviteChyron();

    ~InviteChyron();

    void Update(unsigned int dT);

    void Display(eSk8FEPopup popupTemplate);

    void Display(const char *headerText, const char *bodyText);

    void DisplayPersistent(const char *headerText, const char *bodyText);

private:
    void PlayOutro();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_PS3_INVITE_CHYRON_H
