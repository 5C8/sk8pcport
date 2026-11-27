// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8 units: the fixed update rate of the game simulation.

#ifndef MAIN_SK8UNITS_H
#define MAIN_SK8UNITS_H

#if defined _MSC_VER
    #pragma once
#endif
namespace Sk8 {
const int kUpdateHz = 60;                                   // simulation updates per second
const float kfUpdateHz = static_cast<float>(kUpdateHz);     // the same rate as a float (see below)

// kfUpdateHz is converted from an integer constant, not written as 60.0f: the explicit conversion
// makes it a dynamically initialized variable, as in the binary. The unoptimized libraries (be, fe)
// run an initializer that stores 60.0f into it; optimized code keeps it as initialized data and
// reads it from memory instead of using a literal. kUpdateHz itself has no storage or symbol.

} // namespace Sk8

#endif // MAIN_SK8UNITS_H
