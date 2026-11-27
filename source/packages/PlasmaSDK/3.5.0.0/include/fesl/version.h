// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaVersion: the PlasmaSDK version, as a number and a string.

#ifndef FESL_VERSION_H
#define FESL_VERSION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class PlasmaVersion
{
public:
    static const char *GetVersionStr() { return "3.5.1.0.20"; }  // 0x8325DAA0

    static int GetVersion();

private:
    static const int ver;
};

} // namespace Fesl

#endif // FESL_VERSION_H
