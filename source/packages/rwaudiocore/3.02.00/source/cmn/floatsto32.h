// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FloatsTo32: conversion of float samples to 32-bit PCM.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\floatsto32.h (mangled name ?FloatsTo32@core@audio@rw@@YAXPAHPAMH@Z).

#ifndef RW_AUDIO_CORE_FLOATSTO32_H
#define RW_AUDIO_CORE_FLOATSTO32_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Converts numSamples float samples (-1 .. 1) to 32-bit PCM (rounded to nearest).
void FloatsTo32(int *pDst, float *pSrc, int numSamples);

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_FLOATSTO32_H
