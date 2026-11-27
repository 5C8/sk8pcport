// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ESRB: the ESRB rating screen shown at start-up.

#include "bestate_esrb.h"

namespace Sk8 {

// 0x838B7878
void BackEndState_ESRB::OnEnter()
{
    mbDone = false;
    OpenScreen(FE::eSk8FEScreenState_ESRB, NULL);
}

// 0x838B78C8
void BackEndState_ESRB::OnOutroDone()
{
    mbDone = true;
}

// 0x838B78E0
bool BackEndState_ESRB::IsDone()
{
    return mbDone;
}

// 0x838B78F0
void BackEndState_ESRB::OnLeave()
{
    CloseScreen(true);
}

} // namespace Sk8
