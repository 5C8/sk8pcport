// sk8pc/crash.h - crash handler.
//
// CrashInstall() catches what would end the process: unhandled exceptions (access violations,
// illegal instructions, ...), pure virtual calls, CRT invalid-parameter reports and abort().  The
// handler writes a report to the log (exception code, address as module+offset, the faulting
// thread's name and a symbolised stack) and a minidump <dir>\sk8pc_<date>_<time>.dmp, then ends
// the process with the exception code.
//
// The interface is portable; the implementation is per platform (crash_win32.cpp: SEH filter,
// DbgHelp loaded at run time; a POSIX one would use sigaction + backtrace).
#ifndef SK8PC_CRASH_H
#define SK8PC_CRASH_H

namespace sk8pc {

// Installs the handlers.  dumpDir: directory for minidumps (created on demand; NULL = no dump).
void CrashInstall(const char* dumpDir);

// Writes "<what>" plus the calling thread's stack to the log (for fatal conditions that are not
// exceptions, e.g. a watchdog).  Does not end the process.
void CrashLogStack(const char* what);

// The crash handler itself, for an exception filter that replaced it (JuiceConsole installs its
// own SetUnhandledExceptionFilter): reports, dumps and ends the process.  exceptionPointers is
// the filter's EXCEPTION_POINTERS*.
void CrashHandleException(void* exceptionPointers);

// Writes "module+offset function (file:line)" for a code address (watchdogs, lock traces).
void CrashDescribeAddress(const void* address, char* out, unsigned outSize);

// Writes every other thread's name, instruction pointer and probable callers (code addresses on
// its stack: the game has no frame pointers) to the log; each thread is suspended while it is
// read.  For hang watchdogs.
void CrashDumpAllThreads(const char* why);

// Writes a minidump of every thread (contexts, stacks, thread info, data segments) to the dump
// directory as sk8pc_<date>_<time>_<pid>_hang.dmp, without ending the process.  For hang watchdogs.
void CrashWriteDump(const char* why);

// A hang report: CrashDumpAllThreads + CrashWriteDump on a helper thread, waiting for it at most
// timeoutMs (a report stuck on a lock the hung game holds must not stop the caller, e.g. the exit
// watchdog that ends the process afterwards).
void CrashReportHang(const char* why, unsigned timeoutMs);

// Ends the process now with the given exit code after flushing the log (no destructors, no
// atexit: used when a clean shutdown is stuck).
void HardExit(int code);

} // namespace sk8pc

#endif // SK8PC_CRASH_H
