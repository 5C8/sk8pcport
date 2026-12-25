// sk8pc/log.h - the PC log sink.
//
// Every print channel of the game ends in OutputDebugStringA (xcore's print managers, EAAssert,
// rwcore's debug host, eathread, PlasmaSDK ...).  On Windows LogCaptureDebugOutput() redirects the
// executable's import of OutputDebugStringA / OutputDebugStringW to the sink, which writes each
// message to the log file, to the debugger (the original OutputDebugString) and, with --console,
// to stdout.  Port code logs through Log() / Logf() directly.
//
// Writes are unbuffered (one WriteFile per message) so the file is complete when the process
// crashes; a message without a trailing newline is kept as it is (the game prints lines in
// pieces).
#ifndef SK8PC_LOG_H
#define SK8PC_LOG_H

#include <stdarg.h>

namespace sk8pc {

// Opens the log file (truncated; NULL or "" = no file).  mirrorToStdout: also write to stdout.
bool LogOpen(const char* path, bool mirrorToStdout);
void LogClose();

// Redirects OutputDebugStringA/W of the executable to the sink (Windows; no-op elsewhere).
void LogCaptureDebugOutput();

void Log(const char* text);
void Logf(const char* format, ...);
void LogV(const char* format, va_list args);

// The path of the open log file ("" when there is none).
const char* LogPath();

// SK8_TRACE_SCRIPTS=1: the challenge scripts' prints (Debug.Print, which their print calls) and each state graph
// handler run go to the log (retail sets no xcore print manager, so the scripts' own prints are dropped).
bool ScriptTrace();

// Byte counters of port-side allocations outside the game's allocators (reported by RE_PC_MEMLOG).
enum MemCounter { kMemXmaFifo = 0, kMemCounterCount };
void MemCounterAdd(MemCounter counter, long delta);
long MemCounterGet(MemCounter counter);

} // namespace sk8pc

#endif // SK8PC_LOG_H
