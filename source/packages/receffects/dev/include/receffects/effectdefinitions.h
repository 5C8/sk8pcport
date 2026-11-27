// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Effect definitions header of receffects (dev\include\receffects).
///
/// Recreated (files1): the PDB names it in the file lists of 45 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef RECEFFECTS_EFFECTDEFINITIONS_H
#define RECEFFECTS_EFFECTDEFINITIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "receffectmaterialresolver/materialsymbols.h"

namespace Materials {

/// A predefined effect (EffectMan::SetPreDefinedEffects): its name and the names of the vertex and
/// pixel shaders and the depth-stencil, blend and rasterizer states it is built from.
struct tEffectDefinition
{
    char mEffectName[256];
    char mVertexShaderName[256];
    char mPixelShaderName[256];
    char mDepthStencilName[256];
    char mBlendName[256];
    char mRasterizerName[256];
};

} // namespace Materials

#endif // RECEFFECTS_EFFECTDEFINITIONS_H
