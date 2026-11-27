// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::MorphJob: the morph target blend jobs of the Create-a-Character presentation.

#ifndef PRESENTATION_CAC_MORPH_H
#define PRESENTATION_CAC_MORPH_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

struct BlendJobParams_t;

// Job entry (the job system's four parameters; param2 is the BlendJobParams_t): runs MorphJob_vec on it without a work
// buffer.
void MorphJob(int param1, int param2, int param3, int param4);

// Blends the morph targets described by blendParams with VMX code; the vertex formats of the buffers decide how each vector
// is read and written.
void Morph_VMX(BlendJobParams_t &blendParams);

// The blend job proper, on the parameters of blendJobParams and an optional work buffer (the vertex stride is kept in a
// function-local static).
void MorphJob_vec(BlendJobParams_t &blendJobParams, char *workbuffer, unsigned int workbuffersize);

} // namespace Sk8

#endif // PRESENTATION_CAC_MORPH_H
