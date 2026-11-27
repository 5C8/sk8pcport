// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Util: small helpers (debug host address, address text, byte-order swap, Abs).

#ifndef JUICECORE_JUICEUTIL_H
#define JUICECORE_JUICEUTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {
namespace Util {

const char *GetXboxDebugIP();

char *InAddrGetText(unsigned char *addr, char *str, int len);

void EndianSwitch(char *pData, unsigned int size);

float Abs(float value);

} // namespace Util
} // namespace Juice

#endif // JUICECORE_JUICEUTIL_H
