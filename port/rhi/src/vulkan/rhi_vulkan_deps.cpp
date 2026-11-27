// The one translation unit holding the Vulkan Memory Allocator
// implementation (MIT, Advanced Micro Devices; vendored in rexglue-skate3
// thirdparty/vulkan-memory-allocator). volk.c is compiled as its own source.

#include "rhi_vulkan_config.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#endif
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
