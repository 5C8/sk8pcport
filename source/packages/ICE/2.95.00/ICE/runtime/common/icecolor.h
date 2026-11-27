// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE colour palette: static RGBA colour constants (components 0..255) of the ICE runtime.

#ifndef ICE_RUNTIME_COMMON_ICECOLOR_H
#define ICE_RUNTIME_COMMON_ICECOLOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "icemath.h"

// ICE colour palette: RGBA with every component in 0..255 (the alpha variants have a = 128). Each translation
// unit that includes this header gets its own copy (the binary has three, 16 bytes each, 0x844611C8,
// 0x844A7A64, 0x844A81C4 for BlackAlpha); the values are statically initialized in the binary.
static ICE::Vector4 BlackAlpha(0.0f, 0.0f, 0.0f, 128.0f);
static ICE::Vector4 Black(0.0f, 0.0f, 0.0f, 255.0f);
static ICE::Vector4 WhiteAlpha(255.0f, 255.0f, 255.0f, 128.0f);
static ICE::Vector4 White(255.0f, 255.0f, 255.0f, 255.0f);
static ICE::Vector4 Grey(100.0f, 100.0f, 100.0f, 255.0f);
static ICE::Vector4 GreyBright(180.0f, 180.0f, 180.0f, 255.0f);
static ICE::Vector4 OrangeAlpha(220.0f, 110.0f, 10.0f, 128.0f);
static ICE::Vector4 Yellow(200.0f, 200.0f, 20.0f, 255.0f);
static ICE::Vector4 Green(20.0f, 100.0f, 20.0f, 255.0f);
static ICE::Vector4 RedHi(220.0f, 20.0f, 20.0f, 255.0f);
static ICE::Vector4 GreenHi(20.0f, 220.0f, 20.0f, 255.0f);
static ICE::Vector4 BlueHi(20.0f, 20.0f, 220.0f, 255.0f);
static ICE::Vector4 CyanLight(96.0f, 128.0f, 128.0f, 255.0f);
static ICE::Vector4 VioletLight(128.0f, 96.0f, 128.0f, 255.0f);
static ICE::Vector4 GreenDark(20.0f, 60.0f, 20.0f, 255.0f);
static ICE::Vector4 GreenBright(20.0f, 160.0f, 20.0f, 255.0f);
static ICE::Vector4 OrangeDark(80.0f, 40.0f, 20.0f, 255.0f);
static ICE::Vector4 OrangeBright(200.0f, 100.0f, 20.0f, 255.0f);
static ICE::Vector4 RedDark(60.0f, 20.0f, 20.0f, 255.0f);
static ICE::Vector4 RedBright(160.0f, 20.0f, 20.0f, 255.0f);
static ICE::Vector4 BlueDark(20.0f, 20.0f, 80.0f, 255.0f);
static ICE::Vector4 BluedBright(20.0f, 20.0f, 200.0f, 255.0f);
static ICE::Vector4 VioletDark(60.0f, 20.0f, 80.0f, 255.0f);
static ICE::Vector4 VioletBright(160.0f, 20.0f, 200.0f, 255.0f);
static ICE::Vector4 YellowDark(80.0f, 60.0f, 20.0f, 255.0f);
static ICE::Vector4 YellowBright(160.0f, 120.0f, 20.0f, 255.0f);

#endif // ICE_RUNTIME_COMMON_ICECOLOR_H
