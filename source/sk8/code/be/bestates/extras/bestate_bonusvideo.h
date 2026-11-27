// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BackEndState_BonusVideo: back end state of the bonus video screen.

#ifndef BE_BESTATES_EXTRAS_BESTATE_BONUSVIDEO_H
#define BE_BESTATES_EXTRAS_BESTATE_BONUSVIDEO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back end state of the bonus video screen of the extras: OnEnter opens it (eSk8FEScreenState_BonusVideo), OnLeave closes it.
class BackEndState_BonusVideo : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();
};

} // namespace Sk8

#endif // BE_BESTATES_EXTRAS_BESTATE_BONUSVIDEO_H
