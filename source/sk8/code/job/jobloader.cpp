// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cJobCodeHandle: sets a job's entry point from a function linked into the game or from a job DLL.

#include "jobloader.h"

#include "xcore/impl/assert.h"

#include <xtl.h>

namespace Sk8 {
namespace Job {

// (#line: the functions sit on the lines of the original file; the asserts report lines 142 and 151.)

/**
  \brief Creates an empty handle: a null entry point and no DLL.
*/
// 0x82A89E60
cJobCodeHandle::cJobCodeHandle()
    : Size(0),
      DllObject(NULL)
#line 112
{
}

/**
  \brief Creates a handle for a job function linked into the game.
  \param codeptr  The job function.
  \param jobName  The job's name (kept in the entry point).
*/
// 0x82A89ED0
cJobCodeHandle::cJobCodeHandle(void (*codeptr)(unsigned int, unsigned int, unsigned int, unsigned int), const char *jobName)
    : EntryPoint(codeptr)
#line 123
{
    Size = 0;
    EntryPoint.SetName(jobName);
    DllObject = NULL;
}

/**
  \brief Creates a handle for a job DLL and loads it (LoadJobCode).
  \param fileName  Path of the job DLL.
  \param jobName   The job's name.
*/
// 0x82A8A938
cJobCodeHandle::cJobCodeHandle(const char *fileName, const char *jobName)
#line 135
{
    LoadJobCode(fileName, jobName);
}

/// Frees the job DLL, if any; the entry point must be null afterwards.
// 0x82A8A9A8
cJobCodeHandle::~cJobCodeHandle()
#line 140
{
    UnloadJobCode();
    XCORE_ASSERT(this->EntryPoint.IsNull());
}

/**
  \brief Loads a job DLL and takes its job function as the entry point.
  \param fileName  Path of the job DLL.
  \param jobName   Not used: the entry point of a DLL job keeps no name.
*/
// 0x82A89F38
void cJobCodeHandle::LoadJobCode(const char *fileName, const char *jobName)
#line 147
{
    // Every job DLL exports its job function with ordinal 1.

    this->DllObject = LoadLibrary(fileName);
    XCORE_ASSERT(this->DllObject != 0);
    this->Size = 0;
    if (this->DllObject != NULL)
    {
        FARPROC jobFunction = GetProcAddress(this->DllObject, reinterpret_cast<LPCSTR>(1));
        this->EntryPoint = EA::Jobs::EntryPoint(reinterpret_cast<EA::Jobs::EntryPoint::LocalJob>(jobFunction));
    }
}

/// Frees the job DLL, if one was loaded, and resets the entry point to null.
// 0x82A89FE8
void cJobCodeHandle::UnloadJobCode()
#line 297
{
    if (this->DllObject != NULL)
    {
        FreeLibrary(this->DllObject);
    }
    this->EntryPoint = EA::Jobs::EntryPoint();
    this->Size = 0;
}

} // namespace Job
} // namespace Sk8
