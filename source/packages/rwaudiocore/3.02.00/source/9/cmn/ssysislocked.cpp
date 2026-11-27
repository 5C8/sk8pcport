// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Snd9::System::IsLocked: whether the sound system's (vectored) mutex is held.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists ssysislocked.cpp; UNPROVEN for
/// 3.02.00).

#include "snd/sndo.h"
#include "rw/audio/core/system.h"
#include "sndcmn.h"

/**
  \brief Whether the sound system is locked: false until it is installed, then the audio core system's answer
         (false unless its mutex is vectored to Csis).
  \return  True when locked.
*/
// 0x83167BA0
bool Snd9::System::IsLocked()
{
    if (!sndgs.installed)
        return false;

    return rw::audio::core::System::GetInstance()->IsLocked();
}
