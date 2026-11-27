// rhi_test: self-checking test of sk8rhi (docs/design_render_pc.md 6.5).
//
//   rhi_test [--backend d3d12|vulkan] [--frames N] [--screenshot out.png]
//            [--hidden] [--debug | --no-debug] [--no-resize]
//
// Every frame renders the whole sequence into a 640x360 off-screen "back
// buffer" (the design's 4.5 model), then draws that to the swap chain. On the
// first and the last frame the off-screen image is read back and key pixels
// are compared to expected values. The exit code is 0 only when every pixel
// matched and the API validation layer reported no error.
//
// Layout of the 640x360 image (each cell 160x120 unless noted):
//   row 0: coloured triangle | BC1 DDS quad | RGBA8 DDS quad | 4x MSAA resolve
//   row 1: 1000 quads from the frame ring (400 wide) | depth test (80 wide)
//          | depth read as a texture
//   row 2: resolved MSAA depth | stencil read | blend + constants | cube, 3D

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <rhi/rhi.h>
#include <rhi/rhi_dds.h>
#include <rhi/rhi_prim.h>
#include <rhi/rhi_util.h>
#include <rhi/rhi_window.h>

#include "vs_main_dxil.h"
#include "vs_main_spv.h"
#include "ps_color_dxil.h"
#include "ps_color_spv.h"
#include "ps_tex2d_dxil.h"
#include "ps_tex2d_spv.h"
#include "ps_cube_dxil.h"
#include "ps_cube_spv.h"
#include "ps_tex3d_dxil.h"
#include "ps_tex3d_spv.h"
#include "ps_depth_dxil.h"
#include "ps_depth_spv.h"
#include "ps_stencil_dxil.h"
#include "ps_stencil_spv.h"

namespace {

constexpr uint32_t kSceneW = 640;
constexpr uint32_t kSceneH = 360;
constexpr uint32_t kCellW = 160;
constexpr uint32_t kCellH = 120;

// Binding parameters of the test layout (a small copy of design 5.3).
enum : uint32_t { kParamVsRegs = 0, kParamPsRegs, kParamTextures, kParamSamplers };

enum PsId : uint32_t { kPsColor = 0, kPsTex2d, kPsCube, kPsTex3d, kPsDepth, kPsStencil, kPsCount };

struct Vertex {
  float x, y;
  float u, v;
  uint32_t color;  // R8G8B8A8_UNORM: r in the low byte
};
static_assert(sizeof(Vertex) == 20, "vertex stride");

constexpr uint32_t Rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a = 255) {
  return r | (g << 8) | (b << 16) | (a << 24);
}
constexpr uint32_t kWhite = Rgba(255, 255, 255);

// ---- PNG (stored deflate blocks; no compression library needed) ------------

uint32_t Crc32(const uint8_t* data, size_t size, uint32_t crc = 0) {
  static uint32_t table[256];
  if (table[1] == 0) {
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      table[i] = c;
    }
  }
  crc = ~crc;
  for (size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  return ~crc;
}

void PutBe32(std::vector<uint8_t>& out, uint32_t value) {
  out.push_back(uint8_t(value >> 24));
  out.push_back(uint8_t(value >> 16));
  out.push_back(uint8_t(value >> 8));
  out.push_back(uint8_t(value));
}

void PngChunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
  PutBe32(out, uint32_t(data.size()));
  std::vector<uint8_t> body(type, type + 4);
  body.insert(body.end(), data.begin(), data.end());
  out.insert(out.end(), body.begin(), body.end());
  PutBe32(out, Crc32(body.data(), body.size()));
}

bool WritePng(const char* path, const uint8_t* rgba, uint32_t width, uint32_t height,
              uint32_t row_pitch) {
  std::vector<uint8_t> raw;
  raw.reserve(size_t(height) * (width * 4 + 1));
  for (uint32_t y = 0; y < height; ++y) {
    raw.push_back(0);  // filter: none
    const uint8_t* row = rgba + size_t(y) * row_pitch;
    raw.insert(raw.end(), row, row + width * 4);
  }
  std::vector<uint8_t> z = {0x78, 0x01};
  uint32_t a = 1, b = 0;
  for (uint8_t byte : raw) {
    a = (a + byte) % 65521;
    b = (b + a) % 65521;
  }
  for (size_t offset = 0; offset < raw.size();) {
    const size_t n = std::min<size_t>(raw.size() - offset, 65535);
    z.push_back(offset + n == raw.size() ? 1 : 0);
    z.push_back(uint8_t(n));
    z.push_back(uint8_t(n >> 8));
    z.push_back(uint8_t(~n));
    z.push_back(uint8_t(~n >> 8));
    z.insert(z.end(), raw.begin() + ptrdiff_t(offset), raw.begin() + ptrdiff_t(offset + n));
    offset += n;
  }
  PutBe32(z, (b << 16) | a);
  std::vector<uint8_t> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  std::vector<uint8_t> ihdr;
  PutBe32(ihdr, width);
  PutBe32(ihdr, height);
  ihdr.insert(ihdr.end(), {8, 6, 0, 0, 0});  // 8 bits, RGBA
  PngChunk(png, "IHDR", ihdr);
  PngChunk(png, "IDAT", z);
  PngChunk(png, "IEND", {});
  std::FILE* f = std::fopen(path, "wb");
  if (f == nullptr) return false;
  const bool ok = std::fwrite(png.data(), 1, png.size(), f) == png.size();
  std::fclose(f);
  return ok;
}

// ---- DDS images generated in code ------------------------------------------

void Put32(std::vector<uint8_t>& out, uint32_t value) {
  for (int i = 0; i < 4; ++i) out.push_back(uint8_t(value >> (8 * i)));
}

// 124-byte DDS_HEADER after the magic. `dx10` adds the 20-byte extension
// (148 bytes in all: the layout RW4w32 arenas use, design 3.3).
std::vector<uint8_t> DdsHeader(uint32_t width, uint32_t height, uint32_t mips, bool dx10,
                               uint32_t dxgi_format) {
  std::vector<uint8_t> out;
  Put32(out, 0x20534444);  // "DDS "
  Put32(out, 124);
  Put32(out, 0x1007 | (mips > 1 ? 0x20000 : 0));  // CAPS | HEIGHT | WIDTH | PIXELFORMAT
  Put32(out, height);
  Put32(out, width);
  Put32(out, 0);  // pitch
  Put32(out, 0);  // depth
  Put32(out, mips);
  for (int i = 0; i < 11; ++i) Put32(out, 0);
  Put32(out, 32);  // DDS_PIXELFORMAT size
  if (dx10) {
    Put32(out, 0x4);  // DDPF_FOURCC
    Put32(out, 0x30315844);  // "DX10"
    for (int i = 0; i < 5; ++i) Put32(out, 0);
  } else {
    Put32(out, 0x41);  // DDPF_RGB | DDPF_ALPHAPIXELS
    Put32(out, 0);
    Put32(out, 32);
    Put32(out, 0x000000FF);  // R8G8B8A8
    Put32(out, 0x0000FF00);
    Put32(out, 0x00FF0000);
    Put32(out, 0xFF000000);
  }
  Put32(out, 0x1000 | (mips > 1 ? 0x400008 : 0));  // caps
  for (int i = 0; i < 4; ++i) Put32(out, 0);
  if (dx10) {
    Put32(out, dxgi_format);
    Put32(out, 3);  // D3D10_RESOURCE_DIMENSION_TEXTURE2D
    Put32(out, 0);
    Put32(out, 1);
    Put32(out, 0);
  }
  return out;
}

