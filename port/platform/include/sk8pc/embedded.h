// sk8pc/embedded.h - data built into the executable (docs/DECISIONS.md 2026-11-21: the install folder holds only
// the executables and data\, so the port's own files travel inside them).
#ifndef SK8PC_EMBEDDED_H
#define SK8PC_EMBEDDED_H

#include <stddef.h>

namespace sk8pc {

// The PlayStation texts of the button prompts (port/sk8pc/res/prompts_ps_strings.txt, UTF-8, read by
// sk8/code/fe/pc_prompts.cpp); compiled in by CMakeLists.txt (generated/sk8_embedded_prompts.cpp). Not
// NUL-terminated inside: use *size.
const char* EmbeddedPromptStringsPS(size_t* size);

// The PC shader containers built into the executable (port/platform/embedded_shaders.cpp; the same RWSH files
// sk8convert writes into render.big): calls fn(path, data, size, user) for each, path = "data/render/shaders/
// {debug,final}/<name>.{vsh,psh}.o". The data stays valid for the process's life (read-only). Returns the count,
// 0 for an executable without them.
size_t ForEachEmbeddedPcShader(void (*fn)(const char* path, const void* data, size_t size, void* user), void* user);

} // namespace sk8pc

#endif // SK8PC_EMBEDDED_H
