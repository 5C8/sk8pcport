// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore base definitions: mixer frame sizes, the permanent priority, plug-in buffer status and the Guid type.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name and contents follow
/// rwaudiocore 2.11.00's header of the same name (Burnout Headers); BufferStatus is the Skate 1 PDB's.

#ifndef RW_AUDIO_CORE_BASE_H
#define RW_AUDIO_CORE_BASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/dllinfo.h"
#include "rw/audio/core/private/pdebug.h"

namespace rw {
namespace audio {
namespace core {

/// Priority of a voice or stream that is never stolen.
static const float PRIORITY_PERMANENT = 100.0f;

/// Samples per mixer frame. An enumerator here (static const unsigned short in the 2.11.00 reference): the rewritten
/// mixer code was compared with it in this form.
enum
{
    MIXER_FRAME_SIZE = 256
};

/// Samples over which a gain change is ramped to avoid clicks.
static const unsigned char GAIN_DECLICK_FRAME_SIZE = 64;

/// Whether a plug-in's Process call produced output in its buffer.
enum BufferStatus
{
    BUFFERSTATUS_UNAVAILABLE = 0,
    BUFFERSTATUS_AVAILABLE = 1,
};

/// Four-character identifier of a plug-in, decoder, encoder or stream pool type ('Gai0' style).
typedef unsigned int Guid;

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_BASE_H
