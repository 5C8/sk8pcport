// vp6_test: decodes the first N frames of an EA .vp6 movie with the game's VP6 decoder (decode/cmn +
// criticalpath_pc.cpp) and writes them as raw I420 (width x height, no borders) for comparison.
//   vp6_test <movie.vp6> <out.yuv> [frames=60]
// The EA chunk container: 4-byte id + little-endian u32 size (header included). MVhd (header: codec "vp60",
// u16 width, u16 height, u32 frames, u32 largest frame, u32 rate num, u32 rate den), MV0K key frame,
// MV0F frame; SCHl / SCCl / SCDl / SCEl are the audio stream (SND9 GSTR patch + EA-XA blocks).
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "vp6/vfw_pb_interface.h"

static unsigned le32(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (unsigned(p[3]) << 24); }
static unsigned le16(const unsigned char *p) { return p[0] | (p[1] << 8); }

#ifdef _WIN32
#include <windows.h>
static LONG WINAPI on_crash(EXCEPTION_POINTERS *e)
{
    HMODULE m = GetModuleHandleA(nullptr);
    std::fprintf(stderr, "exception %08lx at %p (module base %p, rva 0x%lx)\n", e->ExceptionRecord->ExceptionCode,
                 e->ExceptionRecord->ExceptionAddress, (void *)m,
                 (unsigned long)((char *)e->ExceptionRecord->ExceptionAddress - (char *)m));
    std::fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

int main(int argc, char **argv)
{
#ifdef _WIN32
    SetUnhandledExceptionFilter(on_crash);
    setvbuf(stdout, nullptr, _IONBF, 0);
#endif
    if (argc < 3)
    {
        std::fprintf(stderr, "usage: vp6_test <movie.vp6> <out.yuv> [frames]\n");
        return 1;
    }
    int want = argc > 3 ? std::atoi(argv[3]) : 60;
    FILE *f = std::fopen(argv[1], "rb");
    if (!f)
        return 2;
    FILE *o = std::fopen(argv[2], "wb");
    if (!o)
        return 2;

    VP6_VPInitLibrary();
    PB_INSTANCE *pbi = nullptr;
    unsigned w = 0, h = 0;
    int done = 0, chunks = 0;
    double tdec = 0;
    std::vector<unsigned char> buf;
    unsigned char hdr[8];
    while (done < want && std::fread(hdr, 1, 8, f) == 8)
    {
        unsigned size = le32(hdr + 4);
        if (size < 8)
            break;
        buf.resize(size - 8 + 64);
        if (std::fread(buf.data(), 1, size - 8, f) != size - 8)
            break;
        std::memset(buf.data() + size - 8, 0, 64);
        chunks++;
        if (!std::memcmp(hdr, "MVhd", 4))
        {
            w = le16(buf.data() + 4);
            h = le16(buf.data() + 6);
            std::printf("MVhd codec %.4s %ux%u frames %u largest %u rate %u/%u\n", buf.data(), w, h, le32(buf.data() + 8),
                        le32(buf.data() + 12), le32(buf.data() + 16), le32(buf.data() + 20));
            std::fprintf(stderr, "starting decoder\n");
            if (!VP6_StartDecoder(&pbi, w, h, false, nullptr, EA::Jobs::JobAffinity(0)))
            {
                std::fprintf(stderr, "VP6_StartDecoder failed\n");
                return 3;
            }
        }
        else if (!std::memcmp(hdr, "MV0K", 4) || !std::memcmp(hdr, "MV0F", 4))
        {
            if (getenv("VP6T_TRACE")) std::fprintf(stderr, "frame %d %.4s size %u\n", done, hdr, size);
            auto t0 = std::chrono::steady_clock::now();
            int r = VP6_DecodeFrameToYUV(pbi, reinterpret_cast<char *>(buf.data()), size - 8, w, h);
            tdec += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            YUV_BUFFER_CONFIG c;
            VP6_GetYUVConfig(pbi, &c);
            if (done == 0)
                std::printf("decode ret %d  Y %dx%d stride %d  UV %dx%d stride %d\n", r, c.YWidth, c.YHeight, c.YStride,
                            c.UVWidth, c.UVHeight, c.UVStride);
            // VP6 stores the frame bottom-up when the stride is negative; the planes point at the first visible row.
            for (unsigned y = 0; y < h; y++)
                std::fwrite(c.YBuffer + static_cast<long>(y) * c.YStride, 1, w, o);
            for (unsigned y = 0; y < h / 2; y++)
                std::fwrite(c.UBuffer + static_cast<long>(y) * c.UVStride, 1, w / 2, o);
            for (unsigned y = 0; y < h / 2; y++)
                std::fwrite(c.VBuffer + static_cast<long>(y) * c.UVStride, 1, w / 2, o);
            done++;
        }
    }
    std::printf("frames %d  decode %.3f s  (%.2f ms/frame)  pointer size %d\n", done, tdec, 1000 * tdec / (done ? done : 1),
                int(sizeof(void *)));
    std::fclose(o);
    std::fclose(f);
    if (pbi)
        VP6_StopDecoder(&pbi);
    VP6_VPDeInitLibrary();
    return done ? 0 : 4;
}
