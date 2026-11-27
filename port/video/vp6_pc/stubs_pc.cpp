// Link stubs for the EA::Jobs / EA::Thread symbols vfwpbdll_if.c references for its job (SPU) decode path.
// The test decodes on the calling thread (VP6_StartDecoder(useSPU = false)), so none of these run; in the game
// the real job_manager and eathread libraries provide them.
#include <cstdlib>
#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "eathread/eathread_semaphore.h"

#include <cstdio>
#define SK8_NEVER() (std::fprintf(stderr, "vp6 stub called: %s\n", __FUNCSIG__), std::abort())

namespace EA {
namespace Jobs {
EntryPoint::EntryPoint(JobEnvironment, void const *, int) {}
Event::Event() {}
EA::Allocator::ICoreAllocator &GetAllocator() { SK8_NEVER(); return *static_cast<EA::Allocator::ICoreAllocator *>(0); }
Job::Job(char const *) { SK8_NEVER(); }
Job::~Job() {}
void Job::SleepOn() const { SK8_NEVER(); }
void Job::Clear() { SK8_NEVER(); }
void Job::SetData(void *, unsigned int) { SK8_NEVER(); }
void Job::DependsOn(Job *, Event::When) { SK8_NEVER(); }
void JobScheduler::AddJobs(Job *, int) { SK8_NEVER(); }
void EntryPoint::SetCode(JobEnvironment, void const *, int) { SK8_NEVER(); }
void EntryPoint::SetAffinity(JobAffinity) { SK8_NEVER(); }
} // namespace Jobs
namespace Thread {
// The synchronous decode path also posts and waits on its own semaphores (balanced, one thread): no-ops.
unsigned int SemaphoreFactory::GetSemaphoreSize() { return 64; }
Semaphore *SemaphoreFactory::ConstructSemaphore(void *p) { return static_cast<Semaphore *>(p); }
void SemaphoreFactory::DestructSemaphore(Semaphore *) {}
int Semaphore::Post(int) { return 0; }
int Semaphore::Wait(unsigned int const &) { return 0; }
int Semaphore::GetCount() const { return 0; }
} // namespace Thread
} // namespace EA
