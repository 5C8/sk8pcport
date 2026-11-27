// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::AIOut: the output an AI skater controller produces each update.

#ifndef AI_SKATER_OUTPUT_DATA_AIOUT_H
#define AI_SKATER_OUTPUT_DATA_AIOUT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace AI {

struct AIOut_Audio;

/// The AI controller's per-update output: owns the audio output block (AIOut_Audio).
struct AIOut
{
private:
    AIOut_Audio *mAudio;

public:
    ~AIOut();

    // 0x82E486D0 (PDB line 58: declared before the non-const overload)
    const AIOut_Audio *GetAudio() const
    {
        return mAudio;
    }

    // 0x827EE198
    AIOut_Audio *GetAudio()
    {
        return mAudio;
    }

private:
    // Owned by AIController (it constructs mAIOut; constructor and Reset are private); the friend declaration is not
    // in the PDB.
    friend class AIController;
    AIOut();

    void Reset();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_OUTPUT_DATA_AIOUT_H