void PutBc1Block(std::vector<uint8_t>& out, uint16_t color565) {
  // color0 == color1, all indices 0: a solid block.
  out.push_back(uint8_t(color565));
  out.push_back(uint8_t(color565 >> 8));
  out.push_back(uint8_t(color565));
  out.push_back(uint8_t(color565 >> 8));
  for (int i = 0; i < 4; ++i) out.push_back(0);
}

// 8x8 BC1 with a full mip chain, DX10 header. Mip 0: red, green / blue,
// white blocks. Lower mips: grey (never sampled: the sampler has no mip
// filter).
std::vector<uint8_t> MakeBc1Dds() {
  std::vector<uint8_t> dds = DdsHeader(8, 8, 4, true, uint32_t(rhi::Format::kBC1_UNORM));
  PutBc1Block(dds, 0xF800);
  PutBc1Block(dds, 0x07E0);
  PutBc1Block(dds, 0x001F);
  PutBc1Block(dds, 0xFFFF);
  for (int mip = 1; mip < 4; ++mip) PutBc1Block(dds, 0x8410);
  return dds;
}

// 4x4 RGBA8, legacy RGB-mask header. Quadrants: red, green / blue, yellow.
std::vector<uint8_t> MakeRgba8Dds() {
  std::vector<uint8_t> dds = DdsHeader(4, 4, 1, false, 0);
  for (uint32_t y = 0; y < 4; ++y) {
    for (uint32_t x = 0; x < 4; ++x) {
      const uint32_t quadrant = (x / 2) + (y / 2) * 2;
      static const uint32_t kColors[4] = {Rgba(255, 0, 0), Rgba(0, 255, 0), Rgba(0, 0, 255),
                                          Rgba(255, 255, 0)};
      Put32(dds, kColors[quadrant]);
    }
  }
  return dds;
}

// ---- the test --------------------------------------------------------------

struct Check {
  const char* what;
  uint32_t x, y;
  uint8_t r, g, b;
  uint8_t tolerance;
};

struct Options {
  rhi::Backend backend = rhi::Backend::kD3D12;
  int frames = 0;  // 0 = until the window is closed
  std::string screenshot;
  bool hidden = false;
#ifdef NDEBUG
  bool debug = false;
#else
  bool debug = true;
#endif
  bool resize_test = true;
};

class App : public rhi::WindowListener {
 public:
  explicit App(const Options& options) : options_(options) {}
  int Run();

  void OnWindowEvent(const rhi::WindowEvent& event) override {
    if (event.type == rhi::WindowEventType::kResize) {
      pending_width_ = uint32_t(event.a);
      pending_height_ = uint32_t(event.b);
    } else if (event.type == rhi::WindowEventType::kKey && event.a == 0x1B && event.b == 1) {
      quit_ = true;  // Escape
    }
  }

 private:
  struct PipeSpec {
    PsId ps = kPsColor;
    bool blend = false;
    bool depth_test = false;
    bool depth_write = false;
    bool stencil_replace = false;
    uint32_t rt_count = 1;
    rhi::Format rt_format = rhi::Format::kR8G8B8A8_UNORM;
    rhi::Format depth_format = rhi::Format::kUnknown;
    uint32_t samples = 1;
  };

  bool CreateStatics(rhi::Cmd* cmd);
  rhi::Pipeline* GetPipeline(const PipeSpec& spec);
  void SetTarget(rhi::Cmd* cmd, rhi::Texture* color, rhi::Texture* depth, uint32_t width,
                 uint32_t height);
  void BindRegs(rhi::Cmd* cmd);
  void SetZ(float z) {
    const float c1[4] = {z, 0, 0, 0};
    vs_regs_.Set(1, c1, 1);
  }
  void SetTint(float r, float g, float b, float a) {
    const float c0[4] = {r, g, b, a};
    ps_regs_.Set(0, c0, 1);
  }
  void SetParam(float x, float y, float z, float w) {
    const float c1[4] = {x, y, z, w};
    ps_regs_.Set(1, c1, 1);
  }
  void SetAdd(float r, float g, float b, float a) {
    const float c40[4] = {r, g, b, a};
    ps_regs_.Set(40, c40, 1);
  }
  // One quad through the quad-list emulation, vertices from the frame ring.
  void Quad(rhi::Cmd* cmd, float x0, float y0, float x1, float y1, uint32_t color = kWhite);
  void Triangle(rhi::Cmd* cmd, const Vertex* vertices);
  void RenderScene(rhi::Cmd* cmd);
  bool Verify(const uint8_t* pixels, uint32_t row_pitch, int frame);
  void DestroyAll();

  Options options_;
  rhi::Window* window_ = nullptr;
  rhi::Device* device_ = nullptr;
  rhi::SwapChain* swap_ = nullptr;
  uint32_t pending_width_ = 0;
  uint32_t pending_height_ = 0;
  bool quit_ = false;

  rhi::BindingLayout* layout_ = nullptr;
  rhi::Shader* vs_ = nullptr;
  rhi::Shader* ps_[kPsCount] = {};
  rhi::PipelineCache* pipelines_ = nullptr;
  rhi::PrimitiveHelper* prims_ = nullptr;
  rhi::RegisterFile vs_regs_;
  rhi::RegisterFile ps_regs_;
  rhi::Sampler* point_sampler_ = nullptr;
  rhi::Sampler* linear_sampler_ = nullptr;

  rhi::Texture* scene_ = nullptr;
  rhi::Texture* scene_depth_ = nullptr;
  rhi::Texture* msaa_color_ = nullptr;
  rhi::Texture* msaa_depth_ = nullptr;
  rhi::Texture* msaa_resolved_ = nullptr;
  rhi::Texture* depth_resolved_ = nullptr;
  rhi::Texture* depth_stencil_ = nullptr;
  rhi::Texture* bc1_ = nullptr;
  rhi::Texture* rgba8_ = nullptr;
  rhi::Texture* white_ = nullptr;
  rhi::Texture* cube_ = nullptr;
  rhi::Texture* volume_ = nullptr;
  rhi::TextureView* scene_view_ = nullptr;
  rhi::TextureView* msaa_resolved_view_ = nullptr;
  rhi::TextureView* depth_resolved_view_ = nullptr;
  rhi::TextureView* depth_view_ = nullptr;
  rhi::TextureView* stencil_view_ = nullptr;
  rhi::TextureView* bc1_view_ = nullptr;
  rhi::TextureView* rgba8_view_ = nullptr;
  rhi::TextureView* white_view_ = nullptr;
  rhi::TextureView* cube_view_ = nullptr;
  rhi::TextureView* volume_view_ = nullptr;
  rhi::Buffer* readback_ = nullptr;
  uint32_t msaa_samples_ = 4;
  uint32_t draw_count_ = 0;
};

