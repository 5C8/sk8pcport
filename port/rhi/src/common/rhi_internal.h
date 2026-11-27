#pragma once

// Internals shared by the back ends: logging, the slot allocator of the
// descriptor heaps, the frame ring.
//
// SlotAllocator is lifted from rexglue-skate3
// src/graphics/d3d12/native_rhi_d3d12.cpp (BSD 3-Clause, Copyright (c) 2026
// Tom Clay; portions Copyright (c) 2022 Ben Vanik and Xenia project
// contributors; see THIRD_PARTY/rexglue-skate3-LICENSE.txt).

#include <cstdarg>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

#include <rhi/rhi.h>

namespace rhi {

// printf-style logging through DeviceDesc::log.
struct Logger {
  LogFn fn = nullptr;
  void* user = nullptr;
  void Log(LogLevel level, const char* format, ...) const;
};

// Back-end factories (rhi_device.cpp dispatches to them).
Device* CreateDeviceD3D12(const DeviceDesc& desc);
void DestroyDeviceD3D12(Device* device);
Device* CreateDeviceVulkan(const DeviceDesc& desc);
void DestroyDeviceVulkan(Device* device);

// A slot allocator over a fixed-size descriptor heap with submission-keyed
// retirement. Freed multi-slot runs are recycled by exact run length (tables
// have a few fixed sizes).
struct SlotAllocator {
  uint32_t capacity = 0;
  uint32_t next = 0;
  std::vector<uint32_t> free_list;
  std::unordered_map<uint32_t, std::vector<uint32_t>> free_runs;
  // (first_slot, count, submission)
  std::vector<std::pair<std::pair<uint32_t, uint32_t>, uint64_t>> retired;

  bool Alloc(uint32_t count, uint32_t* out);
  void Retire(uint32_t first, uint32_t count, uint64_t submission) {
    retired.emplace_back(std::make_pair(first, count), submission);
  }
  // Frees every run whose submission the GPU completed.
  void Drain(uint64_t completed);
  void Reset() {
    next = 0;
    free_list.clear();
    free_runs.clear();
    retired.clear();
  }
};

// The frame ring behind Cmd::AllocTransient: pages of persistently mapped
// upload memory, bump-allocated. Pages used by a submission are parked until
// the GPU completed it, then reused. Owner thread only.
class TransientRing {
 public:
  void Initialize(Device* device, uint32_t page_size, uint32_t page_slack) {
    device_ = device;
    page_size_ = page_size;
    page_slack_ = page_slack;
  }
  void Shutdown();

  TransientAlloc Alloc(uint32_t size, uint32_t alignment);
  // The pages touched since the last call belong to `submission`.
  void OnSubmit(uint64_t submission);
  // Makes pages of completed submissions available again.
  void Reclaim(uint64_t completed);

  uint32_t epoch() const { return epoch_; }

 private:
  struct Page {
    Buffer* buffer = nullptr;
    void* cpu = nullptr;
    uint32_t size = 0;
    uint64_t submission = 0;
  };
  bool NewPage(uint32_t min_size);

  Device* device_ = nullptr;
  uint32_t page_size_ = 0;
  // Bytes kept free at the end of every page so a fixed-range constant
  // buffer descriptor (Vulkan dynamic uniform buffers) never reaches past it.
  uint32_t page_slack_ = 0;
  Page current_;
  uint32_t offset_ = 0;
  std::vector<Page> used_;     // filled in the submission being recorded
  std::vector<Page> pending_;  // waiting for the GPU
  std::vector<Page> free_;
  uint32_t epoch_ = 0;
};

}  // namespace rhi
