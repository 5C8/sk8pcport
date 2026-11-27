// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ColourCubeManager: blends the two colour-grading cubes into a texture on a job.

#ifndef RENDER_COLOURCUBEMAN_H
#define RENDER_COLOURCUBEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "detail/blend.inl"
#include "renderengine/texture.h"

namespace EA {
namespace Jobs {

class Job;

} // namespace Jobs
} // namespace EA

namespace Sk8 {
namespace Job {

class cJobCodeHandle;

} // namespace Job

namespace Render {

class PostFX;

} // namespace Render
} // namespace Sk8

namespace colourcube {

class Cube;

} // namespace colourcube

/// Static manager of the colour cubes (3D colour lookup tables used for colour grading): holds two
/// source cubes and their blend factors, and blends them with a colourcube::Blender job into the
/// texture locked between BlendBegin and BlendEnd.
class ColourCubeManager
{
    // PostFX::StopAllPostEffects and ~PostFX read s_texture (private, mangled 0PAV) directly.
    friend class Sk8::Render::PostFX;

public:
    // Initialized in-class: the symbol is COMDAT data (0x820349F0, among EASTL class constants).
    static const unsigned int NUM_COLOURCUBES = 2;
private:
    static bool s_lock;
    static colourcube::Blender s_blender;
    static colourcube::Cube *s_cubes[2];
    static float s_blendFactors[2];
    static void *s_cubeData[2];
    static EA::Jobs::Job *s_job;
    static Sk8::Job::cJobCodeHandle *s_jobCode;
    static renderengine::Texture *s_texture;
    static renderengine::Texture::Locked s_textureLock;

public:
    static void Start();

    static void Stop();

    static void BlendBegin(renderengine::Texture *texture);

    static void BlendEnd();

    static void SetBlendFactor(float fBlend, unsigned int uiCubeNum);

    static void SetData(void *pvCubeData, unsigned int uiCubeNum);

    static void Purge();

    static bool CubeLocked();
};

#endif // RENDER_COLOURCUBEMAN_H
