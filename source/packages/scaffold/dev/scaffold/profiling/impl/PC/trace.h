// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trace header of scaffold for PC (the twin of Xenon/trace.h, which is empty: no code of the
/// console build comes from it).  CPU trace recording (XTraceStartRecording) has no PC
/// counterpart; a profiler capture (Tracy, Superluminal, ETW) replaces it.

#ifndef SCAFFOLD_PC_TRACE_H
#define SCAFFOLD_PC_TRACE_H

#if defined _MSC_VER
    #pragma once
#endif

#endif // SCAFFOLD_PC_TRACE_H