bool App::CreateStatics(rhi::Cmd* cmd) {
  using namespace rhi;

  BindingLayoutDesc layout;
  layout.param_count = 4;
  layout.params[kParamVsRegs].kind = BindingParamKind::kConstantBuffer;
  layout.params[kParamVsRegs].shader_register = 0;
  layout.params[kParamVsRegs].visibility = Visibility::kVertex;
  layout.params[kParamVsRegs].size_bytes = RegisterFile::kRegisterCount * 16;
  layout.params[kParamVsRegs].vk_set = 0;
  layout.params[kParamVsRegs].vk_binding = 0;
  layout.params[kParamPsRegs] = layout.params[kParamVsRegs];
  layout.params[kParamPsRegs].visibility = Visibility::kPixel;
  layout.params[kParamPsRegs].vk_binding = 1;
  layout.params[kParamTextures].kind = BindingParamKind::kTextureTable;
  layout.params[kParamTextures].shader_register = 0;
  layout.params[kParamTextures].count = 4;
  layout.params[kParamTextures].visibility = Visibility::kPixel;
  layout.params[kParamTextures].vk_set = 1;
  layout.params[kParamTextures].vk_binding = 0;
  layout.params[kParamSamplers] = layout.params[kParamTextures];
  layout.params[kParamSamplers].kind = BindingParamKind::kSamplerTable;
  layout.params[kParamSamplers].vk_binding = 32;
  layout_ = device_->CreateBindingLayout(layout);
  if (layout_ == nullptr) return false;

  auto make_shader = [&](ShaderStage stage, const char* name, const unsigned char* dxil,
                         unsigned dxil_size, const unsigned char* spv, unsigned spv_size) {
    ShaderDesc desc;
    desc.stage = stage;
    desc.name = name;
    desc.dxil = dxil;
    desc.dxil_size = dxil_size;
    desc.spirv = spv;
    desc.spirv_size = spv_size;
    return device_->CreateShader(desc);
  };
#define SHADER(stage, name) \
  make_shader(stage, #name, name##_dxil, name##_dxil_size, name##_spv, name##_spv_size)
  vs_ = SHADER(ShaderStage::kVertex, vs_main);
  ps_[kPsColor] = SHADER(ShaderStage::kPixel, ps_color);
  ps_[kPsTex2d] = SHADER(ShaderStage::kPixel, ps_tex2d);
  ps_[kPsCube] = SHADER(ShaderStage::kPixel, ps_cube);
  ps_[kPsTex3d] = SHADER(ShaderStage::kPixel, ps_tex3d);
  ps_[kPsDepth] = SHADER(ShaderStage::kPixel, ps_depth);
  ps_[kPsStencil] = SHADER(ShaderStage::kPixel, ps_stencil);
#undef SHADER
  if (vs_ == nullptr) return false;
  for (Shader* ps : ps_) {
    if (ps == nullptr) return false;
  }

  pipelines_ = new PipelineCache(device_);
  prims_ = new PrimitiveHelper(device_);

  SamplerDesc sampler;
  sampler.min_filter = sampler.mag_filter = Filter::kPoint;
  sampler.mip_filter = MipFilter::kNone;
  point_sampler_ = device_->CreateSampler(sampler);
  sampler.min_filter = sampler.mag_filter = Filter::kLinear;
  linear_sampler_ = device_->CreateSampler(sampler);
  // The cache returns the same object for the same content.
  if (device_->CreateSampler(sampler) != linear_sampler_) {
    std::fprintf(stderr, "FAIL: sampler cache returned a second object\n");
    return false;
  }

  auto make_target = [&](uint32_t w, uint32_t h, Format format, uint32_t usage, uint32_t samples,
                         ResourceState state, const char* name) {
    TextureDesc desc;
    desc.width = w;
    desc.height = h;
    desc.format = format;
    desc.usage = usage;
    desc.sample_count = samples;
    desc.initial_state = state;
    desc.clear_color[3] = 1.0f;
    Texture* texture = device_->CreateTexture(desc);
    if (texture != nullptr) device_->SetDebugName(texture, name);
    return texture;
  };
  msaa_samples_ = device_->GetSupportedSampleCount(Format::kR8G8B8A8_UNORM, 4);
  if (msaa_samples_ != 4) {
    std::fprintf(stderr, "FAIL: 4x MSAA is not supported (got %u)\n", msaa_samples_);
    return false;
  }
  // 8x is optional hardware; the query itself must answer sanely.
  const uint32_t max_samples = device_->GetSupportedSampleCount(Format::kR8G8B8A8_UNORM, 8);
  std::printf("rhi_test: max MSAA for RGBA8: %ux\n", max_samples);

  scene_ = make_target(kSceneW, kSceneH, Format::kR8G8B8A8_UNORM,
                       kTextureUsageRenderTarget | kTextureUsageCopySource, 1,
                       ResourceState::kShaderResource, "scene");
  scene_depth_ = make_target(kSceneW, kSceneH, Format::kD32_FLOAT, kTextureUsageDepthStencil, 1,
                             ResourceState::kDepthWrite, "scene depth");
  msaa_color_ = make_target(kCellW, kCellH, Format::kR8G8B8A8_UNORM, kTextureUsageRenderTarget,
                            msaa_samples_, ResourceState::kRenderTarget, "msaa colour");
  msaa_depth_ = make_target(kCellW, kCellH, Format::kD32_FLOAT, kTextureUsageDepthStencil,
                            msaa_samples_, ResourceState::kDepthWrite, "msaa depth");
  msaa_resolved_ = make_target(kCellW, kCellH, Format::kR8G8B8A8_UNORM,
                               kTextureUsageRenderTarget, 1, ResourceState::kShaderResource,
                               "msaa resolved");
  depth_resolved_ = make_target(kCellW, kCellH, Format::kD32_FLOAT, kTextureUsageDepthStencil,
                                1, ResourceState::kShaderResource, "depth resolved");
  depth_stencil_ = make_target(kCellW, kCellH, Format::kD24_UNORM_S8_UINT,
                               kTextureUsageDepthStencil, 1, ResourceState::kDepthWrite,
                               "depth stencil");
  if (!scene_ || !scene_depth_ || !msaa_color_ || !msaa_depth_ || !msaa_resolved_ ||
      !depth_resolved_ || !depth_stencil_) {
    return false;
  }

  const char* error = nullptr;
  const std::vector<uint8_t> bc1_dds = MakeBc1Dds();
  bc1_ = CreateTextureFromDds(device_, cmd, bc1_dds.data(), bc1_dds.size(), &error);
  if (bc1_ == nullptr) {
    std::fprintf(stderr, "FAIL: BC1 DDS: %s\n", error != nullptr ? error : "?");
    return false;
  }
  if (bc1_->desc().mip_levels != 4 || bc1_->format() != Format::kBC1_UNORM) {
    std::fprintf(stderr, "FAIL: BC1 DDS parsed wrong\n");
    return false;
  }
  const std::vector<uint8_t> rgba_dds = MakeRgba8Dds();
  rgba8_ = CreateTextureFromDds(device_, cmd, rgba_dds.data(), rgba_dds.size(), &error);
  if (rgba8_ == nullptr) {
    std::fprintf(stderr, "FAIL: RGBA8 DDS: %s\n", error != nullptr ? error : "?");
    return false;
  }

  {
    TextureDesc desc;
    desc.format = Format::kR8G8B8A8_UNORM;
    white_ = device_->CreateTexture(desc);
    const uint32_t white = kWhite;
    UploadTextureSubresource(cmd, white_, 0, 0, &white, 4, 1, 1);
    cmd->Transition(white_, ResourceState::kShaderResource);
  }
  {
    // Cube: every face a solid colour; the test samples -Y (face 3).
    TextureDesc desc;
    desc.kind = TextureKind::kCube;
    desc.width = desc.height = 4;
    desc.format = Format::kR8G8B8A8_UNORM;
    cube_ = device_->CreateTexture(desc);
    static const uint32_t kFaces[6] = {Rgba(200, 50, 50),  Rgba(50, 200, 50),  Rgba(50, 50, 200),
                                       Rgba(200, 200, 40), Rgba(40, 200, 200), Rgba(200, 40, 200)};
    for (uint32_t face = 0; face < 6; ++face) {
      uint32_t texels[16];
      for (uint32_t& texel : texels) texel = kFaces[face];
      UploadTextureSubresource(cmd, cube_, 0, face, texels, 16, 4, 4);
    }
    cmd->Transition(cube_, ResourceState::kShaderResource);
  }
  {
    // 3D: two slices, green then blue; the test samples the second.
    TextureDesc desc;
    desc.kind = TextureKind::k3D;
    desc.width = desc.height = 4;
    desc.depth = 2;
    desc.format = Format::kR8G8B8A8_UNORM;
    volume_ = device_->CreateTexture(desc);
    uint32_t texels[32];
    for (uint32_t i = 0; i < 32; ++i) texels[i] = i < 16 ? Rgba(10, 200, 10) : Rgba(10, 10, 200);
    UploadTextureSubresource(cmd, volume_, 0, 0, texels, 16, 4, 4, 2);
    cmd->Transition(volume_, ResourceState::kShaderResource);
  }
  if (!white_ || !cube_ || !volume_) return false;

  TextureViewDesc view;
  scene_view_ = device_->CreateTextureView(scene_, view);
  msaa_resolved_view_ = device_->CreateTextureView(msaa_resolved_, view);
  depth_resolved_view_ = device_->CreateTextureView(depth_resolved_, view);
  depth_view_ = device_->CreateTextureView(depth_stencil_, view);
  bc1_view_ = device_->CreateTextureView(bc1_, view);
  rgba8_view_ = device_->CreateTextureView(rgba8_, view);
  white_view_ = device_->CreateTextureView(white_, view);
  view.aspect = ViewAspect::kStencil;
  stencil_view_ = device_->CreateTextureView(depth_stencil_, view);
  view.aspect = ViewAspect::kDefault;
  view.dimension = ViewDimension::kCube;
  cube_view_ = device_->CreateTextureView(cube_, view);
  view.dimension = ViewDimension::k3D;
  volume_view_ = device_->CreateTextureView(volume_, view);

  BufferDesc readback;
  readback.size = uint64_t(AlignUp(kSceneW * 4, kRowPitchAlignment)) * kSceneH;
  readback.heap = HeapKind::kReadback;
  readback_ = device_->CreateBuffer(readback);
  return readback_ != nullptr;
}

rhi::Pipeline* App::GetPipeline(const PipeSpec& spec) {
  using namespace rhi;
  static const InputElementDesc kElements[] = {
      {"POSITION", 0, 0, Format::kR32G32_FLOAT, 0, 0, false},
      {"TEXCOORD", 0, 1, Format::kR32G32_FLOAT, 0, 8, false},
      {"COLOR", 0, 2, Format::kR8G8B8A8_UNORM, 0, 16, false},
  };
  GraphicsPipelineDesc desc;
  desc.layout = layout_;
  desc.vs = vs_;
  desc.ps = ps_[spec.ps];
  desc.input_elements = kElements;
  desc.input_element_count = 3;
  desc.stream_strides[0] = sizeof(Vertex);
  if (spec.blend) {
    BlendTargetDesc& target = desc.blend.targets[0];
    target.enable = true;
    target.src = BlendFactor::kSrcAlpha;
    target.dst = BlendFactor::kInvSrcAlpha;
    target.src_alpha = BlendFactor::kOne;
    target.dst_alpha = BlendFactor::kInvSrcAlpha;
  }
  desc.depth_stencil.depth_test = spec.depth_test;
  desc.depth_stencil.depth_write = spec.depth_write;
  desc.depth_stencil.depth_func = CompareFunc::kLessEqual;
  if (spec.stencil_replace) {
    desc.depth_stencil.stencil_enable = true;
    desc.depth_stencil.front.pass = StencilOp::kReplace;
    desc.depth_stencil.back.pass = StencilOp::kReplace;
  }
  desc.topology = TopologyClass::kTriangle;
  desc.rt_count = spec.rt_count;
  desc.rt_formats[0] = spec.rt_count != 0 ? spec.rt_format : Format::kUnknown;
  desc.depth_format = spec.depth_format;
  desc.sample_count = spec.samples;
  desc.name = "rhi_test";

  // The key of design 6.3: shader ids, the vertex binding's layout id, the
  // state hashes and the target description.
  PipelineKey key;
  key.vs_id = 1;
  key.ps_id = uint64_t(spec.ps) + 1;
  key.layout_id = 1;
  FillPipelineKeyFromDesc(desc, &key);
  Pipeline* pipeline = pipelines_->GetOrCreate(key, desc);
  if (pipeline == nullptr) quit_ = true;
  return pipeline;
}

void App::SetTarget(rhi::Cmd* cmd, rhi::Texture* color, rhi::Texture* depth, uint32_t width,
                    uint32_t height) {
  cmd->SetRenderTargets(color, depth);
  rhi::Viewport viewport;
  viewport.width = float(width);
  viewport.height = float(height);
  cmd->SetViewport(viewport);
  cmd->SetScissor(rhi::Rect{0, 0, int32_t(width), int32_t(height)});
  // Target pixels to clip space, y down.
  const float c0[4] = {2.0f / float(width), -2.0f / float(height), -1.0f, 1.0f};
  vs_regs_.Set(0, c0, 1);
}

void App::BindRegs(rhi::Cmd* cmd) {
  vs_regs_.Bind(cmd, kParamVsRegs, 2);
  ps_regs_.Bind(cmd, kParamPsRegs, 41);
}

void App::Quad(rhi::Cmd* cmd, float x0, float y0, float x1, float y1, uint32_t color) {
  rhi::TransientAlloc alloc = cmd->AllocTransient(4 * sizeof(Vertex), 4);
  if (alloc.cpu == nullptr) return;
  const Vertex vertices[4] = {
      {x0, y0, 0, 0, color}, {x1, y0, 1, 0, color}, {x1, y1, 1, 1, color}, {x0, y1, 0, 1, color}};
  std::memcpy(alloc.cpu, vertices, sizeof(vertices));
  BindRegs(cmd);
  cmd->SetVertexBuffer(0, alloc.buffer, alloc.offset, sizeof(vertices), sizeof(Vertex));
  prims_->DrawQuads(cmd, 4, 0);
  ++draw_count_;
}

void App::Triangle(rhi::Cmd* cmd, const Vertex* vertices) {
  rhi::TransientAlloc alloc = cmd->AllocTransient(3 * sizeof(Vertex), 4);
  if (alloc.cpu == nullptr) return;
  std::memcpy(alloc.cpu, vertices, 3 * sizeof(Vertex));
  BindRegs(cmd);
  cmd->SetVertexBuffer(0, alloc.buffer, alloc.offset, 3 * sizeof(Vertex), sizeof(Vertex));
  cmd->SetPrimitiveTopology(rhi::PrimitiveTopology::kTriangleList);
  cmd->Draw(3, 0);
  ++draw_count_;
}

void App::RenderScene(rhi::Cmd* cmd) {
  using namespace rhi;
  const float kBlack[4] = {0, 0, 0, 1};
  cmd->SetBindingLayout(layout_);
  SetTint(1, 1, 1, 1);
  SetParam(0, 0, 0, 0);
  SetAdd(0, 0, 0, 0);
  cmd->SetSampler(kParamSamplers, 0, point_sampler_);
  cmd->SetSampler(kParamSamplers, 1, point_sampler_);
  cmd->SetTexture(kParamTextures, 1, white_view_);

  // ---- pass A: 4x MSAA colour + depth, then resolves -----------------------
  cmd->BeginEvent("msaa pass");
  cmd->Transition(msaa_color_, ResourceState::kRenderTarget);
  cmd->Transition(msaa_depth_, ResourceState::kDepthWrite);
  SetTarget(cmd, msaa_color_, msaa_depth_, kCellW, kCellH);
  cmd->ClearRenderTarget(RenderTarget{msaa_color_}, kBlack);
  cmd->ClearDepthStencil(RenderTarget{msaa_depth_}, kClearDepth, 1.0f, 0);
  {
    PipeSpec spec;
    spec.depth_write = true;
    spec.depth_format = Format::kD32_FLOAT;
    spec.samples = msaa_samples_;
    cmd->SetPipeline(GetPipeline(spec));
    SetZ(0.25f);
    // The lower-left half: the diagonal edge crosses pixels at every slope
    // position, so its resolved pixels have intermediate values.
    const Vertex tri[3] = {{0, 0, 0, 0, kWhite},
                           {float(kCellW), float(kCellH), 0, 0, kWhite},
                           {0, float(kCellH), 0, 0, kWhite}};
    Triangle(cmd, tri);
  }
  cmd->Transition(msaa_color_, ResourceState::kResolveSource);
  cmd->Transition(msaa_resolved_, ResourceState::kResolveDest);
  cmd->ResolveTexture(msaa_resolved_, msaa_color_, ResolveMode::kAverage);
  cmd->Transition(msaa_resolved_, ResourceState::kShaderResource);
  cmd->Transition(msaa_depth_, ResourceState::kResolveSource);
  cmd->Transition(depth_resolved_, ResourceState::kResolveDest);
  cmd->ResolveTexture(depth_resolved_, msaa_depth_, ResolveMode::kMin);
  cmd->Transition(depth_resolved_, ResourceState::kShaderResource);
  cmd->EndEvent();

  // ---- pass B: depth-only D24S8 with a stencil write -----------------------
  cmd->BeginEvent("depth pass");
  cmd->Transition(depth_stencil_, ResourceState::kDepthWrite);
  SetTarget(cmd, nullptr, depth_stencil_, kCellW, kCellH);
  cmd->ClearDepthStencil(RenderTarget{depth_stencil_}, kClearDepth | kClearStencil, 1.0f, 0);
  {
    PipeSpec spec;
    spec.depth_write = true;
    spec.stencil_replace = true;
    spec.rt_count = 0;
    spec.depth_format = Format::kD24_UNORM_S8_UINT;
    cmd->SetPipeline(GetPipeline(spec));
    cmd->SetStencilRef(0x80);
    SetZ(0.5f);
    Quad(cmd, 0, 0, float(kCellW / 2), float(kCellH));
  }
  cmd->Transition(depth_stencil_, ResourceState::kShaderResource);
  cmd->EndEvent();

  // ---- pass C: the 640x360 image -------------------------------------------
  cmd->BeginEvent("scene pass");
  cmd->Transition(scene_, ResourceState::kRenderTarget);
  cmd->Transition(scene_depth_, ResourceState::kDepthWrite);
  SetTarget(cmd, scene_, scene_depth_, kSceneW, kSceneH);
  const float kClear[4] = {32 / 255.0f, 64 / 255.0f, 96 / 255.0f, 1.0f};
  cmd->ClearRenderTarget(RenderTarget{scene_}, kClear);
  cmd->ClearDepthStencil(RenderTarget{scene_depth_}, kClearDepth, 1.0f, 0);
  SetZ(0.0f);

  PipeSpec base;
  base.depth_format = Format::kD32_FLOAT;

  // Row 0, cell 0: coloured triangle.
  {
    PipeSpec spec = base;
    cmd->SetPipeline(GetPipeline(spec));
    const Vertex tri[3] = {{80, 10, 0, 0, Rgba(255, 0, 0)},
                           {150, 110, 0, 0, Rgba(0, 255, 0)},
                           {10, 110, 0, 0, Rgba(0, 0, 255)}};
    Triangle(cmd, tri);
  }
  // Row 0, cells 1-3: textured quads.
  {
    PipeSpec spec = base;
    spec.ps = kPsTex2d;
    cmd->SetPipeline(GetPipeline(spec));
    cmd->SetTexture(kParamTextures, 0, bc1_view_);
    Quad(cmd, 160, 0, 320, 120);
    cmd->SetTexture(kParamTextures, 0, rgba8_view_);
    Quad(cmd, 320, 0, 480, 120);
    cmd->SetTexture(kParamTextures, 0, msaa_resolved_view_);
    Quad(cmd, 480, 0, 640, 120);
  }
  // Row 1, 400 wide: 1000 quads in one draw from the frame ring, each 6x4
  // pixels in an 8x6 cell, colour from its index.
  {
    PipeSpec spec = base;
    cmd->SetPipeline(GetPipeline(spec));
    constexpr uint32_t kQuads = 1000;
    TransientAlloc alloc = cmd->AllocTransient(kQuads * 4 * sizeof(Vertex), 4);
    if (alloc.cpu != nullptr) {
      // The ring is write-combined memory: build in a local array, copy once.
      std::vector<Vertex> vertices(kQuads * 4);
      for (uint32_t i = 0; i < kQuads; ++i) {
        const uint32_t column = i % 50;
        const uint32_t row = i / 50;
        const float x0 = float(column * 8 + 1);
        const float y0 = float(120 + row * 6 + 1);
        const uint32_t color = Rgba(column * 5, row * 12, 128);
        Vertex* v = &vertices[i * 4];
        v[0] = {x0, y0, 0, 0, color};
        v[1] = {x0 + 6, y0, 1, 0, color};
        v[2] = {x0 + 6, y0 + 4, 1, 1, color};
        v[3] = {x0, y0 + 4, 0, 1, color};
      }
      std::memcpy(alloc.cpu, vertices.data(), vertices.size() * sizeof(Vertex));
      BindRegs(cmd);
      cmd->SetVertexBuffer(0, alloc.buffer, alloc.offset, alloc.size, sizeof(Vertex));
      prims_->DrawQuads(cmd, kQuads * 4, 0);
      ++draw_count_;
    }
  }
  // Row 1, x 400..480: depth test. Red at z 0.3, then green at z 0.6
  // overlapping it: the overlap stays red.
  {
    PipeSpec spec = base;
    spec.depth_test = true;
    spec.depth_write = true;
    cmd->SetPipeline(GetPipeline(spec));
    SetZ(0.3f);
    Quad(cmd, 400, 120, 460, 240, Rgba(255, 0, 0));
    SetZ(0.6f);
    Quad(cmd, 420, 120, 480, 240, Rgba(0, 255, 0));
    SetZ(0.0f);
  }
  // Row 1, cell 3: the D24S8 depth buffer read as a texture.
  {
    PipeSpec spec = base;
    spec.ps = kPsDepth;
    cmd->SetPipeline(GetPipeline(spec));
    cmd->SetTexture(kParamTextures, 0, depth_view_);
    Quad(cmd, 480, 120, 640, 240);
    // Row 2, cell 0: the resolved MSAA depth.
    cmd->SetTexture(kParamTextures, 0, depth_resolved_view_);
    Quad(cmd, 0, 240, 160, 360);
  }
  // Row 2, cell 1: the stencil plane.
  {
    PipeSpec spec = base;
    spec.ps = kPsStencil;
    cmd->SetPipeline(GetPipeline(spec));
    cmd->SetTexture(kParamTextures, 0, stencil_view_);
    SetParam(float(kCellW), float(kCellH), 0, 0);
    Quad(cmd, 160, 240, 320, 360);
  }
  // Row 2, cell 2: constants and blending. Left: red (white vertices times
  // the c0 tint) under 50% blue. Right: red plus the c40 register.
  {
    PipeSpec spec = base;
    cmd->SetPipeline(GetPipeline(spec));
    SetTint(1, 0, 0, 1);
    Quad(cmd, 320, 240, 400, 360);
    SetAdd(0, 128 / 255.0f, 0, 0);
    Quad(cmd, 400, 240, 480, 360);
    SetAdd(0, 0, 0, 0);
    SetTint(1, 1, 1, 1);
    spec.blend = true;
    cmd->SetPipeline(GetPipeline(spec));
    Quad(cmd, 320, 240, 400, 360, Rgba(0, 0, 255, 128));
  }
  // Row 2, cell 3: cube face -Y, 3D slice 1.
  {
    PipeSpec spec = base;
    spec.ps = kPsCube;
    cmd->SetPipeline(GetPipeline(spec));
    cmd->SetTexture(kParamTextures, 0, cube_view_);
    SetParam(0, -1, 0, 0);
    Quad(cmd, 480, 240, 560, 360);
    spec.ps = kPsTex3d;
    cmd->SetPipeline(GetPipeline(spec));
    cmd->SetTexture(kParamTextures, 0, volume_view_);
    SetParam(0.75f, 0, 0, 0);
    Quad(cmd, 560, 240, 640, 360);
  }
  cmd->SetTexture(kParamTextures, 0, nullptr);
  cmd->EndEvent();
}

bool App::Verify(const uint8_t* pixels, uint32_t row_pitch, int frame) {
  static const Check kChecks[] = {
      // Clear colour where nothing draws (the triangle cell's corner, the
      // gap between ring quads).
      {"clear colour", 2, 2, 32, 64, 96, 0},
      {"clear colour between ring quads", 0, 120, 32, 64, 96, 0},
      // Triangle: the centroid has a third of each vertex colour; near the
      // corners the vertex colour dominates.
      {"triangle centroid", 80, 77, 85, 85, 85, 4},
      {"triangle top (red)", 80, 16, 240, 8, 8, 16},
      {"triangle right (green)", 142, 107, 8, 240, 8, 20},
      {"triangle left (blue)", 18, 107, 8, 8, 240, 20},
      // BC1 DDS: one solid block per quadrant.
      {"BC1 red block", 200, 30, 255, 0, 0, 0},
      {"BC1 green block", 280, 30, 0, 255, 0, 0},
      {"BC1 blue block", 200, 90, 0, 0, 255, 0},
      {"BC1 white block", 280, 90, 255, 255, 255, 0},
      // RGBA8 DDS.
      {"RGBA8 red", 360, 30, 255, 0, 0, 0},
      {"RGBA8 green", 440, 30, 0, 255, 0, 0},
      {"RGBA8 blue", 360, 90, 0, 0, 255, 0},
      {"RGBA8 yellow", 440, 90, 255, 255, 0, 0},
      // MSAA resolve: inside and outside the triangle.
      {"MSAA inside", 500, 100, 255, 255, 255, 0},
      {"MSAA outside", 620, 20, 0, 0, 0, 0},
      // 1000 ring quads: first, some in the middle, last.
      {"ring quad 0", 4, 123, 0, 0, 128, 0},
      {"ring quad 49", 49 * 8 + 4, 123, 245, 0, 128, 0},
      {"ring quad 525", 25 * 8 + 4, 120 + 10 * 6 + 3, 125, 120, 128, 0},
      {"ring quad 999", 49 * 8 + 4, 120 + 19 * 6 + 3, 245, 228, 128, 0},
      // Depth test.
      {"depth test: near quad", 410, 180, 255, 0, 0, 0},
      {"depth test: overlap keeps near", 440, 180, 255, 0, 0, 0},
      {"depth test: far quad", 470, 180, 0, 255, 0, 0},
      // Depth as a texture (D24S8): 0.5 where the quad wrote, 1.0 elsewhere.
      {"depth read: written 0.5", 520, 180, 128, 128, 128, 1},
      {"depth read: cleared 1.0", 600, 180, 255, 255, 255, 0},
      // Resolved MSAA depth (D32): 0.25 inside the triangle.
      {"depth resolve: inside 0.25", 20, 340, 64, 64, 64, 1},
      {"depth resolve: outside 1.0", 140, 260, 255, 255, 255, 0},
      // Stencil plane: reference 0x80 where the quad wrote.
      {"stencil read: written 0x80", 200, 300, 128, 128, 128, 0},
      {"stencil read: cleared 0", 280, 300, 0, 0, 0, 0},
      // Blend and constants.
      {"blend 50% blue over red", 360, 300, 127, 0, 128, 2},
      {"constant c40 added", 440, 300, 255, 128, 0, 1},
      // Cube face -Y and 3D slice 1.
      {"cube face -Y", 520, 300, 200, 200, 40, 0},
      {"3D slice 1", 600, 300, 10, 10, 200, 0},
  };
  bool ok = true;
  for (const Check& check : kChecks) {
    const uint8_t* p = pixels + size_t(check.y) * row_pitch + check.x * 4;
    const int dr = std::abs(int(p[0]) - int(check.r));
    const int dg = std::abs(int(p[1]) - int(check.g));
    const int db = std::abs(int(p[2]) - int(check.b));
    if (dr > check.tolerance || dg > check.tolerance || db > check.tolerance || p[3] != 255) {
      std::fprintf(stderr,
                   "FAIL frame %d: %s at (%u, %u): got (%u, %u, %u, %u), expected "
                   "(%u, %u, %u, 255) +-%u\n",
                   frame, check.what, check.x, check.y, p[0], p[1], p[2], p[3], check.r,
                   check.g, check.b, check.tolerance);
      ok = false;
    }
  }
  // The resolved edge of the MSAA triangle must contain intermediate values:
  // a single-sampled target has none. Row 60 of the cell, around x = 80.
  bool edge = false;
  for (uint32_t x = 480 + 70; x < 480 + 92 && !edge; ++x) {
    const uint8_t r = pixels[size_t(60) * row_pitch + x * 4];
    edge = r > 16 && r < 240;
  }
  if (!edge) {
    std::fprintf(stderr, "FAIL frame %d: no partially covered pixel on the MSAA edge\n", frame);
    ok = false;
  }
  return ok;
}

void App::DestroyAll() {
  if (device_ == nullptr) return;
  delete pipelines_;
  delete prims_;
  rhi::TextureView* views[] = {scene_view_, msaa_resolved_view_, depth_resolved_view_,
                               depth_view_, stencil_view_,       bc1_view_,
                               rgba8_view_, white_view_,         cube_view_,
                               volume_view_};
  for (rhi::TextureView* view : views) device_->DestroyDeferred(view);
  rhi::Texture* textures[] = {scene_,          scene_depth_,   msaa_color_, msaa_depth_,
                              msaa_resolved_,  depth_resolved_, depth_stencil_, bc1_,
                              rgba8_,          white_,         cube_,       volume_};
  for (rhi::Texture* texture : textures) device_->DestroyDeferred(texture);
  device_->DestroyDeferred(readback_);
  device_->DestroyDeferred(vs_);
  for (rhi::Shader* ps : ps_) device_->DestroyDeferred(ps);
  device_->DestroyDeferred(layout_);
  if (swap_ != nullptr) device_->DestroySwapChain(swap_);
  rhi::DestroyDevice(device_);
  device_ = nullptr;
}

int App::Run() {
  using namespace rhi;
  WindowDesc window_desc;
  window_desc.title = "rhi_test";
  window_desc.width = 1280;
  window_desc.height = 720;
  window_desc.visible = !options_.hidden;
  window_ = CreatePlatformWindow(window_desc);
  if (window_ == nullptr) {
    std::fprintf(stderr, "FAIL: window creation\n");
    return 2;
  }
  window_->SetListener(this);

  DeviceDesc device_desc;
  device_desc.backend = options_.backend;
  device_desc.debug = options_.debug;
  device_ = CreateDevice(device_desc);
  if (device_ == nullptr) {
    std::fprintf(stderr, "FAIL: device creation\n");
    delete window_;
    return 2;
  }
  std::printf("rhi_test: %s on \"%s\", %u-bit, validation %s (requested)\n",
              device_->backend() == Backend::kD3D12 ? "D3D12" : "Vulkan",
              device_->adapter_name(), unsigned(sizeof(void*) * 8),
              options_.debug ? "on" : "off");

  SwapChainDesc swap_desc;
  swap_desc.window = window_->native();
  window_->GetClientSize(&swap_desc.width, &swap_desc.height);
  swap_ = device_->CreateSwapChain(swap_desc);
  if (swap_ == nullptr) {
    std::fprintf(stderr, "FAIL: swap chain creation\n");
    DestroyAll();
    delete window_;
    return 2;
  }

  const uint32_t readback_pitch = AlignUp(kSceneW * 4, kRowPitchAlignment);
  bool ok = true;
  int verified = 0;
  bool resized = false;
  PipeSpec final_spec;
  final_spec.ps = kPsTex2d;
  final_spec.rt_format = swap_->format();

  for (int frame = 0; (options_.frames == 0 || frame < options_.frames) && !quit_; ++frame) {
    if (!window_->PumpEvents()) break;
    // The resize path: change the real window size once; the WM_SIZE event
    // comes back through the listener.
    if (options_.resize_test && options_.frames >= 3 && frame == options_.frames / 2) {
      window_->SetClientSize(960, 540);
      window_->PumpEvents();
    }
    if (pending_width_ != 0 && pending_height_ != 0 &&
        (pending_width_ != swap_->width() || pending_height_ != swap_->height())) {
      if (!swap_->Resize(pending_width_, pending_height_)) {
        std::fprintf(stderr, "FAIL: swap chain resize to %ux%u\n", pending_width_,
                     pending_height_);
        ok = false;
        break;
      }
      resized = true;
    }

    Cmd* cmd = device_->BeginFrame();
    if (cmd == nullptr) {
      ok = false;
      break;
    }
    if (frame == 0 && !CreateStatics(cmd)) {
      std::fprintf(stderr, "FAIL: resource creation\n");
      device_->EndFrame();
      ok = false;
      break;
    }
    RenderScene(cmd);

    const bool check = frame == 0 || (options_.frames != 0 && frame == options_.frames - 1);
    if (check) {
      cmd->Transition(scene_, ResourceState::kCopySource);
      cmd->CopyTextureToBuffer(readback_, 0, readback_pitch, scene_, 0, 0, kSceneW, kSceneH);
    }
    cmd->Transition(scene_, ResourceState::kShaderResource);

    // Final pass (design 4.5): the off-screen image scaled to the window.
    Texture* back_buffer = swap_->AcquireBackBuffer();
    if (back_buffer != nullptr) {
      cmd->BeginEvent("final pass");
      cmd->Transition(back_buffer, ResourceState::kRenderTarget);
      SetTarget(cmd, back_buffer, nullptr, swap_->width(), swap_->height());
      const float kBlack[4] = {0, 0, 0, 1};
      cmd->ClearRenderTarget(RenderTarget{back_buffer}, kBlack);
      cmd->SetPipeline(GetPipeline(final_spec));
      cmd->SetTexture(kParamTextures, 0, scene_view_);
      cmd->SetSampler(kParamSamplers, 0, linear_sampler_);
      Quad(cmd, 0, 0, float(swap_->width()), float(swap_->height()));
      cmd->SetTexture(kParamTextures, 0, nullptr);
      cmd->Transition(back_buffer, ResourceState::kPresent);
      cmd->EndEvent();
    }
    const uint64_t submission = device_->EndFrame();
    // No vertical sync for the first half, vertical sync after: both
    // present paths get used (Vulkan switches present modes once).
    const uint32_t sync = (options_.frames != 0 && frame >= options_.frames / 2) ? 1 : 0;
    if (back_buffer != nullptr && !swap_->Present(sync)) {
      ok = false;
      break;
    }

    if (check) {
      device_->WaitForSubmission(submission);
      const uint8_t* pixels = static_cast<const uint8_t*>(device_->Map(readback_));
      device_->InvalidateForRead(readback_, 0, readback_->size());
      if (pixels == nullptr) {
        std::fprintf(stderr, "FAIL: read-back map\n");
        ok = false;
        break;
      }
      const bool frame_ok = Verify(pixels, readback_pitch, frame);
      ok = ok && frame_ok;
      ++verified;
      const bool last = options_.frames != 0 && frame == options_.frames - 1;
      if (!options_.screenshot.empty() && (last || options_.frames == 1 || !frame_ok)) {
        if (WritePng(options_.screenshot.c_str(), pixels, kSceneW, kSceneH, readback_pitch)) {
          std::printf("rhi_test: wrote %s\n", options_.screenshot.c_str());
        } else {
          std::fprintf(stderr, "FAIL: could not write %s\n", options_.screenshot.c_str());
          ok = false;
        }
      }
      device_->Unmap(readback_);
    }
  }

  if (device_ != nullptr) device_->WaitIdle();
  if (options_.frames != 0) {
    const int expected = options_.frames == 1 ? 1 : 2;
    if (verified != expected) {
      std::fprintf(stderr, "FAIL: %d of %d verification frames ran\n", verified, expected);
      ok = false;
    }
    if (options_.resize_test && options_.frames >= 3 && !resized) {
      std::fprintf(stderr, "FAIL: the swap chain was not resized\n");
      ok = false;
    }
  }
  if (pipelines_ != nullptr) {
    // Constant uploads are skipped when the registers did not change; the
    // pipeline cache creates each state once.
    std::printf("rhi_test: %u draws, %u + %u register-block uploads, %u pipelines (%u misses)\n",
                draw_count_, vs_regs_.upload_count(), ps_regs_.upload_count(),
                pipelines_->size(), pipelines_->miss_count());
    if (pipelines_->miss_count() != pipelines_->size() ||
        vs_regs_.upload_count() >= draw_count_) {
      std::fprintf(stderr, "FAIL: cache statistics\n");
      ok = false;
    }
  }
  uint32_t validation_errors = device_->ValidationErrorCount();
  DestroyAll();
  delete window_;
  if (validation_errors != 0) {
    std::fprintf(stderr, "FAIL: %u API validation error(s)\n", validation_errors);
    ok = false;
  }
  std::printf("rhi_test: %s\n", ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

}  // namespace

#ifdef _WIN32
// A crash must fail the test with a message, not with a silent exit code.
LONG WINAPI CrashFilter(EXCEPTION_POINTERS* info) {
  HMODULE module = nullptr;
  char name[260] = "?";
  void* address = info->ExceptionRecord->ExceptionAddress;
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                             GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         static_cast<const char*>(address), &module)) {
    GetModuleFileNameA(module, name, sizeof(name));
  }
  std::fprintf(stderr, "FAIL: exception 0x%08lX at %p (%s + 0x%zX)\n",
               info->ExceptionRecord->ExceptionCode, address, name,
               size_t(static_cast<char*>(address) - reinterpret_cast<char*>(module)));
  void* frames[32];
  const USHORT count = CaptureStackBackTrace(0, 32, frames, nullptr);
  for (USHORT i = 0; i < count; ++i) {
    HMODULE frame_module = nullptr;
    char frame_name[260] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<const char*>(frames[i]), &frame_module)) {
      GetModuleFileNameA(frame_module, frame_name, sizeof(frame_name));
    }
    std::fprintf(stderr, "  #%u %s + 0x%zX\n", unsigned(i), frame_name,
                 size_t(static_cast<char*>(frames[i]) - reinterpret_cast<char*>(frame_module)));
  }
  std::fflush(stderr);
  return EXCEPTION_EXECUTE_HANDLER;
}
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
  SetUnhandledExceptionFilter(&CrashFilter);
