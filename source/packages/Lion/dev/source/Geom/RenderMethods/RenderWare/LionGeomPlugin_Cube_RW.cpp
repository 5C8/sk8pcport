// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare drawing of the "Cube" geometry behaviour (cLionGeomBehaviourCube::Render): empty in this build.
/// The Lion library shipped without debug information: this file was rebuilt from the binary.
/// LionGeomPlugin_Cube_RW.obj also holds gLionGeomQuadVertIndices.
#include "liongeombehaviour.h"

/// Vertex indices of the box's six faces, four corners each (0x844B49B8). Unused in this build.
unsigned int gLionGeomQuadVertIndices[6][4] =
{
    { 2, 0, 1, 3 },
    { 6, 2, 3, 7 },
    { 4, 6, 7, 5 },
    { 0, 4, 5, 1 },
    { 6, 4, 0, 2 },
    { 3, 1, 5, 7 }
};

/**
  \brief Draws the shape: does nothing in this build.
  \param apDescriptor  The descriptor drawn.
  \param apTransform   Its evaluated transform.
  \param apBindings    The effect instance drawn.
*/
// 0x83A47440
void cLionGeomBehaviourCube::Render(const cLionGeomDescriptor *apDescriptor, sLionGeomDesTransform *apTransform, cLionBindings *apBindings)
{
}
