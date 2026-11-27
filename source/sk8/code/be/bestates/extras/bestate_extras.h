// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Extras: back-end state of the Extras menu.

#ifndef BE_BESTATES_EXTRAS_BESTATE_EXTRAS_H
#define BE_BESTATES_EXTRAS_BESTATE_EXTRAS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the Extras menu: the viral movies of the skaters (Cole, Hsu, PJ, Dill, Busenitz, Gonz, Carroll)
/// and the credits. OnMenuSelect pushes the movie player state (eSk8HUDState_MoviePlayer) for the chosen item;
/// GetOptionText gives the item texts (ID_EXTRA_MOVIE_*).
class BackEndState_Extras : public BackEndState
{
public:
    /// Entries of the Extras menu.
    enum eExtras
    {
        eExtra_Viral_Cole = 0,
        eExtra_Viral_Hsu = 1,
        eExtra_Viral_PJ = 2,
        eExtra_Viral_Dill = 3,
        eExtra_Viral_Busenitz = 4,
        eExtra_Viral_Gonz = 5,
        eExtra_Viral_Carroll = 6,
        eExtra_Credits = 7,
        eExtra_Total = 8,
    };

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    const char *GetOptionText(int index) const;

    int GetNumOptions() const;
};

} // namespace Sk8

#endif // BE_BESTATES_EXTRAS_BESTATE_EXTRAS_H
