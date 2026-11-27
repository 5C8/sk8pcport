// re_core_smoke: stage-1 check of the renderengine PC device core (docs/design_render_pc.md 6.5, stage 1:
// "the window shows the clear colour at a steady frame rate").
//
//   re_core_smoke [--frames N] [--vulkan] [--debug]
//
// Starts the core on its own window at 1280x720, clears an A8R8G8B8 back buffer + D24S8 depth buffer
// (the pixel buffers Device::Start makes) every frame with a cycling colour, presents, and at the end
// resolves the back buffer into a renderable texture and reads one pixel back. Exit code 0 when the
// read-back matches the last clear colour.

#include "re_pc_core.h"
#include "re_pc_texture.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

const uint32_t kA8R8G8B8 = 0x18280186u;   // renderengine::PIXELFORMAT_A8R8G8B8
const uint32_t kD24S8 = 0x2D200196u;      // renderengine::PIXELFORMAT_D24S8

void InitPixelBuffer(Rw4PixelBuffer &pb, uint32_t format, uint32_t dxgi, int type)
{
    std::memset(&pb, 0, sizeof(pb));
    pb.common = RW4_COMMON_TYPE_SURFACE | RW4_COMMON_PC;
    pb.referenceCount = 1;
    pb.pixelFormat = format;
    pb.dxgiFormat = static_cast<uint16_t>(dxgi);
    pb.width = 1280;
    pb.height = 720;
    pb.sampleCount = 1;
    pb.type = type;
}

} // namespace

extern "C" void sk8_stub_hit(volatile long *once, const char *function, const char *file, int line, const char *note)
{
    *once = 1;
    std::fprintf(stderr, "[sk8 stub] %s (%s:%d)%s%s\n", function, file, line, note != nullptr ? " " : "", note != nullptr ? note : "");
}

int main(int argc, char **argv)
{
    int frames = 120;
    re_pc::StartParams params;
    std::memset(&params, 0, sizeof(params));
    params.renderWidth = 1280;
    params.renderHeight = 720;
    params.backBufferFormat = kA8R8G8B8;
    params.depthStencilFormat = kD24S8;
    params.syncInterval = 1;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
            frames = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--vulkan") == 0)
            params.vulkan = true;
        else if (std::strcmp(argv[i], "--debug") == 0)
            params.debug = true;
    }

    if (!re_pc::Start(params))
    {
        std::fprintf(stderr, "FAIL: re_pc::Start\n");
        return 1;
    }
    re_pc::AcquireThreadOwnership();

    Rw4PixelBuffer back, depth;
    InitPixelBuffer(back, kA8R8G8B8, 87, 0);   // B8G8R8A8_UNORM
    InitPixelBuffer(depth, kD24S8, 45, 1);     // D24_UNORM_S8_UINT
    Rw4PixelBuffer *colors[4] = {&back, nullptr, nullptr, nullptr};

    float color[4] = {0, 0, 0, 1};
    for (int f = 0; f < frames; ++f)
    {
        re_pc::SetRenderTargets(colors, &depth);
        color[0] = (f % 60) / 60.0f;
        color[1] = 0.25f;
        color[2] = 1.0f - color[0];
        re_pc::Clear(0x1 | 0x10 | 0x20, color, 1.0f, 0, nullptr);
        re_pc::Present(&back);
    }

    // Read the last clear colour back: resolve (copy) the back buffer into a renderable texture.
    re_pc::SetRenderTargets(colors, &depth);
    re_pc::Clear(0x1, color, 1.0f, 0, nullptr);
    Rw4Texture tex;
    std::memset(&tex, 0, sizeof(tex));
    tex.format = 21;                 // D3DFMT_A8R8G8B8
    RePcTextureSetXboxFormat(&tex, kA8R8G8B8);
    tex.width = 1280;
    tex.height = 720;
    tex.depth = 1;
    tex.mipLevels = 1;
    tex.type = RW4_TEXTYPE_2D;
    tex.flags = RW4_TEXFLAG_RENDERTARGET;
    bool ok = re_pc::Resolve(&back, false, nullptr, &tex, 0, 0, 0, 0, 0, nullptr, 1.0f, 0);
    static uint8_t pixels[1280 * 720 * 4];
    ok = ok && re_pc::TextureReadBack(&tex, 0, 0, pixels, 1280 * 4);
    const uint8_t *p = pixels + (360 * 1280 + 640) * 4;  // B G R A
    const int r = static_cast<int>(color[0] * 255.0f + 0.5f), gch = 64, b = static_cast<int>(color[2] * 255.0f + 0.5f);
    const bool match = ok && std::abs(p[2] - r) <= 1 && std::abs(p[1] - gch) <= 1 && std::abs(p[0] - b) <= 1;
    std::printf("%s: %d frames presented (%u), centre pixel BGRA %u %u %u %u, expected R %d G %d B %d\n",
                match ? "PASS" : "FAIL", frames, re_pc::GetFrameCount(), p[0], p[1], p[2], p[3], r, gch, b);

    re_pc::TextureDestroyed(&tex);
    re_pc::PixelBufferDestroyed(&back);
    re_pc::PixelBufferDestroyed(&depth);
    re_pc::Stop();
    return match ? 0 : 1;
}
