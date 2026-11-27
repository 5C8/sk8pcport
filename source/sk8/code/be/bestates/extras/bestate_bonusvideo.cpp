// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_BonusVideo: the bonus video screen of the extras.

#include "bestate_bonusvideo.h"

namespace Sk8 {

// 0x838D4738
void BackEndState_BonusVideo::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_BonusVideo, NULL);
}

// 0x838D4778
void BackEndState_BonusVideo::OnLeave()
{
    // The video screen is destroyed, not kept for reuse.
    CloseScreen(true);
}

} // namespace Sk8
