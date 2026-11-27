// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProBehaviour: the blend of two post-processing behaviours, member by member.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions).

#include "lionpostprobehaviour.h"
#include "liontokeniser.h"

/**
  \brief Sets this behaviour to the blend of two others of the same plugin, through the plugin's
         token table (cLionTokenTable::Lerp).
  \param aFrom    Behaviour at weight 0.
  \param aTo      Behaviour at weight 1.
  \param aWeight  Blend weight.
*/
// 0x83A47448
void cLionPostProBehaviour::Lerp(const cLionPostProBehaviour &aFrom, const cLionPostProBehaviour &aTo, float aWeight)
{
    GetpTokenTable()->Lerp(&aFrom, &aTo, aWeight, this);
}
