// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Voice reflections header of the game's audio code.
///
/// Recreated (files1): the PDB names it in the file lists of 46 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its declarations
/// and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_AUDIO_VOICEREFLECTIONS_H
#define SK8_AUDIO_VOICEREFLECTIONS_H

#if defined _MSC_VER
    #pragma once
#endif
#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"   // SPCHType_*_EventID

namespace Sk8 {
namespace Audio {

/// Event_Tuning value of attribute class aud_an_speechtuning: a SPCHType_3 speech event and the
/// collection with its tuning parameters.
struct ANSpeechRefSpec
{
    SPCHType_3_EventID SpeechEvent;
    Attrib::RefSpec TuningParameters;
};

/// Event_Tuning value of attribute class aud_cm_speechtuning: a SPCHType_2 speech event and the
/// collection with its tuning parameters.
struct CMSpeechRefSpec
{
    SPCHType_2_EventID SpeechEvent;
    Attrib::RefSpec TuningParameters;
};

/// Event_Tuning value of attribute class aud_lw_speechtuning: a SPCHType_LW speech event and the
/// collection with its tuning parameters.
struct LWSpeechRefSpec
{
    SPCHType_LW_EventID SpeechEvent;
    Attrib::RefSpec TuningParameters;
};

/// Event_Tuning value of attribute class aud_mc_speechtuning: a SPCHType_SK8 speech event and the
/// collection with its tuning parameters.
struct MCSpeechRefSpec
{
    SPCHType_SK8_EventID SpeechEvent;
    Attrib::RefSpec TuningParameters;
};

} // namespace Audio
} // namespace Sk8

#endif // SK8_AUDIO_VOICEREFLECTIONS_H
