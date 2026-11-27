// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Material info header of the game's audio code.
///
/// Recreated (files1): the PDB names it in the file lists of 46 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_AUDIO_MATERIALINFO_H
#define SK8_AUDIO_MATERIALINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/emittersystemincludes.h"
#include "attribsys/runtime/attribsys.h"

namespace Sk8 {
namespace Audio {

/// One audio material of the aud_materials attribute class (64 bytes): the splicer sample index and
/// the random variation counts of its soft, medium and hard impact layers (L1, L3) and of the L4
/// layer, its volume and pitch, and the attribute of its volume mapping; AudioSystem reads it per
/// eAudioMaterialTypes.
struct tMaterialInfo
{
    int SoftL1Index;
    int SoftL1Rand;
    int SoftL3Rand;
    int MediumL1Rand;
    int MediumL3Rand;
    int HardL1Rand;
    int HardL3Rand;
    int L4Rand;
    int Volume;
    int Pitch;
    Attrib::RefSpec VolumeMapping;
};

} // namespace Audio
} // namespace Sk8

#endif // SK8_AUDIO_MATERIALINFO_H
