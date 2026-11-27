// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE target box widget: the box the ICE editor draws around a camera target.

#include "icewidgettargetbox.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"

/**
  \brief A half-size orange box with a shadow, at an identity placement.
*/
// 0x839472A0
ICEWidgetTargetBox::ICEWidgetTargetBox()
: mBoxSize(0.5f),
  mIsShadowVisible(true),
  mBoxColor(OrangeAlpha),
  mShadowColor(BlackAlpha)
{
    // mLocalWorld's vectors are zeroed by their constructors first.
    ICE::Identity(&mLocalWorld);
}

/**
  \brief Draws the box at its local-to-world placement (the shadow is not drawn).
*/
// 0x839473A0
void ICEWidgetTargetBox::Render()
{
    TheICERenderer->RenderBox(mBoxSize, &mBoxColor, &mLocalWorld);
}
