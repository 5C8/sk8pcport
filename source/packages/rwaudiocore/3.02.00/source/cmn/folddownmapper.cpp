// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FoldDownMapper: the fold-down gain, group and mapping tables.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\folddownmapper.cpp (EAAudioCore defines sFoldDownGains there); the
/// tables sit in .rdata at 0x8227A130..0x8227A1AE, after fft.cpp's data, which fits this file's ALPHA slot. The
/// values are the binary's. Channel order: mono C; stereo L R; quad L R BL BR; 5.1 L C R BL BR LFE.

#include "folddownmapper.h"

namespace rw {
namespace audio {
namespace core {

// 0x8227A130
const float FoldDownMapper::sFoldDownGains[FOLDDOWNGAIN_MAX] =
{
    // FOLDDOWNGAIN_PASSTHROUGH
    1.0f,
    // FOLDDOWNGAIN_EQUALPOWER
    0.707f
};

// 0x8227A138: [source channels - 1][destination channels - 1]. Three and five channels are not supported.
const FoldDownMapper::FoldDownGroup FoldDownMapper::sFoldDownGroups[MAX_CHANNELS][MAX_CHANNELS] =
{
    // 1 source channel
    { { 40, 40 }, { 0, 1 }, { 255, 255 }, { 2, 3 }, { 255, 255 }, { 4, 4 } },
    // 2 source channels
    { { 5, 6 }, { 40, 41 }, { 255, 255 }, { 7, 8 }, { 255, 255 }, { 9, 10 } },
    // 3 source channels
    { { 255, 255 }, { 255, 255 }, { 255, 255 }, { 255, 255 }, { 255, 255 }, { 255, 255 } },
    // 4 source channels
    { { 11, 14 }, { 15, 18 }, { 255, 255 }, { 40, 43 }, { 255, 255 }, { 19, 22 } },
    // 5 source channels
    { { 255, 255 }, { 255, 255 }, { 255, 255 }, { 255, 255 }, { 255, 255 }, { 255, 255 } },
    // 6 source channels
    { { 23, 27 }, { 28, 33 }, { 255, 255 }, { 34, 39 }, { 255, 255 }, { 40, 45 } }
};

// 0x8227A180: { gain, source channel, destination channel }.
const FoldDownMapper::FoldDownMap FoldDownMapper::sFoldDownMaps[46] =
{
    // 0: 1 -> 2
    { FOLDDOWNGAIN_EQUALPOWER, 0, 0 }, { FOLDDOWNGAIN_EQUALPOWER, 0, 1 },
    // 2: 1 -> 4
    { FOLDDOWNGAIN_EQUALPOWER, 0, 0 }, { FOLDDOWNGAIN_EQUALPOWER, 0, 1 },
    // 4: 1 -> 6 (to the center)
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 1 },
    // 5: 2 -> 1
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 0 },
    // 7: 2 -> 4
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 1 },
    // 9: 2 -> 6
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 2 },
    // 11: 4 -> 1
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 0 },
    { FOLDDOWNGAIN_PASSTHROUGH, 3, 0 },
    // 15: 4 -> 2
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 1 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 0 },
    { FOLDDOWNGAIN_PASSTHROUGH, 3, 1 },
    // 19: 4 -> 6
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 2 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 3 },
    { FOLDDOWNGAIN_PASSTHROUGH, 3, 4 },
    // 23: 6 -> 1 (the LFE is dropped)
    { FOLDDOWNGAIN_PASSTHROUGH, 1, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 4, 0 },
    { FOLDDOWNGAIN_PASSTHROUGH, 3, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 },
    // 28: 6 -> 2
    { FOLDDOWNGAIN_EQUALPOWER, 1, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 3, 0 },
    { FOLDDOWNGAIN_EQUALPOWER, 1, 1 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 1 }, { FOLDDOWNGAIN_PASSTHROUGH, 4, 1 },
    // 34: 6 -> 4
    { FOLDDOWNGAIN_EQUALPOWER, 1, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 3, 2 },
    { FOLDDOWNGAIN_EQUALPOWER, 1, 1 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 1 }, { FOLDDOWNGAIN_PASSTHROUGH, 4, 3 },
    // 40: N -> N (straight through)
    { FOLDDOWNGAIN_PASSTHROUGH, 0, 0 }, { FOLDDOWNGAIN_PASSTHROUGH, 1, 1 }, { FOLDDOWNGAIN_PASSTHROUGH, 2, 2 },
    { FOLDDOWNGAIN_PASSTHROUGH, 3, 3 }, { FOLDDOWNGAIN_PASSTHROUGH, 4, 4 }, { FOLDDOWNGAIN_PASSTHROUGH, 5, 5 }
};

} // namespace core
} // namespace audio
} // namespace rw
