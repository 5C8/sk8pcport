// Back-end-independent parts of sk8rhi: device factory, logging, format
// table, slot allocator, frame ring.
//
// SlotAllocator is lifted from rexglue-skate3
// src/graphics/d3d12/native_rhi_d3d12.cpp (BSD 3-Clause, Copyright (c) 2026
// Tom Clay; portions Copyright (c) 2022 Ben Vanik and Xenia project
// contributors; see THIRD_PARTY/rexglue-skate3-LICENSE.txt).

#include "rhi_internal.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>

namespace rhi {

// ---- logging ---------------------------------------------------------------

void Logger::Log(LogLevel level, const char* format, ...) const {
  char message[2048];
  va_list args;
  va_start(args, format);
  std::vsnprintf(message, sizeof(message), format, args);
  va_end(args);
  if (fn != nullptr) {
    fn(level, message, user);
    return;
  }
  static const char* const kPrefix[] = {"rhi: ", "rhi warning: ", "rhi ERROR: "};
  std::fprintf(stderr, "%s%s\n", kPrefix[uint32_t(level) < 3 ? uint32_t(level) : 2], message);
  std::fflush(stderr);
}

// ---- costly-event counters -------------------------------------------------

bool g_events_enabled = false;

namespace {
std::atomic<uint64_t> g_event_count[uint32_t(Event::kCount)];
std::atomic<uint64_t> g_event_ns[uint32_t(Event::kCount)];
}  // namespace

void SetEventsEnabled(bool enabled) { g_events_enabled = enabled; }

uint64_t EventClockNs() {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

void RecordEvent(Event event, uint64_t ns) {
  if (!g_events_enabled || uint32_t(event) >= uint32_t(Event::kCount)) return;
  g_event_count[uint32_t(event)].fetch_add(1, std::memory_order_relaxed);
  g_event_ns[uint32_t(event)].fetch_add(ns, std::memory_order_relaxed);
}

void ReadEvents(EventTotals* out) {
  for (uint32_t i = 0; i < uint32_t(Event::kCount); ++i) {
    out->count[i] = g_event_count[i].load(std::memory_order_relaxed);
    out->ns[i] = g_event_ns[i].load(std::memory_order_relaxed);
  }
}

// ---- device factory --------------------------------------------------------

bool IsBackendAvailable(Backend backend) {
  switch (backend) {
    case Backend::kD3D12:
#if SK8RHI_D3D12
      return true;
#else
      return false;
#endif
    case Backend::kVulkan:
#if SK8RHI_VULKAN
      return true;
#else
      return false;
#endif
  }
  return false;
}

Device* CreateDevice(const DeviceDesc& desc) {
  switch (desc.backend) {
    case Backend::kD3D12:
#if SK8RHI_D3D12
      return CreateDeviceD3D12(desc);
#else
      break;
#endif
    case Backend::kVulkan:
#if SK8RHI_VULKAN
      return CreateDeviceVulkan(desc);
#else
      break;
#endif
  }
  Logger logger{desc.log, desc.log_user};
  logger.Log(LogLevel::kError, "back end %u is not compiled into this build",
             uint32_t(desc.backend));
  return nullptr;
}

void DestroyDevice(Device* device) {
  if (device == nullptr) return;
  switch (device->backend()) {
    case Backend::kD3D12:
#if SK8RHI_D3D12
      DestroyDeviceD3D12(device);
#endif
      break;
    case Backend::kVulkan:
#if SK8RHI_VULKAN
      DestroyDeviceVulkan(device);
#endif
      break;
  }
}

// ---- inline Cmd helpers ----------------------------------------------------

TransientAlloc Cmd::SetConstants(uint32_t param, const void* data, uint32_t size) {
  TransientAlloc alloc = AllocTransient(size, kBufferOffsetAlignment);
  if (alloc.cpu != nullptr) {
    std::memcpy(alloc.cpu, data, size);
    SetConstantBuffer(param, alloc.buffer, alloc.offset);
  }
  return alloc;
}

void Cmd::SetRenderTargets(Texture* color, Texture* depth) {
  RenderTarget color_target{color, 0, 0};
  RenderTarget depth_target{depth, 0, 0};
  SetRenderTargets(color != nullptr ? 1 : 0, color != nullptr ? &color_target : nullptr,
                   depth != nullptr ? &depth_target : nullptr);
}

// ---- formats ---------------------------------------------------------------

FormatInfo GetFormatInfo(Format format) {
#define F(name, bytes) \
  case Format::k##name: \
    return FormatInfo{1, 1, bytes, false, false, false, #name};
#define BC(name, bytes) \
  case Format::k##name: \
    return FormatInfo{4, 4, bytes, true, false, false, #name};
#define D(name, bytes, stencil) \
  case Format::k##name: \
    return FormatInfo{1, 1, bytes, false, true, stencil, #name};
  switch (format) {
    F(R32G32B32A32_FLOAT, 16) F(R32G32B32A32_UINT, 16) F(R32G32B32A32_SINT, 16)
    F(R32G32B32_FLOAT, 12) F(R32G32B32_UINT, 12) F(R32G32B32_SINT, 12)
    F(R16G16B16A16_FLOAT, 8) F(R16G16B16A16_UNORM, 8) F(R16G16B16A16_UINT, 8)
    F(R16G16B16A16_SNORM, 8) F(R16G16B16A16_SINT, 8)
    F(R32G32_FLOAT, 8) F(R32G32_UINT, 8) F(R32G32_SINT, 8)
    D(D32_FLOAT_S8X24_UINT, 8, true)
    F(R10G10B10A2_UNORM, 4) F(R10G10B10A2_UINT, 4) F(R11G11B10_FLOAT, 4)
    F(R8G8B8A8_UNORM, 4) F(R8G8B8A8_UNORM_SRGB, 4) F(R8G8B8A8_UINT, 4)
    F(R8G8B8A8_SNORM, 4) F(R8G8B8A8_SINT, 4)
    F(R16G16_FLOAT, 4) F(R16G16_UNORM, 4) F(R16G16_UINT, 4) F(R16G16_SNORM, 4)
    F(R16G16_SINT, 4)
    D(D32_FLOAT, 4, false)
    F(R32_FLOAT, 4) F(R32_UINT, 4) F(R32_SINT, 4)
    D(D24_UNORM_S8_UINT, 4, true)
    F(R8G8_UNORM, 2) F(R8G8_UINT, 2) F(R8G8_SNORM, 2) F(R8G8_SINT, 2)
    F(R16_FLOAT, 2)
    D(D16_UNORM, 2, false)
    F(R16_UNORM, 2) F(R16_UINT, 2) F(R16_SNORM, 2) F(R16_SINT, 2)
    F(R8_UNORM, 1) F(R8_UINT, 1) F(R8_SNORM, 1) F(R8_SINT, 1)
    BC(BC1_UNORM, 8) BC(BC1_UNORM_SRGB, 8) BC(BC2_UNORM, 16) BC(BC2_UNORM_SRGB, 16)
    BC(BC3_UNORM, 16) BC(BC3_UNORM_SRGB, 16) BC(BC4_UNORM, 8) BC(BC4_SNORM, 8)
    BC(BC5_UNORM, 16) BC(BC5_SNORM, 16)
    F(B5G6R5_UNORM, 2) F(B5G5R5A1_UNORM, 2)
    F(B8G8R8A8_UNORM, 4) F(B8G8R8X8_UNORM, 4) F(B8G8R8A8_UNORM_SRGB, 4)
    F(B8G8R8X8_UNORM_SRGB, 4) F(B4G4R4A4_UNORM, 2)
    default:
      return FormatInfo{1, 1, 0, false, false, false, nullptr};
  }
#undef F
#undef BC
#undef D
}

Format SrgbFormatOf(Format format) {
  switch (format) {
    case Format::kR8G8B8A8_UNORM:
      return Format::kR8G8B8A8_UNORM_SRGB;
    case Format::kB8G8R8A8_UNORM:
      return Format::kB8G8R8A8_UNORM_SRGB;
    case Format::kB8G8R8X8_UNORM:
      return Format::kB8G8R8X8_UNORM_SRGB;
    case Format::kBC1_UNORM:
      return Format::kBC1_UNORM_SRGB;
    case Format::kBC2_UNORM:
      return Format::kBC2_UNORM_SRGB;
    case Format::kBC3_UNORM:
      return Format::kBC3_UNORM_SRGB;
    default:
      return Format::kUnknown;
  }
}

uint32_t FormatRowBytes(Format format, uint32_t width) {
  FormatInfo info = GetFormatInfo(format);
  return ((width + info.block_width - 1) / info.block_width) * info.bytes_per_block;
}

uint32_t FormatRowCount(Format format, uint32_t height) {
  FormatInfo info = GetFormatInfo(format);
  return (height + info.block_height - 1) / info.block_height;
}

// ---- slot allocator --------------------------------------------------------

bool SlotAllocator::Alloc(uint32_t count, uint32_t* out) {
  if (count == 1 && !free_list.empty()) {
    *out = free_list.back();
    free_list.pop_back();
    return true;
  }
  if (count > 1) {
    auto it = free_runs.find(count);
    if (it != free_runs.end() && !it->second.empty()) {
      *out = it->second.back();
      it->second.pop_back();
      return true;
    }
  }
  if (next + count <= capacity) {
    *out = next;
    next += count;
    return true;
  }
  if (count == 1) {
    // Single slot fallback: split a freed run.
    for (auto& [len, runs] : free_runs) {
      if (!runs.empty()) {
        const uint32_t first = runs.back();
        runs.pop_back();
        for (uint32_t i = 1; i < len; ++i) {
          free_list.push_back(first + i);
        }
        *out = first;
        return true;
      }
    }
  }
  return false;
}

void SlotAllocator::Drain(uint64_t completed) {
  size_t kept = 0;
  for (size_t i = 0; i < retired.size(); ++i) {
    const auto& entry = retired[i];
    if (entry.second <= completed) {
      if (entry.first.second > 1) {
        free_runs[entry.first.second].push_back(entry.first.first);
      } else {
        free_list.push_back(entry.first.first);
      }
    } else {
      retired[kept++] = entry;
    }
  }
  retired.resize(kept);
}

// ---- frame ring ------------------------------------------------------------

bool TransientRing::NewPage(uint32_t min_size) {
  ScopedEvent event_timer(Event::kTransientPage);
  if (current_.buffer != nullptr) {
    used_.push_back(current_);
    current_ = Page{};
  }
  offset_ = 0;
  for (size_t i = 0; i < free_.size(); ++i) {
    if (free_[i].size >= min_size) {
      current_ = free_[i];
      // Reuse check: a free page must belong to a submission the GPU finished.
      const uint64_t completed = device_->CompletedSubmission();
      if (current_.submission > completed) {
        static int reported = 0;
        if (reported++ < 20) {
          std::fprintf(stderr, "rhi ERROR: transient page reused early (page submission %llu, completed %llu)\n",
                       static_cast<unsigned long long>(current_.submission),
                       static_cast<unsigned long long>(completed));
        }
      }
      free_[i] = free_.back();
      free_.pop_back();
      return true;
    }
  }
  BufferDesc desc;
  desc.size = std::max(min_size, page_size_);
  desc.heap = HeapKind::kUpload;
  Buffer* buffer = device_->CreateBuffer(desc);
  if (buffer == nullptr) return false;
  current_.buffer = buffer;
  current_.cpu = device_->Map(buffer);
  current_.size = uint32_t(desc.size);
  return current_.cpu != nullptr;
}

TransientAlloc TransientRing::Alloc(uint32_t size, uint32_t alignment) {
  TransientAlloc result;
  if (alignment == 0) alignment = 1;
  uint32_t start = AlignUp(offset_, alignment);
  if (current_.buffer == nullptr || start + size + page_slack_ > current_.size) {
    if (!NewPage(size + page_slack_)) return result;
    start = 0;
  }
  offset_ = start + size;
  result.buffer = current_.buffer;
  result.offset = start;
  result.cpu = static_cast<uint8_t*>(current_.cpu) + start;
  result.size = size;
  return result;
}

void TransientRing::OnSubmit(uint64_t submission) {
  if (current_.buffer != nullptr) {
    used_.push_back(current_);
    current_ = Page{};
    offset_ = 0;
  }
  for (Page& page : used_) {
    page.submission = submission;
    pending_.push_back(page);
  }
  used_.clear();
  ++epoch_;
}

void TransientRing::Reclaim(uint64_t completed) {
  size_t kept = 0;
  for (size_t i = 0; i < pending_.size(); ++i) {
    if (pending_[i].submission <= completed) {
      // Oversized one-off pages are not worth keeping around (32-bit address
      // space).
      if (pending_[i].size > page_size_ * 2) {
        device_->DestroyDeferred(pending_[i].buffer);
      } else {
        free_.push_back(pending_[i]);
      }
    } else {
      pending_[kept++] = pending_[i];
    }
  }
  pending_.resize(kept);
}

void TransientRing::Shutdown() {
  if (device_ == nullptr) return;
  if (current_.buffer != nullptr) device_->DestroyDeferred(current_.buffer);
  for (Page& page : used_) device_->DestroyDeferred(page.buffer);
  for (Page& page : pending_) device_->DestroyDeferred(page.buffer);
  for (Page& page : free_) device_->DestroyDeferred(page.buffer);
  current_ = Page{};
  used_.clear();
  pending_.clear();
  free_.clear();
}

}  // namespace rhi
