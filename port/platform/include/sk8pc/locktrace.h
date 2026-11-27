// sk8pc/locktrace.h - debug aid: lock tracker (SK8_LOCK_TRACE=1); hang watchdog (always on).
//
// With the environment variable SK8_LOCK_TRACE=1 (or a number of seconds: the watchdog's limit,
// default 8), every EA::Thread::Mutex and Futex reports to a table (eathread's
// gEAThreadLockTraceHook): which thread holds which lock, how often (recursion), from which call
// site it was acquired, and which threads wait for it from where.  A watchdog thread watches
// progress counters (the main loop's update tick and the render loop's render tick); when one does
// not move for the limit it writes to the log, once per stall:
//   * every thread's instruction pointer and the code addresses on its stack (CrashDumpAllThreads),
//   * every held lock with owner, recursion and acquiring call site, and every waiter.
// Without the variable no lock hook is installed and the cost is one pointer test per lock operation.
//
// The watchdog runs in every build (SK8_HANG_SECONDS=<s> sets its limit, default 10; 0 turns it off):
// once both loops have run, a stall of either writes every thread's symbolised stack to the log and a
// minidump of all threads (sk8pc_<date>_<time>_<pid>_hang.dmp, at most 3 per session) to the dump
// directory; the lock table only with SK8_LOCK_TRACE.  Not while a debugger is attached.
#ifndef SK8PC_LOCKTRACE_H
#define SK8PC_LOCKTRACE_H

namespace sk8pc {

// Reads SK8_LOCK_TRACE and installs the lock hook.  Call before other threads start.
void LockTraceInit();

// Whether SK8_LOCK_TRACE is on.
bool LockTraceEnabled();

// Starts the watchdog (unless SK8_HANG_SECONDS=0).  The functions return the progress counters.
void HangWatchdogStart(unsigned (*mainTick)(), unsigned (*renderTick)());

// Writes the lock table to the log.
void LockTraceDump(const char* why);

} // namespace sk8pc

#endif // SK8PC_LOCKTRACE_H
