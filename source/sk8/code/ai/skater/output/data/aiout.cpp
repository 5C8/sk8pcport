// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::AIOut: the AI controller's per-update output (owns its audio output block).

#include "aiout.h"

#include "aiout_audio.h"
#include "coreallocator/icoreallocator_interface.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace AI {

/**
  \brief Creates the output with its audio block (AI memory category, permanent).
*/
// 0x82808D30
AIOut::AIOut()
{
    mAudio = new (kMemCategory_AI, "AIOut_Audio", EA::Allocator::MEM_PERM) AIOut_Audio;
}

/**
  \brief Frees the audio block.
*/
// 0x827FB280
AIOut::~AIOut()
{
    delete mAudio;
    mAudio = NULL;
}

/**
  \brief Clears the output for a new update (indices -1, scores 0, flags and IsValid bits cleared).
*/
// 0x82808DF0
void AIOut::Reset()
{
    mAudio->Reset();
}

} // namespace AI
} // namespace Sk8
