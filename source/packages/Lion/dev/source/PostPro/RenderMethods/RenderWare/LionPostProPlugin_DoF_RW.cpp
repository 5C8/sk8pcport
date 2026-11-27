// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare side of the "DOF" post-processing plugin: its descriptor data hooks (empty) and the
/// behaviour's Render, which hands the settings to the game's renderer callback.
/// The Lion library shipped without debug information: this file was rebuilt from the binary.

#include "lionpostproplugin.h"
#include "lionpostprobehaviour.h"

#include <stddef.h>

// 0x83A465F0
void cLionPostProPluginDoF::CustomDataInit(cLionPostProDescriptor *apDescriptor)
{
}

// 0x83A465F8
void cLionPostProPluginDoF::CustomDataDeInit(cLionPostProDescriptor *apDescriptor)
{
}

/**
  \brief Hands the settings to the renderer callback, when the game has set one (SetDataCallbak).
  \param apDescriptor  The descriptor drawn (unused).
  \param apBindings    The effect instance drawn (unused).
  \param aWeight       The descriptor's weight (unused).
*/
// 0x83A46600
void cLionPostProBehaviourDoF::Render(cLionPostProDescriptor *apDescriptor, cLionBindings *apBindings, float aWeight)
{
    if (mpDataCallback != NULL)
    {
        (*mpDataCallback)(mNearPlane, mNearFocalPlane, mFarFocalPlane, mFarPlane, mMaxCoC, mBlurBias);
    }
}
