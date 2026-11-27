// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE avatar pointer widget: the marker the ICE editor draws on an avatar.

#include "icewidgetavatarpointer.h"

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/interfaces/iicerender.h"

/**
  \brief A half-size orange pointer, half a unit above an identity placement.
*/
// 0x839473C8
ICEWidgetAvatarPointer::ICEWidgetAvatarPointer()
: mPointerSize(0.5f),
  mPointerOffset(0.5f),
  mPointerColor(OrangeAlpha)
{
    // mLocalWorld's vectors are zeroed by their constructors first.
    ICE::Identity(&mLocalWorld);
}

/**
  \brief Draws the pointer at its local-to-world placement.
*/
// 0x83947498
void ICEWidgetAvatarPointer::Render()
{
    TheICERenderer->RenderPointer(mPointerSize, &mPointerColor, &mLocalWorld);
}
