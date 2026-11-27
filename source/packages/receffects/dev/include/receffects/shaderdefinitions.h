// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Shader definitions header of receffects (dev\include\receffects).
///
/// Recreated (files1): the PDB names it in the file lists of 45 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef RECEFFECTS_SHADERDEFINITIONS_H
#define RECEFFECTS_SHADERDEFINITIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "receffects/effectdefinitions.h"
#include "assman/assetid.h"
#include "renderengine/programbuffer.h"

class cRecShaderHandle;

namespace Materials {

/// A compiled vertex or pixel shader: its binary (loaded from disk through the asset manager or
/// built in memory), the asset it came from and the cRecShaderHandle that wraps it (ShaderMan).
/// The default constructor is compiler-generated (PDB attr 0x103; out-of-line copy at 0x8395A4F0):
/// it only constructs mShaderId (kInvalidAssetID) and mAssetResource (no resources).
struct tBinaryShaderDefinition
{
    cRecShaderHandle *mRECHandle;
    void *mShaderBinary;
    int mShaderBinarySize;
    bool mLoadedFromDisk;
    assman::cAssetID mShaderId;
    rw::Resource mAssetResource;
    renderengine::ProgramBuffer::Type mType;
};

} // namespace Materials

#endif // RECEFFECTS_SHADERDEFINITIONS_H
