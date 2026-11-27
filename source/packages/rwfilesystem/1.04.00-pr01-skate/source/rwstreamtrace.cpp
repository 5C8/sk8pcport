// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Stream tracing (logging of stream operations). Built only with RW_CORE_FILESYS_ENABLE_STREAMTRACE,
/// which this build did not define: the PDB lists the file in BB_runtime.rwfilesystem, but the unit has
/// no code, data or __FILE__ string from it, so its contents are unknown and nothing is reconstructed.

#if defined(RW_CORE_FILESYS_ENABLE_STREAMTRACE)
#error rwstreamtrace.cpp: the stream trace implementation is not part of this build
#endif
