// The PC shader containers built into sk8.exe (sk8pc/embedded.h, docs/first_run_import.md "Shaders").
//
// CMakeLists.txt links the same Windows resources into sk8.exe as into sk8convert.exe: RCDATA ID 1 = an index of
// "<id>\t<data/render/shaders/...>" lines, IDs 100.. = the RWSH files (port/shaders/out, build_shaders.py). The
// game's shader loader (receffects ShaderMan::ProcessShader) prefers them to the copies the import wrote into
// data\big\render.big, so a shader change reaches an installed game with the new executable, without a new import.
// An executable without them (tests, a build without port/shaders/out, not Windows) has none: render.big's are used.
#include "sk8pc/embedded.h"

#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>

namespace {

bool Resource(unsigned id, const void** data, size_t* size)
{
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));   // RT_RCDATA
    if (r == nullptr)
        return false;
    HGLOBAL g = LoadResource(nullptr, r);
    if (g == nullptr)
        return false;
    *data = LockResource(g);
    *size = SizeofResource(nullptr, r);
    return *data != nullptr;
}

} // namespace

namespace sk8pc {

size_t ForEachEmbeddedPcShader(void (*fn)(const char* path, const void* data, size_t size, void* user), void* user)
{
    const void* indexData = nullptr;
    size_t indexSize = 0;
    if (!Resource(1, &indexData, &indexSize))
        return 0;
    const char* text = static_cast<const char*>(indexData);
    size_t count = 0;
    size_t at = 0;
    char line[512];
    while (at < indexSize)
    {
        size_t end = at;
        while (end < indexSize && text[end] != '\n')
            ++end;
        size_t len = end - at;
        if (len > 0 && text[at + len - 1] == '\r')
            --len;
        if (len > 0 && len < sizeof(line))
        {
            memcpy(line, text + at, len);
            line[len] = 0;
            char* tab = strchr(line, '\t');
            const void* data = nullptr;
            size_t size = 0;
            if (tab != nullptr && Resource(unsigned(strtoul(line, nullptr, 10)), &data, &size))
            {
                fn(tab + 1, data, size, user);
                ++count;
            }
        }
        at = end + 1;
    }
    return count;
}

} // namespace sk8pc


#elif defined(SK8_EMBEDDED_SHADER_TABLE)
// Linux / POSIX: the containers are data of the executable (CMakeLists.txt: generated/sk8_shaders_incbin.S + table).

struct Sk8EmbeddedShader
{
    const char* path;
    const unsigned char* begin;
    const unsigned char* end;
};
extern "C" const Sk8EmbeddedShader sk8_embedded_shaders[];
extern "C" const size_t sk8_embedded_shader_count;

namespace sk8pc {

size_t ForEachEmbeddedPcShader(void (*fn)(const char* path, const void* data, size_t size, void* user), void* user)
{
    for (size_t i = 0; i < sk8_embedded_shader_count; ++i)
        fn(sk8_embedded_shaders[i].path, sk8_embedded_shaders[i].begin,
           size_t(sk8_embedded_shaders[i].end - sk8_embedded_shaders[i].begin), user);
    return sk8_embedded_shader_count;
}

} // namespace sk8pc

#else

namespace sk8pc {

size_t ForEachEmbeddedPcShader(void (*)(const char*, const void*, size_t, void*), void*) { return 0; }

} // namespace sk8pc

#endif
