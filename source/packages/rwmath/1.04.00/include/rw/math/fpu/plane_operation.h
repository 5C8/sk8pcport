// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Plane operation header of rwmath (1.04.00\include\rw\math\fpu).
///
/// Recreated (files1): the PDB names it in the file lists of 60 modules (AnimCommandSystem_lib.obj,
/// asset_lib.obj, ...), but no function or line record of the binary comes from it, so no code from it
/// survives. Its declarations and includes are unknown (the PDB keeps no type source lines). A newer version
/// is in the references: Extra AE
/// Stuff\Code\fifa\gameplay\tools\DeepLearning\Lib\rwmath\include\rw\math\fpu\plane_operation.h.

#ifndef RWMATH_FPU_PLANE_OPERATION_H
#define RWMATH_FPU_PLANE_OPERATION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace math {
namespace fpu {

/// Number of points an intersection with a plane has: none, one or infinitely many (a type the PDB has without
/// a source line).
enum PlaneIntersection
{
    PI_ZERO = 0,
    PI_ONE = 1,
    PI_INFINITY = 2,
};

} // namespace fpu
} // namespace math
} // namespace rw

#endif // RWMATH_FPU_PLANE_OPERATION_H
