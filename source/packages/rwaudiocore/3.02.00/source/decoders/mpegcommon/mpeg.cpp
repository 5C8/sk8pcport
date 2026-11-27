// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CMpegBase construction and the synthesis filter history: the base of the MPEG layer 3 and EA Layer 3 (3.1)
/// decoders.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (mpeg.cpp lines 29, 43, 48, 72). It is the newer form of the HELPER_ decoder's helper_lbmpeg.cpp: the
/// history is allocated for a given channel count and freed only by the destructor. ~CMpegBase sits in a later
/// emission run of the unit (0x83172628).

#include "rw/audio/core/private/mpegcommon.h"
#include "rw/audio/core/system.h"
#include "../../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Constructs a closed decoder with no synthesis filter history.
*/
// 0x831542D8
CMpegBase::CMpegBase()
{
    mResetSynthRequired = 0;
    mOpened = 0;
    mHeader = 0;
    mpPolySynthHistoryF = 0;
    mpLoadedPolySynthHistoryF = 0;
}

/**
  \brief Frees the synthesis filter history.
*/
// 0x83172628
CMpegBase::~CMpegBase()
{
    FreeSynth();
}

/**
  \brief Allocates and clears the synthesis filter history.
  \param numChannels  Number of channels.
  \return             0, or -1 if the allocation failed.
*/
// 0x83154300
int CMpegBase::AllocateSynth(int numChannels)
{
    const unsigned int size = numChannels * sizeof(PolySynthHistoryF);

    mpPolySynthHistoryF = static_cast<PolySynthHistoryF *>(System::GetInstance()->Alloc(size, "PolySynthHistoryF"));
    if (mpPolySynthHistoryF == 0)
    {
        return -1;
    }

    MemSet(mpPolySynthHistoryF, 0, size);
    return 0;
}

/**
  \brief Frees the synthesis filter history (the pointer is left as it was).
*/
// 0x83154398
void CMpegBase::FreeSynth()
{
    if (mpPolySynthHistoryF)
    {
        System::GetInstance()->Free(mpPolySynthHistoryF);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