#endif
  // Unbuffered: the log must survive a crash.
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--frames" && i + 1 < argc) {
      options.frames = std::atoi(argv[++i]);
    } else if (arg == "--screenshot" && i + 1 < argc) {
      options.screenshot = argv[++i];
    } else if (arg == "--backend" && i + 1 < argc) {
      const std::string backend = argv[++i];
      if (backend == "vulkan") {
        options.backend = rhi::Backend::kVulkan;
      } else if (backend == "d3d12") {
        options.backend = rhi::Backend::kD3D12;
      } else {
        std::fprintf(stderr, "unknown back end %s\n", backend.c_str());
        return 2;
      }
    } else if (arg == "--hidden") {
      options.hidden = true;
    } else if (arg == "--debug") {
      options.debug = true;
    } else if (arg == "--no-debug") {
      options.debug = false;
    } else if (arg == "--no-resize") {
      options.resize_test = false;
    } else {
      std::fprintf(stderr,
                   "usage: rhi_test [--backend d3d12|vulkan] [--frames N] "
                   "[--screenshot out.png] [--hidden] [--debug|--no-debug] [--no-resize]\n");
      return 2;
    }
  }
  if (!rhi::IsBackendAvailable(options.backend)) {
    std::fprintf(stderr, "FAIL: this build has no such back end\n");
    return 2;
  }
  App app(options);
  return app.Run();
}
