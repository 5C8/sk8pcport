// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomBehaviour: blending of the shape settings of a Lion geometry descriptor.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "liongeombehaviour.h"
#include "liontokeniser.h"

/**
  \brief Sets the behaviour's members to the blend of two behaviours of the same shape, member by
         member as the shape's token table lists them (with aWeight 0 a plain copy of aFrom).
  \param aFrom    Behaviour at weight 0.
  \param aTo      Behaviour at weight 1.
  \param aWeight  Blend weight.
*/
// 0x83A473D8
void cLionGeomBehaviour::Lerp(const cLionGeomBehaviour &aFrom, const cLionGeomBehaviour &aTo, float aWeight)
{
    GetpTokenTable()->Lerp(&aFrom, &aTo, aWeight, this);
}
