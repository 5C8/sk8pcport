// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare side of the "PALETTE" post-processing plugin: its descriptor data hooks (empty) and the
/// behaviour's Render, which hands the settings to the game's renderer callback.
/// The Lion library shipped without debug information: this file was rebuilt from the binary.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"

#include <stddef.h>

// 0x83A46358
void cLionPostProPluginPalette::CustomDataInit(cLionPostProDescriptor *apDescriptor)
{
}

// 0x83A46360
void cLionPostProPluginPalette::CustomDataDeInit(cLionPostProDescriptor *apDescriptor)
{
}

/**
  \brief Hands the settings to the renderer callback, when the game has set one (SetDataCallbak).
  \param apDescriptor  The descriptor drawn (unused).
  \param apBindings    The effect instance drawn (unused).
  \param aWeight       The descriptor's weight (unused).
*/
// 0x83A46368
void cLionPostProBehaviourPalette::Render(cLionPostProDescriptor *apDescriptor, cLionBindings *apBindings, float aWeight)
{
    if (mpDataCallback != NULL)
    {
        (*mpDataCallback)(mPalette, mDelta, mBrightness, mContrast, mHue, mSaturation);
    }
}
