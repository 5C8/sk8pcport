// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The load cost factors of rw::audio::core::FastFirEngine (cycles per unit of FFT, multiply-accumulate and
/// overlap-add work), which EstimateLoad and LoadDistributionCalc weigh the work with.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is the Skate 2 PDB's (rwaudiocore 4.04.00 source\cmn\fastfirengineshared.cpp; EAAudioCore defines
/// the factors there too); the values are the binary's .rdata (0x8227A114). FastFirEngine's code loads them from
/// memory instead of folding them, as when they are defined after it in the unit's alphabetical order.

#include "rw/audio/core/private/fastfirengine.h"

namespace rw {
namespace audio {
namespace core {

// Calibration (EAAudioCore): with cycle counts of a typical FFT block, per platform,
//   Load_FFT  = K_FFT * N log2 N * InputChannels
//   Load_MAC  = K_MAC * L * OutputChannels * (1 - PercentHighFreqCut / 100)
//   Load_OADD = K_OADD * N * OutputChannels
// where N is the block size and L the filter length in samples.
const float FastFirEngine::K_FFT = 25.15f;
const float FastFirEngine::K_MAC = 19.22f;
const float FastFirEngine::K_OADD = 50.09f;

} // namespace core
} // namespace audio
} // namespace rw
