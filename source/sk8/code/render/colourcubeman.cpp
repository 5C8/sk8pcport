// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ColourCubeManager: blends the two colour-grading cubes into a locked texture on a job.

#include "colourcubeman.h"

#include "coreallocator/icoreallocator.h"
#include "detail/cube.inl"
#include "job/jobloader.h"
#include "job/jobmanager.h"
#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "renderengine/texture.h"
#include "scaffold/util/singletonholder.h"

#include <string.h>

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;

enum
{
    kCubeSize = 32  ///< Edge length of a colour cube (32 x 32 x 32 entries).
};

renderengine::Texture::Locked ColourCubeManager::s_textureLock;
renderengine::Texture *ColourCubeManager::s_texture;
Sk8::Job::cJobCodeHandle *ColourCubeManager::s_jobCode;
EA::Jobs::Job *ColourCubeManager::s_job;
float ColourCubeManager::s_blendFactors[2];
colourcube::Cube *ColourCubeManager::s_cubes[2];
bool ColourCubeManager::s_lock;
colourcube::Blender ColourCubeManager::s_blender;

/// The two cubes SetData points at the caller's pixel data (s_cubes points at them).
static colourcube::Cube testCube[2];

/**
  \brief Job entry point: blends the cubes of the Blender passed as the job's data.
  \param gId       Job id (unused).
  \param data      The colourcube::Blender (ColourCubeManager::s_blender).
  \param datasize  Size of the data (unused).
  \param unused    Unused.
*/
// 0x82EECBB0
static void BlendJobEntryPoint(unsigned int gId, unsigned int data, unsigned int datasize, unsigned int unused)
{
    reinterpret_cast<colourcube::Blender *>(data)->Execute();
}

/**
  \brief Loads the blend job code, creates the blend job and resets the blend factors to half each.
*/
// 0x82F116A0
void ColourCubeManager::Start()
{
    s_lock = false;
    s_texture = NULL;
    s_jobCode = JobManagerHolder::Get().LoadJobCode(BlendJobEntryPoint, "colourcube");
    s_job = new EA::Jobs::Job(NULL);
    s_job->SetEntryPoint(s_jobCode->GetJobEntryPoint());
    for (unsigned int i = 0; i < NUM_COLOURCUBES; ++i)
        s_blendFactors[i] = 0.5f;
}

/**
  \brief Deletes the blend job and unloads its code.
*/
// 0x82F11800
void ColourCubeManager::Stop()
{
    delete s_job;

    if (s_jobCode != NULL)
        JobManagerHolder::Get().UnLoadJobCode(s_jobCode);

    s_job = NULL;
    s_jobCode = NULL;
}

/**
  \brief Sets the weight one cube gets in the blend.
  \param fBlend     The blend factor.
  \param uiCubeNum  Which cube (below NUM_COLOURCUBES).
*/
// 0x82EECBC0
#line 68
void ColourCubeManager::SetBlendFactor(float fBlend, unsigned int uiCubeNum)
{
    XCORE_ASSERT(uiCubeNum < NUM_COLOURCUBES);
    s_blendFactors[uiCubeNum] = fBlend;
}

/**
  \brief Sets the pixel data of one cube (the data stays the caller's).
  \param pvCubeData  The cube's pixel data (kCubeSize^3 entries).
  \param uiCubeNum   Which cube (below NUM_COLOURCUBES).
*/
// 0x82EECC40
#line 76
void ColourCubeManager::SetData(void *pvCubeData, unsigned int uiCubeNum)
{
    XCORE_ASSERT(uiCubeNum < NUM_COLOURCUBES);
    colourcube::Cube *cube = &testCube[uiCubeNum];
    cube->SetData(pvCubeData, kCubeSize);
    s_cubes[uiCubeNum] = cube;
}

/**
  \brief Locks a texture and starts the job that blends the cubes into it; BlendEnd waits for the
         job and unlocks the texture.
  \param texture  The destination volume texture.
*/
// 0x82F118C8
#line 86
void ColourCubeManager::BlendBegin(renderengine::Texture *texture)
{
    XCORE_ASSERT(!s_lock);
    XCORE_ASSERT(texture);
    s_lock = true;
    s_texture = texture;
    texture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, s_textureLock);

    s_blender.SetNumSources(NUM_COLOURCUBES);
    s_blender.SetCubeSize(kCubeSize);
    s_blender.SetDestinationStride(s_textureLock.stride, s_textureLock.sliceStride);
    s_blender.SetDestinationPointer(s_textureLock.pixelData);
    for (unsigned int i = 0; i < NUM_COLOURCUBES; ++i)
        s_blender.SetSourcePointer(s_cubes[i]->GetPixelData(), i, s_blendFactors[i]);

    s_job->SetData(&s_blender, sizeof(s_blender));
    s_job->SetAffinity(EA::Jobs::JOB_AFFINITY_2);
    JobManagerHolder::Get().GetJobScheduler().AddJobs(s_job, 1);
}

/**
  \brief Waits for the blend job started by BlendBegin and unlocks the texture.
*/
// 0x82EECCE0
#line 114
void ColourCubeManager::BlendEnd()
{
    XCORE_ASSERT(s_lock);
    XCORE_ASSERT(s_texture);
    s_job->WaitOn(NULL, NULL, -1);
    renderengine::Texture *texture = s_texture;
    s_texture = NULL;
    texture->Unlock(s_textureLock);
    s_lock = false;
}

/**
  \brief Finishes a blend still in progress, then stops the manager.
*/
// 0x82F11B38
void ColourCubeManager::Purge()
{
    if (s_texture != NULL)
        BlendEnd();
    Stop();
}

/**
  \brief Whether a texture is locked for a blend (between BlendBegin and BlendEnd).
  \return  true while locked.
*/
// 0x82EECDA8
bool ColourCubeManager::CubeLocked()
{
    return s_lock;
}
