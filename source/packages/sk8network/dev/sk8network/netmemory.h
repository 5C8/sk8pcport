// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net memory hooks of the online code: the allocation and free functions that OnlineInit installs.

#ifndef NETMEMORY_H
#define NETMEMORY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Net {

void OnlineInit(void *(*allocFn)(unsigned int, const char *), void (*freeFn)(void *));

void *OnlineAlloc(unsigned int size, const char *debugName);

void OnlineFree(void *ptr);

extern void *(*gAllocFn)(unsigned int, const char *);
extern void (*gFreeFn)(void *);

} // namespace Net
} // namespace Sk8

#endif // NETMEMORY_H
